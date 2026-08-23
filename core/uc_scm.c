/* ===========================================================================
 * uc_scm.c - the git baseline, and the per-document diff the gutter reads
 * (UCD-29).  See uc_scm.h for the decisions; uc_diff.c is the algorithm.
 * ======================================================================== */
#include "unocode.h"
#include "uc_scm.h"
#include "uc_proc.h"

/* ---- what is known about each file ---------------------------------------- */

enum { F_NEW = 0, F_ASKING, F_READY };

typedef struct {
    int   used;
    int   vol;
    char  dir[UC_PATH_MAX], name[UC_NAME_MAX];
    int   state;
    int   tracked;                 /* the baseline came from git HEAD       */
    char *base; int baselen;       /* HEAD's bytes, ours to free            */
    unsigned char *flag; int nflag;
    /* What the flags were computed FROM.  The document's revision alone is
     * not enough: an untracked file is compared against the local snapshot,
     * and that is replaced under us on every save. */
    int         diff_valid;
    unsigned    diff_rev;
    const char *diff_base;
    int         diff_baselen;
    unsigned long touched;
} ScmFile;

#define UC_SCM_FILES 24
static ScmFile g_f[UC_SCM_FILES];
static unsigned long g_clock;

static void file_drop_diff(ScmFile *f)
{
    free(f->flag);
    f->flag = 0;
    f->nflag = 0;
    f->diff_valid = 0;
}

static void file_drop(ScmFile *f)
{
    file_drop_diff(f);
    free(f->base);
    memset(f, 0, sizeof *f);
}

/* Documents are addressed by PATH here, never by UcDoc *: they live in a
 * shifting array and are closed while something still refers to them, which
 * is the same reason UCD-26's navigation history keeps paths. */
static ScmFile *file_find(UcDoc *d, int make)
{
    ScmFile *lru = 0;
    int i;
    if (!d || d->vol < 0 || !d->name[0]) return 0;
    for (i = 0; i < UC_SCM_FILES; i++) {
        ScmFile *f = &g_f[i];
        if (f->used && f->vol == d->vol && !strcmp(f->dir, d->dir) &&
            !strcmp(f->name, d->name)) {
            f->touched = ++g_clock;
            return f;
        }
    }
    if (!make) return 0;
    for (i = 0; i < UC_SCM_FILES; i++) {
        if (!g_f[i].used) { lru = &g_f[i]; break; }
        if (!lru || g_f[i].touched < lru->touched) lru = &g_f[i];
    }
    if (!lru) return 0;
    if (lru->used) file_drop(lru);
    lru->used = 1;
    lru->vol = d->vol;
    uc_scpy(lru->dir, d->dir, (int)sizeof lru->dir);
    uc_scpy(lru->name, d->name, (int)sizeof lru->name);
    lru->state = F_NEW;
    lru->touched = ++g_clock;
    return lru;
}

/* ---- asking git ------------------------------------------------------------
 *
 * `git cat-file --batch` reads object names on stdin and answers
 * "<sha> <type> <size>\n<bytes>\n", or "<name> missing\n".  One child answers
 * one question and is then let go: a long-lived one per repository would save
 * a fork and would cost the whole lifecycle - a repository that moved, a git
 * that died, a request outliving the document that wanted it - for a saving
 * nobody can perceive.
 *
 * One job runs at a time.  Opening a folder can queue twenty files, and twenty
 * concurrent gits is a worse citizen than one at a time on a machine that is
 * also compiling something.
 */
static uc_proc *g_p;
static int      g_job = -1;
static char     g_req[UC_FULL_MAX + 16];
static int      g_reqlen, g_reqat;
static char    *g_out;
static int      g_outlen, g_outcap;
static unsigned long g_started;

#define UC_SCM_TIMEOUT_MS 8000

static void job_end(void)
{
    if (g_p) { uc_proc_free(g_p); g_p = 0; }
    g_job = -1;
    g_outlen = 0;
    g_reqlen = g_reqat = 0;
}

