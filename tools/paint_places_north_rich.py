"""Richer pictures for Himeji, Nagoya, Morioka, Hakodate, Aomori, Shirakawa-go and Mount Haruna, added to the pages of
paint_places_north.py and paint_places_peaks.py after their own, with the tools of paint_places_rich.py. A picture with the
name of an old one takes its place. The pages keep their size. Every shop and company is invented."""
import math, random
import numpy as np
import paint_places_rich as rich
from paint_places_rich import needles, crown, limb, shrubs, stones, hedge_wall, timber_gable, boards, pane, smaller, shopfront, FIR, OAK, AUTUMN


def setup(g):
    globals().update({k: g[k] for k in ("cell", "windows", "kawara", "mix", "INK", "W", "WARM", "COOL")})


BLOOM = ((66, 34, 66), (176, 96, 138), (238, 164, 192), (255, 230, 238))
FIRE = ((52, 18, 34), (150, 44, 46), (214, 84, 48), (255, 168, 78))
GOLD = ((50, 28, 40), (150, 92, 48), (222, 156, 62), (255, 220, 120))
LARCH = ((44, 26, 40), (136, 82, 52), (204, 138, 64), (250, 204, 114))
SPRUCE = ((14, 24, 48), (28, 52, 74), (50, 86, 100), (120, 156, 150))


def tree(name, tones, seed, w=112, h=128, leaf=2.4, blobs=None, fruit=None, wood=(108, 78, 84)):
    """round tree whose branches show between the heaps of leaves"""
    R = random.Random(seed)
    c = cell(name, w, h, tones[1], 0)
    x = w / 2
    limb(c, [(x + 1, h), (x - 2, h * .76), (x + 2, h * .52)], w * .075, w * .045, wood)
    limb(c, [(x - 2, h * .76), (x - w * .13, h * .60), (x - w * .27, h * .46)], w * .045, w * .025, wood); limb(c, [(x, h * .72), (x + w * .15, h * .58), (x + w * .28, h * .44)], w * .045, w * .025, wood)
    B = blobs or ((.24, .47, .17), (.77, .45, .17), (.51, .49, .17), (.33, .28, .19), (.69, .26, .19), (.50, .17, .16))
    B = [(w * a, h * b, w * r) for a, b, r in B]
    crown(c, B, tones, R, leaf, 30)
    for k in range(fruit[1] if fruit else 0):
        a, b, r = B[k % len(B)]
        t, d = R.random() * 6.283, math.sqrt(R.random()) * r * .9
        px, py = a + d * math.cos(t), b + d * math.sin(t) * .76 + 2
        c.ell(px, py, 3.6, 3.6, INK); c.ell(px, py, 2.8, 2.8, fruit[0]); c.ell(px - .9, py - 1, 1.2, 1, mix(fruit[0], W, .6))
    return c, R


def pine(name="PINE", w=80, h=72):
    """clipped garden pine in cushions"""
    c = cell(name, w, h, OAK[1], 0)
    R, a, b = random.Random(41), w / 80, h / 72
    limb(c, [(38 * a, h), (32 * a, 54 * b), (44 * a, 38 * b), (38 * a, 20 * b)], 6, 3); limb(c, [(34 * a, 52 * b), (16 * a, 44 * b)], 3, 2); limb(c, [(43 * a, 40 * b), (64 * a, 36 * b)], 3, 2)
    crown(c, [(16 * a, 42 * b, 11), (63 * a, 34 * b, 12), (38 * a, 17 * b, 13), (52 * a, 52 * b, 10), (24 * a, 27 * b, 10)], ((16, 24, 46), (30, 66, 66), (58, 104, 84), (128, 164, 104)), R, 2, 16)


def conifer(name, tones, seed, w=56, h=128, tiers=9, droop=.36, gap=0.0, snow=False):
    R = random.Random(seed)
    c = cell(name, w, h, tones[1], 0)
    needles(c, w / 2, h, h - 2, w * .78, tones, R, tiers, droop, gap)
    if snow:  # a load of snow on every bough
        for k in range(tiers):
            t = k / (tiers - 1)
            y, half = h - (h - 2) * (.17 + .80 * t), (w * .39) * (1 - t) ** .78 + 2
            n = max(2, int(6 * (1 - t) + 2))
            for q in range(n):
                s = (q + .5) / n * 2 - 1
                x, r = w / 2 + s * half * .86, half * .30 + 1.2
                c.ell(x, y + abs(s) * half * .34 + 1, r + .6, 2.9, (150, 170, 214)); c.ell(x - .5, y + abs(s) * half * .34, r, 2.3, (242, 247, 255))


def shoji(c, x0, y0, x1, y1, n, lit=(255, 224, 154), low=.2):
    """paper doors with the light on behind them"""
    c.rect(x0 - 1.4, y0 - 1.4, x1 + 1.4, y1 + 1.4, INK)
    w = (x1 - x0) / n
    for k in range(n):
        a, b = x0 + k * w + .6, x0 + (k + 1) * w - .6
        col = lit if k % 3 != 1 else mix(lit, (240, 150, 90), .28)
        c.rect(a, y0, b, y1, col); c.rect(a, y0, b, y0 + (y1 - y0) * .25, mix(col, W, .35)); c.rect(a, y1 - (y1 - y0) * low, b, y1, (120, 82, 74))
        for q in range(1, 3):
            c.rect(a + (b - a) * q / 3 - .35, y0, a + (b - a) * q / 3 + .35, y1 - (y1 - y0) * low, (146, 104, 84))
        for q in range(1, 4):
            c.rect(a, y0 + (y1 - y0) * (1 - low) * q / 4 - .35, b, y0 + (y1 - y0) * (1 - low) * q / 4 + .35, (146, 104, 84))


