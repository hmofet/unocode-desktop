/* ===========================================================================
 * uc_diff.h - a line diff, and the three answers a gutter wants from one
 * (UCD-29).
 *
 * THIS FILE HAS NO EDITOR IN IT.  No framebuffer, no toolkit, no filesystem,
 * no UcDoc - two byte buffers in, one byte per line out.  That is why it is
 * separate from uc_scm.c, which has all four: this half can be compiled and
 * exercised on the build host in a second, by core/tools/test.sh, in both the
 * desktop tree and the UnoDOS one.  A diff is exactly the kind of code that
 * is easy to write plausibly and hard to write correctly, so the half that
 * can be tested cheaply is kept testable.
 *
 * It still takes unocode.h in the .c, for memcpy and malloc.  Reaching for
 * <string.h> instead is what every other file in core/ avoids and for a reason
 * that only shows up two repositories away: the core declares its own libc
 * prototypes with `unsigned long`, pc64 is built with mingw where that is 32
 * bits against a 64-bit size_t, and the two declarations then conflict so
 * hard that nothing in the module compiles.  On this build host they are the
 * same type and either spelling is silently fine.
 *
 * THE ALGORITHM IS MYERS, IN ITS LINEAR-SPACE FORM.  The greedy variant of
 * O(ND) has to keep every V array it computed in order to walk the path back,
 * which is O(D^2) integers - a twenty-thousand-line file rewritten end to end
 * would want gigabytes of trace to report that everything changed.  The
 * divide-and-conquer refinement finds the middle snake, where a forward and a
 * reverse search meet, and recurses on the two halves; it keeps two arrays for
 * the entire run.  The gutter re-diffs on every keystroke, so the worst case
 * has to be survivable rather than merely unlikely.
 * ======================================================================== */
#ifndef UC_DIFF_H
#define UC_DIFF_H

/* Per-line status, as BITS: a line can be an addition and ALSO have deletions
 * hanging above it, and the gutter draws both marks. */
enum {
    UC_DIFF_SAME     = 0,
    UC_DIFF_MODIFIED = 1,   /* present in the baseline, differently          */
    UC_DIFF_ADDED    = 2,   /* not in the baseline at all                    */
    UC_DIFF_DELETED  = 4    /* baseline lines were removed ABOVE this line   */
};

/* Diff `a` (the baseline) against `b` (the current text), both plain bytes
 * with '\n' separators, and write one UC_DIFF_* byte per line of `b`.
 *
 * `nflags` is the CAPACITY of `flags`, not a promise about `b`: pass what was
 * allocated and nothing is written past it.  `added` and `removed` may be
 * NULL; when given they count lines the way `git diff --numstat` does, so a
 * modified line is one added and one removed.
 *
 * Returns 1 when the flags were filled, 0 when the inputs were too large to
 * diff or could not be allocated - the caller then draws nothing, which is a
 * better answer than a guess. */
int uc_diff_lines(const char *a, int alen, const char *b, int blen,
                  unsigned char *flags, int nflags, int *added, int *removed);

/* How many lines a buffer holds: one more than the newlines in it.  That is
 * uc_line_count()'s rule and matching it is the point - a file ending in '\n'
 * gets an empty last line on BOTH sides of the diff, where the two match each
 * other and cost nothing, and every flag index lines up with the line the
 * gutter is painting.  Counting the other way saves a phantom line and
 * misaligns the entire file by one below the first trailing newline. */
int uc_diff_nlines(const char *s, int len);

/* Give back the scratch the diff grows and keeps.  Called from
 * uc_scm_shutdown(); a caller that only ever diffs need not bother. */
void uc_diff_free_scratch(void);

#endif /* UC_DIFF_H */