/* No blob came back, for any of the reasons there are: no git on the PATH,
 * not a repository, a repository with no commit yet, or a path git does not
 * have.  The file keeps its marks - drawn against the local snapshot, which is
 * what the gutter did before this task existed and is still worth having. */
static void job_untracked(ScmFile *f)
{
    if (f) { f->state = F_READY; f->tracked = 0; f->diff_valid = 0; }
    job_end();
}

static int out_reserve(int need)
{
    char *p;
    if (need <= g_outcap) return 1;
    if (need < 8192) need = 8192;
    p = (char *)realloc(g_out, (unsigned long)need);
    if (!p) return 0;
    g_out = p;
    g_outcap = need;
    return 1;
}

/* 1 when a whole reply has been seen and dealt with - which includes deciding
 * it was a refusal.  0 means keep reading. */
static int job_parse(ScmFile *f)
{
    int i, hdr = -1, size = 0, digits = 0;
    const char *sp = 0;

    for (i = 0; i < g_outlen; i++) if (g_out[i] == '\n') { hdr = i; break; }
    if (hdr < 0) return 0;
    /* The size is the last field of "<sha> <type> <size>".  Anything else on
     * that line - "missing", "ambiguous" - is git saying no. */
    for (i = hdr - 1; i >= 0; i--) if (g_out[i] == ' ') { sp = g_out + i + 1; break; }
    if (!sp) { job_untracked(f); return 1; }
    for (i = 0; sp + i < g_out + hdr; i++) {
        if (sp[i] < '0' || sp[i] > '9') { digits = -1; break; }
        size = size * 10 + (sp[i] - '0');
        digits++;
    }
    if (digits <= 0) { job_untracked(f); return 1; }
    if (g_outlen < hdr + 1 + size) return 0;          /* the body is still arriving */

    free(f->base);
    f->base = (char *)malloc((unsigned long)size + 1);
    if (f->base) {
        memcpy(f->base, g_out + hdr + 1, (unsigned long)size);
        f->base[size] = 0;
        f->baselen = size;
        f->tracked = 1;
    } else {
        f->baselen = 0;
        f->tracked = 0;
    }
    f->state = F_READY;
    f->diff_valid = 0;
    job_end();
    uc_repaint();
    return 1;
}

static void job_start(ScmFile *f, int idx)
{
    char wd[UC_FULL_MAX];
    int n;

    if (!uc_proc_available() ||
        !uc_proc_workdir(f->vol, f->dir, wd, (int)sizeof wd)) {
        f->state = F_READY;
        f->tracked = 0;
        return;
    }
    g_p = uc_proc_spawn_pipes("git cat-file --batch", wd);
    if (!g_p) { f->state = F_READY; f->tracked = 0; return; }

    /* "HEAD:./NAME" - the ./ makes git resolve the path against the child's
     * working directory, which is the file's own, so no repository root has
     * to be found first and no path has to be made relative to one. */
    uc_scpy(g_req, "HEAD:./", (int)sizeof g_req);
    n = (int)strlen(g_req);
    uc_scpy(g_req + n, f->name, (int)sizeof g_req - n);
    n = (int)strlen(g_req);
    if (n < (int)sizeof g_req - 1) { g_req[n++] = '\n'; g_req[n] = 0; }
    g_reqlen = n;
    g_reqat = 0;
    g_outlen = 0;
    g_job = idx;
    g_started = uno_dbg_uptime_ms();
    f->state = F_ASKING;
}

