#!/usr/bin/env python3
"""LullaSweep asset generator.

Reads assets_src/lulla.jpg and writes, into src/assets/:
  radar_bg.h   - full 320x240 background (grid rings + spokes), RGB565 BYTE-SWAPPED
                 (sprite buffer order, so plain copies need no swap on the board)
  heart.h      - 8-bit anti-aliased masks: the pulsing center heart and the small blip heart
  photo.h      - splash_photo: round pink-duotone photo with ring, pre-composited on the
                 background colour (boot splash); card_photo: small round photo
                 pre-composited on the message-card colour. Both plain RGB565.
  angle_lut.h  - 232x232 table: angle (0-255, 0 = straight up, clockwise) of each pixel
                 around the radar center
and previews into assets_src/ (preview_photo.png = splash, preview_card_photo.png,
preview_screen.png = radar with one sample trail and the heart at full brightness).

Run from the lullasweep folder:  python tools/make_assets.py
Needs Pillow (pip install pillow). RGB565 values are stored in normal (not byte-swapped) order.
"""
import math
from pathlib import Path
from PIL import Image, ImageOps, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets_src" / "lulla.jpg"
OUT = ROOT / "src" / "assets"
PREV = ROOT / "assets_src"

# ---- Screen / radar geometry (matches the plan's Global Constraints) ----
W, H = 320, 240
CX, CY = 160, 120
R_OUTER = 116
LUT = 232                   # angle table covers 2*R_OUTER square
RINGS = (29, 58, 87, 116)
SPOKE_START = 18            # spokes start outside the center heart
HEART = 28                  # heart mask is HEART x HEART, centered on (CX, CY)
BLIP = 11                   # small heart "contact" mask
SPLASH = 180                # boot splash photo (incl. ring), centered on screen
SPLASH_RING = 4             # ring width around the splash photo
CARD_PHOTO = 56             # small round photo on the loadout card

# ---- Palette ----
BG = (0x0D, 0x02, 0x08)
GRID = (0x5A, 0x1A, 0x3C)
SWEEP = (0xFF, 0x4F, 0xA3)
DUO_DARK = (0x2A, 0x0A, 0x1F)
DUO_MID = (0xFF, 0x4F, 0xA3)
DUO_LIGHT = (0xFF, 0xE0, 0xEF)
CARD = (0xFF, 0xD6, 0xEA)
HEART_LIT = (0xFF, 0x8C, 0xC6)

# ---- Photo tint knobs (tune these for the approval gate) ----
AUTOCONTRAST_CUTOFF = 1     # % of darkest/lightest pixels clipped before mapping
GAMMA = 0.9                 # < 1 brightens midtones, > 1 darkens them
MID_POINT = 128             # luminance that maps exactly to DUO_MID
SUPERSAMPLE = 4             # for smooth rings and mask edge

# ---- Crisp photo variant (cyd2usb build: its panel flattens the photo's midtones) ----
CRISP_CUTOFF = 3            # stronger autocontrast clip than AUTOCONTRAST_CUTOFF
CRISP_SHARPEN = dict(radius=1.5, percent=140, threshold=2)  # UnsharpMask on luminance


def pixels(im):
    """Flat pixel list; works on old and new Pillow."""
    f = getattr(im, "get_flattened_data", None)
    return list(f() if f else im.getdata())


def rgb565(c):
    r, g, b = c[:3]
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def swap16(v):
    return ((v >> 8) | (v << 8)) & 0xFFFF


def lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def duotone_lut():
    lut = []
    for v in range(256):
        g = 255.0 * (v / 255.0) ** GAMMA
        if g <= MID_POINT:
            lut.append(lerp(DUO_DARK, DUO_MID, g / MID_POINT))
        else:
            lut.append(lerp(DUO_MID, DUO_LIGHT, (g - MID_POINT) / (255 - MID_POINT)))
    return lut


def round_mask(size, inset=0.0):
    big = size * SUPERSAMPLE
    m = Image.new("L", (big, big), 0)
    i = inset * SUPERSAMPLE
    ImageDraw.Draw(m).ellipse((i, i, big - 1 - i, big - 1 - i), fill=255)
    return m.resize((size, size), Image.LANCZOS)


def tinted_photo(size, crisp=False):
    im = Image.open(SRC).convert("RGB")
    im = ImageOps.fit(im, (size, size), Image.LANCZOS, centering=(0.5, 0.5))
    lum = ImageOps.autocontrast(im.convert("L"), cutoff=CRISP_CUTOFF if crisp else AUTOCONTRAST_CUTOFF)
    if crisp:
        lum = lum.filter(ImageFilter.UnsharpMask(**CRISP_SHARPEN))
    lut = duotone_lut()
    tinted = Image.new("RGB", (size, size))
    tinted.putdata([lut[v] for v in pixels(lum)])
    return tinted


