#!/usr/bin/env python3
"""Render faithful mocks of the CoreS3 Arcade screens for the README.

Each screen reproduces, in true 320x240 layout, what the firmware draws
(see src/helper/Theme.h, src/core/Game.h and the screen/* sources). Rendered
8x supersampled and downscaled to 1280x960 for smooth edges.

Outputs (assets/):
  screen-games.png        game selection list (SINGLE PLAYER)
  screen-settings.png     volume / brightness sliders
  screen-leaderboard.png  a game's top-5 (Single | Multi)
  screen-maze.png         Maze game in play (tilt-to-roll)
  screen-duel.png         Tap War split-screen duel
"""
import random
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
ASSETS.mkdir(exist_ok=True)

W, H = 320, 240
SS, OUT = 8, 4
HEADER_H = 24

# palette (true RGB the firmware feeds into rgb565)
BG       = (18, 20, 28)
HEADER   = (10, 11, 16)
CARD     = (34, 38, 52)
CARD_HI  = (46, 54, 82)
ACCENT   = (80, 200, 255)
ACCENT2  = (255, 165, 70)
TEXT     = (236, 239, 246)
TEXT_DIM = (140, 146, 162)
GOOD     = (90, 220, 120)
WARN     = (240, 200, 70)
BAD      = (240, 90, 90)
PAD_LIT  = [(255, 70, 70), (70, 220, 90), (80, 150, 255), (240, 210, 70)]

_FONTS = {}


def font(px_tall, bold=False):
    key = (px_tall, bold)
    if key in _FONTS:
        return _FONTS[key]
    target = px_tall * SS
    paths = (["/System/Library/Fonts/Supplemental/Arial Bold.ttf",
              "/Library/Fonts/Arial Bold.ttf"] if bold else
             ["/System/Library/Fonts/Supplemental/Arial.ttf",
              "/Library/Fonts/Arial.ttf", "/System/Library/Fonts/Helvetica.ttc"])
    f = ImageFont.load_default()
    for p in paths:
        try:
            f = ImageFont.truetype(p, int(target / 0.72))
            break
        except Exception:
            pass
    _FONTS[key] = f
    return f


def Sc(v):
    return int(round(v * SS))


class R:
    """A supersampled 320x240 draw surface with device-style helpers."""

    def __init__(self, bg=BG):
        self.img = Image.new("RGB", (W * SS, H * SS), bg)
        self.d = ImageDraw.Draw(self.img)

    def rect(self, x, y, w, h, fill):
        self.d.rectangle([Sc(x), Sc(y), Sc(x + w) - 1, Sc(y + h) - 1], fill=fill)

    def rrect(self, x, y, w, h, r, fill=None, outline=None, width=1):
        self.d.rounded_rectangle([Sc(x), Sc(y), Sc(x + w) - 1, Sc(y + h) - 1],
                                 radius=Sc(r), fill=fill, outline=outline,
                                 width=max(1, Sc(width)))

    def circle(self, cx, cy, r, fill):
        self.d.ellipse([Sc(cx - r), Sc(cy - r), Sc(cx + r), Sc(cy + r)], fill=fill)

    def tri(self, p, fill):
        self.d.polygon([(Sc(x), Sc(y)) for x, y in p], fill=fill)

    def vline(self, x, y, h, fill, w=1):
        self.rect(x - w / 2.0, y, w, h, fill)

    def hline(self, x, y, w, fill, h=1):
        self.rect(x, y - h / 2.0, w, h, fill)

    def _xy(self, s, f, anchor, x, cy):
        l, t, r, b = self.d.textbbox((0, 0), s, font=f)
        ty = Sc(cy) - (b - t) / 2 - t
        if anchor == "l":
            return Sc(x) - l, ty
        if anchor == "r":
            return Sc(x) - (r - l) - l, ty
        return Sc(x) - (r - l) / 2 - l, ty           # centred

    def text(self, s, x, cy, fill, size, anchor="c", bold=None):
        f = font(8 * size, size >= 2 if bold is None else bold)
        self.d.text(self._xy(s, f, anchor, x, cy), s, font=f, fill=fill)

    def text_rot(self, s, cx, cy, fill, size, angle, bold=True):
        f = font(8 * size, bold)
        l, t, r, b = self.d.textbbox((0, 0), s, font=f)
        pad = 6 * SS
        timg = Image.new("RGBA", (r - l + pad * 2, b - t + pad * 2), (0, 0, 0, 0))
        ImageDraw.Draw(timg).text((pad - l, pad - t), s, font=f, fill=fill)
        rot = timg.rotate(angle, expand=True, resample=Image.BICUBIC)
        self.img.paste(rot, (int(Sc(cx) - rot.width / 2),
                             int(Sc(cy) - rot.height / 2)), rot)

    def status_bar(self, lvl=82):
        self.rect(0, 0, W, HEADER_H, HEADER)
        self.rect(0, HEADER_H - 1, W, 1, CARD)
        self.text("CoreS3 Arcade", 8, HEADER_H / 2, TEXT, 1, "l")
        bw, bh, nub = 24, 12, 2
        bx, by = W - 8 - bw - nub, HEADER_H / 2 - bh / 2
        self.rrect(bx, by, bw, bh, 2, outline=TEXT_DIM)
        self.rect(bx + bw, HEADER_H / 2 - 3, nub, 6, TEXT_DIM)
        col = GOOD if lvl >= 50 else WARN if lvl >= 20 else BAD
        self.rect(bx + 2, by + 2, (bw - 4) * lvl / 100, bh - 4, col)
        self.text(f"{lvl}%", bx - 5, HEADER_H / 2, TEXT, 1, "r")

    def subheader(self, right_label, right_col=TEXT_DIM):
        self.rect(0, HEADER_H, W, 24, BG)
        self.text("< BACK", 8, HEADER_H + 12, ACCENT, 1, "l")
        self.text(right_label, W - 8, HEADER_H + 12, right_col, 1, "r")

    def save(self, name):
        final = self.img.resize((W * OUT, H * OUT), Image.LANCZOS)
        final.save(ASSETS / f"{name}.png")
        print("wrote", name, final.size)