void uc_scm_tick(void)
{
    ScmFile *f;
    int i;

    if (g_p) {
        f = (g_job >= 0 && g_job < UC_SCM_FILES) ? &g_f[g_job] : 0;
        if (!f || !f->used) { job_end(); return; }
        /* A child on pipes has a non-blocking stdin and may take less than it
         * is given, so the request is written across frames if it has to be. */
        if (g_reqat < g_reqlen) {
            int w = uc_proc_write(g_p, g_req + g_reqat, g_reqlen - g_reqat);
            if (w > 0) g_reqat += w;
        }
        for (;;) {
            int got;
            if (!out_reserve(g_outlen + 8192)) { job_untracked(f); return; }
            got = uc_proc_read(g_p, g_out + g_outlen, 8192);
            if (got > 0) { g_outlen += got; continue; }
            if (got < 0) {                       /* the child ended and drained */
                if (!job_parse(f)) job_untracked(f);
                return;
            }
            break;                               /* nothing waiting, which is normal */
        }
        if (job_parse(f)) return;
        if (uno_dbg_uptime_ms() - g_started > UC_SCM_TIMEOUT_MS) job_untracked(f);
        return;
    }
    for (i = 0; i < UC_SCM_FILES; i++)
        if (g_f[i].used && g_f[i].state == F_NEW) { job_start(&g_f[i], i); return; }
}

void uc_scm_shutdown(void)
{
    int i;
    job_end();
    for (i = 0; i < UC_SCM_FILES; i++) if (g_f[i].used) file_drop(&g_f[i]);
    free(g_out); g_out = 0; g_outcap = 0;
    uc_diff_free_scratch();
}

void uc_scm_invalidate(UcDoc *d)
{
    int i;
    if (!d) {
        /* Everything, baselines included: a commit, a checkout or a stash
         * happened outside the editor and HEAD is not what it was. */
        job_end();
        for (i = 0; i < UC_SCM_FILES; i++) if (g_f[i].used) file_drop(&g_f[i]);
        uc_repaint();
        return;
    }
    /* One document, its diff only.  Saving a file does not move HEAD, so a
     * tracked baseline is still good; what a save replaces is the local
     * snapshot an UNtracked file is compared against. */
    {
        ScmFile *f = file_find(d, 0);
        if (f) file_drop_diff(f);
    }
}

/* ---- what the gutter asks -------------------------------------------------- */

static ScmFile *file_ready(UcDoc *d)
{
    ScmFile *f;
    const char *base;
    int baselen, nl;

    if (!d || !d->text) return 0;
    f = file_find(d, 1);
    if (!f) return 0;
    if (f->state != F_READY) return 0;          /* the answer is still coming */

    base    = f->tracked ? f->base    : d->base;
    baselen = f->tracked ? f->baselen : d->baselen;
    if (!base) return 0;

    nl = uc_line_count(d);
    if (f->diff_valid && f->diff_rev == d->rev && f->diff_base == base &&
        f->diff_baselen == baselen && f->nflag == nl)
        return f;

    file_drop_diff(f);
    if (nl <= 0) return 0;
    /* Not zeroed here: uc_diff_lines clears the capacity it is given before it
     * writes anything, and on failure the array is freed unread. */
    f->flag = (unsigned char *)malloc((unsigned long)nl);
    if (!f->flag) return 0;
    f->nflag = nl;
    /* The counts are not kept: nothing reads them yet, and the SCM panel
     * (UCD-31) can ask uc_diff_lines for them when it is the thing that
     * needs them. */
    if (!uc_diff_lines(base, baselen, d->text, d->len, f->flag, nl, 0, 0)) {
        file_drop_diff(f);
        return 0;
    }
    f->diff_valid    = 1;
    f->diff_rev      = d->rev;
    f->diff_base     = base;
    f->diff_baselen  = baselen;
    return f;
}

const unsigned char *uc_scm_flags(UcDoc *d, int *n)
{
    ScmFile *f = file_ready(d);
    if (n) *n = f ? f->nflag : 0;
    return f ? f->flag : 0;
}

int uc_scm_tracked(UcDoc *d)
{
    ScmFile *f = file_find(d, 0);
    return f && f->state == F_READY && f->tracked;
}
