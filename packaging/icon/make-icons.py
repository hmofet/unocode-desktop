#!/usr/bin/env python3
"""Generate every form of the UnoCode application icon from one description.

There is no hand-drawn source art: the icon is a handful of primitives, so the
generator IS the source and every platform's form is derived from it.  That is
what keeps the Windows .ico, the macOS .icns, the Linux hicolor PNGs and the
in-process SDL window icon from drifting apart, which is the usual fate of an
icon that is exported five times by hand.

Run it with a Python that has Pillow (quill has one):

    python3 packaging/icon/make-icons.py

Outputs, all under packaging/icon/ except the last:

    unocode.ico          16..256, for the Windows exe resource
    unocode.icns         16..1024 incl. @2x, for the macOS bundle
    png/unocode-N.png    16..512, for the Linux hicolor theme
    ../../host/host_icon.c   64x64 RGBA, the SDL_SetWindowIcon surface

DESIGN.  A rounded-square tile in the UnoDOS "Aurora" blue that pc64's own
unodos.ico uses, carrying a chevron pair - the universal "this edits code"
mark - with a block caret between them in the same phosphor green as that
icon's boot cursor.  Sibling to the OS, distinct from it, and not a copy of
anyone else's editor.

The mark SIMPLIFIES below 48px: the caret is a couple of pixels wide there and
turns into mud, so small sizes drop it and thicken the chevrons instead.  Every
size is drawn at its own proportions and supersampled down, rather than one big
render being resized, because thin strokes scaled to 16px are exactly the thing
that looks blurry in a taskbar.
"""

import os
import struct
import sys

try:
    from PIL import Image, ImageDraw
except ImportError:
    sys.exit("this needs Pillow: pip install pillow (or run it on quill)")

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

# ---- the palette, shared with pc64/flash/make-icon.py ----------------------
BLUE_TOP = (74, 126, 228)        # Aurora blue, lit
BLUE_BOT = (47, 93, 190)         # Aurora blue, shaded
PAPER    = (247, 249, 255)       # the chevrons
CURSOR   = (120, 220, 150)       # phosphor green - the family's boot cursor
SHADE    = (28, 58, 128)         # the chevrons' contact shadow

SS = 8                           # supersampling factor


def _lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def _chevron(d, tip, arm, y0, y1, w, colour):
    """One chevron, drawn as two rounded arms meeting at `tip`.

    Drawn as thick lines with round caps rather than as a polygon: a polygon
    needs a mitre at the vertex and the mitre is what goes wrong first when the
    stroke is wide relative to the angle.
    """
    ym = (y0 + y1) // 2
    d.line([(arm, y0), (tip, ym)], fill=colour, width=w, joint="curve")
    d.line([(tip, ym), (arm, y1)], fill=colour, width=w, joint="curve")
    # round the three ends off by hand; PIL's line caps are square
    for (x, y) in ((arm, y0), (tip, ym), (arm, y1)):
        r = w // 2
        d.ellipse([x - r, y - r, x + r, y + r], fill=colour)