# ---- Himeji ----------------------------------------------------------------------------------------------
def merchant(name, word, sub, cloth, wall, seed, kura=False):
    """townhouse of the castle town: slits in the plaster above, sign, lattice, curtain at the door"""
    R = random.Random(seed)
    c = cell(name, 128, 72, wall)
    c.grad(0, 0, 128, 9, mix(wall, INK, .5), wall, bands=3)
    if kura:  # storehouse of the sake maker: tiles laid as a net
        c.rect(0, 40, 128, 72, (54, 56, 86))
        for k in range(-5, 18):
            c.line(k * 8, 72, k * 8 + 32, 40, 1.9, (232, 230, 236)); c.line(k * 8 + 32, 72, k * 8, 40, 1.9, (232, 230, 236))
        for x in (14, 92):
            c.rect(x, 11, x + 22, 28, INK); c.rect(x + 1.4, 12.4, x + 20.6, 26.6, (196, 194, 208)); c.rect(x + 5, 14, x + 17, 25.4, WARM)
            for q in range(4):
                c.rect(x + 6.6 + q * 3, 14, x + 7.8 + q * 3, 25.4, (84, 62, 70))
    else:
        for x0 in (8, 74):  # bars moulded in the plaster
            c.rect(x0 - 2, 8, x0 + 48, 25, mix(wall, INK, .35)); c.rect(x0, 9.6, x0 + 46, 23.6, (255, 208, 118) if x0 == 8 else (86, 74, 96))
            for k in range(12):
                c.rect(x0 + 1 + k * 3.9, 9.6, x0 + 3 + k * 3.9, 23.6, wall)
        c.rect(0, 36, 128, 72, (86, 60, 62)); boards(c, 0, 62, 128, 72, (96, 70, 70), 5, seed)
        for x0, x1 in ((4, 38), (90, 124)):
            c.rect(x0 - 1.4, 47, x1 + 1.4, 63, INK); c.rect(x0, 48.4, x1, 62, (255, 212, 128)); c.rect(x0, 48.4, x1, 52, (255, 240, 196))
            for k in range(9):
                c.rect(x0 + k * 4, 48.4, x0 + k * 4 + 1.4, 62, (90, 60, 60))
    c.rect(0, 29, 128, 36, (72, 78, 108))
    for k in range(22):
        c.rect(k * 6, 29, k * 6 + 1.4, 36, (42, 44, 74))
    c.rect(25, 34.6, 103, 47, INK); c.rect(26.4, 36, 101.6, 45.6, (124, 86, 64)); c.rect(26.4, 36, 101.6, 37.2, (176, 134, 96)); c.text(word, 64, 41, 8, (255, 240, 204), fit=70, bold=.014)
    c.rect(41, 48, 87, 71, INK); c.rect(42.4, 49.4, 85.6, 71, (255, 226, 158)); c.rect(42.4, 49.4, 85.6, 58.6, cloth); c.text(sub, 64, 54, 6.6, W, fit=40, bold=.014)
    for x in (53, 64, 75):
        c.rect(x - .5, 56, x + .5, 58.6, INK)
    c.ell(58, 64, 3.2, 5, (196, 122, 92)); c.rect(0, 70.4, 128, 72, (126, 122, 138))


