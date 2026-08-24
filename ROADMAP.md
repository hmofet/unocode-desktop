# UnoCode Desktop: the road to VS Code parity

Ordered by what a **day-to-day user** hits first, not by what is architecturally
interesting. A task near the top is one that makes someone put the editor down
today; a task near the bottom is one they would miss in their second month.

Each task is sized to **one agent session**. If a task turns out to need more,
split it and say so here rather than growing it.

## Where things stand (2026-08-22)

**Tier 0 is finished.** UCD-01 through UCD-10 are done; UnoCode Desktop is a
daily driver on Windows, Linux and macOS. What exists:

- The unmodified core builds and runs on **Windows, Linux and macOS** (the mac
  build is a Universal Binary 2; both slices render byte-identical frames).
- `./build.sh --gate` builds, runs six test suites, renders the workbench
  headlessly and asserts a UTF-8 round trip through a real save. That is the
  check every task below must leave green. **Check its exit status, not its
  output**: a grep over the log will happily hide a stage that aborted.
- The editor is [benchmarked](BENCHMARK.md) against VS Code and wins on startup,
  memory, process count and disk by large multiples.

**Tier A, Tier 1 and Tier 2 are COMPLETE** (UCD-44..51 and UCD-11..20 on
2026-08-21; UCD-21..28 on 2026-08-22). The editor has real Promises and
`await`, a language-server client with diagnostics, completions, hover,
go-to-definition, rename and format, and it loads Microsoft's own TypeScript
and C++ grammars.

**Tier 3 is COMPLETE** (UCD-29, UCD-30 and UCD-31, 2026-08-22/23). The gutter
and minimap mark what changed against the index, the diff view shows it at full
size with per-hunk stage and revert, and Source Control lists changed files,
stages and unstages them, commits, pushes and pulls, with the branch in the
status bar. **Start with UCD-32**, the first of Tier 4 - which is packaging and
release rather than capability.

The assistant is what the product is going to be shown doing, and every layer of
it now exists: the editor lives here (44), the network seam (45), the HTTP +
SSE client (46), nothing blocking the frame (47), a key that is not in a
settings file (48), the streaming chat view with proposed-edit diffs (49),
`vscode.lm` behind a manifest permission (50), and the Assistant extension
with consent-gated tools (51). Every path is proved against the real
api.anthropic.com up to the 401 a keyless box earns; the write-run-fix-run
session on pc64 is the FILMING demo and needs a real key in the store -
`AI: Set API Key`, then `Assistant: Do a Task`.

**Nothing in a request blocks any more** (UCD-47). Measured on a real request
to api.anthropic.com: `uc_http_begin()` 0.07 ms, worst poll 8.32 ms, worst
poll after the handshake 0.04 ms. That 8 ms is the certificate chain
verification - real arithmetic, once per request - which is why the test
asserts separately on the post-handshake figure.

UCD-11 waits - it buys long filenames on the desktop and nothing at all on the
device, where FAT is 8.3 regardless.

**Test builds for all three platforms are on `U:\UnoCode`** (2026-08-21, from
`main` @ 2a85c46, each from a clean `--recurse-submodules` clone). Read the
README beside them first: U: is a network share and Windows will not execute
from one, so they have to be copied to a local disk. And note that UCD-44 to
UCD-47 have **no user interface** - the editor a tester sees is Tier 0, and the
new transport is reachable only through `linux/tests/http_test` and `net_test`.

**The editor now lives here.** `core/` is canonical and UnoDOS vendors it;
`upstream/` is still pinned and read-only but is down to unoui, unojs and fb.
Read [core/README.md](core/README.md) before touching either side of that.

### What Tier 0 turned up

Three things worth knowing before Tier 1 starts, none of them tasks yet:

- **CJK and emoji draw as .notdef boxes.** UTF-8 works end to end - typed,
  stored, moved through by character, saved byte-exact, and laid out at the
  right width - but the four bundled faces carry no glyphs for those blocks.
  Latin-1, Greek, Cyrillic and box drawing all render. This is a
  font-SHIPPING decision (a CJK face is 5-20 MB, which is most of the "136x
  smaller on disk" the benchmark claims) and not a code defect. Whoever takes
  it should decide whether to ship one, subset one, or fall back to a system
  font.
- **Three Tier 0 tasks turned out to have upstream halves**, which the
  original entries did not mark: UCD-03 (the whole document model, column
  arithmetic and glyph cache), and UCD-06/07/08/09, which need queries only
  the subsystem can answer. Expect this: "host-side" is a guess until the
  seam is read.
- **UCD-04's 2x path is UNVERIFIED.** Every other Tier 0 acceptance criterion
  was exercised and watched: long names listed and saved back, the clipboard
  round-tripping through a real X clipboard, UTF-8 typed and re-read
  byte-exact, the native picker opening and re-rooting, the close prompt
  refusing to lose work, the pointer changing shape, geometry restoring to
  the pixel, settings landing in HOME and surviving a restart. HiDPI is the
  exception: neither machine available here has a 2x display, so what is
  confirmed is that the code computes 100% and changes nothing at 1x. The
  arithmetic and the resize path want a Retina Mac or a 150% Windows display
  before anyone calls that task closed.
- **`--type`, `--keys` and `--save`** now join `--shot` as the gate's hands.
  A screenshot can say the workbench painted; only typing, moving and saving
  can say that what went in came back out. Later tasks should use them rather
  than inventing another harness.

Two known issues that are deliberately **not** yet tasks, recorded so nobody
rediscovers them as bugs:

- **Idle CPU is ~1.2%** because the SDL event loop wakes every 15 ms whether or
  not anything happened. Deferred on purpose: the right time to tune the frame
  loop is after the feature set stops changing, since what the loop has to do
  per frame is exactly what is being changed by the work below.
- **A Developer ID certificate is missing.** The mac build signs with an Apple
  Development identity, which cannot be notarized or distributed. Obtaining one
  is an Apple Developer Program enrolment, not a code change (see UCD-32).

## How to use this list

Read [AGENTS.md](AGENTS.md) first: which machine builds what, how to run the
gate so it cannot lie to you, how to drive the GUI to verify something visual,
and the two-repo dance an `[UPSTREAM]` task needs.


- **Take the lowest unclaimed ID in the highest unfinished tier.** Tiers are
  strictly ordered; within a tier, order is a strong suggestion.
- **Claim by editing this file** (set `Status: claimed (<agent/date>)`) in its own
  commit, before you start.
- **`[UPSTREAM]` tasks do not belong to this repo.** Nothing under `upstream/`
  is ever patched here. They are changes to `hmofet/unodos`, filed and landed
  under that repo's `AGENTS.md` process, then consumed here by bumping the
  submodule. Doing one of these means working in two repos, in that order.
  **Since UCD-44 this is a much smaller set**: the editor itself is `core/` and
  ours, so only unoui, unojs and fb changes are `[UPSTREAM]` now.
- **Done means the gate is green**: `./build.sh --gate` still renders a
  workbench, and whatever check the task names below passes too. Since Tier 2
  the gate also runs `--lsp`, which drives the running editor headlessly and
  reads what it printed - the language-server suites skip loudly without
  clangd, the grammar suite never skips.

Status values: `open`, `claimed (<who>, <date>)`, `done (<commit>)`.

---

# Tier 0: it is not a daily driver until these land  -  DONE

These were the reasons someone would try UnoCode Desktop for an hour and go
back to VS Code. All ten landed on 2026-08-21; the entries are kept for the
reasoning, and each records the commit that closed it.

### UCD-01: long filenames, via a FAT-style alias table
**Status:** done (28914dd) · **Size:** M

Today `host_fs.c` withholds any name longer than 15 bytes from listings, because
the core's listing seam hands out `char[16]` buffers. On a real project most
files are therefore **invisible**. This is the single biggest blocker.

Do it host-side first, the way FAT itself solved it: keep a per-directory table
mapping a generated short alias (`COMPON~1.TSX`) to the true name, hand the alias
across the seam, and resolve aliases back in `resolve()`. Every file becomes
openable and saveable immediately, with only the *display* truncated. UCD-11 then
removes the truncation properly.

- **Where:** `host/host_fs.c` (`list_into`, `resolve`, a new alias table).
- **Done when:** a directory containing `VeryLongComponentName.tsx` lists it,
  opens it, edits it and saves it back to the original filename; aliases are
  stable within a session; the table is bounded and its cap is logged, not
  silently hit.

### UCD-02: system clipboard
**Status:** done (c760b22) · **Size:** S

Ctrl+C / Ctrl+X / Ctrl+V move text inside the editor but do not reach the OS
clipboard, so you cannot paste a URL in or copy a snippet out. This is the most
frequently used feature in any editor.

- **Where:** `host/` (SDL_GetClipboardText / SDL_SetClipboardText); find where
  the core's copy/cut/paste commands land and give the host a seam to serve
  them. If the core has no such seam, that is a `[UPSTREAM]` sub-request, so
  check `uc_cmd.c` first and report which it is.
- **Done when:** copy from a browser pastes into UnoCode and vice versa, on both
  Windows and Linux; multi-line and empty clipboards behave.

### UCD-03: UTF-8 input and rendering
**Status:** done (77a4161; upstream af891f91) · **Size:** M

`on_text()` in `main.c` drops every byte >= 0x80, so accented characters, curly
quotes, box drawing and emoji cannot be typed, and a file containing them may
render wrongly. Users outside ASCII cannot use the editor at all.

Establish first whether the core's `ch` is a codepoint or a byte (read
`uc_edit_char` and the document model), then carry UTF-8 end to end: input,
storage, cursor movement by codepoint, and rasterisation (stb_truetype is
already codepoint-based).