def framed_photo(size, ring, ring_col, under_col, crisp=False):
    """Round tinted photo with a pink ring, pre-composited on a solid colour."""
    out = Image.new("RGB", (size, size), under_col)
    out.paste(Image.new("RGB", (size, size), ring_col), (0, 0), round_mask(size))
    out.paste(tinted_photo(size, crisp), (0, 0), round_mask(size, inset=ring))
    return out


def make_heart(size=HEART):
    """Anti-aliased heart mask: two circles + a triangle, supersampled."""
    s = SUPERSAMPLE
    big = size * s
    m = Image.new("L", (big, big), 0)
    d = ImageDraw.Draw(m)
    r = big * 0.25
    top = big * 0.30
    d.ellipse((big * 0.04, top - r, big * 0.04 + 2 * r, top + r), fill=255)
    d.ellipse((big * 0.96 - 2 * r, top - r, big * 0.96, top + r), fill=255)
    d.polygon([(big * 0.06, top + r * 0.35), (big * 0.94, top + r * 0.35), (big * 0.5, big * 0.92)], fill=255)
    return m.resize((size, size), Image.LANCZOS)


def make_background():
    s = SUPERSAMPLE
    img = Image.new("RGB", (W * s, H * s), BG)
    d = ImageDraw.Draw(img)
    for r in RINGS:
        d.ellipse(((CX - r) * s, (CY - r) * s, (CX + r) * s, (CY + r) * s), outline=GRID, width=s)
    # crosshair spokes between the photo ring and the outer ring (every 45 degrees, diagonals fainter)
    faint = lerp(BG, GRID, 0.55)
    for k in range(8):
        a = math.radians(k * 45)
        col = GRID if k % 2 == 0 else faint
        x0, y0 = CX + SPOKE_START * math.sin(a), CY - SPOKE_START * math.cos(a)
        x1, y1 = CX + R_OUTER * math.sin(a), CY - R_OUTER * math.cos(a)
        d.line((x0 * s, y0 * s, x1 * s, y1 * s), fill=col, width=s)
    return img.resize((W, H), Image.LANCZOS)


def pixel_angle(x, y):
    """0-255, 0 = straight up, clockwise. (x, y) are screen coords of the pixel center."""
    dx, dy = (x + 0.5) - CX, (y + 0.5) - CY
    a = math.atan2(dx, -dy)  # 0 up, clockwise positive
    if a < 0:
        a += 2 * math.pi
    return int(a * 256 / (2 * math.pi)) & 0xFF


def make_angle_lut():
    x0, y0 = CX - LUT // 2, CY - LUT // 2
    return [pixel_angle(x0 + i, y0 + j) for j in range(LUT) for i in range(LUT)]


def trail_level(pix, sweep):
    behind = (sweep - pix) & 0xFF
    return 0 if behind >= 64 else 255 - behind * 255 // 64


def write_array(f, ctype, name, values, per_line, fmt):
    f.write(f"const {ctype} {name}[{len(values)}] = {{\n")
    for i in range(0, len(values), per_line):
        f.write("  " + ",".join(fmt.format(v) for v in values[i:i + per_line]) + ",\n")
    f.write("};\n\n")


