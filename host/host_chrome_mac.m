/* ===========================================================================
 * host_chrome_mac.m - the four lines of Cocoa that host_win.c cannot say.
 *
 * This is the ONE source file in the tree that is not built on all three
 * platforms, and it is not a violation of sources.sh's rule so much as the
 * limit of it: the rule exists so that a platform-conditional LIST cannot let
 * two builds drift, and it is enforced by having each platform's C compile
 * everywhere behind an #ifdef.  Objective-C cannot compile everywhere - there
 * is no Objective-C compiler in the mingw cross toolchain or on quill - so
 * this file is named in sources.sh under HOST_MAC, in one place, read only by
 * build-mac.sh.
 *
 * What it does: adopts the appearance the active editor theme implies, so the
 * title bar, the traffic lights and every sheet the app puts up are drawn in
 * the matching half of the system theme.  macOS deliberately gives no way to
 * set a caption colour the way DWM does on Windows - an app either follows the
 * system appearance or draws its own title bar - so "match the theme" here
 * means dark-vs-light and nothing finer.
 * ======================================================================== */
#import <Cocoa/Cocoa.h>

void host_chrome_mac(void *nswindow, int dark);

void host_chrome_mac(void *nswindow, int dark)
{
    NSWindow *w = (__bridge NSWindow *)nswindow;
    if (!w) return;

    /* appearanceNamed: is 10.14+, and LSMinimumSystemVersion is 11.0, so the
     * symbol is always there.  The responds-to check is for the simulator-ish
     * case of a host object that is not really an NSWindow. */
    if (![w respondsToSelector:@selector(setAppearance:)]) return;

    [w setAppearance:[NSAppearance appearanceNamed:
        dark ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua]];
}