- **Where:** `host/main.c` `on_text`; expect a `[UPSTREAM]` component in the
  document model. Report the split before writing code.
- **Done when:** a file of mixed Latin-1, CJK and emoji opens, renders,
  round-trips through a save unchanged, and arrow keys move by character.

### UCD-04: HiDPI / Retina rendering
**Status:** done (26ec1e6) · **Size:** M

`SDL_WINDOW_ALLOW_HIGHDPI` is set but the framebuffer is sized in **points**,
not pixels, so on any Retina or 150%-scaled display the editor is upscaled and
blurry. Every Mac is a Retina Mac; this blocks the mac build from looking
credible in a screenshot.

Size `fb` to the drawable size (`SDL_GetRendererOutputSize`), keep input in
points, and drive the UI scale (`uno_font_set_ui_scale`) from the ratio so text
is rendered at native resolution rather than magnified.

- **Where:** `host/main.c` (window/texture sizing, the resize path).
- **Done when:** on a 2x display, glyph edges are crisp at 1:1 and the UI is the
  same physical size as at 1x; dragging between a 1x and a 2x monitor re-lays out.

### UCD-05: settings live in the user's home, not in their project
**Status:** done (26ec1e6) · **Size:** S

`uno_fs_pref_vol()` returns volume 0 (the workspace), so `UNOCODE\SETTINGS.JSN`
is written **into the folder being edited**. That pollutes every repo it touches
and will end up in someone's pull request.

Point the config volume at `HOME` (already registered), keeping workspace-scoped
files (`TASKS.JSN`, `LAUNCH.JSN`) where they belong.

- **Where:** `host/host_fs.c` (`uno_fs_pref_vol`), `host/main.c` volume order.
  Check `uc_cfg.c` for how the config volume is chosen before moving anything.
- **Done when:** settings and keybindings persist across restarts, live under
  `%APPDATA%\UnoCode` / `~/.unocode`, and a freshly opened project gains no new
  files.

### UCD-06: open a folder and a file from the GUI
**Status:** done (26ec1e6; upstream 20eea5dc) · **Size:** M

The folder can only be chosen as a command-line argument. A desktop application
must have File > Open Folder, File > Open File, and a recent-folders list.

Use a native picker per platform (`IFileDialog` on Windows, `NSOpenPanel` on
mac, portal/zenity on Linux) rather than an in-app one, because users expect
their own file manager's places and bookmarks.

- **Where:** new `host/host_dialog_{win,mac,linux}.c`, wired to commands.
- **Done when:** all three platforms open a picker, changing folders re-roots the
  explorer without restarting, and the recent list survives a restart.

### UCD-07: window title, dirty state, and close confirmation
**Status:** done (26ec1e6; upstream 20eea5dc) · **Size:** S

The title is always "UnoCode": it never names the file or folder, never shows
the dirty dot, and closing the window discards unsaved work **silently**. That
last one loses data, which makes this a Tier 0 item rather than a polish one.

- **Where:** `host/main.c` (`SDL_SetWindowTitle`, the `SDL_QUIT` path).
- **Done when:** the title reads `file - folder`, gains a marker when dirty, and
  quitting with unsaved editors prompts save / discard / cancel.

### UCD-08: mouse cursor shapes
**Status:** done (26ec1e6; upstream 20eea5dc) · **Size:** S

The pointer is an arrow everywhere: over text, over the two splitters, over the
scrollbar. It reads as a toy immediately, and the splitters look non-draggable.

