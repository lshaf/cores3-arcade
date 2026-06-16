#!/usr/bin/env python3
"""Render a faithful mock of the CoreS3 Arcade home menu for the M5Burner listing.

Reproduces, pixel-for-pixel in layout, what MenuScreen + Ui (helper/Theme.h)
draw on the 320x240 display: the status bar (firmware name + battery) and the
2x2 card grid (Single focused, Multi, Leaders, Settings). Supersampled 8x and
downscaled for smooth edges.

Outputs (in assets/):
  menu-preview.png   1280x960  (crisp, lossless)
  menu-preview.jpg   1280x960  (for M5Burner upload)
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
ASSETS.mkdir(exist_ok=True)

W, H = 320, 240
SS = 8                      # supersample factor for anti-aliasing
OUT = 4                     # final scale (1280x960)

# --- palette (true RGB the firmware feeds into rgb565) ----------------------
BG       = (18, 20, 28)
HEADER   = (10, 11, 16)
CARD     = (34, 38, 52)
CARD_HI  = (46, 54, 82)
ACCENT   = (80, 200, 255)
ACCENT2  = (255, 165, 70)
TEXT     = (236, 239, 246)
TEXT_DIM = (140, 146, 162)
GOOD     = (90, 220, 120)

img = Image.new("RGB", (W * SS, H * SS), BG)
d = ImageDraw.Draw(img)


def S(v):                                  # scale a device coord to render space
    return int(round(v * SS))


def rrect(x, y, w, h, r, fill=None, outline=None, width=1):
    d.rounded_rectangle([S(x), S(y), S(x + w) - 1, S(y + h) - 1],
                        radius=S(r), fill=fill, outline=outline,
                        width=max(1, S(width)))


def rect(x, y, w, h, fill):
    d.rectangle([S(x), S(y), S(x + w) - 1, S(y + h) - 1], fill=fill)


def circle(cx, cy, r, fill):
    d.ellipse([S(cx - r), S(cy - r), S(cx + r), S(cy + r)], fill=fill)


# Fonts: device uses a 6x8 bitmap font (size1 ~8px tall, size2 ~16px tall).
def font(px_tall, bold=False):
    target = px_tall * SS
    paths = (["/System/Library/Fonts/Supplemental/Arial Bold.ttf",
              "/Library/Fonts/Arial Bold.ttf"] if bold else
             ["/System/Library/Fonts/Supplemental/Arial.ttf",
              "/Library/Fonts/Arial.ttf",
              "/System/Library/Fonts/Helvetica.ttc"])
    for p in paths:
        try:
            f = ImageFont.truetype(p, int(target / 0.72))   # cap-height ~0.72em
            return f
        except Exception:
            pass
    return ImageFont.load_default()


F_STATUS = font(8)
F_LABEL = font(16, bold=True)


def text_c(s, cx, cy, fill, f):            # centred on (cx, cy)
    l, t, r, b = d.textbbox((0, 0), s, font=f)
    d.text((S(cx) - (r - l) / 2 - l, S(cy) - (b - t) / 2 - t), s, font=f, fill=fill)


def text_l(s, x, cy, fill, f):
    l, t, r, b = d.textbbox((0, 0), s, font=f)
    d.text((S(x), S(cy) - (b - t) / 2 - t), s, font=f, fill=fill)


def text_r(s, xr, cy, fill, f):
    l, t, r, b = d.textbbox((0, 0), s, font=f)
    d.text((S(xr) - (r - l) - l, S(cy) - (b - t) / 2 - t), s, font=f, fill=fill)


# ---------------------------------------------------------------------------
# Status bar (Ui::statusBar)
# ---------------------------------------------------------------------------
HEADER_H = 24
rect(0, 0, W, HEADER_H, HEADER)
rect(0, HEADER_H - 1, W, 1, CARD)
text_l("CoreS3 Arcade", 8, HEADER_H // 2, TEXT, F_STATUS)

# battery (Ui::battery) — show 82% (green)
lvl = 82
bw, bh, nub = 24, 12, 2
bx, by = W - 8 - bw - nub, HEADER_H // 2 - bh // 2
rrect(bx, by, bw, bh, 2, outline=TEXT_DIM, width=1)
rect(bx + bw, HEADER_H // 2 - 3, nub, 6, TEXT_DIM)
rect(bx + 2, by + 2, int((bw - 4) * lvl / 100), bh - 4, GOOD)
text_r(f"{lvl}%", bx - 5, HEADER_H // 2, TEXT, F_STATUS)

# ---------------------------------------------------------------------------
# Card grid (MenuScreen)
# ---------------------------------------------------------------------------
COLS, CW, CH, GX, GY = 2, 138, 84, 14, 16
X0 = (W - (CW * COLS + GX)) // 2          # 15
Y0 = 50
FOCUS = 0


def card_xy(i):
    return X0 + (i % COLS) * (CW + GX), Y0 + (i // COLS) * (CH + GY)


def person(cx, cy, s, color):
    circle(cx, cy - 14 * s, 8 * s, color)
    bw_, bh_ = 30 * s, 22 * s
    rrect(cx - bw_ / 2, cy - 2 * s, bw_, bh_, 10 * s, fill=color)


def gear(cx, cy, r, color, hole):
    import math
    for i in range(8):
        a = i * (6.2832 / 8)
        circle(cx + math.cos(a) * r, cy + math.sin(a) * r, r * 22 / 100, color)
    circle(cx, cy, r * 72 / 100, color)
    circle(cx, cy, r * 30 / 100, hole)


def bars(cx, cy, col):
    bw_, gap, hs = 9, 5, (10, 18, 26)
    base_x = cx - (3 * bw_ + 2 * gap) / 2
    base_y = cy + 13
    for k, hh in enumerate(hs):
        rrect(base_x + k * (bw_ + gap), base_y - hh, bw_, hh, 2, fill=col)


LABELS = ("Single", "Multi", "Leaders", "Settings")
for i in range(4):
    x, y = card_xy(i)
    f = (i == FOCUS)
    fill = CARD_HI if f else CARD
    ic = ACCENT if f else TEXT
    lc = TEXT if f else TEXT_DIM
    rrect(x, y, CW, CH, 14, fill=fill)
    if f:
        rrect(x, y, CW, CH, 14, outline=ACCENT, width=2)

    cx, iy = x + CW // 2, y + 28
    if i == 0:
        person(cx, iy, 1.0, ic)
    elif i == 1:
        person(cx - 12, iy - 2, 0.8, ic)
        person(cx + 12, iy + 2, 0.95, ic)
    elif i == 2:
        bars(cx, iy, ic)
    else:
        gear(cx, iy, 18, ic, fill)
    text_c(LABELS[i], cx, y + CH - 16, lc, F_LABEL)

# ---------------------------------------------------------------------------
final = img.resize((W * OUT, H * OUT), Image.LANCZOS)
final.save(ASSETS / "menu-preview.png")
final.convert("RGB").save(ASSETS / "menu-preview.jpg", quality=92)
img.resize((W, H), Image.LANCZOS).save(ASSETS / "menu-preview@1x.png")
print("wrote", ASSETS / "menu-preview.png", final.size)