# --- per-game list icons (mirror each game's drawIcon) ----------------------
def icon_speedtap(r, cx, cy, rr, col):
    r.circle(cx, cy, rr, col)
    r.circle(cx, cy, rr * 2 / 3, CARD)
    r.circle(cx, cy, rr / 3, col)


def icon_memory(r, cx, cy, rr, col):
    q, gap = rr - 2, 4
    lx, rx = cx - gap / 2 - q, cx + gap / 2
    ty, by = cy - gap / 2 - q, cy + gap / 2
    for (x, y), c in zip([(lx, ty), (rx, ty), (lx, by), (rx, by)], PAD_LIT):
        r.rrect(x, y, q, q, 3, fill=c)


def icon_math(r, cx, cy, rr, col):
    t = rr / 3
    r.rrect(cx - rr, cy - t / 2, 2 * rr, t, t / 2, fill=col)
    r.rrect(cx - t / 2, cy - rr, t, 2 * rr, t / 2, fill=col)


def icon_reaction(r, cx, cy, rr, col):
    r.tri([(cx + rr / 2, cy - rr), (cx - rr / 2, cy + rr / 5), (cx + rr / 8, cy + rr / 5)], col)
    r.tri([(cx - rr / 2, cy + rr), (cx + rr / 2, cy - rr / 5), (cx - rr / 8, cy - rr / 5)], col)


GAMES = [("Speed Tap", icon_speedtap), ("Memory", icon_memory),
         ("Math Blitz", icon_math), ("Reaction", icon_reaction)]