def render(size):
    """Draw the icon at `size` pixels, supersampled."""
    S = size * SS
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))

    # --- the tile: a vertical gradient, masked to a rounded square ----------
    grad = Image.new("RGBA", (S, S))
    gd = ImageDraw.Draw(grad)
    for y in range(S):
        gd.line([(0, y), (S, y)], fill=_lerp(BLUE_TOP, BLUE_BOT, y / max(1, S - 1)) + (255,))

    mask = Image.new("L", (S, S), 0)
    md = ImageDraw.Draw(mask)
    # 4% inset so the tile does not touch the edge of its box, 22% corner
    # radius - the proportions Windows 11 and macOS both sit comfortably with
    inset = int(S * 0.043)
    md.rounded_rectangle([inset, inset, S - inset - 1, S - inset - 1],
                         radius=int(S * 0.22), fill=255)
    img.paste(grad, (0, 0), mask)

    # a hairline of light along the top edge, which is what stops a flat tile
    # reading as a sticker
    hl = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    hd = ImageDraw.Draw(hl)
    hd.rounded_rectangle([inset, inset, S - inset - 1, S - inset - 1],
                         radius=int(S * 0.22), outline=(255, 255, 255, 46),
                         width=max(1, int(S * 0.008)))
    img = Image.alpha_composite(img, hl)

    d = ImageDraw.Draw(img)

    small = size < 48
    cx = S // 2

    # The gap down the middle is the whole mark.  Close the chevrons up and the
    # two of them trace one hollow diamond instead of a "<" and a ">" - which
    # is what the first draft did, and it stopped reading as code entirely
    # below 32px.  Every number here is chosen to keep that channel open.
    if small:
        # no caret at this size: it lands on two pixels and turns to mud, and
        # the space it frees is what lets the chevrons stay apart
        w    = int(S * 0.100)
        y0   = int(S * 0.315)
        y1   = int(S * 0.685)
        tipL = int(S * 0.200)
        armL = int(S * 0.400)
        tipR = S - tipL
        armR = S - armL
    else:
        w    = int(S * 0.072)
        y0   = int(S * 0.300)
        y1   = int(S * 0.700)
        tipL = int(S * 0.205)
        armL = int(S * 0.375)
        tipR = S - tipL
        armR = S - armL

    cw = int(S * 0.062)
    ch0, ch1 = int(S * 0.345), int(S * 0.655)

    # The contact shadow is offset by a fraction of the tile, not a fixed
    # number of pixels, so it stays proportionate at every size - and it is
    # skipped entirely on the small renders, where a one-pixel dark fringe
    # under a two-pixel stroke just reads as blur.
    if not small:
        off = max(1, int(S * 0.011))
        sh = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        sd = ImageDraw.Draw(sh)
        _chevron(sd, tipL + off, armL + off, y0 + off, y1 + off, w, SHADE + (90,))
        _chevron(sd, tipR + off, armR + off, y0 + off, y1 + off, w, SHADE + (90,))
        sd.rounded_rectangle([cx - cw // 2 + off, ch0 + off, cx + cw // 2 + off, ch1 + off],
                             radius=cw // 3, fill=SHADE + (90,))
        img = Image.alpha_composite(img, sh)
        d = ImageDraw.Draw(img)

    _chevron(d, tipL, armL, y0, y1, w, PAPER + (255,))
    _chevron(d, tipR, armR, y0, y1, w, PAPER + (255,))

    if not small:
        d.rounded_rectangle([cx - cw // 2, ch0, cx + cw // 2, ch1],
                            radius=cw // 3, fill=CURSOR + (255,))

    return img.resize((size, size), Image.LANCZOS)


# ---- .icns ----------------------------------------------------------------
# The format is a header and a flat list of typed chunks, so it is written here
# rather than shelling out to iconutil - which only exists on macOS, and would
# mean the icon could not be regenerated on the machine that builds everything
# else.  Every type below is one macOS reads as PNG.
ICNS_TYPES = [
    (b"icp4",   16),   (b"icp5",   32),   (b"ic11",   32),
    (b"ic12",   64),   (b"ic07",  128),   (b"ic13",  256),
    (b"ic08",  256),   (b"ic14",  512),   (b"ic09",  512),
    (b"ic10", 1024),
]


def write_icns(path, png_bytes):
    chunks = b""
    for tag, px in ICNS_TYPES:
        data = png_bytes[px]
        chunks += tag + struct.pack(">I", len(data) + 8) + data
    with open(path, "wb") as f:
        f.write(b"icns" + struct.pack(">I", len(chunks) + 8) + chunks)


# ---- the SDL window icon --------------------------------------------------
def write_icon_c(path, img):
    """Emit the 64x64 icon as RGBA bytes in a C array.

    Embedded rather than loaded from res/: the window icon has to be set before
    anything is on screen, and making that depend on a file beside the
    executable means a moved executable loses its icon - which is exactly the
    state the app ships in today.  16 KB of .rodata is the cheaper trade.
    """
    px = img.convert("RGBA").tobytes()
    w, h = img.size
    out = []
    out.append("/* ====================================================================")
    out.append(" * host_icon.c - the window icon, as raw RGBA.")
    out.append(" *")
    out.append(" * GENERATED by packaging/icon/make-icons.py.  Do not edit: change the")
    out.append(" * generator and re-run it, or the .ico, the .icns, the hicolor PNGs and")
    out.append(" * this will start disagreeing about what the application looks like.")
    out.append(" *")
    out.append(" * It is a byte array rather than a file in res/ because SDL_SetWindowIcon")
    out.append(" * is called before the first frame, and an icon that lives beside the")
    out.append(" * executable is one a moved executable loses.")
    out.append(" * ================================================================== */")
    out.append("")
    out.append("const int  host_icon_w = %d;" % w)
    out.append("const int  host_icon_h = %d;" % h)
    out.append("const unsigned char host_icon_rgba[%d] = {" % len(px))
    for i in range(0, len(px), 16):
        out.append("    " + ",".join("%d" % b for b in px[i:i + 16]) + ",")
    out.append("};")
    out.append("")
    with open(path, "w", newline="\n") as f:
        f.write("\n".join(out))


def main():
    pngdir = os.path.join(HERE, "png")
    os.makedirs(pngdir, exist_ok=True)

    wanted = sorted({16, 22, 24, 32, 48, 64, 128, 256, 512, 1024})
    imgs = {}
    raw = {}
    for s in wanted:
        im = render(s)
        imgs[s] = im
        p = os.path.join(pngdir, "unocode-%d.png" % s)
        im.save(p)
        with open(p, "rb") as f:
            raw[s] = f.read()
        print("  png  %4d  %s" % (s, os.path.relpath(p, ROOT)))

    ico = os.path.join(HERE, "unocode.ico")
    # Pillow writes one .ico holding every size it is given, each as a PNG
    # subimage above 48px and BMP below, which is what Windows expects.
    imgs[256].save(ico, sizes=[(16, 16), (24, 24), (32, 32), (48, 48),
                               (64, 64), (128, 128), (256, 256)])
    # ...but Pillow DOWNSCALES the one image it was handed to make those sizes,
    # which throws away the small-size simplification above.  Rebuild it from
    # the per-size renders instead.
    imgs[16].save(ico, append_images=[imgs[s] for s in (24, 32, 48, 64, 128, 256)],
                  sizes=[(16, 16), (24, 24), (32, 32), (48, 48),
                         (64, 64), (128, 128), (256, 256)])
    print("  ico        %s" % os.path.relpath(ico, ROOT))

    icns = os.path.join(HERE, "unocode.icns")
    write_icns(icns, raw)
    print("  icns       %s" % os.path.relpath(icns, ROOT))

    ic = os.path.join(ROOT, "host", "host_icon.c")
    write_icon_c(ic, imgs[64])
    print("  c          %s" % os.path.relpath(ic, ROOT))


if __name__ == "__main__":
    main()