- **Where:** `host/main.c` (SDL_CreateSystemCursor, set from a hit test the core
  can already answer, or from the host's own region test).
- **Done when:** I-beam over text, resize arrows over both splitters, arrow
  elsewhere, updated as the pointer moves.

### UCD-09: remember window geometry and the open workspace
**Status:** done (26ec1e6; upstream 20eea5dc) · **Size:** S

Every launch is a 1280x800 window at the centre of the screen with nothing open.

- **Where:** `host/` (a small host-owned state file under `HOME`).
- **Done when:** size, position, maximised state, last folder and open tabs come
  back; a geometry that no longer fits any attached display is clamped rather
  than restored off-screen.

### UCD-10: smooth and precise scrolling
**Status:** done (26ec1e6) · **Size:** S

`SDL_MOUSEWHEEL` integer notches are translated 1:1, so trackpad scrolling is
steppy and fast wheel spins overshoot. Reading code is most of what an editor is
used for.

- **Where:** `host/main.c` (prefer `preciseY`, accumulate sub-notch deltas).
- **Done when:** two-finger scrolling on a trackpad is continuous, and a fast
  wheel does not jump pages.

---

# Tier A: the assistant  -  jumped the queue

This tier was inserted on 2026-08-21, ahead of Tier 1, because writing software
inside UnoDOS with an assistant is the thing the product is going to be shown
doing. Nothing in Tier 1 blocks it, and UCD-11 in particular buys long
filenames on the desktop and buys nothing on the device, where FAT is 8.3
regardless.

### What already exists, and changes the size of this work

**UnoDOS Studio already ships a working HTTPS chat client that talks to
api.anthropic.com**, and it is built entirely from kernel exports:
`pc64_net_up` + `net_dns_query` + `tls_connect_ca` + `tls_write`/`tls_read`,
with a hand-written HTTP/1.1 POST and a JSON extractor
(`upstream/unodos/pc64/apps/studio_ai.c`, `studio_json.c`, ~760 lines together).
It supports three providers, keeps keys in `AI.CFG`, attaches the current file,
pastes a code block at the caret, and has an **offline fake-provider test
server** at `pc64/tls_test/ai_server.py` that gates the whole transport with no
key and no internet.

So the transport question is answered and the answer is not `pc64_http.c`. Read
`studio_ai.c` before starting UCD-45; most of these tasks are lifting proven
code into the core and widening it, not writing a client from scratch.

Four things Studio's client does **not** do, which is most of what is left:

- It **blocks**. The request is issued in one frame after a "thinking..."
  repaint, and a big response stalls the UI. v1 accepted that; an editor
  cannot.
- It sends **only the latest user message**. The conversation buffer exists and
  is drawn, but `build_request()` puts one user turn in the body, so the model
  has no history. Fixed in Studio too, as part of UCD-46.
- It has **no tool use**, so it can write code into a reply but cannot read a
  file, write one, or run what it wrote. That is the whole difference between a
  chat pane and an assistant.
- It is a **built-in pane**, not an extension, so nothing about it is VS Code
  compatible and no third-party extension can reach the model.

The stale model string and the missing history are **defects in Studio, not
just gaps**, and they are fixed as UCD-46's `[UPSTREAM]` half rather than left
for someone to rediscover.

### UCD-44: `[DONE]` the core moves here, and this repo becomes its home
**Status:** done · **Size:** M

The editor was developed in `hmofet/unodos` and consumed here read-only. That is
now the other way round: `core/` is canonical, UnoDOS vendors it. See
[core/README.md](core/README.md), and `pc64/UNOCODE-UPSTREAM.md` +
`pc64/tools/sync_unocode.py` in that repo.

`unoui`, `unojs` and `fb` stay upstream and are still consumed read-only, so
nothing is canonical in both places.

- **Done when:** `./build.sh --gate` is green building from `core/`, the sync
  reproduces `pc64/unocode/` byte for byte with its banners, and pc64's own
  gate is green on the vendored copy.

### UCD-45: one net + TLS seam, implemented by both platforms
**Status:** done (083c7f9; upstream d9e03433) · **Size:** M

Declare the seam the core will reach the network through - link up, resolve,
CA-validated connect, read, write, close, plus an entropy-source query - as
`core/uc_net.h`. On pc64 it is a shim over kernel exports. On the desktop it is
new: `host/host_net.c`, over BearSSL (which upstream already vendors at
`pc64/bearssl`, MIT) and platform sockets.

Keep it a **socket** seam, not a request seam. `pc64_http.c` is the browser's
client, owned by the browser lane, and its POST is form-encoded with no way to
set a header - which is why Studio went around it rather than through it.

**Shape the seam like pc64's HANDLE API, not like the one Studio uses.**
`tls.h` has two surfaces over one engine: `tls_open`/`tls_poll`/`tls_send`/
`tls_recv`/`tls_free`, which are non-blocking and pumped from wherever you
already call `net_poll()`, and the legacy module-scoped `tls_connect`/
`tls_write`/`tls_read`/`tls_close`, which block. Studio uses the legacy one,
which is exactly why it stalls the frame. Copying that shape here would make
UCD-47 a rewrite of this task instead of a use of it.

**The `[UPSTREAM]` half, and it is in the file this repo's gate cannot see.**
The five handle calls are **not in `kExports`** - `pc64_modload.c` exports
`net_poll`, `pc64_net_up`, `net_dns_query` and the four legacy `tls_*`, and
nothing else. UNOCODE.UNO is a module, so today it can only reach the blocking
API. Add `tls_open`, `tls_poll`, `tls_send`, `tls_recv`, `tls_free`,
`tls_conn_error` and `tls_open_error` to that list in `hmofet/unodos`, and
**run `pc64/tools/gate.sh` there** - a one-line kernel export is the exact
change that gated green here and did not compile in pc64 on 2026-08-21.

- **Done when:** the same core code reaches api.anthropic.com from pc64 and
  from all three desktop targets; certificate validation is not disableable
  from a config file on any of them; and the fake provider in
  `upstream/unodos/pc64/tls_test/ai_server.py` serves the desktop build too.

### UCD-46: an HTTP + JSON client in the core, and Studio's two defects
**Status:** done (725b482; upstream ee8ba5ee) · **Size:** M

Lift `studio_ai.c`'s request construction and `studio_json.c`'s extractor into
`core/uc_http.c`, against `uc_json.c` (which already parses JSONC and is
already gated by `core/tools/test.sh`). Then widen it past what Studio needed:
arbitrary headers, a body of any size, multi-turn message history, and
**incremental SSE decode** so a stream can be delivered as it arrives.

Streaming is the part with no precedent to copy. Studio de-chunks in place
after the whole response has landed; an SSE stream is chunked *and* still
arriving, so the decoder has to hand out events mid-transfer.
`pc64_http.c`'s progress callback is no help either: it is explicitly not
offered for chunked responses.

**The `[UPSTREAM]` half: fix Studio while you are reading it.** Two defects are
in `pc64/apps/studio_ai.c` in `hmofet/unodos`, which is that repo's own file
and not vendored, so they are commits there under its `AGENTS.md` process.
Whoever lifts this code is the person who has just understood it, which is why
they are attached to this task rather than left as a separate one.

- **The default model is `claude-sonnet-4-5`, two families stale.** Current ids
  are `claude-opus-5`, `claude-sonnet-5`, `claude-fable-5` and
  `claude-haiku-4-5-20251001` (that one carries a date suffix; the others do
  not). Default to `claude-sonnet-5` and leave Opus 5 selectable with `/model`.
  Check the ids rather than copying them from here - this list ages.
- **Only the latest user turn is sent.** `build_request()` puts one user message
  in the body. The conversation buffer exists, is bounded, drops the oldest turn
  and is drawn on screen, so the pane *looks* like it has a memory and the model
  has never seen one. Feed `msg[]` through as a real `messages` array. Both
  other providers need the same, in their own shapes.

**Do not try to make Studio and UnoCode share one compiled client in this
task.** They are separate `.UNO` modules, so sharing means either compiling the
same file into both or adding a kernel export, and the vendored core is not
reachable from the `apps/` lane today. Fix Studio in place; the sharing question
is worth revisiting once the seam is real, and the one thing to preserve for it
is that **`uc_http.c` must not include `unocode.h`** - it should need only
`uc_net.h` and `uc_json.c`, which is what would make it liftable later.

- **Done when:** a POST with custom headers and a 100 KB body round-trips, an
  SSE stream is delivered event by event rather than at the end, both are gated
  offline against `ai_server.py` with no key and no internet, and Studio holds a
  real multi-turn conversation against a current model with `tools/json_test.c`
  still green.

### UCD-47: the request must not stop the frame
**Status:** done (upstream: net.c gains a non-blocking resolver) · **Size:** M

Studio's `do_request()` runs to completion inside one frame. Drive the exchange
from the frame loop instead, as a state machine the host pumps, so the editor
stays live while a generation runs.

This is deliberately **not** UCD-21. A real event loop in unojs is still wanted
and still Tier 2; what this task needs is narrower, and the existing thenable
plus a pump between frames carries it.

- **Done when:** a 20-second generation leaves the workbench scrolling, typing
  and repainting; the request can be cancelled; and closing the view or the
  window mid-flight tears the connection down instead of leaking it.

### UCD-48: `SecretStorage`, and a key that is not sitting in a settings file
**Status:** done (DPAPI / Keychain / 0600 file / a FAT file that says so;
`context.secrets` for extensions, names prefixed with the extension identity)
· **Size:** S

Studio keeps API keys in `AI.CFG` in plaintext and says so. Offer VS Code's
`SecretStorage` shape, backed by DPAPI on Windows and the Keychain on macOS.

On Linux and on pc64 there may be nothing better than a file with tight
permissions - in which case **say that in the UI** rather than implying a
secret store that is not there. An honest plaintext caveat is what Studio did
right.

- **Done when:** a key set in the UI survives a restart, never appears in
  `SETTINGS.JSN`, and the storage in use is named on screen.

### UCD-49: the assistant view
**Status:** done (a sixth activity-bar view; streams without blocking; an
applied edit is one undo step, proven by a single Ctrl+Z on disk) ·
**Size:** L · **Depends:** UCD-47

A native side-bar view and panel: a scrolling transcript, streamed text
appearing as it arrives, code blocks in the editor's own grammars, and a
proposed edit shown as a diff you can apply or reject.

Native because **webviews are out of scope and staying out of scope** - the
whole value here is not shipping a browser. Everything this needs, unoui and
the existing document model already draw.

- **Done when:** a generation streams into the transcript without stutter, a
  code block is syntax-coloured, and an applied edit is one undo step.

### UCD-50: a model API extensions can call
**Status:** done (refusal names the missing manifest declaration; the
response streams through onText/onDone/onError - the deviations are in
UNOCODE.md) · **Size:** M · **Depends:** UCD-46, UCD-47

Expose the client to the extension host in `vscode.lm`'s shape, so the
assistant is an **extension** rather than a built-in pane and a third-party
extension can use the model too.

Gate it on a permission declared in `PACKAGE.JSN`. An extension host that can
reach the network is an extension host that can exfiltrate a workspace, and
`EXT\` is a folder anyone can drop a file into.

- **Done when:** an extension sends a prompt and receives a stream, an
  extension without the permission is refused with a message that says why,
  and `UNOCODE.md` documents the API and its deviations.

### UCD-51: the assistant extension, with tools
**Status:** done (line-protocol tools; every write a diff + consent first;
run absent where pc64_shell_can_run() says 0 - the live pc64 session is the
filming demo, behind a real key) · **Size:** L · **Depends:** UCD-49, UCD-50

`EXT\ASSIST\`: a CommonJS extension against `vscode` plus UCD-50, with tools
for read file, write file, list directory, and run. The loop that turns a chat
pane into something that writes software.

Studio's system prompt is a good starting point and is already correct about
this platform - UnoC's subset, `uno_app_main`, the Python `uno.App` shape, the
`Canvas` methods. Take it and add the tools.

**Run** is where the two platforms differ, and the device is the easier one:
`pc64_shell_run_user()` already launches a Python app, and the terminal already
calls it, so an edit-run-read-output loop works on UnoDOS today. On the desktop
the same call is an honest refusal until **UCD-14** lands, so ship the desktop
build with the run tool absent rather than present and broken - offer only what
the platform can do.

- **Done when:** on pc64, the assistant writes a Python app, runs it, reads the
  failure, fixes it and runs it again, with each file write shown as a diff
  first; and on the desktop the same session works with the run tool absent.

---

### UCD-57: `uc_buf_json` never adds the quotes, so the assistant has never worked
**Status:** claimed (agent, 2026-08-24) · **Size:** S

`core/uc_http.h` says, of the appender it documents:

> uc_buf_json escapes through uc_json_esc and adds the quotes, which is the
> only correct way to put arbitrary text into a request body.

It does not add the quotes. `uc_buf_json` (`core/uc_http.c`) calls
`uc_json_esc`, which escapes the CONTENTS and returns them bare, and then
advances the cursor. No caller adds quotes of its own - there are five, in
`uc_ai.c` and `uc_api.c`, and every one of them writes `"role":` or
`{"model":` and then hands the value straight to `uc_buf_json`.

So every request body the assistant has ever built is malformed at its first
string:

```
{"model":claude-sonnet-5,"max_tokens":1024,"stream":true,...}
```

Found by filming it on pc64 for the demo video: the machine reached
`api.anthropic.com` over its own TCP and TLS, sent that, and rendered the
reply, which was

```
HTTP 400: The request body is not valid JSON: unexpected character:
line 1 column 10 (char 9)
```

`{"model":` is nine characters, so char 9 is the first character of the model
name - the API is pointing straight at the missing quote.

**This is not a pc64 problem.** `uc_http.c` is core, so the desktop build has
it too: `vscode.lm` and the Assistant extension are equally unable to complete
a request. Tier A is marked complete and its headline feature has never sent a
valid request, which is worth more than the fix: **a green gate says the code
compiles, and every one of these callers compiled.**

The fix is the contract the header already states - open quote, escaped body,
close quote - plus a test that would have caught it. `core/tools/test.sh` did
not compile `uc_http.c` at all; it does now, against stubs for the `uc_net_*`
seam, because the appenders are pure logic and deserve the same second-long
coverage the JSONC parser gets.

---

# Tier 1: the editing features people reach for every hour

### UCD-11: `[UPSTREAM]` widen the filename seam
**Status:** done (the seam takes the caller's STRIDE, so the width cannot be
baked into two headers that disagree; the alias table is gone) · **Size:** L

Replace `char (*names)[16]` in the listing seam with a width the platform picks
(`UC_NAME_MAX`, 256), so long names stop being an alias trick. Touches
`uno_fs_list_dir`, `uc_list_dir`, the explorer, tabs, breadcrumbs and quick open.
Land it in unodos, then bump the submodule here and delete UCD-01's alias table.

- **Done when:** the alias table is gone, names round-trip verbatim, and pc64
  still builds and passes its own gate (the FAT backend keeps 8.3 internally).

**Read [AGENTS.md](AGENTS.md) §4.1 before you start this one.** `uno_fs_list_dir`
is touched by three `.c` files, and **this repo's gate compiles exactly one of
them**: `uc_main.c`. The other two - `pc64_fs.c`, which DEFINES it, and
`pc64_modload.c`, which exports it - are kernel-side and are never built here at
any warning level. Changing that signature will therefore build clean, gate
green and run correctly in UnoCode Desktop while leaving pc64 unable to compile.
That already happened once on a one-line export (unodos `029a4f17`); this task
changes a signature used across the kernel, so it will happen harder. Run
`cd upstream/unodos/pc64 && sh tools/gate.sh` before you push upstream, not
after.

### UCD-12: workspace-wide search
**Status:** done (recursive, ignores node_modules and friends, grouped by
file, scanned in slices from the frame loop so progress is real and Escape
cancels) · **Size:** M

Find in the open file exists; find across the folder does not. It is one of the
top three things anyone does in a codebase.

The pieces are all present: a file walker, the core's budgeted regex engine, and
a spare side-bar view slot.

- **Done when:** a query lists hits grouped by file with line context, clicking a
  hit opens it at that line, the walk skips ignored directories, and a huge tree
  stays responsive (report progress, allow cancel).

### UCD-13: workspace-wide replace
**Status:** done (one hit / one file / everywhere; one undo step per file;
files left open and dirty rather than saved) · **Size:** M · **Depends:** UCD-12

Preview per hit, replace one / all in a file / all everywhere, and a single undo
step per file.

### UCD-14: real processes in the terminal
**Status:** done (forkpty / ConPTY behind core/uc_proc.h; pc64 answers "no
processes" and keeps its builtins) · **Size:** L

`pc64_shell_run_user` currently refuses honestly. The terminal has builtins but
cannot run `git status`, a compiler, or a test suite, so the panel is decorative.

Spawn through a PTY (ConPTY on Windows, `forkpty` elsewhere), stream output into
the existing terminal buffer, forward keystrokes and Ctrl+C, and report exit
codes. This also unblocks Tier 2 and Tier 3, which both need child processes.

- **Done when:** an interactive shell runs, `git log` pages, a long build streams
  without blocking the UI, and closing the panel kills the child.

### UCD-15: tasks run real commands
**Status:** done (+ a problem matcher: gcc/clang/MSVC diagnostics land in the
Problems panel with the failing line) · **Size:** S · **Depends:** UCD-14

`TASKS.JSN` is parsed in VS Code's shape already. Route it through UCD-14 and
surface failures with the failing line.

### UCD-16: multi-cursor and column selection
**Status:** done (Ctrl+D ADDS a cursor now rather than moving one; per-caret
tab stops; paste distributes N lines to N cursors; Alt+Shift box select) ·
**Size:** L

Alt+click, Ctrl+Alt+Up/Down, and "select next occurrence" (Ctrl+D). Once someone
has this in their fingers, an editor without it feels broken.

- **Done when:** every editing operation (typing, delete, indent, paste) applies
  at all cursors, and one undo step reverses the whole multi-edit.

### UCD-17: go to line, and go to symbol in file
**Status:** done (Ctrl+Shift+O and the '@' prefix, from the grammar's own
scopes; a storage.type test keeps call sites out of the list) · **Size:** S

Ctrl+G and Ctrl+Shift+O. The quick-open widget already exists; these are two more
modes on it, and the symbol list can come from the existing grammar's scopes
until UCD-22 replaces it with real symbols.

### UCD-18: split editors
**Status:** done (two groups, each with its own tabs, active editor AND view -
so two views of one file scroll independently) · **Size:** L

Side-by-side editing of two files, or two views of one file. Common enough that
its absence is noticed on day one, expensive enough that it sits below the cheap
wins.

### UCD-19: drag and drop files onto the window
**Status:** done (SDL_DROPFILE, enabled explicitly; shares the picker's
re-rooting rules) · **Size:** S

`SDL_DROPFILE`. Dropping a file opens it; dropping a folder opens the workspace.

### UCD-20: auto-detect indentation and line endings
**Status:** done (detected on load, preserved on save, an explicit user
setting still wins) · **Size:** S

Opening a tabs file in a spaces editor and saving it rewrites the whole file,
which shows up as a catastrophic diff. Detect per file, show it in the status
bar, and preserve on save.

---

# Tier 2: code intelligence - **complete**

This is the largest single block of what people mean by "VS Code", and it is
mostly one dependency chain. UCD-21 is the foundation for all of it.

**UCD-21 through UCD-28 are done.** The editor has real Promises and `await`, a
language-server client that survives its servers dying, diagnostics,
completions, hover, go-to-definition with a navigation history, rename, format
and format-on-save, and it loads Microsoft's own TypeScript and C++ grammars.

Three things worth carrying into Tier 3, because each cost more than the task
that surfaced it and none was in any description:

- **A silent degradation is worse than a refusal**, and this tier was full of
  them. A regex that would not compile dropped its grammar rule without a word;
  a construct the parser did not know had its body eaten and compiled to
  something else; a language server that died took the editor with it via
  SIGPIPE and exited 141 with no output. Every one looked like "the feature is
  just not very good" from outside.
- **Test the content, not the picture.** Almost nothing in this tier can be
  seen in a screenshot: which completion, at which column, in whose order;
  which scope, given the twelve lines above it; whether the edits were applied
  last-first. `build.sh --lsp` drives the running editor and reads what it
  printed, and one of its checks is a *cost* rather than a behaviour, because
  the only regression that mattered in UCD-28 produced byte-identical output.
- **Numbers, where a number exists.** "Real grammars mis-colour" was the
  description for a year; "36.7% of TypeScript's rules were being discarded"
  is the same fact and it decides what to do about it.

### UCD-21: real Promises and an event loop in unojs `[UPSTREAM]`
**Status:** done (microtask queue + `await` as a real coroutine suspension;
unojs 96/96; deviation #1 deleted from UNOCODE.md) · **Size:** L

`showQuickPick`/`showInputBox` return thenables because there is no microtask
queue; real extensions are `async`/`await` throughout, and an LSP client needs
somewhere for responses to land. Add a microtask queue and a host-pumped event
loop, then `Promise`, `async`/`await` and `Promise.all`.

- **Done when:** unojs's own test suite passes, an `async` extension activates,
  and the documented "deliberate deviation #1" is deleted from `UNOCODE.md`.

### UCD-22: LSP transport and lifecycle
**Status:** done (clangd and pyright both verified live; full-text sync on a
quiet timer, and a killed server comes back and re-opens its documents) ·
**Size:** L · **Depends:** UCD-14, UCD-21

Spawn a language server, frame JSON-RPC over stdio, handle initialize/shutdown,
map documents to URIs, and send did-open/did-change/did-save. No UI yet: this
task ends with a server running and a log of real traffic.

- **Done when:** clangd and pyright both start, initialize and stay alive across
  edits, and a crashed server is restarted with a bounded backoff.

Four things this cost that the task description does not hint at, all found by
running it rather than by reading it:

- **A dead child killed the editor.** Writing to a pipe whose reader has exited
  raises SIGPIPE, whose default disposition is to terminate. A crashed server
  took the whole editor with it, exiting 141 with no output - which reads like a
  crash in the editor, not a signal from a child. `host_proc.c` ignores it now,
  and `child_exec()` was already putting it back to `SIG_DFL` before every exec,
  so nothing inherits the ignore.
- **A `UcDoc *` is not a stable identity.** `uc_doc_close()` shifts every later
  document down a slot, so a pointer kept across a frame can come to mean a
  different file. The URI is the identity that survives; pointers are re-derived
  from it each tick.
- **A timestamp sampled before the work it times reads as a wrap.** `now` was
  taken at the top of the tick and the server was started later in the same
  tick, so `now - started_at` underflowed to 0xFFFF... and every server was
  declared unresponsive before it had run for a microsecond.
- **The `pc64/build.sh` source list is explicit** while the desktop globs
  `core/uc_*.c`, so a new core file builds on the desktop and fails only at the
  pc64 link.

### UCD-23: diagnostics
**Status:** done (squiggles, minimap and overview-ruler marks, the Problems
panel fed from real servers, and status-bar counts that carry their severity's
colour) · **Size:** M · **Depends:** UCD-22

Squiggles in the editor, marks in the minimap and scrollbar, a Problems panel,
and counts in the status bar (the status bar already reserves `E 0  W 0`).

The description above was written before the code existed and two of its
assumptions were wrong: the Problems panel and the status-bar counts were
already live and reading `uc_problems_count()`, so what they needed was a
producer, severity colour and a click target that is not swallowed by the
folder-name band beside them.

Four things this actually cost:

- **LSP counts a column in UTF-16 code units** and UnoCode already counted one
  three other ways: bytes, code points (`uc_col_of`) and visual cells
  (`vcol_of`, tabs expanded, wide glyphs two). All four agree on ASCII, which
  is how a conversion bug survives every test written by hand, and diverge on
  the first emoji - one code point, two UTF-16 units, two cells, four bytes.
  `uc_lsp_pos_to_offset()` is the only place that knows, and the gate asserts
  the one column number that distinguishes the right answer from both plausible
  wrong ones.
- **A mark drawn under the viewport slider is a mark that disappears when you
  scroll to it.** The minimap slider is a 28/255 blend, so it does not hide a
  mark - it shifts its colour - and in a short file it covers the whole
  minimap. Both rulers draw their marks last.
- **The overview ruler cannot use the slider's mapping.** The slider's track is
  shortened by its own height so a slider at the bottom stays visible; a mark
  placed with that formula sits above the line it points at by up to a slider's
  worth, which is exactly the distance that makes clicking one land elsewhere.
- **A diagnostic with no range still has to underline something.** A build
  prints `file:12:5:` and no width at all. The word at the column is the honest
  answer; a single cell is invisible and the whole line is a claim the compiler
  did not make.

### UCD-24: completions from the language server
**Status:** done (server completions replace the scraped words when one
answers, in the server's order, with its kinds and signatures) · **Size:** M ·
**Depends:** UCD-22

Replace the word-based suggestions with real ones: detail, kind icons,
documentation, and insert text. The suggest widget already exists.

The widget did exist, with a kind icon and a detail column already painted, so
almost none of this was UI. What it cost instead:

- **The widget is synchronous and the protocol is not.** `uc_suggest_open()`
  has to return with something on screen and the server answers frames later,
  so the local sources still run and the server's answer *replaces* the list
  when it lands. Waiting would either block the frame loop or flash the widget
  empty on every keystroke.
- **A reply that arrives too late must be thrown away.** Every request carries
  the generation it was sent in, and a reply whose generation is no longer
  current is dropped. Tracking "is a request outstanding" instead would accept
  an old reply that overtook a newer one, and a completion list for a prefix
  you have already finished typing is not a symptom anyone would blame on
  ordering.
- **LSP's `CompletionItemKind` is not UnoCode's `UC_CI_*`.** LSP is 1..25 and
  starts at Text=1; ours is 0..8 and starts at Text=0, so a straight cast is
  wrong for every value, not just the ones past the end. There is a table.
- **The trigger character is read from the server's capabilities**, not
  assumed: clangd registers `.`, `>`, `:` and `"`, pyright registers `.` and
  `[`. `triggerKind` decides whether the server offers members or the whole
  translation unit, so it is worth reporting truthfully.
- The item buffers were sized for scraped words (label 48, detail 40, insert
  80). A C++ signature is most of the old detail field on its own, and a
  truncated completion is worse than none because it *inserts*.

Known simplifications, deliberate: `textEdit.range` is ignored in favour of the
widget's own word start (they agree for a word completion, and honouring a
range computed before the user kept typing would not); `snippetSupport` stays
false, so a function completes to its name without a parameter placeholder; and
superseded requests are not cancelled with `$/cancelRequest` - the reply is
dropped instead, which costs the server work nobody wanted.

### UCD-25: hover
**Status:** done (a dwell-triggered popup over the pointer, Ctrl+K Ctrl+I at
the caret, with the server's markdown stripped to readable text) · **Size:** S ·
**Depends:** UCD-22

Sized S and it was, but three details decide whether a hover is liked or turned
off:

- **A dwell, not a move.** Asking on every mouse-move event puts a request on
  the wire for every pixel the pointer crosses and shows a box the instant it
  passes over a name on its way somewhere else. The pointer has to stop for
  450 ms over the same word, and the word has to be a word - hovering a comma
  asks a question with no answer, and a resting pointer would otherwise be a
  request per idle second.
- **Nothing to say is not a box saying nothing.** clangd answers with an empty
  hover for whitespace and punctuation, which is most of where a pointer rests.
  An empty result shows nothing at all.
- **The content arrives as markdown**, with fenced code blocks inside it.
  It is stripped rather than rendered: a monospace popup showing ```` ```cpp ````
  on its own line is worse than plain text, and a markdown renderer is not this
  task.

Drawn over the whole workbench rather than inside the editor rect, so a hover
near a split editor's edge is not cut in half by a rect it has no reason to
respect. The gate runs the same file twice, once with `--hover` and once
without, and asserts that the pixels that differ form one contiguous box: every
other assertion reads a flag and a string, and a popup whose painter had been
clipped out of existence would satisfy all of them.

### UCD-26: go to definition, and find all references
**Status:** done (F12, Shift+F12, and a browser-style history on Alt+Left /
Alt+Right that every jump in the workbench now goes through) · **Size:** M ·
**Depends:** UCD-22

Includes the navigation stack (Alt+Left / Alt+Right), which is the part people
actually feel.

- **The navigation stack is a browser history, not a stack.** A stack lets you
  go back and never forward, so one press too many is unrecoverable. The
  current position is an index into a list; only a *new* jump truncates what is
  ahead. A location is a path and a line, never a `UcDoc *` - documents live in
  a shifting array and are closed while history still refers to them, so
  history survives closing the tab, which is exactly when you want it.
- **Recording where you are had to be separate from moving.** Go to Definition
  must open the target before it can convert the server's UTF-16 column, and by
  then "where we are" *is* the target: the entry gets written describing the
  destination, and the arrival is then skipped as a duplicate of it. The
  symptom is indistinguishable from history not being recorded at all.
  `uc_nav_mark()` and `uc_nav_to()` are the two halves.
- **A location comes back in three shapes**: a `Location`, an array of them, or
  an array of `LocationLink`, which spells the fields `targetUri` and
  `targetSelectionRange` instead. A client that handled only the shape it first
  saw would work perfectly against one server and silently do nothing against
  the next.
- **A definition outside the workspace is a real answer, not a failure.** Go to
  Definition on `printf` lands in `/usr/include`, which the editor cannot open
  because it addresses files by volume. It says so and names the file.
- References reuse the **Search view** rather than getting a panel of their
  own: same grouping by file, same rows, same clicks. A second panel would have
  been a second scroll model and a second set of row arithmetic to show the
  same shape of answer.
- Every jump in the workbench now goes through the history - the Search
  results, the Problems panel, and Go to Definition - because a jump you cannot
  return from is why people keep the previous file's tab pinned in their head.

### UCD-27: rename symbol, and format document
**Status:** done (F2 renames across every file the server names, Shift+Alt+F
formats, and `editor.formatOnSave` formats before writing rather than after) ·
**Size:** M · **Depends:** UCD-22

Format on save is the setting most people turn on first.

- **Edits are applied last first, and that is the whole difficulty.** A
  `TextEdit`'s range is stated against the document as the server saw it, so
  applying them front to back invalidates every range after the first one that
  changed a length - by a different amount each time. Sorting descending by
  start offset means no edit ever moves text a later-applied edit still has to
  address. They also arrive *unsorted*: the protocol requires only that edits
  in one array do not overlap.
- **A `WorkspaceEdit` comes in two shapes**, `changes` (an object of URI to
  edits) and `documentChanges` (an array of `TextDocumentEdit`). Servers pick
  based on what the client claimed to support, and this one claimed nothing, so
  both are read.
- **One undo step per file**, the same rule Replace All follows: a rename
  needing forty presses of Ctrl+Z to reverse is a trap, not a feature. The
  files are left open and dirty rather than saved, for the same reason.
- **Format on save formats *then* saves.** Saving first and formatting after
  would write the file twice and leave it dirty immediately after a save -
  the one moment a user is entitled to believe the file on disk is what they
  are looking at. Only the explicit Ctrl+S formats: `files.autoSave` fires on
  a timer, and a formatter reflowing the file under the caret a second after
  you stop typing is nobody's idea of a feature.
- The format request sends the **editor's** `tabSize` and `insertSpaces`. A
  formatter told nothing reformats the whole file to its own house style on the
  first save, which is the diff nobody wanted.

Also added along the way: `uc_cfg_override()`, the in-memory half of
`uc_cfg_set()`, and a `--set key=value` for the headless driver. A gate that
had to edit the real `SETTINGS.JSN` to exercise a setting would damage the
machine it runs on, and would leave that machine configured differently
depending on whether it passed.

### UCD-28: TextMate fidelity
**Status:** done (TypeScript 36.7% → 99.8% of patterns compile, C++ 32.3% →
100%; cross-line state is a stack) · **Size:** L

The `[UPSTREAM]` tag on this task was stale and has been removed. It was
written before UCD-44 moved the editor into `core/`; the two files this touches,
`uc_rx.c` and `uc_lang.c`, are both ours now, and the rule above says only
unoui, unojs and fb changes are upstream any more.

The regex engine rejects lookaround and backreferences, and cross-line state is
one open rule rather than a stack, so real published grammars (TypeScript, C++)
either fail to load or mis-colour. Until this lands, "any VS Code grammar works"
is true only of simple ones.

**The description named the wrong two things.** Measured over Microsoft's own
grammars, lookaround is in 49% of TypeScript's patterns and 48% of C++'s;
backreferences are in under 1% of either. And a rule whose regex will not
compile is *silently dropped* - `uc_lang.c` leaves the slot inert - so "fails
to load" understated it: **TypeScript loaded as 36.7% of itself and C++ as
32.3%**, with no diagnostic anywhere. `tools/rx_grammar.c` is the measurement,
and it is not in the gate because it needs a published grammar file and
shipping 200 KB of somebody else's JSON to test our regex engine is a licensing
question answered for the wrong reason.

What actually got the number to 99.8% and 100%:

| what | why it mattered |
|---|---|
| lookaround, all four forms | 49% / 48% of patterns |
| `(?x)` extended mode | 42 TypeScript patterns; see below |
| class and instruction caps | one 8 KB machine-written pattern needs **571** character classes |
| `(?>...)` atomic groups | were having their bodies eaten |
| possessive `*+` `++` | the `+` became a literal |
| POSIX `[[:alpha:]]`, `\h`, `\G`, named groups, backreferences | the tail |

**Three of those were silent wrongness, not refusal, and that is worse.** A
refused pattern leaves its rule inert and the text uncoloured; a pattern that
compiles to something else colours it *wrongly*, or matches nothing while
looking like it should. `(?>abc)d` compiled to `d`. `\s*+x` demanded a literal
`+`. `(?i)` compiled a group containing the letter `i`. Each was found by
running real grammars through the engine and reading what came back, not by
reading the code.

**The stack.** `scan()` threw away the recursive call's result on one line and
recorded only its own level, so a rule left open inside another was forgotten
at the line break: the next line resumed one level too shallow, and closing the
inner rule dropped straight to the top instead of back into the outer one. The
state is still one `unsigned short` per line - each distinct nesting is
**interned** to an id, so a document pays for the nestings that actually occur
rather than for a stack per line. Carrying the close position back also removed
a duplicated end-regex execution per closed block per line.

Two rules that shipped in `uc_lang.c` from the beginning and had **never once
fired** - HTML attribute names and CSS selectors, both `(?=`-based - now work,
and are the gate's cheapest proof that the regex work reaches real colouring.

---

# Tier 3: source control  -  DONE

### UCD-29: git gutter marks
**Status:** done (a real line diff against HEAD, in the gutter and the
minimap) · **Size:** M · **Depends:** UCD-14

Added / modified / deleted marks against HEAD, in the gutter and the minimap. An
editor without these reads as dated immediately.

There were marks here already and they could not be trusted.
`uc_line_changed()` compared line N of the buffer with line N of the snapshot
taken when the file was opened, so inserting one line at the top marked every
line beneath it. That is a signal a reader learns to ignore, which is worse
than not having one.

`core/uc_diff.c` is Myers in its **linear-space** form - the greedy variant
keeps every V array it computed in order to walk the path back, and a file
rewritten end to end would want gigabytes of trace. It knows nothing of the
editor, so `core/tools/test.sh` runs it on the build host in a second in both
trees; twenty-five cases state the answer as the string the gutter should
paint and compare it whole.

`core/uc_scm.c` makes the baseline **HEAD**, which is the difference between a
mark that tells you what you are about to commit and one that tells you what
you have typed since lunch. It asks `git` through UCD-14's process seam rather
than reimplementing packfiles and zlib; the path is written to the child's
**stdin**, never into a shell command line, so a file name may contain a space,
a quote, a `$` or a `%`. Where there is no git, no repository or no commit -
pc64 included, where `uc_proc_available()` is 0 and no child is ever started -
the local snapshot is still the baseline and the diff against it is honest now
too.

Verified under Xvfb against a real repository by **sampling the pixels**: one
line changed, two inserted and two deleted give `rgb(12,95,173)` one line tall,
`rgb(88,124,12)` two lines tall, and a three-pixel `rgb(148,21,27)` wedge, with
nothing on any other line. The file was never edited in the editor, so those
marks can only have come from HEAD.

### UCD-30: diff view
**Status:** done (side-by-side and inline, per-hunk stage and revert against
the index) · **Size:** L · **Depends:** UCD-18, UCD-29

Side-by-side and inline, with per-hunk stage and revert.

`core/uc_dv.c`. It is a **mode on an editor, not a second document**: a tab
here IS a document, and the only diff this editor can show is the one the
gutter is already marking. The deviation that buys is that one file cannot be
diffed in one group and plain in the other.

**The rows are the data structure.** Everything hard about drawing a diff is
alignment, so it is settled once into a list of rows and both layouts and the
hit test read it. Side by side pairs a removal with the insertion it sits
against, so an edited line faces its old self; inline lists removals then
additions, the way a patch reads.

**The baseline moved from HEAD to the INDEX** (`:./name` rather than
`HEAD:./name`). Staging has to be observable: a hunk staged from this view must
stop being shown as changed, and against HEAD it would not. For a file with
nothing staged the two are identical, which is the ordinary case.

**Staging says what it means.** "Stage this hunk" is expressed as "the index
should now hold exactly this content" - `git hash-object -w --stdin`, then
`git update-index -z --index-info` - rather than as a generated patch fed to
`git apply --cached`. The patch route is one command instead of three and worse
in every other way: it must get context lines, 1-based arithmetic and "\ No
newline at end of file" all right, it can half-apply, and **when the path is
not what git expected it skips the patch, prints nothing and exits 0**.

**Known gap: no syntax colouring inside the diff view.** The current side is a
UcDoc and could be tokenized; the baseline is a plain buffer with no document
behind it, and colouring one side only reads as a fault rather than a choice.
Both sides are drawn in the editor's foreground over the add/remove tints,
which is what `git diff` shows.

Verified by driving the real editor under Xvfb, through the command palette by
name: both layouts photographed and their tints sampled (`rgb(44,52,26)` add,
`rgb(58,28,30)` remove, plain background for context and for a side with
nothing to show); staging one hunk left `git diff --cached` holding **exactly**
that hunk (`1 1`) with the other two changes still unstaged (`2 2`) and the
working file untouched; reverting one hunk restored that line, left the others,
and **one** Ctrl+Z brought the file back byte-identical.

### UCD-31: SCM panel
**Status:** done (changed files, stage/unstage, commit, push/pull, branch in
the status bar) · **Size:** M · **Depends:** UCD-29

Changed files, stage/unstage, commit with a message, push/pull, current branch in
the status bar.

**Two sections, because git has two.** A file can be staged AND changed again
on top, so it gets a row under each, which is what `git status` means and what
makes stage and unstage separate acts rather than one toggle. The button on a
row is the ACTION, not the state.

**Every repository-wide command runs from the repository ROOT**, learned once
from `git rev-parse --show-toplevel`. That is not tidiness: `git status`
reports paths relative to the root, `git update-index --stdin` resolves them
against the WORKING DIRECTORY, and both no-op in silence when handed the other
kind. Run from the root, the two coincide.

**Unstaging is two different acts** and the panel does not make the user know
which: a tracked file's entry is restored from HEAD (found via
`git ls-tree -r -z HEAD`, since asking for one path means putting it on a
command line), and a newly added file's entry is removed outright.

`git pull` is **`--ff-only`**. A merge started by a button, in an editor with no
conflict resolution, leaves a repository half-merged and nothing here to finish
it.

**The root is discovered at startup, not when the panel is first shown** - and
that was a real bug caught by driving it: the branch never reached the status
bar, and Commit, Push and Pull all quietly did nothing, until Source Control
had been visited once.

Verified against real repositories by driving the editor: the list and the
branch, staging a file **in a subdirectory** (`M  sub/nested.txt`), unstaging
both a tracked file (`M ` back to ` M`) and a new one (`A ` back to `??`) with
the working tree untouched throughout, committing exactly the staged files, and
pulling a fast-forward and pushing to a real bare remote.

---

# Tier 4: shipping it as a product

These do not change what the editor can do, and every one of them blocks release
on at least one store.

### UCD-52: the application icon, and a window frame in the theme's colours
**Status:** done (this branch) · **Size:** S

There was no icon anywhere - not in the exe, not in the bundle, not on the
window - so every store listing and every taskbar showed a default. And the
window wore the OS's own caption colours, which put a light Windows title bar
on top of a dark editor.

`packaging/icon/make-icons.py` is now the single source for all of it: one
description of the art, from which the `.ico`, the `.icns`, the hicolor PNGs
and the embedded `SDL_SetWindowIcon` surface are all derived, so they cannot
drift the way five hand-exports do.

The frame is painted from `titleBar.activeBackground` and
`.activeForeground` - keys every theme here has always carried and nothing had
ever painted with, because on pc64 the shell owns the frame. Windows gets the
real thing through DWM (dark mode, caption, text and border); macOS gets the
matching system appearance, which is as fine-grained as Cocoa allows without
drawing your own title bar; X11 gets `_GTK_THEME_VARIANT`, which the
GTK-based window managers honour and everything else ignores.

**Deliberately not a custom-drawn title bar.** That is how VS Code gets its
menu into the caption, and it costs the snap-layouts flyout, the system menu,
the drag and double-click semantics, and the accessibility of the window
buttons - which is the wrong trade to make immediately before UCD-37.

- **Done when:** the exe shows its icon in Explorer with the process not
  running, and the caption tracks a theme change. Both verified on Windows 11
  against Dark+ (`#3C3C3C`) and Light+ (`#DDDDDD`).

### UCD-53: text that is not fringed, and is as sharp as an unhinted renderer gets
**Status:** done (this branch) · **Size:** S

Two faults, reported as one.

The **colour fringing** was subpixel (LCD) anti-aliasing, on by default because
nothing here had ever chosen otherwise. Correct on pc64, which owns its panel;
a guess on a desktop, where the display may be rotated, pentile, a projector or
an RDP session, and a wrong guess paints orange down one side of every stem and
blue down the other. 22.7% of pixels in a text region had a channel spread over
12. The hosted build now picks greyscale in `boot_app()`, and
`editor.fontAntialiasing` (`auto` | `grayscale` | `subpixel`) overrides it.
`auto` is a real value meaning "leave the platform's choice alone", which is
what stops this taking subpixel AA away from the OS when the core is vendored
back into it.

The **softness** was separate, and greyscale barely touched it. stb_truetype
does not hint, so a stem straddles two pixels at half coverage instead of
filling one. A smootherstep contrast curve on cached coverage, applied once at
rasterisation and before the subpixel filter, takes the smeared share from 7.3%
to 4.9%. That is an upstream change (`pc64/pc64_font.c`), gated at
`87 PASS, 0 FAIL, 7 SKIP`.

**Not a hinted renderer, and not becoming one.** Sharper than it was; not
ClearType. Hinting is not a thing to grow inside that font module.

- **Done when:** chromatic pixels in a text region are 0.0%, and the smeared
  share measurably drops. Both verified on Windows 11 at 13px.

### UCD-54: the UI is drawn in the built-in 8x8 bitmap font
**Status:** open · **Size:** M

**Every label in the workbench chrome** - the side bar, tabs, breadcrumbs, the
activity bar, the status bar - is rendered by `fb_glyph()`, fb.c's built-in
**8x8 fixed-pitch bitmap font**. Not a TTF. Not a choice anybody made.

`fb_text()` falls through to the built-in whenever no provider is registered,
and the only call to `uno_font_use()` in the whole tree is in `pc64_uui.c` -
the pc64 shell, which the desktop replaces with `host_shell.c`. So `g_active`
stays at its initial -1 forever, `fb_set_font()` is never reached, and the four
TTFs this build stages into `res/` go unused except `MONO.TTF`, which the
editor asks for by slot for document text only.

Confirmed from the pixels, not just the code: character advance in the status
bar is exactly 8px with 6px of ink, the 8x8 signature. The vestigial
`g_uifont` in `uc_edit.c` - declared, `(void)`-ed inside `uc_ui_text()`, never
assigned - and the `g_uipx` computed on every `uc_metrics_init()` and never
read say a UI font was intended and never wired.

Being fixed-pitch matters more than being a bitmap: proportional words at a
rigid 8px advance is most of what reads as "not a modern application".

Proved with a two-line experiment (`uno_font_set_px(13); uno_font_use(1);` in
`boot_app()`), which transforms the window. It was reverted, not committed.

**The spacing pass is part of this task, not follow-up.** `uc_ui_h()` returns 8
today and the chrome's metrics are literals built around that - `row_h()` is
`uc_ui_h() + 7`, `ACT_ICON` is 34, paddings are `y + 7` and `x + 10`. Moving to
a ~16px cell without revisiting them looks worse, not better.

- **Open question:** ship-and-use (`SANS.TTF`/`UBUNTU.TTF`, identical on all
  three platforms, zero new assets) or the **system** UI font - Segoe UI, SF,
  fontconfig's default - which is what makes an app look native rather than
  merely modern. The latter needs `font_read()` to reach outside volume roots
  and `EFI\UNODOS\`, plus per-platform fallbacks.

### UCD-55: the activity bar icons are 1px procedural outlines
**Status:** open · **Size:** S · **Depends:** UCD-54

Drawn from `fb_hline`/`fb_frame_rect` at a one-pixel stroke on a 22px box. The
note in `uc_view.c` explains the call - no icon font available, a bitmap sheet
is one more asset to keep in step with the themes - and it was right while the
text beside them was also 1-bit. After UCD-54 they are the weakest thing in the
window, and search and SCM barely read as their subject.

Either redraw on a real 16px grid at a consistent 1.5-2px weight, or ship a
Codicons subset (MIT, which the licensing rule allows).

### UCD-56: the editor's mono face is unhinted and therefore soft
**Status:** open · **Size:** L

Separate from UCD-53, which took the anti-aliasing as far as it goes. The
remaining softness is that stb_truetype does **no hinting**: DejaVu Sans Mono
at 14px has ~1.3px stems that always straddle two pixels, and no rasterisation
trick invents stem alignment. VS Code is not winning on technique here, it is
using DirectWrite with full hinting.

Cheapest first:

1. **Swap the face** for one built to survive unhinted rendering at small sizes
   - JetBrains Mono (Apache-2.0) or Cascadia Mono (OFL). Replacing a file in
   `res/`; try before anything ambitious.
2. **Raise the default `editor.fontSize`** from 14; at 15-16 stems land nearer
   2px and the softness stops mattering.
3. **Light vertical autohinting** in `pc64_font.c` - snapping baselines and
   x-height to the pixel grid. The real fix, a substantial upstream project,
   and not worth starting before 1 and 2 are measured.

**Measure on the console, not over RDP.** RDP compresses the framebuffer
lossily; every judgement about this so far has been made through it.

### UCD-32: macOS app bundle, notarization and hardened runtime
**Status:** partly done (UB2 builds; see `build-mac.sh`) · **Size:** M

A signed `.app`, a notarized and stapled `.dmg`, and the hardened runtime with
whatever entitlements the file-access story needs. Mac App Store additionally
needs sandboxing, which changes how folders are opened (security-scoped
bookmarks) and therefore interacts with UCD-06 and UCD-09.

### UCD-33: MSIX package for the Microsoft Store
**Status:** open · **Size:** M

Package identity, a signed MSIX, and store metadata. Note that a packaged app has
a virtualised writable location, which interacts with UCD-05.

### UCD-34: Linux packaging
**Status:** open · **Size:** M

A `.deb` and an `.rpm` with a desktop entry, icon, MIME associations, and an
AppImage or Flatpak for distributions we do not target directly.

### UCD-35: automatic updates
**Status:** open · **Size:** M

Store builds update themselves; the direct downloads need their own channel.
Signature verification is not optional.

### UCD-36: crash reporting and anonymous diagnostics
**Status:** open · **Size:** M

Opt-in, with the privacy story written down before the code is written.

### UCD-37: accessibility — **split, see UCD-37a..d**
**Status:** split (2026-08-23) · **Size:** L

Screen-reader output, full keyboard reachability, high-contrast themes and
respect for the OS reduced-motion setting. Because everything is drawn into a
framebuffer, there is no accessibility tree for free: one has to be published
per platform. This is a legal requirement for public-sector sales, and it is
large, so it needs starting well before it is urgent.

**It is four tasks, not one**, and the surveying that established this is worth
recording rather than repeating:

- The focus model is real but narrow: `UC.focus` is one of three parts
  (`UC_F_EDITOR`, `UC_F_SIDEBAR`, `UC_F_PANEL`), and almost every command that
  touches it just forces focus back to the editor. There is **no
  `workbench.action.focusNextPart`** - VS Code's F6, the single affordance a
  keyboard-only user reaches for first - and the activity bar and status bar
  cannot be reached from the keyboard at all.
- Exactly **one** high-contrast theme exists (`High Contrast`, VS Code's HC
  Black), there is no HC Light, and nothing reads the OS's high-contrast
  setting.
- `unoui_anim` drives real animation with **no switch to turn it off**.
- There is **nothing whatsoever** for a screen reader, on any platform.

The order below is deliberate: an announcement a user cannot navigate to is
worth nothing, so reachability comes before the screen reader that would
describe it.

### UCD-37a: keyboard reachability, and a focus model worth announcing
**Status:** done (this branch) · **Size:** M

`focusNextPart`/`focusPreviousPart` on F6/Shift+F6, the activity bar and status
bar as focusable parts, and a visible focus ring on whatever holds focus. Every
part reachable, in a defined order, without a mouse - and a single place that
can answer "what has focus and what is it called", which UCD-37b needs.

- **Done when:** F6 walks every part in order and back, each showing focus, and
  the headless `--keys` harness can drive a full circuit. **Met**: `parts_gate`
  in `build.sh` asserts the NAMES F6 lands on, and `--keys F` parks focus for a
  screenshot.

Two things it turned up, both now in AGENTS.md:

- **Shift+F6 is undeliverable.** A hosted build's function keys reach the
  module carrying ctrl and nothing else, so VS Code's binding would have
  registered and never fired. It is on **Ctrl+F6**.
- **A focus ring in `focusBorder` was invisible on the status bar.** Dark+ puts
  `focusBorder` at `#007FD4` and the status bar at `#007ACC`. `focus_ring()`
  now takes the colour behind it and falls back to black or white.

It also replaced the status bar's click handling. That was a chain of
remembered x-ranges which had already been wrong once - the comment there
records it sending every click on the error count to the Explorer. The draw now
records what it placed and where, and the keyboard and the mouse read the same
table, so there is no ordering left to get wrong.

### UCD-37b: the announcement seam, and Windows screen-reader output
**Status:** open · **Size:** L · **Depends:** UCD-37a

A host seam the core pushes announcements into, and a UI Automation provider on
the HWND that raises them as notification events, which is what Narrator and
NVDA actually read. A full UIA text pattern over the document is NOT in scope
here; getting focus changes, diagnostics, notifications and quick-pick items
spoken is.

### UCD-37c: high-contrast themes, OS detection, and reduced motion
**Status:** open · **Size:** M

An HC Light theme beside the existing HC Black; `SPI_GETHIGHCONTRAST` and its
mac and Linux equivalents selecting one automatically on first run; and
`SPI_GETCLIENTAREAANIMATION` / `accessibilityDisplayShouldReduceMotion` /
`gtk-enable-animations` gating `unoui_anim`. The animation gate is upstream.

### UCD-37d: macOS NSAccessibility and Linux AT-SPI
**Status:** open · **Size:** L · **Depends:** UCD-37b

The other two platforms' backends behind the same seam. Separated because each
is a different object model and neither shares code with UIA, so bundling all
three guarantees the third is done badly.

---

# Tier 5: the long tail

### UCD-38: debugging (DAP)
**Status:** open · **Size:** L · **Depends:** UCD-22

`LAUNCH.JSN` already exists in VS Code's shape, and DAP is JSON-RPC like LSP, so
the transport is reused. The cost is UI: breakpoints, variables, call stack,
watch, and stepping state.

### UCD-39: settings and keybindings editors
**Status:** open · **Size:** M

Both are editable as JSON today. A searchable UI over the existing `kDefs` table
is what makes them discoverable.

### UCD-40: extension install from a folder or archive
**Status:** open · **Size:** M

Extensions load from `EXT\`, but there is no way to install one from the UI. A
real marketplace is out of scope; installing a downloaded extension is not.

### UCD-41: file watching
**Status:** open · **Size:** M

Reload on external change, and refresh the explorer when git checks out a branch
underneath it.

### UCD-42: workspace trust
**Status:** open · **Size:** S · **Depends:** UCD-14

Opening a folder that can run tasks and language servers is an execution
decision. VS Code learned this the hard way; we should not have to.

### UCD-43: `[UPSTREAM]` spell the app-descriptor section per target
**Status:** open · **Size:** S

`UNO_APP_DESC` hardcodes `section(".unodesc")`, which Mach-O rejects outright
(Apple's assembler wants `__SEGMENT,__section`), so macOS could not compile
`uc_main.c` at all. The desktop works around it with `host/compat/uno_appdesc.h`,
which shadows the macro to nothing.

Spell the section per target inside `uno_appdesc.h` so the freestanding builds
keep their descriptor block and hosted builds need no shim, then delete
`host/compat/uno_appdesc.h` here.

- **Done when:** the shim is gone, macOS still builds, and pc64's loader still
  finds descriptors in a `.UNO`.

---

## Explicitly out of scope

Not oversights. Chasing these means re-deriving Electron:

- **Webviews and an HTML-rendering extension surface.** The whole value here is
  not shipping a browser.
- **Remote development** (SSH / containers / WSL).
- **A marketplace.** Compatible file formats, yes; hosting and ranking, no.
- **Settings sync as a hosted service.**