# === screens ================================================================
def screen_games():
    r = R()
    r.status_bar()
    r.subheader("SINGLE PLAYER")
    VTOP, ROW_H, TOPPAD = 48, 46, 8
    for i, (title, icon) in enumerate(GAMES):
        y = VTOP + TOPPAD + i * ROW_H
        x, w, h = 8, W - 16, ROW_H - 8
        r.rrect(x, y, w, h, 10, fill=CARD)
        icon(r, x + 26, y + h / 2, 14, ACCENT)
        r.text(title, x + 54, y + h / 2, TEXT, 2, "l")
        r.text(">", x + w - 16, y + h / 2, TEXT_DIM, 2, "r")
    # scrollbar (18 games -> a thumb near the top)
    content_h = TOPPAD + 18 * ROW_H
    VH = H - VTOP
    r.rect(W - 4, VTOP, 3, VH, CARD)
    th = max(20, VH * VH // content_h)
    r.rect(W - 4, VTOP, 3, th, ACCENT)
    r.save("screen-games")


def screen_settings():
    r = R()
    r.status_bar()
    r.subheader("SETTINGS")
    TX, TW, TH = 30, W - 60, 12

    def slider(label, pct, label_y, track_y):
        r.text(label, 24, label_y, TEXT, 2, "l")
        r.text(f"{pct}%", W - 24, label_y, ACCENT, 2, "r")
        r.rrect(TX, track_y, TW, TH, TH / 2, fill=CARD)
        fill = TW * pct / 100
        if fill > 0:
            r.rrect(TX, track_y, fill, TH, TH / 2, fill=ACCENT)
        r.circle(TX + fill, track_y + TH / 2, 11, TEXT)

    slider("VOLUME", 70, 80, 110)
    slider("BRIGHTNESS", 85, 154, 184)
    r.text("tap or drag to adjust", W / 2, 224, TEXT_DIM, 1)
    r.save("screen-settings")


def screen_leaderboard():
    r = R()
    r.status_bar()
    r.subheader("Speed Tap", TEXT)
    DHDR_Y, DROW0, DSTRIDE = 70, 96, 24
    r.vline(W / 2, DHDR_Y - 6, H - DHDR_Y - 16, CARD)

    def column(x0, hdr, hc, singles, multis):
        colW = W / 2
        r.text(hdr, x0 + colW / 2, DHDR_Y, hc, 2)
        rows = singles if hc == ACCENT else multis
        for i, val in enumerate(rows):
            y = DROW0 + i * DSTRIDE
            r.text(f"{i + 1}.", x0 + 14, y, TEXT if i == 0 else TEXT_DIM, 1, "l")
            r.text(val, x0 + colW - 14, y, hc, 1, "r")

    column(0, "SINGLE", ACCENT, ["42", "38", "35", "29", "21"], [])
    column(W / 2, "MULTI", ACCENT2, [], ["31 / 27", "26 / 30", "28 / 19",
                                         "22 / 20", "15 / 18"])
    r.text("Multi shows each player (P1 / P2)", W / 2, 226, TEXT_DIM, 1)
    r.save("screen-leaderboard")


def screen_maze():
    HUDH, T = 24, 4
    rows, cols, cell = 5, 8, 40
    ox, oy = 0, 8
    ballr = cell // 5 + 2

    rng = random.Random(7)
    vert = [[True] * cols for _ in range(rows)]
    horiz = [[True] * cols for _ in range(rows)]
    vis = [[False] * cols for _ in range(rows)]
    stack = [(0, 0)]
    vis[0][0] = True
    while stack:
        cr, cc = stack[-1]
        dirs = []
        if cr > 0 and not vis[cr - 1][cc]: dirs.append(0)
        if cr < rows - 1 and not vis[cr + 1][cc]: dirs.append(1)
        if cc > 0 and not vis[cr][cc - 1]: dirs.append(2)
        if cc < cols - 1 and not vis[cr][cc + 1]: dirs.append(3)
        if not dirs:
            stack.pop(); continue
        d = rng.choice(dirs)
        if d == 0:   nr, nc = cr - 1, cc; horiz[cr - 1][cc] = False
        elif d == 1: nr, nc = cr + 1, cc; horiz[cr][cc] = False
        elif d == 2: nr, nc = cr, cc - 1; vert[cr][cc - 1] = False
        else:        nr, nc = cr, cc + 1; vert[cr][cc] = False
        vis[nr][nc] = True
        stack.append((nr, nc))

    walls = []
    MW, MH = cols * cell, rows * cell
    walls += [(ox, oy, MW, T), (ox, oy + MH - T, MW, T),
              (ox, oy, T, MH), (ox + MW - T, oy, T, MH)]
    for cr in range(rows):
        for cc in range(cols):
            if cc < cols - 1 and vert[cr][cc]:
                walls.append((ox + (cc + 1) * cell - T // 2, oy + cr * cell, T, cell + T))
            if cr < rows - 1 and horiz[cr][cc]:
                walls.append((ox + cc * cell, oy + (cr + 1) * cell - T // 2, cell + T, T))

    r = R()
    # HUD
    r.rect(0, 0, W, 4, CARD)
    r.rect(0, 0, W * 0.7, 4, ACCENT)                     # ~70% time remaining
    r.text("MAZES  0", 10, 13, TEXT, 2, "l")
    # maze area (sprite pushed to y = HUDH)
    for (x, y, w, h) in walls:
        r.rect(x, y + HUDH, w, h, CARD_HI)
    gcx, gcy = ox + (cols - 1) * cell, oy + (rows - 1) * cell
    r.rrect(gcx + T, gcy + T + HUDH, cell - 2 * T, cell - 2 * T, 4, fill=GOOD)
    r.circle(ox + cell / 2, oy + cell / 2 + HUDH, ballr, ACCENT)
    r.save("screen-maze")


def screen_speedtap():
    r = R()
    # time bar (y0..6), ~55% remaining
    r.rect(0, 0, W, 6, CARD)
    r.rect(0, 0, W * 0.55, 6, ACCENT)
    r.text("SCORE  7", 10, 21, TEXT, 2, "l")
    # bullseye target (drawTarget: r=24 accent / r-6 bg / r-12 accent)
    tx, ty, rr = 214, 150, 24
    r.circle(tx, ty, rr, ACCENT)
    r.circle(tx, ty, rr - 6, BG)
    r.circle(tx, ty, rr - 12, ACCENT)
    r.save("screen-speedtap")


def screen_stack():
    r = R()
    BH = 14                                            # shorter blocks
    PAL = [(90, 220, 120), (240, 200, 70), (255, 165, 70), (80, 200, 255), (150, 120, 240)]
    r.text("FLOORS  9", 10, 16, TEXT, 2, "l")
    placed = [(92, 180), (104, 194), (116, 208), (128, 222)]   # only last 4, top -> bottom
    offs   = [6, -4, 3, 0]                                       # imperfect stacking
    for i, (w, y) in enumerate(placed):
        r.rect((W - w) // 2 + offs[i], y, w, BH - 2, PAL[i])
    r.rect((W - 92) // 2 + 58, 166, 92, BH - 2, PAL[4])         # moving block on top, overhang right
    r.save("screen-stack")


def screen_tetris():
    r = R()
    ROWS, COLS, CELL = 20, 10, 11
    BX, BY = (W - COLS * CELL) // 2, 10                  # centred well
    PAL = [(80, 200, 255), (240, 210, 70), (170, 110, 235), (90, 220, 120),
           (233, 100, 80), (80, 150, 255), (240, 165, 70)]   # I O T S Z J L
    r.rect(BX - 2, BY - 2, COLS * CELL + 4, ROWS * CELL + 4, HEADER)

    board = [[0] * COLS for _ in range(ROWS)]
    heap = {19: [6, 6, 3, 3, 3, 0, 4, 4, 1, 1],
            18: [6, 0, 3, 5, 0, 0, 4, 0, 1, 0],
            17: [0, 0, 0, 5, 5, 0, 2, 2, 1, 0],
            16: [0, 0, 0, 0, 5, 0, 0, 2, 0, 0]}
    for rr, row in heap.items():
        board[rr] = row
    for rr in range(ROWS):
        for c in range(COLS):
            if board[rr][c]:
                r.rect(BX + c * CELL, BY + rr * CELL, CELL - 1, CELL - 1, PAL[board[rr][c] - 1])

    for rr, cc in [(0, 2), (1, 0), (1, 1), (1, 2)]:     # falling L piece near the top
        r.rect(BX + (4 + cc) * CELL, BY + (2 + rr) * CELL, CELL - 1, CELL - 1, PAL[6])

    lx, rx = 8, BX + COLS * CELL + 8                     # info in the two side margins
    r.text("SCORE", lx, 28, TEXT_DIM, 1, "l")
    r.text("3400", lx, 48, TEXT, 2, "l")
    r.text("LINES", lx, 82, TEXT_DIM, 1, "l")
    r.text("12", lx, 102, ACCENT, 2, "l")
    r.text("NEXT", rx, 28, TEXT_DIM, 1, "l")
    for rr, cc in [(0, 1), (1, 0), (1, 1), (1, 2)]:     # next: T piece
        r.rect(rx + cc * 10, 44 + rr * 10, 9, 9, PAL[2])
    r.text("sides move", rx, 192, TEXT_DIM, 1, "l")
    r.text("mid rotate", rx, 208, TEXT_DIM, 1, "l")
    r.text("swipe drop", rx, 224, TEXT_DIM, 1, "l")
    r.save("screen-tetris")


def screen_stroop():
    r = R()
    r.rect(0, 0, W, 6, CARD); r.rect(0, 0, W * 0.6, 6, ACCENT)
    r.text("SCORE  5", 10, 21, TEXT, 2, "l")
    r.text("tap the INK colour", W / 2, 44, TEXT_DIM, 1)
    COLS = [(240, 90, 90), (90, 220, 120), (80, 150, 255), (240, 210, 70)]
    r.text("BLUE", W / 2, 116, COLS[0], 5)              # word BLUE printed in RED ink
    BW, BH, GAP, BY = 68, 50, 8, 176
    X0 = (W - (4 * BW + 3 * GAP)) // 2
    for i, c in enumerate(COLS):
        r.rrect(X0 + i * (BW + GAP), BY, BW, BH, 8, fill=c)
    r.save("screen-stroop")


def screen_stopbar():
    r = R()
    r.rect(0, 0, W, 6, CARD); r.rect(0, 0, W * 0.55, 6, ACCENT)
    r.text("SCORE  6", 10, 21, TEXT, 2, "l")
    r.text("TAP in the green", W / 2, 70, TEXT_DIM, 1)
    TX, TW, TY, TH = 20, W - 40, 132, 20
    r.rrect(TX, TY, TW, TH, 6, fill=CARD)
    r.rrect(176, TY, 38, TH, 6, fill=GOOD)              # green zone
    r.rect(150 - 2, TY - 8, 5, TH + 16, ACCENT)         # marker
    r.save("screen-stopbar")


def screen_rhythm():
    r = R()
    r.text("SCORE  18", 10, 21, TEXT, 2, "l")
    r.text("TAP to the beat", W / 2, 44, TEXT_DIM, 1)
    CX, CY = W // 2, 132
    r.d.ellipse([Sc(CX - 58), Sc(CY - 58), Sc(CX + 58), Sc(CY + 58)],
                outline=CARD, width=Sc(2))
    r.circle(CX, CY, 42, ACCENT)
    r.text("PERFECT", W / 2, 210, GOOD, 2)
    r.save("screen-rhythm")


def screen_breakout():
    r = R()
    BCOLS, BROWS, BW, BH, BTOP = 8, 4, W // 8, 16, 36
    PAL = [(233, 100, 80), (240, 165, 70), (240, 210, 70), (90, 220, 120)]
    r.text("SCORE  23", 10, 13, TEXT, 2, "l")
    broken = {(0, 3), (0, 4), (1, 3), (1, 4), (2, 0), (3, 7)}
    for row in range(BROWS):
        for c in range(BCOLS):
            if (row, c) in broken:
                continue
            r.rect(c * BW + 1, BTOP + row * BH + 1, BW - 2, BH - 2, PAL[row % 4])
    r.rrect(150, 224, 58, 8, 3, fill=ACCENT)            # paddle
    r.circle(176, 150, 4, TEXT)                         # ball
    r.save("screen-breakout")


def screen_climber():
    r = R()
    PLW, PLH = 58, 10
    r.text("HEIGHT  37", 10, 13, TEXT, 2, "l")
    for x, y in [(40, 212), (185, 172), (92, 132), (224, 92), (120, 52), (28, 30)]:
        r.rrect(x, y, PLW, PLH, 3, fill=GOOD)
    r.rrect(96, 132 - 18, 22, 18, 4, fill=ACCENT)       # hero on a platform
    r.save("screen-climber")


def screen_steady():
    r = R()
    r.rect(0, 0, W, 6, CARD); r.rect(0, 0, W * 0.6, 6, ACCENT)
    r.text("SCORE  512", 10, 21, TEXT, 2, "l")
    r.text("tilt to keep the strip in the green", W / 2, 70, TEXT_DIM, 1)
    TX, TW, TY, TH, GW = 18, W - 36, 128, 26, 52
    r.rrect(TX, TY, TW, TH, 6, fill=CARD)               # track
    gx = 150
    r.rrect(gx, TY, GW, TH, 6, fill=GOOD)               # green bar
    r.rect(gx + 24 - 3, TY - 8, 6, TH + 16, TEXT)       # blue strip (on target -> bright)
    r.save("screen-steady")


def screen_quickorder():
    r = R()
    r.rect(0, 0, W, 6, CARD); r.rect(0, 0, W * 0.7, 6, ACCENT)
    r.text("SCORE  3", 10, 21, TEXT, 2, "l")
    COLS, CW, CH, GAP = 3, 86, 52, 10
    GX = (W - (COLS * CW + (COLS - 1) * GAP)) // 2
    GY = 48
    nums = [0, 7, 0, 5, 4, 9, 0, 8, 6]                  # 0 = already tapped; 4 = next
    for i, n in enumerate(nums):
        if n == 0:
            continue
        x = GX + (i % 3) * (CW + GAP); y = GY + (i // 3) * (CH + GAP)
        r.rrect(x, y, CW, CH, 10, fill=CARD)
        r.text(str(n), x + CW // 2, y + CH // 2, ACCENT if n == 4 else TEXT, 3)
    r.save("screen-quickorder")


def screen_oddone():
    r = R()
    r.rect(0, 0, W, 6, CARD); r.rect(0, 0, W * 0.65, 6, ACCENT)
    r.text("FOUND  4", 10, 21, TEXT, 2, "l")
    TOP, PAD, cols = 40, 10, 4
    base, odd = (90, 140, 200), (90, 180, 200)
    tw, th = (W - 2 * PAD) // cols, (H - TOP - PAD) // cols
    for i in range(cols * cols):
        x, y = PAD + (i % cols) * tw, TOP + (i // cols) * th
        r.rrect(x + 2, y + 2, tw - 4, th - 4, 6, fill=odd if i == 6 else base)
    r.save("screen-oddone")


def screen_dino():
    r = R()
    GND = 200
    r.text("SCORE  12", 10, 13, TEXT, 2, "l")
    r.rect(0, GND, W, 2, CARD_HI)
    for x, h in [(200, 28), (300, 20)]:
        r.rrect(x, GND - h, 16, h, 3, fill=GOOD)
    r.rrect(46, GND - 26, 22, 26, 5, fill=ACCENT)
    r.circle(46 + 16, GND - 26 + 7, 2, BG)
    r.save("screen-dino")


def screen_flood():
    r = R()
    N, CELL = 8, 20
    BX, BY = (W - N * CELL) // 2, 34
    PAL = [(240, 90, 90), (90, 220, 120), (80, 150, 255), (240, 210, 70), (170, 110, 235)]
    r.text("BOARDS  3", 10, 17, TEXT, 2, "l")
    r.text("MOVES 14", W - 10, 17, ACCENT, 2, "r")
    for i in range(N):
        for j in range(N):
            v = 2 if (i < 3 and j < 3) else (i * 3 + j * 5 + i // 2) % 5
            r.rect(BX + j * CELL, BY + i * CELL, CELL - 1, CELL - 1, PAL[v])
    PW, PH, PGAP, PY = 52, 30, 6, 206
    PX0 = (W - (5 * PW + 4 * PGAP)) // 2
    for i in range(5):
        r.rrect(PX0 + i * (PW + PGAP), PY, PW, PH, 6, fill=PAL[i])
    r.save("screen-flood")


def _split(r):
    MID, BG1, BG2 = W // 2, (18, 26, 34), (34, 26, 18)
    r.rect(0, 0, MID, H, BG1); r.rect(MID, 0, W - MID, H, BG2)
    r.rect(MID - 1, 0, 2, H, CARD)
    return MID


def screen_mathduel():
    r = R()
    MID = _split(r)
    r.text_rot("3", 13, 40, ACCENT, 2, 90); r.text_rot("2", W - 13, 40, ACCENT2, 2, -90)
    r.text_rot("7+5=12", MID // 2, H // 2, TEXT, 3, 90)
    r.text_rot("7+5=12", MID + MID // 2, H // 2, TEXT, 3, -90)
    r.save("screen-mathduel")


def screen_territory():
    r = R()
    MID = _split(r)
    COLS, ROWS, CW, CH, GAP, GY = 3, 4, 40, 42, 6, 30
    gw = COLS * CW + (COLS - 1) * GAP
    gx1, gx2 = (MID - gw) // 2, MID + (MID - gw) // 2
    c1, c2 = {0, 1, 2, 3, 4, 6}, {0, 1, 3, 5}
    for i in range(COLS * ROWS):
        x, y = gx1 + (i % COLS) * (CW + GAP), GY + (i // COLS) * (CH + GAP)
        r.rrect(x, y, CW, CH, 8, fill=ACCENT if i in c1 else CARD)
        r.rrect(gx2 + (i % COLS) * (CW + GAP), y, CW, CH, 8, fill=ACCENT2 if i in c2 else CARD)
    r.save("screen-territory")


def screen_tiltcatch():
    r = R()
    r.rect(0, 0, W, 6, CARD); r.rect(0, 0, W * 0.6, 6, ACCENT)
    r.text("SCORE  14", 10, 21, TEXT, 2, "l")
    for x, y, t in [(80, 70, 0), (210, 120, 0), (150, 40, 1)]:
        r.circle(x, y, 9, GOOD if t == 0 else BAD)
        if t == 1:
            r.rect(x - 1, y - 12, 2, 4, WARN)
    BW, BY, bx = 58, 206, 130
    r.rrect(bx, BY, BW, 12, 4, fill=ACCENT)
    r.rect(bx, BY - 5, 4, 5, ACCENT); r.rect(bx + BW - 4, BY - 5, 4, 5, ACCENT)
    r.save("screen-tiltcatch")


def screen_higherlower():
    r = R()
    r.rect(0, 0, W, 6, CARD); r.rect(0, 0, W * 0.7, 6, ACCENT)
    r.text("SCORE  7", 10, 21, TEXT, 2, "l")
    r.text("42", W / 2, 104, TEXT, 7)
    BY, BH, GAP = 176, 52, 12
    BW = (W - 3 * GAP) // 2
    r.rrect(GAP, BY, BW, BH, 10, fill=CARD); r.text("HIGHER", GAP + BW // 2, BY + BH // 2, GOOD, 2)
    r.rrect(2 * GAP + BW, BY, BW, BH, 10, fill=CARD); r.text("LOWER", 2 * GAP + BW + BW // 2, BY + BH // 2, BAD, 2)
    r.save("screen-higherlower")


def screen_gonogo():
    r = R()
    r.rect(0, 0, W, 6, CARD); r.rect(0, 0, W * 0.55, 6, ACCENT)
    r.text("SCORE  9", 10, 21, TEXT, 2, "l")
    r.text("tap GREEN, skip RED", W / 2, 30, TEXT_DIM, 1)
    tx, ty, rr = 180, 142, 30
    r.circle(tx, ty, rr, GOOD); r.circle(tx, ty, rr - 7, BG); r.circle(tx, ty, rr - 13, GOOD)
    r.save("screen-gonogo")


def screen_planeshooter():
    r = R()
    PY, PHW = 210, 13
    r.text("SCORE  18", 10, 13, TEXT, 2, "l")
    for i in range(3):
        r.circle(W - 16 - i * 18, 12, 5, BAD)
    for x, y in [(90, 70), (210, 108), (150, 44)]:
        r.circle(x, y, 13, BAD); r.circle(x, y, 7, WARN)
    for x, y in [(120, 150), (120, 118)]:
        r.rect(x - 1, y - 5, 3, 9, ACCENT)
    r.tri([(120, PY - 16), (120 - PHW, PY + 6), (120 + PHW, PY + 6)], ACCENT)
    r.save("screen-planeshooter")


def screen_memorymatch():
    r = R()
    r.rect(0, 0, W, 6, CARD); r.rect(0, 0, W * 0.6, 6, ACCENT)
    r.text("BOARDS  2", 10, 21, TEXT, 2, "l")
    COLS, CW, CH, GAP = 4, 66, 40, 8
    GX, GY = (W - (COLS * CW + (COLS - 1) * GAP)) // 2, 42
    PAL = [(240, 90, 90), (90, 220, 120), (80, 150, 255), (240, 210, 70),
           (170, 110, 235), (80, 210, 210), (240, 150, 70), (230, 110, 170)]
    up = {3: 2, 9: 2, 6: 0}
    matched = {0, 5}
    for i in range(16):
        if i in matched:
            continue
        x, y = GX + (i % 4) * (CW + GAP), GY + (i // 4) * (CH + GAP)
        if i in up:
            r.rrect(x, y, CW, CH, 8, fill=PAL[up[i]])
        else:
            r.rrect(x, y, CW, CH, 8, fill=CARD); r.text("?", x + CW // 2, y + CH // 2, TEXT_DIM, 3)
    r.save("screen-memorymatch")


def screen_lightsout():
    r = R()
    N, CELL, GAP = 5, 40, 6
    BX, BY = (W - (N * CELL + (N - 1) * GAP)) // 2, 40
    r.text("BOARDS  4", 10, 17, TEXT, 2, "l")
    r.text("TAPS 9", W - 10, 17, ACCENT, 2, "r")
    lit = {(0, 1), (1, 1), (1, 2), (2, 2), (2, 3), (3, 0), (4, 4)}
    for rr in range(N):
        for c in range(N):
            r.rrect(BX + c * (CELL + GAP), BY + rr * (CELL + GAP), CELL, CELL, 8,
                    fill=ACCENT if (rr, c) in lit else CARD)
    r.save("screen-lightsout")


def screen_match3():
    r = R()
    N, CELL, GAP = 6, 30, 2
    BX, BY = (W - N * (CELL + GAP)) // 2, 42
    PAL = [(240, 90, 90), (90, 220, 120), (80, 150, 255), (240, 210, 70), (170, 110, 235)]
    r.text("SCORE  240", 10, 17, TEXT, 2, "l")
    r.text("SWAPS 18", W - 10, 17, ACCENT, 2, "r")
    for rr in range(N):
        for c in range(N):
            v = (rr * 2 + c * 3 + rr // 2) % 5
            r.rrect(BX + c * (CELL + GAP), BY + rr * (CELL + GAP), CELL, CELL, 5, fill=PAL[v])
    r.save("screen-match3")


def screen_oddduel():
    r = R()
    MID = _split(r)
    COLS, TW, TH, GAP, GY = 2, 56, 56, 8, 28
    gw = COLS * TW + (COLS - 1) * GAP
    gx1, gx2 = (MID - gw) // 2, MID + (MID - gw) // 2
    base1, odd1, base2, odd2 = (90, 140, 200), (90, 180, 200), (200, 140, 90), (200, 180, 90)
    for i in range(6):
        x, y = gx1 + (i % COLS) * (TW + GAP), GY + (i // COLS) * (TH + GAP)
        r.rrect(x, y, TW, TH, 8, fill=odd1 if i == 4 else base1)
        r.rrect(gx2 + (i % COLS) * (TW + GAP), y, TW, TH, 8, fill=odd2 if i == 1 else base2)
    r.text_rot("4", 10, H // 2, ACCENT, 2, 90); r.text_rot("5", W - 10, H // 2, ACCENT2, 2, -90)
    r.save("screen-oddduel")


def screen_colorcall():
    r = R()
    MID = _split(r)
    r.text_rot("3", 13, 40, ACCENT, 2, 90); r.text_rot("2", W - 13, 40, ACCENT2, 2, -90)
    green = (90, 220, 120)
    r.text_rot("GREEN", MID // 2, H // 2, green, 3, 90)
    r.text_rot("GREEN", MID + MID // 2, H // 2, green, 3, -90)
    r.save("screen-colorcall")


def screen_duel():
    r = R()
    divX = 190
    r.rect(0, 0, divX, H, ACCENT)
    r.rect(divX, 0, W - divX, H, ACCENT2)
    r.text_rot("P1", 22, H / 2, BG, 2, 90)
    r.text_rot("P2", W - 22, H / 2, BG, 2, -90)
    r.save("screen-duel")


if __name__ == "__main__":
    screen_games()
    screen_settings()
    screen_leaderboard()
    screen_maze()
    screen_speedtap()
    screen_stack()
    screen_tetris()
    screen_breakout()
    screen_climber()
    screen_stroop()
    screen_rhythm()
    screen_stopbar()
    screen_steady()
    screen_quickorder()
    screen_oddone()
    screen_dino()
    screen_flood()
    screen_mathduel()
    screen_territory()
    screen_tiltcatch()
    screen_higherlower()
    screen_gonogo()
    screen_planeshooter()
    screen_memorymatch()
    screen_lightsout()
    screen_match3()
    screen_oddduel()
    screen_colorcall()
    screen_duel()