def header(path, guard, body_writer):
    with open(path, "w", newline="\n") as f:
        f.write("// Generated by tools/make_assets.py - do not edit by hand.\n")
        f.write(f"#pragma once\n#include <stdint.h>\n\n")
        body_writer(f)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    bg = make_background()
    heart = make_heart()
    splash = framed_photo(SPLASH, SPLASH_RING, SWEEP, BG)
    card = framed_photo(CARD_PHOTO, 2, SWEEP, CARD)
    splash_c = framed_photo(SPLASH, SPLASH_RING, SWEEP, BG, crisp=True)
    card_c = framed_photo(CARD_PHOTO, 2, SWEEP, CARD, crisp=True)
    angles = make_angle_lut()

    header(OUT / "radar_bg.h", "RADAR_BG", lambda f: (
        f.write(f"// {W}x{H} RGB565, row-major, BYTE-SWAPPED (sprite buffer order)\n"),
        write_array(f, "uint16_t", "radar_bg", [swap16(rgb565(p)) for p in pixels(bg)], 16, "0x{:04X}")))
    header(OUT / "heart.h", "HEART", lambda f: (
        f.write(f"#define HEART_SIZE {HEART}\n#define HEART_X {CX - HEART // 2}\n#define HEART_Y {CY - HEART // 2}\n\n"),
        write_array(f, "uint8_t", "heart_mask", pixels(heart), 28, "{}"),
        f.write(f"#define BLIP_SIZE {BLIP}\n\n"),
        write_array(f, "uint8_t", "blip_mask", pixels(make_heart(BLIP)), BLIP, "{}")))
    header(OUT / "photo.h", "PHOTO", lambda f: (
        f.write("// Plain RGB565 (use with setSwapBytes(true) / pushImage)\n"),
        f.write(f"#define SPLASH_SIZE {SPLASH}\n#define CARD_PHOTO_SIZE {CARD_PHOTO}\n\n"),
        f.write("#ifdef DISPLAY_INVERT  // cyd2usb board: crisper photos for its flatter panel\n\n"),
        write_array(f, "uint16_t", "splash_photo", [rgb565(p) for p in pixels(splash_c)], 16, "0x{:04X}"),
        write_array(f, "uint16_t", "card_photo", [rgb565(p) for p in pixels(card_c)], 16, "0x{:04X}"),
        f.write("#else\n\n"),
        write_array(f, "uint16_t", "splash_photo", [rgb565(p) for p in pixels(splash)], 16, "0x{:04X}"),
        write_array(f, "uint16_t", "card_photo", [rgb565(p) for p in pixels(card)], 16, "0x{:04X}"),
        f.write("#endif\n\n")))
    header(OUT / "angle_lut.h", "ANGLE_LUT", lambda f: (
        f.write(f"#define ANGLE_LUT_SIZE {LUT}\n#define ANGLE_LUT_X {CX - LUT // 2}\n#define ANGLE_LUT_Y {CY - LUT // 2}\n\n"),
        write_array(f, "uint8_t", "angle_lut", angles, 24, "{}")))

    # ---- previews ----
    PREV.mkdir(exist_ok=True)
    sp = Image.new("RGB", (W, H), BG)
    sp.paste(splash, ((W - SPLASH) // 2, (H - SPLASH) // 2))
    sp.resize((W * 2, H * 2), Image.NEAREST).save(PREV / "preview_photo.png")
    cp = Image.new("RGB", (CARD_PHOTO + 40, CARD_PHOTO + 40), CARD)
    cp.paste(card, (20, 20))
    cp.resize((cp.width * 4, cp.height * 4), Image.NEAREST).save(PREV / "preview_card_photo.png")

    # normal vs crisp side by side (splash on top, card below), 2x
    cmp_ = Image.new("RGB", (SPLASH * 2 + 30, SPLASH + CARD_PHOTO * 2 + 40), CARD)
    cmp_.paste(Image.new("RGB", (cmp_.width, SPLASH + 20), BG), (0, 0))
    cmp_.paste(splash, (10, 10)); cmp_.paste(splash_c, (SPLASH + 20, 10))
    cmp_.paste(card.resize((CARD_PHOTO * 2,) * 2, Image.NEAREST), (10 + SPLASH // 2 - CARD_PHOTO, SPLASH + 30))
    cmp_.paste(card_c.resize((CARD_PHOTO * 2,) * 2, Image.NEAREST), (SPLASH + 20 + SPLASH // 2 - CARD_PHOTO, SPLASH + 30))
    cmp_.resize((cmp_.width * 2, cmp_.height * 2), Image.NEAREST).save(PREV / "preview_crisp_compare.png")

    screen = bg.copy()
    px = screen.load()
    sweep = 40  # sample sweep position (about 56 degrees)
    for y in range(H):
        for x in range(W):
            r2 = (x + 0.5 - CX) ** 2 + (y + 0.5 - CY) ** 2
            if r2 <= R_OUTER ** 2:
                t = trail_level(pixel_angle(x, y), sweep)
                if t:
                    px[x, y] = lerp(px[x, y], SWEEP, t / 255)
    screen.paste(Image.new("RGB", (HEART, HEART), HEART_LIT), (CX - HEART // 2, CY - HEART // 2), heart)
    screen.resize((W * 2, H * 2), Image.NEAREST).save(PREV / "preview_screen.png")

    for p in ("radar_bg.h", "heart.h", "photo.h", "angle_lut.h"):
        print(f"wrote src/assets/{p} ({(OUT / p).stat().st_size // 1024} KB)")
    print("wrote previews in assets_src/")


if __name__ == "__main__":
    main()