def himeji(old):
    old()
    R = random.Random(401)
    tree("SAKURA", BLOOM, 403, 112, 116, 2.0, wood=(96, 66, 80))
    c = cell("WEEP", 88, 112, BLOOM[1], 0)  # weeping cherry: long threads of flowers
    limb(c, [(44, 112), (42, 72), (48, 36), (44, 20)], 8, 4, (96, 66, 80)); limb(c, [(43, 66), (24, 34), (16, 26)], 4, 2, (96, 66, 80)); limb(c, [(47, 50), (66, 28), (74, 26)], 4, 2, (96, 66, 80))
    crown(c, [(26, 24, 14), (62, 22, 15), (44, 16, 14)], BLOOM, R, 2, 16)
    for k in range(46):
        x = 4 + k * 1.78
        l = (72 - abs(x - 44) * .55) * R.uniform(.62, 1)
        y0 = 16 + abs(x - 44) * .28
        c.line(x, y0, x + (x - 44) * .06, y0 + l, 3.6, BLOOM[0], .9, 2.2); c.line(x, y0, x + (x - 44) * .06, y0 + l, 2, R.choice((BLOOM[1], BLOOM[2], BLOOM[2])), 1, 1)
        for q in range(8):
            c.ell(x + R.uniform(-1.4, 1.4), y0 + l * q / 8, 1.5, 1.1, BLOOM[3] if R.random() < .5 else BLOOM[2])
    pine()
    timber_gable("GABLE", (240, 238, 234), (110, 96, 106), True, 80, 40)
    merchant("SHOP", "白鷺まんじゅう", "お土産", (52, 74, 140), (240, 238, 234), 5); merchant("SHOP2", "播磨屋 穴子めし", "あなご", (168, 48, 56), (222, 206, 184), 6); merchant("SHOP3", "姫路の酒 白鳥蔵", "地酒", (46, 104, 90), (244, 242, 240), 7, True)
    shrubs("SHRUB", 21, OAK, ((250, 190, 212), (255, 240, 246), (236, 120, 160)), .3)
    c = cell("GWALL", 128, 32, (240, 236, 228))  # earthen wall of the samurai gardens, five lines, tiles on top
    c.rect(0, 0, 128, 8, (84, 90, 118)); c.rect(0, 0, 128, 2, (52, 56, 86)); c.rect(0, 8, 128, 10.4, (52, 48, 74))
    for k in range(26):
        c.rect(k * 5, 2, k * 5 + 1.4, 8, (54, 58, 88)); c.ell(k * 5 + 3.2, 7.6, 1.4, 1.4, (148, 154, 176))
    for y in (13, 17, 21):
        c.rect(0, y, 128, y + 1, (206, 198, 190))
    stones(c, 0, 25, 128, 32, (150, 146, 156), R, 6)
    c = cell("PAGODA", 96, 40, (150, 62, 54))  # one floor of the pagoda
    c.rect(0, 0, 96, 6, (66, 44, 54)); c.rect(0, 6, 96, 9, (236, 226, 210)); c.rect(0, 33, 96, 36, (206, 84, 64)); c.rect(0, 36, 96, 40, (92, 44, 50))
    for x in (0, 30, 62, 92):
        c.rect(x, 6, x + 4, 40, (190, 74, 58)); c.rect(x, 6, x + 1.2, 40, (232, 124, 90))
    for x in (6, 68):
        c.rect(x + 1, 12, x + 21, 31, INK)
        for q in range(6):
            c.rect(x + 2.4 + q * 3.1, 13, x + 4.3 + q * 3.1, 30, (62, 126, 104))
    c.rect(36, 11, 60, 33, INK); c.rect(37.4, 12.4, 58.6, 33, (255, 206, 118)); c.rect(47, 12.4, 49, 33, (120, 56, 52)); c.rect(37.4, 12.4, 58.6, 17, (255, 238, 186))
    for k in range(12):
        c.rect(k * 8 + 2, 2, k * 8 + 5, 6, (120, 80, 74))
    c = cell("PAPER", 112, 36, (206, 194, 180))  # tea house over the pond
    c.rect(0, 0, 112, 36, (92, 64, 66)); shoji(c, 5, 6, 107, 30, 9); c.rect(0, 0, 112, 3, (62, 42, 52)); c.rect(0, 32, 112, 36, (132, 96, 86))
    c = cell("CASTLETOWN", 256, 44, (60, 66, 104), 0)  # roofs of the castle town behind the houses
    for row in range(3):
        base, x = 44 - (2 - row) * 9, -8
        while x < 256:
            w, h = R.uniform(18, 32), R.uniform(9, 14)
            wall, tile = mix((206, 200, 214), (54, 60, 110), .55 - .1 * row), mix((82, 92, 128), INK, .28 - .08 * row)
            for dx in (0, 256):
                c.rect(x + dx, base - h, x + dx + w, 44, wall); c.poly([(x + dx - 3, base - h + 1), (x + dx + 3, base - h - 7), (x + dx + w - 3, base - h - 7), (x + dx + w + 3, base - h + 1)], tile); c.rect(x + dx + 2, base - h - 8, x + dx + w - 2, base - h - 6.6, mix(tile, W, .25))
                for q in range(int(w // 7)):
                    if (q * 7 + int(x) + row) % 3: c.rect(x + dx + 3 + q * 7, base - h + 3, x + dx + 7 + q * 7, base - h + 7, WARM)
            x += w + R.uniform(0, 3)
    for name, up in (("FLY", True), ("FLY2", False)):  # white herons on the wing, beat up and beat down
        c = cell(name, 56, 40, (250, 250, 252), 0)
        for g, col in ((1.5, INK), (0, (250, 250, 254))):
            c.poly([(16 - g, 22), (28, 18 - g), (38 + g, 20), (40, 23 + g), (26, 26 + g)], col); c.line(37, 21, 44, 18, 2.4 + 2 * g, col, 1, 2 + 2 * g); c.line(20, 23, 2, 26, 1.4 + g, col if g else (70, 70, 96))
            if up:
                c.poly([(23 - g, 21), (14 - g, 2 - g), (24, 6), (36 + g, 20)], col); c.poly([(27, 20), (30 - g, 5), (38, 10), (37 + g, 21)], col if g else (206, 214, 236))
            else:
                c.poly([(22 - g, 22), (12 - g, 38 + g), (24, 34), (35 + g, 23)], col); c.poly([(27, 23), (29, 35 + g), (37 + g, 28), (37 + g, 22)], col if g else (206, 214, 236))
        c.poly([(44, 16.8), (54, 18.6), (44, 19.6)], (250, 180, 60))
    smaller(TREES=(208, 66), LAWN=(96, 96), STREET=(96, 96), MOAT=(104, 104), STONE=(96, 72), GATE=(72, 48), CHIDORI=(72, 36), ROOF2=(72, 48), HERON=(56, 56), LANTERN=(28, 42), KEEP=(112, 42), WALL=(208, 58), CASTLETOWN=(208, 36), SHOP=(112, 63), SHOP2=(112, 63), SHOP3=(112, 63), GWALL=(104, 26))


# ---- Nagoya ----------------------------------------------------------------------------------------------
def nagoya(old):
    old()
    R = random.Random(411)
    c, _ = tree("TREE", ((16, 24, 46), (34, 66, 70), (64, 106, 88), (132, 170, 110)), 413, 88, 96, 2.0)
    for k in range(70):  # wound with small lights
        a, d = R.random() * 6.283, math.sqrt(R.random()) * 36
        x, y = 44 + d * math.cos(a), 32 + d * math.sin(a) * .74
        c.ell(x, y, 1.8, 1.8, (255, 214, 120), .5); c.ell(x, y, 1, 1, (255, 250, 220))
    timber_gable("GABLE", (190, 184, 200), (92, 88, 116), True, 56, 28); shrubs("SHRUB", 23, OAK, ((240, 90, 100), (255, 206, 90), (250, 246, 240)), 0)
    c = cell("ARCADE", 128, 96, (226, 60, 56), 0)  # mouth of the covered shopping street, seen right down to its end
    c.ell(64, 50, 62, 46, INK); c.rect(2, 50, 126, 96, INK); c.ell(64, 50, 60, 44, (222, 52, 52)); c.rect(4, 50, 124, 96, (222, 52, 52)); c.ell(64, 54, 50, 34, (255, 226, 130)); c.rect(14, 54, 114, 96, (255, 226, 130))
    for k in range(6):  # ribs of the glass vault going away
        q = .92 - k * .135
        c.ell(64, 58, 50 * q + 1.4, 34 * q + 1.4, (120, 140, 190)); c.ell(64, 58, 50 * q, 34 * q, mix((214, 234, 250), (255, 240, 200), k / 6))
        c.rect(64 - 50 * q, 58, 64 + 50 * q, 96, mix((214, 234, 250), (255, 240, 200), k / 6))
        for s in (-1, 1):  # shops on both sides
            a, b = 64 + s * 50 * q, 64 + s * 50 * (q - .1)
            c.rect(min(a, b), 58, max(a, b), 60 + 34 * q, R.choice(((200, 70, 66), (70, 110, 170), (236, 170, 70), (90, 140, 100), (190, 90, 130)))); c.rect(min(a, b), 66, max(a, b), 58 + 30 * q, (255, 236, 176))
    c.poly([(14, 96), (58, 66), (70, 66), (114, 96)], (196, 180, 176)); c.poly([(54, 96), (62, 66), (66, 66), (74, 96)], (226, 212, 200))
    for k in range(9):  # people
        x, h = R.uniform(34, 94), R.uniform(9, 15)
        c.rect(x - 2, 92 - h, x + 2, 93, R.choice(((60, 60, 90), (190, 60, 70), (60, 110, 150), (240, 236, 226)))); c.ell(x, 91 - h, 2, 2.2, (120, 80, 80))
    c.rect(22, 10, 106, 27, INK); c.rect(23.4, 11.4, 104.6, 25.6, (255, 246, 220)); c.text("招き猫商店街", 64, 18.8, 11.5, (200, 34, 44), fit=76, bold=.024)
    c = cell("ROW", 256, 64)  # shops under the arcade
    for k, a in enumerate((((214, 196, 186), (206, 46, 52), "たい焼 金太", ("warm", "dark")), ((150, 160, 190), (60, 60, 120), "古着 レトロ", ("tv", "cool")), ((226, 208, 176), (226, 140, 40), "ういろう本舗", ("dark", "warm")), ((186, 170, 190), (150, 50, 120), "ゲーム 銀河", ("cool", "tv")))):
        shopfront(c, k * 64, 64, 64, a[0], a[1], a[2], R, True, a[3])
    c = cell("CAT", 72, 88, W, 0)  # giant lucky cat
    for g, col in ((1.8, INK), (0, (252, 250, 246))):
        c.ell(36, 62, 25 + g, 25 + g, col); c.ell(36, 32, 23 + g, 19 + g, col)
        for s in (-1, 1):
            c.poly([(36 + s * 9, 17 - g), (36 + s * (20 + g), 5 - g), (36 + s * (23 + g), 26)], col)
        c.line(58, 58, 63, 22, 11 + 2 * g, col, 1, 12 + 2 * g); c.ell(63, 17, 7.6 + g, 7.6 + g, col); c.ell(22, 84, 9 + g, 5 + g, col); c.ell(50, 84, 9 + g, 5 + g, col); c.line(16, 54, 24, 70, 9 + 2 * g, col)
    for s in (-1, 1):
        c.poly([(36 + s * 12, 16), (36 + s * 18.6, 9), (36 + s * 20, 22)], (240, 120, 120)); c.ell(36 + s * 9.5, 31, 3.4, 4.2, INK); c.ell(36 + s * 9.5 - 1, 29.6, 1.1, 1.3, W); c.ell(36 + s * 16, 38, 3.4, 2, (250, 170, 170))
        for q in (-2, 1.4):
            c.line(36 + s * 15, 35 + q, 36 + s * 25, 34 + q * 2.2, .8, INK)
    c.ell(36, 36.4, 2, 1.4, (226, 80, 90)); c.line(32.4, 40, 36, 38, 1.1, INK); c.line(39.6, 40, 36, 38, 1.1, INK)
    c.rect(18, 48, 54, 53.4, (214, 40, 48)); c.ell(36, 55, 4.6, 4.6, INK); c.ell(36, 55, 3.6, 3.6, (255, 206, 70)); c.ell(37, 71, 11, 13.6, INK); c.ell(37, 71, 9.8, 12.4, (255, 206, 70)); c.text("千万両", 37, 71, 8, (150, 80, 20), fit=16, bold=.03)
    c.ell(20, 24, 7, 5, (240, 160, 70)); c.ell(50, 20, 5, 4, (70, 60, 76))
    c = cell("GLASS", 96, 128, (54, 92, 140))  # glass tower with its lifts
    c.grad(0, 0, 96, 128, (44, 66, 118), (86, 128, 170), bands=8)
    for r in range(16):
        c.rect(0, r * 8, 96, r * 8 + 1.2, (150, 186, 216))
        for k in range(12):
            if R.random() < .34: c.rect(k * 8 + 1, r * 8 + 1.6, k * 8 + 7.4, r * 8 + 7.6, R.choice((WARM, COOL, (255, 240, 200))), .92)
    for k in range(13):
        c.rect(k * 8, 0, k * 8 + .8, 128, (112, 150, 190))
    c.rect(44, 0, 52, 128, (30, 40, 80)); c.rect(45.4, 34, 50.6, 44, (255, 244, 200)); c.rect(45.4, 90, 50.6, 100, (255, 244, 200)); c.poly([(0, 84), (40, 0), (54, 0), (0, 112)], W, .10)
    c = cell("BLIMP", 128, 48, (230, 234, 246), 0)  # airship of the works, its side one great screen
    c.ell(62, 24, 61, 22.6, INK); c.ell(62, 24, 59.6, 21.2, (112, 126, 180)); c.ell(62, 21, 57, 17, (214, 222, 244)); c.ell(58, 14, 42, 7, W, .8); c.rect(22, 13, 102, 34, INK); c.rect(23.4, 14.4, 100.6, 32.6, (22, 26, 74)); c.text("GOOD NIGHT", 62, 20.4, 8.4, (255, 226, 120), fit=70, bold=.02); c.text("NAGOYA", 62, 28.4, 6.6, (120, 230, 255), fit=54, bold=.02)
    for y in (3, 34):
        c.poly([(104, 24), (112, y), (127, y), (124, y + 9), (118, 24)], INK); c.poly([(107, 23), (113, y + 1.4), (125.4, y + 1.4), (122.6, y + 8.4), (116, 23)], (222, 60, 62))
    c = cell("FOOD2", 96, 128, (56, 52, 80))  # tall narrow house of bars
    for r, (s, bg, fg) in enumerate((("BAR さくら", (170, 40, 100), (255, 232, 240)), ("カラオケ 星", (60, 50, 150), (255, 240, 130)), ("焼鳥 名古屋っ子", (206, 90, 34), (255, 246, 220)), ("ひつまぶし", (28, 90, 74), (255, 236, 170)))):
        y = r * 32
        c.rect(3, y + 2, 93, y + 15, INK); c.rect(4.4, y + 3.4, 91.6, y + 13.6, bg); c.text(s, 48, y + 8.7, 8.8, fg, fit=82, bold=.016)
        for k in range(3):
            pane(c, 7 + k * 29, y + 19, 30 + k * 29, y + 28, ("warm", "blind", "cool", "tv")[(r + k * 2) % 4], R)
    smaller(CITY=(216, 80), LOT=(96, 96), AVENUE=(104, 104), OFFICE=(104, 130), V_MISO=(28, 100), V_EBI=(28, 100), LATTICE=(56, 112), SCALES=(56, 56), WORKS=(112, 56), DECK=(96, 24), ROOF=(64, 42), NEWCARS=(232, 36), FOOD=(112, 112), NEON=(112, 35), ROW=(232, 58), ARCADE=(112, 84), CAT=(64, 78), GLASS=(80, 108), FOOD2=(84, 112), BLIMP=(112, 42))


# ---- Morioka ---------------------------------------------------------------------------------------------
def morioka(old):
    old()
    R = random.Random(421)
    APPLES = ((18, 30, 44), (44, 78, 66), (84, 124, 76), (156, 182, 98))
    tree("APPLE", APPLES, 423, 112, 104, 2.0, ((.20, .50, .16), (.80, .48, .16), (.50, .52, .17), (.34, .30, .18), (.67, .29, .18), (.50, .19, .14)), ((214, 36, 46), 58))
    conifer("LARCH", LARCH, 424, 56, 128, 10, .30); conifer("LARCH2", ((40, 24, 44), (118, 66, 54), (182, 112, 60), (232, 176, 96)), 425, 48, 128, 9, .44, .10)
    shrubs("SHRUB", 25, ((40, 30, 44), (104, 92, 66), (156, 136, 82), (222, 200, 132)), ((206, 214, 236), (240, 236, 226)), .9)
    timber_gable("GABLE", (206, 192, 176), (92, 66, 66), True, 80, 40)
    c = cell("CRAFTS", 256, 72)  # street of the old town: iron, dyed cloth, noodles, sweets
    for k, a in enumerate((((196, 178, 160), (54, 52, 74), "鉄器 釜源", ("warm", "dark")), ((224, 214, 200), (44, 74, 134), "紺屋 草紫堂", ("dark", "blind")), ((174, 158, 160), (186, 56, 46), "じゃじゃ麺", ("cool", "warm")), ((214, 198, 172), (150, 98, 50), "南部せんべい", ("blind", "warm")))):
        shopfront(c, k * 64, 64, 72, a[0], a[1], a[2], R, True, a[3])
    c = cell("BARN", 96, 72, (164, 62, 54))  # great red barn of the ranch
    boards(c, 0, 0, 96, 72, (160, 60, 54), 5, 3)
    c.rect(0, 0, 96, 3, (238, 232, 226)); c.rect(26, 26, 70, 72, INK); c.rect(27.4, 27.4, 68.6, 72, (250, 196, 104)); c.rect(27.4, 27.4, 68.6, 36, (255, 226, 150)); c.rect(27.4, 60, 68.6, 72, (190, 128, 74))
    for x in (30, 48, 60):  # a cow looks out
        c.ell(x + 3, 62, 6, 4.6, (226, 180, 92))
    c.ell(50, 50, 9, 6, INK); c.ell(50, 50, 8, 5, W); c.ell(47, 49, 3, 3, (50, 44, 60)); c.ell(41, 47, 4, 3.4, INK); c.ell(41, 47, 3.2, 2.6, W); c.rect(45, 53, 47, 60, INK); c.rect(53, 53, 55, 60, INK)
    for s in (0, 1):
        x = 4 if s == 0 else 73
        c.rect(x, 26, x + 19, 72, (238, 232, 226)); c.rect(x + 1.8, 28, x + 17.2, 72, (176, 70, 58)); c.line(x + 2, 29, x + 17, 71, 2, (238, 232, 226)); c.line(x + 17, 29, x + 2, 71, 2, (238, 232, 226))
    c.rect(38, 6, 58, 20, INK); c.rect(39.4, 7.4, 56.6, 18.6, WARM); c.rect(47.2, 7.4, 48.8, 18.6, (238, 232, 226))
    c = cell("LOCO", 104, 56, (40, 44, 84), 0)  # the night train of the stars: an old engine
    for g, col in ((1.6, INK), (0, (44, 52, 100))):
        c.rect(30 - g, 20 - g, 96 + g, 40 + g, col); c.rect(6 - g, 8 - g, 32 + g, 44 + g, col); c.poly([(84 - g, 20), (82 - g, 5 - g), (94 + g, 5 - g), (92 + g, 20)], col); c.ell(62, 19, 6 + g, 5 + g, col); c.poly([(94, 40), (104, 50 + g), (92, 50 + g)], col)
    c.rect(4, 6, 34, 10, (70, 84, 146)); c.rect(10, 14, 27, 27, INK); c.rect(11.2, 15.2, 25.8, 25.8, (255, 226, 140)); c.rect(32, 22, 95, 25, (110, 130, 200)); c.rect(32, 34, 96, 36, (255, 206, 100))
    for x in (16, 38, 54, 70):
        c.ell(x, 46, 8, 8, INK); c.ell(x, 46, 6.2, 6.2, (222, 70, 70)); c.ell(x, 46, 4.4, 4.4, (54, 58, 100)); c.ell(x, 46, 1.6, 1.6, (255, 226, 140))
    c.line(38, 48, 70, 48, 2.2, (214, 220, 240)); c.ell(86, 48, 5, 5, INK); c.ell(86, 48, 3.4, 3.4, (54, 58, 100)); c.ell(98, 28, 4.6, 5.4, INK); c.ell(98, 28, 3.6, 4.4, (255, 252, 220))
    c = cell("CARRIAGE", 104, 40, (44, 52, 100), 0)
    c.rect(1, 3, 103, 34, INK); c.rect(2.4, 4.4, 101.6, 32.6, (48, 58, 110)); c.rect(2.4, 4.4, 101.6, 8, (84, 98, 164)); c.rect(2.4, 24.4, 101.6, 26, (255, 206, 100))
    for k in range(7):
        c.rect(6 + k * 13.6, 11, 16 + k * 13.6, 22, INK); c.rect(7 + k * 13.6, 12, 15 + k * 13.6, 21, (255, 232, 156)); c.rect(7 + k * 13.6, 12, 15 + k * 13.6, 14.6, W)
        if k in (1, 4, 5): c.ell(11 + k * 13.6, 18.4, 2.2, 2.6, (110, 70, 80))
    for x in (16, 28, 76, 88):
        c.ell(x, 35, 4.6, 4.6, INK); c.ell(x, 35, 3, 3, (110, 124, 180))
    c = cell("STONES", 96, 64, (120, 118, 134)); stones(c, 0, 0, 96, 64, (142, 138, 150), R, 11)  # what is left of the castle
    smaller(TREES=(208, 66), ORCHARD=(104, 104), MEADOW=(104, 104), BANK=(112, 84), HORSE=(80, 80), STALL=(112, 56), THATCH=(72, 48), ROOF=(72, 48), IRON=(72, 48), TETSUBIN=(96, 30), CRAFTS=(232, 66), BARN=(88, 66), LOCO=(92, 50), CARRIAGE=(92, 36), STONES=(72, 48), APPLE=(104, 97))


# ---- Hakodate --------------------------------------------------------------------------------------------
def western(name, wall, trim, R, sign=None):
    """painted wooden house of the open port: Japanese below, Western above, as they build them there"""
    c = cell(name, 128, 76, wall)
    boards(c, 0, 0, 128, 40, wall, 3.6, 4, False); c.grad(0, 0, 128, 6, mix(wall, INK, .5), wall, bands=3)
    c.rect(0, 35, 128, 40, trim); c.rect(0, 40, 128, 43, mix(wall, INK, .5)); c.rect(0, 43, 128, 76, (112, 80, 76)); boards(c, 0, 66, 128, 76, (96, 70, 72), 5, 6)
    for k in range(4):
        x = 10 + k * 29
        c.poly([(x - 3, 10), (x + 9, 4.6), (x + 21, 10)], trim); c.rect(x - 2, 9.6, x + 20, 33, trim); pane(c, x + 2, 12, x + 16, 29.6, ("warm", "cool", "warm", "dark")[(k + len(name)) % 4], R); c.rect(x + 1, 20, x + 17, 21.4, trim)
    for x in (0, 124.4):
        c.rect(x, 0, x + 3.6, 40, trim)
    if sign:
        c.rect(10, 45, 118, 73, INK); c.rect(11.4, 46.4, 116.6, 73, (255, 222, 150)); c.rect(11.4, 46.4, 116.6, 55, sign[1]); c.text(sign[0], 64, 51, 6.8, W, fit=92, bold=.014)
        for k in range(17):
            c.rect(14 + k * 6, 66 - R.uniform(2, 6), 18.6 + k * 6, 70, R.choice(((196, 80, 70), (80, 134, 92), (90, 104, 156), (226, 152, 70), (240, 236, 220))))
        for x in (10, 45, 82, 117):
            c.rect(x, 46, x + 1.6, 73, (70, 50, 60))
    else:
        shoji(c, 8, 47, 46, 64, 4); c.rect(56, 45, 74, 74, INK); c.rect(57.4, 46.4, 72.6, 74, (148, 104, 84)); c.rect(59, 49, 71, 62, (255, 224, 156)); c.rect(64.4, 49, 65.6, 62, (92, 62, 60)); pane(c, 84, 48, 116, 62, "blind", R)


def hakodate(old):
    old()
    import paint
    del paint.CELLS["HOUSE"]
    R = random.Random(431)
    western("HOUSE1", (222, 172, 152), (250, 246, 240), R); western("HOUSE2", (120, 166, 176), (252, 240, 214), R, ("港の喫茶 かもめ", (44, 96, 110))); western("HOUSE3", (236, 212, 146), (120, 74, 66), R, ("五稜 キャンデー", (186, 60, 66)))
    timber_gable("GABLE", (232, 220, 206), (134, 100, 98), True, 72, 36)
    tree("ROWAN", FIRE, 433, 80, 88, 1.8, fruit=((236, 60, 50), 26)); conifer("SPRUCE", SPRUCE, 434, 48, 112, 9, .4)
    shrubs("SHRUB", 27, ((22, 24, 52), (58, 66, 104), (108, 104, 160), (196, 176, 232)), ((214, 176, 250), (240, 226, 255)), .7)  # lavender
    c = cell("DRYING", 128, 48, (240, 230, 214), 0)  # squid hung out to dry
    for x in (4, 64, 124):
        c.rect(x - 1.8, 0, x + 1.8, 48, INK); c.rect(x - .8, 0, x + .8, 48, (140, 104, 92))
    for y in (5, 26):
        c.rect(0, y, 128, y + 1.6, INK)
        for k in range(15):
            x = 8 + k * 8.2 + (k > 6) * 2
            for g, col in ((1, INK), (0, R.choice(((250, 236, 220), (244, 214, 196), (255, 244, 230))))):
                c.poly([(x, y - g), (x + 3.4 + g, y + 4), (x + 2.6 + g, y + 12), (x - 2.6 - g, y + 12), (x - 3.4 - g, y + 4)], col)
                for d in (-2, 0, 2):
                    c.line(x + d, y + 11, x + d * 1.3, y + 17, 1 + 1.4 * g, col)
    c = cell("CABIN", 56, 48, (240, 240, 246), 0)  # cable car of the mountain, full of people
    c.rect(3, 10, 53, 46, INK); c.rect(4.4, 11.4, 51.6, 44.6, (226, 64, 58)); c.rect(4.4, 11.4, 51.6, 14, (250, 244, 236)); c.rect(4.4, 33, 51.6, 36, (250, 244, 236)); c.rect(7, 16, 49, 31, INK); c.rect(8, 17, 48, 30, (255, 236, 170)); c.rect(8, 17, 48, 20, W)
    for k in range(5):
        c.ell(12 + k * 8, 25, 2.4, 2.8, (110, 76, 86)); c.rect(9 + k * 8, 27.4, 15 + k * 8, 30, R.choice(((70, 90, 150), (190, 70, 80), (80, 130, 110))))
    c.rect(20.6, 16, 21.6, 31, INK); c.rect(34.6, 16, 35.6, 31, INK); c.rect(27, 0, 29, 11, INK); c.rect(18, 0, 38, 3, INK); c.text("函館山", 28, 40.4, 5.6, W, fit=30, bold=.02)
    c = cell("PIER", 96, 32, (120, 92, 88)); boards(c, 0, 0, 96, 32, (128, 98, 92), 6, 7)
    smaller(SLOPE=(232, 72), QUAY=(104, 104), HARBOUR=(112, 112), ROOF2=(72, 48), ROOF=(72, 48), BULBS=(112, 28), CHURCH=(88, 88), HALL=(112, 63), SQUID=(56, 84), HOUSE1=(112, 66), HOUSE2=(112, 66), HOUSE3=(112, 66), DRYING=(112, 42), TRAM=(112, 42), PIER=(64, 22), BRICKSIDE=(112, 42))


# ---- Aomori ----------------------------------------------------------------------------------------------
def aomori(old):
    old()
    R = random.Random(441)
    c = cell("BOOTHS", 256, 64, (90, 70, 86))  # stalls of the night market
    for k, (s, a, b) in enumerate((("たこ焼き", (222, 52, 50), (250, 244, 232)), ("金魚すくい", (44, 110, 180), (250, 244, 232)), ("りんご飴", (206, 40, 70), (255, 214, 110)), ("焼きそば", (46, 130, 90), (250, 244, 232)))):
        x = k * 64
        c.rect(x, 0, x + 64, 64, (70, 52, 70)); c.rect(x + 3, 22, x + 61, 44, (255, 232, 166)); c.rect(x + 3, 22, x + 61, 28, (255, 248, 216))
        for q in range(8):
            c.poly([(x + q * 8, 0), (x + q * 8 + 8, 0), (x + q * 8 + 8, 20), (x + q * 8 + 4, 23), (x + q * 8, 20)], a if q & 1 else b)
        c.rect(x + 7, 4, x + 57, 16.6, INK); c.rect(x + 8.2, 5.2, x + 55.8, 15.4, W); c.text(s, x + 32, 10.6, 9.6, a, fit=45, bold=.024)
        c.ell(x + 32, 35, 4.2, 4.6, (250, 214, 188)); c.ell(x + 32, 32.4, 4.6, 2.8, (240, 240, 246)); c.rect(x + 26, 39, x + 38, 45, (60, 80, 150))
        for q in range(9):
            y = 43.6 - (q % 2)
            c.ell(x + 7 + q * 6.2, y, 2.7, 2.4, INK); c.ell(x + 7 + q * 6.2, y, 2, 1.8, ((206, 130, 60), (250, 110, 70), (220, 30, 50), (190, 120, 60))[k])
        c.rect(x + 1, 46, x + 63, 62, a); c.rect(x + 1, 46, x + 63, 48, W); c.rect(x + 1, 58, x + 63, 60, b); c.text("祭", x + 32, 53, 8, W, bold=.03); c.rect(x, 0, x + 1.4, 64, INK)
    c = cell("SHOP3", 128, 80, (150, 152, 178))  # record shop and noodles under the flats
    for k in range(4):
        pane(c, 9 + k * 30, 7, 30 + k * 30, 24, ("tv", "warm", "dark", "blind")[k], R)
    c.rect(4, 31, 62, 46, INK); c.rect(5.4, 32.4, 60.6, 44.6, (40, 40, 60)); c.text("味噌ラーメン", 33, 38.8, 8, (255, 206, 90), fit=50, bold=.02); c.rect(66, 31, 124, 46, INK); c.rect(67.4, 32.4, 122.6, 44.6, (232, 90, 130)); c.text("レコード 海峡", 95, 38.8, 8, W, fit=50, bold=.02)
    c.rect(4, 49, 62, 78, (255, 214, 130)); c.rect(66, 49, 124, 78, (214, 236, 246)); c.rect(4, 49, 62, 58, (206, 44, 44))
    c.text("らーめん", 33, 53.6, 7, W, fit=46, bold=.02)
    for k in range(9):
        c.rect(69 + k * 6, 62 - (k % 3) * 3, 74 + k * 6, 72, R.choice(((206, 60, 70), (70, 90, 170), (240, 190, 80), (60, 130, 120), (90, 60, 110))))
    c.rect(4, 74, 124, 78, (96, 74, 88)); c.rect(0, 78, 128, 80, (110, 108, 126)); c.rect(62, 28, 66, 80, (84, 82, 108))
    timber_gable("GABLE", (200, 184, 170), (92, 68, 70), True, 72, 36)
    conifer("HIBA", FIR, 443, 56, 128, 10, .36); tree("OAKS", OAK, 444, 88, 96, 1.9)
    shrubs("SHRUB", 29, OAK, ((150, 170, 250), (206, 170, 250), (240, 236, 255)), .3)
    c = cell("REED", 80, 48, (150, 122, 92))  # roofs of the ancient village
    c.grad(0, 0, 80, 48, (172, 142, 102), (104, 82, 76), bands=5)
    for k in range(300):
        x, y = R.random() * 80, R.random() * 48
        c.line(x, y - 4, x + R.uniform(-1, 1), y + 4, 1.2, R.choice(((192, 162, 116), (100, 78, 74), (152, 124, 94), (84, 66, 70))), .8, .5)
    for y in (12, 26, 40):
        c.rect(0, y, 80, y + 1.6, (86, 62, 62))
    c = cell("DOOR", 40, 40, (120, 90, 78)); boards(c, 0, 0, 40, 40, (120, 92, 80), 5, 9); c.poly([(10, 40), (12, 10), (28, 10), (30, 40)], INK); c.poly([(11.6, 40), (13.4, 11.6), (26.6, 11.6), (28.4, 40)], (255, 170, 80)); c.ell(20, 34, 6, 8, (255, 230, 140))
    c = cell("DANCER", 48, 56, W, 0)  # one dancer in mid-leap
    for g in (1.4, 0):
        q = lambda col: INK if g else col
        c.poly([(15 - g, 20), (33 + g, 20), (37 + g, 42 + g), (11 - g, 42 + g)], q((250, 246, 240))); c.line(17, 40, 9, 53, 4 + 2 * g, q((255, 220, 196))); c.line(31, 40, 40, 49, 4 + 2 * g, q((255, 220, 196)))
        c.line(16, 23, 5, 10, 6 + 2 * g, q((250, 246, 240)), 1, 5 + 2 * g); c.line(32, 23, 43, 12, 6 + 2 * g, q((250, 246, 240)), 1, 5 + 2 * g); c.ell(24, 14, 6.4 + g, 7 + g, q((255, 220, 196)))
    c.rect(13, 29, 35, 34, (230, 60, 90)); c.line(30, 21, 14, 31, 3, (240, 90, 120)); c.poly([(12, 36), (36, 36), (37, 42), (11, 42)], (60, 120, 210)); c.ell(24, 8, 12, 4.4, INK); c.ell(24, 7.4, 10.8, 3.4, (255, 214, 90))
    for d, col in ((-7, (255, 90, 130)), (-2, (90, 190, 240)), (3, (250, 240, 110)), (8, (255, 130, 90))):
        c.ell(24 + d, 4, 3, 3, INK); c.ell(24 + d, 4, 2.2, 2.2, col)
    c.ell(21.6, 14, .9, 1.1, INK); c.ell(26.4, 14, .9, 1.1, INK); c.ell(24, 17.6, 1.6, 1.1, (200, 50, 70)); c.ell(9, 54, 3.4, 1.6, INK); c.ell(41, 50, 3.4, 1.6, INK)
    smaller(HERO=(160, 107), DEMON=(160, 107), CITY=(216, 61), STREET=(104, 104), DELTA=(104, 104), BAY=(112, 112), SHOP=(112, 70), SHOP2=(112, 70), SHOP3=(112, 70), FLOAT=(160, 27), HULL=(112, 35), ROOF=(64, 42), BOOTHS=(224, 56), DANCERS=(112, 35), LAMPS=(112, 28), GOLDFISH=(56, 56), REED=(64, 38), OAKS=(80, 87))


# ---- Shirakawa-go ----------------------------------------------------------------------------------------
def shirakawa(old):
    old()
    R = random.Random(451)
    SNOW, BLUE = (240, 246, 255), (178, 194, 230)
    conifer("CEDAR", ((20, 30, 58), (34, 58, 80), (58, 90, 106), (110, 144, 150)), 453, 64, 136, 10, .40, 0, True); conifer("CEDAR2", ((20, 28, 56), (36, 54, 82), (56, 82, 108), (120, 146, 164)), 454, 48, 128, 9, .46, .08, True)
    c = cell("KAKI", 80, 88, (130, 90, 80), 0)  # bare persimmon tree, its last fruits in the snow
    WOOD = (96, 72, 82)
    limb(c, [(40, 88), (38, 60), (43, 36), (40, 14)], 7, 2.4, WOOD)
    ends = []
    for p in ([(39, 62), (22, 46), (8, 40)], [(41, 52), (58, 38), (73, 34)], [(42, 40), (28, 24), (16, 20)], [(42, 34), (54, 18), (66, 14)], [(22, 46), (14, 30), (6, 26)], [(58, 38), (68, 50), (75, 54)], [(41, 24), (34, 10), (28, 5)], [(28, 24), (24, 36), (18, 38)]):
        limb(c, p, 3.4, 1.4, WOOD); ends += p[1:]
        for a, b in zip(p, p[1:]):
            c.line(a[0], a[1] - 2, b[0], b[1] - 1.6, 1.8, SNOW)
    for k in range(26):
        x, y = ends[k % len(ends)]
        x, y = x + R.uniform(-6, 6), y + R.uniform(0, 7)
        c.ell(x, y, 3.5, 3.3, INK); c.ell(x, y, 2.7, 2.5, (250, 124, 44)); c.ell(x - .8, y - 1, 1.5, .9, SNOW)
    shrubs("SHRUB", 31, ((60, 74, 116), (166, 184, 222), (212, 224, 246), (250, 252, 255)), (), .5)
    timber_gable("GABLE", (132, 98, 84), (72, 50, 56), True, 72, 36)
    c = cell("KURAW", 96, 64, (236, 236, 242))  # white storehouse, straw coats hung at its door
    c.grad(0, 0, 96, 10, (150, 152, 186), (236, 236, 242), bands=3); boards(c, 0, 40, 96, 60, (92, 70, 76), 5, 5); c.rect(0, 38, 96, 41, (62, 48, 60)); c.rect(0, 58, 96, 64, SNOW)
    c.rect(34, 16, 62, 60, INK); c.rect(35.4, 17.4, 60.6, 60, (122, 86, 78)); c.rect(47.4, 17.4, 48.6, 60, INK); c.rect(38, 21, 45, 34, WARM); c.rect(51, 21, 58, 34, WARM); pane(c, 10, 13, 24, 28, "warm", R); pane(c, 72, 13, 86, 28, "warm", R)
    for x in (16, 79):
        c.poly([(x - 6, 41), (x + 6, 41), (x + 8, 56), (x - 8, 56)], (206, 170, 110))
    c = cell("ROCKS", 128, 40, (112, 116, 146), 0)  # round the hot spring
    for k in range(19):
        x, r = (k * 47 % 128) * 1.0, R.uniform(8, 15)
        for dx in (-128, 0, 128):
            c.ell(x + dx, 38, r + 1.3, r * 1.05 + 1.3, INK); c.ell(x + dx, 38, r, r * 1.05, mix((104, 106, 136), W, k % 3 * .07)); c.ell(x + dx - r * .1, 38 - r * .74, r * .62, r * .26, SNOW); c.ell(x + dx + r * .35, 40, r * .5, r * .5, (74, 78, 114), .7)
    c = cell("MONKEYS", 96, 40, (170, 130, 110), 0)  # snow monkeys in the bath, a towel on the head
    for x, y, k in ((18, 22, 1.0), (44, 24, .9), (72, 20, 1.1)):
        c.ell(x, 40, 13 * k, 13 * k, INK); c.ell(x, 40, 11.8 * k, 11.8 * k, (150, 126, 122)); c.ell(x, y, 11 * k, 10 * k, INK); c.ell(x, y, 9.8 * k, 8.8 * k, (172, 146, 136)); c.ell(x, y + 1.6 * k, 6.8 * k, 6.2 * k, (240, 130, 116)); c.ell(x, y - 8.6 * k, 6.6 * k, 2.8 * k, INK); c.ell(x, y - 8.8 * k, 5.6 * k, 2 * k, W)
        for s in (-1, 1):
            c.line(x + s * 1.4 * k, y + .6, x + s * 4.4 * k, y + .2, 1.3, INK)
        c.ell(x, y + 5 * k, 1.8 * k, .8 * k, (160, 60, 66))
    c = cell("SHRINE", 96, 48, (120, 80, 72))  # old shrine under the snow
    boards(c, 0, 0, 96, 48, (116, 82, 76), 6, 4); shoji(c, 24, 12, 72, 40, 4); c.rect(0, 0, 96, 5, (66, 46, 54)); c.rect(0, 42, 96, 48, (232, 238, 250)); c.line(16, 9, 80, 9, 3.4, (232, 214, 170))
    for x in (28, 40, 56, 68):
        c.poly([(x, 10), (x + 4, 10), (x + 1, 16), (x + 5, 16), (x + 1, 22)], W)
    smaller(TREES=(216, 68), RIVER=(112, 112), SNOW=(112, 112), FIELD=(112, 112), FRONT=(120, 120))


# ---- Mount Haruna ----------------------------------------------------------------------------------------
def haruna(old):
    old()
    R = random.Random(461)
    tree("MAPLE", FIRE, 463, 112, 116, 2.1); tree("MAPLE2", GOLD, 464, 88, 100, 2.0); conifer("CEDAR", ((14, 22, 44), (28, 54, 66), (48, 82, 84), (106, 142, 116)), 465, 64, 136, 10, .38)
    shrubs("SHRUB", 33, ((36, 26, 44), (92, 84, 62), (150, 112, 66), (226, 178, 104)), ((230, 90, 54), (250, 190, 90)), .8)
    timber_gable("GABLE", (188, 170, 152), (84, 58, 62), True, 72, 36)
    def inn(name, wood, word, cloth, seed):  # three floors of paper windows and balconies
        r = random.Random(seed)
        c = cell(name, 128, 96, wood)
        boards(c, 0, 0, 128, 96, wood, 6, seed)
        for k in range(3):
            y = 5 + k * 31
            if k < 2:
                shoji(c, 5, y, 123, y + 18, 10, (255, 216, 140) if k else (255, 226, 160), .1); c.rect(0, y + 20, 128, y + 22, mix(wood, W, .35))
                for q in range(32):
                    c.rect(q * 4 + 1, y + 22, q * 4 + 2.2, y + 27, mix(wood, W, .22))
                c.rect(0, y + 27, 128, y + 29.6, mix(wood, INK, .5))
            else:
                shoji(c, 5, y, 38, 93, 3); shoji(c, 90, y, 123, 93, 3); c.rect(43, y - 2, 85, 95, INK); c.rect(44.4, y, 83.6, 95, (255, 230, 166)); c.rect(44.4, y, 83.6, y + 11, cloth); c.text(word, 64, y + 5.8, 7.4, W, fit=36, bold=.018)
                c.rect(56, 78, 72, 95, (206, 130, 90)); c.ell(64, 77, 3.4, 3.8, (120, 76, 80))
    inn("INN", (110, 76, 72), "石段の湯", (40, 62, 120), 3); inn("INN2", (150, 118, 98), "紅葉館", (170, 44, 50), 4)
    c = cell("ROCK", 112, 96, (92, 96, 110))  # mossy cliff of the shrine
    c.rect(0, 0, 112, 96, (70, 74, 96))
    for k in range(90):
        x, y, a, b = R.uniform(-8, 104), R.uniform(-4, 90), R.uniform(12, 26), R.uniform(10, 24)
        col = mix((104, 106, 124), R.choice((W, INK, (110, 140, 100))), R.uniform(0, .25))
        c.poly([(x, y + b * .3), (x + a * .4, y), (x + a, y + b * .2), (x + a * .9, y + b), (x + a * .2, y + b * .9)], INK); c.poly([(x + 1, y + b * .3), (x + a * .4, y + 1), (x + a - 1, y + b * .24), (x + a * .87, y + b - 1.4), (x + a * .22, y + b * .86)], col); c.poly([(x + 1, y + b * .3), (x + a * .4, y + 1), (x + a * .6, y + b * .3)], mix(col, W, .3))
    for k in range(60):
        c.ell(R.random() * 112, R.random() * 96, R.uniform(2, 6), R.uniform(1, 2.4), R.choice(((86, 122, 86), (112, 146, 92), (70, 100, 84))), .85)
    c = cell("FALL", 32, 96, (190, 214, 240), 0)  # waterfall
    c.poly([(8, 0), (24, 0), (30, 96), (2, 96)], (150, 186, 226))
    for k in range(20):
        x = R.uniform(8, 24)
        c.line(x, R.uniform(0, 40), x + (x - 16) * .5, R.uniform(60, 96), R.uniform(1, 2.6), R.choice((W, (214, 232, 250), (120, 160, 210))), .9)
    c.ell(16, 93, 15, 5, W)
    c = cell("SHRINE", 112, 48, (70, 44, 54))  # carved and painted wood
    for k in range(5):
        x = k * 27
        c.rect(x, 0, x + 4.4, 48, (190, 52, 48)); c.rect(x, 0, x + 1.4, 48, (240, 110, 84))
    for k in range(4):
        x = 5.6 + k * 27
        c.rect(x, 13, x + 20.4, 40, (255, 200, 106) if k in (1, 2) else (46, 92, 96))
        for q in range(5):
            c.rect(x + 1.4 + q * 4, 13, x + 2.8 + q * 4, 40, (120, 50, 50) if k in (1, 2) else (216, 176, 80))
    c.rect(0, 0, 112, 4, (232, 190, 80)); c.rect(0, 4, 112, 11, (40, 84, 104)); c.rect(0, 41, 112, 44, (232, 190, 80)); c.rect(0, 44, 112, 48, (120, 40, 46))
    for k in range(14):
        c.ell(4 + k * 8, 7.6, 2.8, 2.4, ((232, 90, 70), (246, 214, 110), (110, 190, 150))[k % 3])
    c = cell("BOATS", 128, 48, (150, 120, 104))  # boat house on the lake
    boards(c, 0, 0, 128, 48, (134, 102, 90), 5, 7); c.rect(4, 3, 124, 15, INK); c.rect(5.4, 4.4, 122.6, 13.6, (246, 240, 226)); c.text("榛名湖 貸ボート", 58, 9.4, 8, (40, 70, 140), fit=88, bold=.02); c.ell(112, 9, 3.6, 3.6, (214, 50, 56))
    c.rect(8, 19, 60, 40, INK); c.rect(9.4, 20.4, 58.6, 40, (255, 222, 148)); c.rect(33, 20, 34.6, 40, (80, 56, 62)); pane(c, 72, 21, 90, 36, "blind", R); c.rect(98, 19, 118, 48, INK); c.rect(99.4, 20.4, 116.6, 48, (110, 78, 76)); c.rect(103, 24, 113, 34, WARM)
    for x in (14, 22, 42, 50):
        c.ell(x, 34, 3, 5, (214, 74, 60)); c.ell(x, 34, 1.4, 2.4, W)
    smaller(TREES=(208, 66), STEPS=(104, 104), LAKE=(112, 112), GRASS=(104, 104), SLOPE=(112, 84), ROOF2=(64, 42), ROOF=(72, 48), HAIRPIN=(52, 65), FANS=(112, 42), SWAN=(56, 56), TOFU=(112, 63), INN=(112, 84), INN2=(112, 84), ROCK=(96, 82), MAPLE=(104, 108))


PAINT = dict(HIMEJI=himeji, NAGOYA=nagoya, MORIOKA=morioka, HAKODATE=hakodate, AOMORI=aomori, SHIRAKAWA=shirakawa, HARUNA=haruna)


def wrap(old):
    """the pictures of a place: first the old ones, then these"""
    return {p: (lambda f=PAINT[p], o=o: f(o)) for p, o in old.items()}
