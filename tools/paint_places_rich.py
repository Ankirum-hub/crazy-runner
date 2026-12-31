"""Richer pictures for the places (trees, house fronts, shops, walls), added to the pages of paint_places.py after its own.
A picture with the name of an old one takes its place. The pages keep their size, so this costs the console no memory.
Every shop and company is invented."""
import math, random
import numpy as np
import paint

NIGHT_IN = (34, 34, 66)


def setup(g):
    """borrows the tools of paint_places.py"""
    globals().update({k: g[k] for k in ("cell", "windows", "kawara", "mix", "INK", "W", "WARM", "COOL")})


# ---- plants -----------------------------------------------------------------------------------------
def needles(c, x, base, h, w, tones, R, tiers=9, droop=.34, gap=0.0):
    """conifer: boughs hanging in ragged tiers, lit from the upper left; tones: ink, dark, mid, light"""
    ink, dark, mid, lit = tones
    c.line(x, base, x, base - h * .9, w * .13, ink, 1, w * .04); c.line(x - w * .012, base, x, base - h * .8, w * .07, (112, 78, 80), 1, w * .03)
    boughs = []
    for k in range(tiers):
        t = k / (tiers - 1)
        y, half = base - h * (.13 + .80 * t), w * .5 * (1 - t) ** .78 + w * .05
        n = max(2, int(round(6 * (1 - t) + 2)))
        for q in range(n):
            s = (q + .5) / n * 2 - 1
            if R.random() < gap:
                continue
            l = half * (abs(s) * .55 + .5) * R.uniform(.86, 1.14)
            boughs.append((k, x + s * half * .45, y - h * .012 * (1 - abs(s)), s, l, h * .8 / tiers * R.uniform(.85, 1.15)))
        boughs.append((k, x, y - h * .02, .05, half * .5, h * .9 / tiers))

    def bough(bx, by, s, l, th, col, grow=0.0):
        d = 1 if s >= 0 else -1
        ex, ey = bx + d * l * (.35 + .65 * min(1, abs(s) * 1.3)), by + l * droop + th * .55
        mx = (bx + ex) / 2
        c.poly([(bx - d * th * .5, by - th * .75 - grow), (mx, by - th * .42 - grow), (ex + d * grow * 1.6, ey + grow * .7), (ex - d * l * .16, ey + th * .10 + grow), (mx + d * l * .08, by + l * droop * .5 + th * .72 + grow),
                (mx - d * l * .10, by + l * droop * .4 + th * .42 + grow), (bx - d * th * .3, by + th * .8 + grow)], col)
    for tier in range(tiers):  # each tier with its own ink edge over the one below
        row = [q[1:] for q in boughs if q[0] == tier]
        for bx, by, s, l, th in row:
            bough(bx, by, s, l, th, ink, 1.3)
        for bx, by, s, l, th in row:
            bough(bx, by, s, l, th, dark)
            for q in range(3):  # sprays of needles, brighter to the left
                f = (q + .6) / 3
                px, py = bx + (1 if s >= 0 else -1) * l * f * (.35 + .65 * min(1, abs(s) * 1.3)), by + l * droop * f - th * .1
                col = mid if s < .25 else mix(dark, mid, .5)
                if s < -.1 and q < 2 or abs(s) <= .1 and q == 0:
                    col = lit if R.random() < .6 else mix(mid, lit, .5)
                r = max(1.1, th * .38 * (1.1 - f * .5))
                c.poly([(px - r * 1.5, py + r * .9), (px - r * .2, py - r * .8), (px + r * 1.3, py + r * .5), (px + r * .3, py + r * 1.5)], col)
    c.poly([(x - w * .05, base - h * .90), (x, base - h), (x + w * .05, base - h * .90)], ink); c.poly([(x - w * .025, base - h * .90), (x, base - h * .985), (x + w * .02, base - h * .90)], mid)


def crown(c, blobs, tones, R, leaf=2.6, dabs=26):
    """round tree: heaps of leaves with an ink edge, shaded in steps. blobs: (x, y, radius)"""
    ink, dark, mid, lit = tones
    edge = []
    for x, y, r in blobs:
        for k in range(int(9 + r * .5)):
            a = R.random() * 6.283
            edge.append((x + math.cos(a) * r * .93, y + math.sin(a) * r * .78, leaf * R.uniform(.9, 1.7), R.random() * 3))
    for x, y, r in blobs:
        c.ell(x, y, r + 1.4, r * .82 + 1.4, ink)
    for x, y, r, a in edge:
        c.ell(x, y, r + 1.3, r * .7 + 1.2, ink, 1, a)
    for x, y, r in sorted(blobs, key=lambda b: b[1]):
        c.ell(x, y + r * .06, r * .98, r * .80, mix(dark, ink, .45)); c.ell(x - r * .06, y - r * .05, r * .90, r * .70, dark)
        c.ell(x - r * .17, y - r * .17, r * .70, r * .52, mid); c.ell(x - r * .28, y - r * .30, r * .42, r * .28, lit)
        for col, q0, q1, dx in ((dark, .75, 1.0, 0), (mid, .45, .82, -.14), (lit, .15, .5, -.26), (mix(dark, ink, .4), .5, .95, .3)):
            for _ in range(dabs // 4 + 1):
                a, d = R.random() * 6.283, R.uniform(q0, q1) * r
                c.ell(x + dx * r + math.cos(a) * d * .92, y + dx * r * .9 + math.sin(a) * d * .72, leaf * R.uniform(.6, 1.1), leaf * .55, col, 1, R.random() * 3)
    for x, y, r, a in edge:
        c.ell(x, y, r, r * .62, dark if R.random() < .7 else mid, 1, a)


def limb(c, pts, w0, w1, col=(108, 78, 84)):
    n = len(pts) - 1
    for grow, k in ((2.4, INK), (0, col)):
        for i in range(n):
            a, b = w0 + (w1 - w0) * i / n + grow, w0 + (w1 - w0) * (i + 1) / n + grow
            c.line(*pts[i], *pts[i + 1], a, k, 1, b); c.ell(*pts[i + 1], b / 2, b / 2, k)
    for i in range(n):
        a = w0 + (w1 - w0) * i / n
        c.line(pts[i][0] - a * .24, pts[i][1], pts[i + 1][0] - a * .2, pts[i + 1][1], a * .28, mix(col, W, .3))


def broadleaf(name, tones, seed, w=112, h=128):
    R = random.Random(seed)
    c = cell(name, w, h, tones[1], 0)
    x = w / 2
    limb(c, [(x, h), (x - 2, h * .74), (x + 2, h * .5)], 8, 5); limb(c, [(x - 2, h * .74), (x - w * .2, h * .5)], 4.5, 3); limb(c, [(x, h * .7), (x + w * .22, h * .46)], 4.5, 3)
    crown(c, [(x - w * .25, h * .46, w * .18), (x + w * .25, h * .44, w * .18), (x + w * .02, h * .50, w * .19), (x - w * .17, h * .27, w * .20), (x + w * .18, h * .25, w * .20), (x, h * .18, w * .16)], tones, R)


def shrubs(name, seed, greens, flowers=(), reeds=.5):
    """wild plants at the foot of the rail: 12 m long, repeats"""
    R = random.Random(seed)
    c = cell(name, 128, 40, greens[1], 0)
    def around(f):
        for dx in (-128, 0, 128):
            f(dx)
    for k in range(9):
        x, r = R.random() * 128, R.uniform(7, 12)
        q = R.random()
        def bush(dx, x=x, r=r, s=k):
            if -20 < x + dx < 148:
                crown(c, [(x + dx, 40 - r * .5, r)], greens, random.Random(s), 1.7, 14)
        around(bush)
    for k in range(int(70 * reeds)):
        x, l, h = R.random() * 128, R.uniform(-5, 5), R.uniform(12, 32)
        col = R.choice((greens[1], greens[2], greens[2], greens[3]))
        around(lambda dx: (c.line(x + dx, 40, x + dx + l, 40 - h, 3.2, INK, 1, 1.4), c.line(x + dx, 40, x + dx + l, 40 - h, 1.7, col, 1, .5)))
    for k in range(16 if flowers else 0):
        x, y, col = R.random() * 128, R.uniform(9, 30), R.choice(flowers)
        around(lambda dx: (c.line(x + dx, 40, x + dx, y, 1.2, greens[2]), c.ell(x + dx, y, 3.2, 2.7, INK), c.ell(x + dx, y, 2.3, 1.9, col), c.ell(x + dx - .5, y - .5, .8, .7, W)))


def stones(c, x0, y0, x1, y1, base, R, size=9):
    c.rect(x0, y0, x1, y1, mix(base, INK, .62))
    y, r = y0, 0
    while y < y1:
        h, x = size * R.uniform(.75, 1.0), x0 - R.uniform(0, size)
        while x < x1:
            w = size * R.uniform(1.0, 1.9)
            a, b, d, e = max(x0, x + .7), max(y0, y + .6), min(x1, x + w - .7), min(y1, y + h - .6)
            if d - a > 1.5 and e - b > 1:
                k = mix(base, R.choice((W, INK, (120, 140, 120))), R.uniform(0, .22))
                q = min(1.8, (d - a) / 3, (e - b) / 3)
                c.poly([(a + q, b), (d - q, b), (d, b + q), (d, e - q), (d - q, e), (a + q, e), (a, e - q), (a, b + q)], k)
                c.rect(a + q, b, d - q, b + 1.1, mix(k, W, .35))
            x += w
        y += h


def hedge_wall(name, stone, greens, seed, w=128, h=40):
    """low wall with a clipped hedge above"""
    R = random.Random(seed)
    c = cell(name, w, h, greens[1])
    c.rect(0, 0, w, h * .55, greens[1])
    for k in range(230):
        x, y = R.random() * w, R.uniform(0, h * .55)
        col = greens[3] if y < h * .16 and R.random() < .7 else R.choice((greens[1], greens[2], greens[2], mix(greens[1], INK, .5)))
        c.ell(x, y, 2.3, 1.3, col, 1, R.random() * 3)
    c.rect(0, h * .53, w, h * .58, INK); stones(c, 0, h * .57, w, h, stone, R, 6)


def timber_gable(name, wall, wood, vent=True, w=96, h=48):
    """the triangle under a roof: beams, a small opening, the shadow of the eaves"""
    c = cell(name, w, h, wall)
    c.grad(0, 0, w, h, mix(wall, INK, .30), wall, bands=3)
    for y in (h * .52, h - 3):
        c.rect(0, y, w, y + 3, wood)
    c.rect(w / 2 - 1.6, 0, w / 2 + 1.6, h, wood)
    for s in (-1, 1):
        c.rect(w / 2 + s * w * .22 - 1.3, h * .5, w / 2 + s * w * .22 + 1.3, h, wood)
        c.line(w / 2, 0, w / 2 + s * w / 2, h, 5, mix(wall, INK, .55))
    if vent:
        c.rect(w / 2 - 8, h * .58, w / 2 + 8, h * .86, INK)
        for k in range(5):
            c.rect(w / 2 - 6.6 + k * 2.9, h * .60, w / 2 - 5 + k * 2.9, h * .84, mix(wood, W, .25))


def boards(c, x0, y0, x1, y1, col, step=5, seed=1, upright=True):
    R = random.Random(seed)
    c.rect(x0, y0, x1, y1, col)
    n = int(((x1 - x0) if upright else (y1 - y0)) / step)
    for k in range(n + 1):
        t = mix(col, R.choice((W, INK)), R.uniform(0, .14))
        if upright:
            c.rect(x0 + k * step, y0, min(x1, x0 + k * step + step), y1, t); c.rect(x0 + k * step, y0, min(x1, x0 + k * step + .9), y1, mix(col, INK, .5))
        else:
            c.rect(x0, y0 + k * step, x1, min(y1, y0 + k * step + step), t); c.rect(x0, y0 + k * step, x1, min(y1, y0 + k * step + .9), mix(col, INK, .5))


def pane(c, x0, y0, x1, y1, kind, R):
    """window seen at night. warm, cool, blind, tv or dark; frame, sill and a hint of the room"""
    frame = (70, 58, 78)
    c.rect(x0 - 2, y0 - 2, x1 + 2, y1 + 2, INK); c.rect(x0 - 1, y0 - 1, x1 + 1, y1 + 1, frame)
    w, h = x1 - x0, y1 - y0
    if kind == "dark":
        c.rect(x0, y0, x1, y1, NIGHT_IN); c.poly([(x0, y1), (x0 + w * .45, y0), (x0 + w * .65, y0), (x0 + w * .2, y1)], (74, 86, 136), .8)
    else:
        lit = dict(warm=(255, 212, 124), cool=(196, 232, 244), blind=(255, 226, 160), tv=(150, 176, 250))[kind]
        c.rect(x0, y0, x1, y1, lit); c.rect(x0, y0, x1, y0 + h * .22, mix(lit, W, .45)); c.rect(x0, y1 - h * .24, x1, y1, mix(lit, (190, 90, 70), .42))
        if kind == "blind":
            for k in range(int(h / 2.6)):
                c.rect(x0, y0 + k * 2.6, x1, y0 + k * 2.6 + .9, mix(lit, (150, 90, 70), .45))
        else:
            col = R.choice(((214, 116, 96), (120, 150, 130), (236, 190, 150)))
            c.rect(x0, y0, x0 + w * .17, y1, col); c.rect(x1 - w * .17, y0, x1, y1, col)
            if R.random() < .6:  # someone's shelf or plant
                c.rect(x0 + w * .55, y1 - h * .4, x0 + w * .74, y1, mix(lit, (90, 50, 60), .7))
    c.rect(x0 + w / 2 - .8, y0, x0 + w / 2 + .8, y1, frame); c.rect(x0 - 3, y1 + 1.6, x1 + 3, y1 + 3.4, mix(frame, W, .35))


FIR = ((16, 24, 46), (26, 58, 66), (48, 92, 84), (112, 156, 116))
OAK = ((16, 24, 44), (34, 70, 66), (66, 110, 78), (142, 170, 98))
AUTUMN = ((40, 18, 40), (132, 60, 58), (196, 102, 58), (246, 174, 84))


def smaller(**sizes):
    """stores a picture at fewer pixels than it was drawn with"""
    for name, (w, h) in sizes.items():
        c = paint.CELLS[name]
        ys, xs = (np.arange(h * paint.SS) * c.h // h), (np.arange(w * paint.SS) * c.w // w)
        c.px, c.w, c.h = c.px[ys][:, xs], w, h


def country(old):
    old()
    R = random.Random(131)
    c = cell("CEDAR", 80, 144, FIR[1], 0); needles(c, 40, 144, 142, 58, FIR, R, 10)
    c = cell("CEDAR2", 64, 144, FIR[1], 0); needles(c, 32, 144, 140, 42, ((18, 24, 50), (30, 50, 70), (52, 82, 92), (106, 142, 128)), R, 9, .46, .12)
    broadleaf("ZELKOVA", OAK, 9)
    shrubs("SHRUB", 3, OAK, ((232, 90, 84), (250, 206, 96), (206, 160, 232)))
    kawara("THATCH", (122, 98, 84), 96, 64)
    c = cell("THATCH", 96, 64, (132, 106, 86))  # thick straw, darker towards the eaves
    c.grad(0, 0, 96, 64, (158, 130, 98), (104, 80, 76), bands=5)
    for k in range(520):
        x, y = R.random() * 96, R.random() * 64
        c.line(x, y - 4, x + R.uniform(-.8, .8), y + 4, 1.2, R.choice(((176, 148, 108), (96, 74, 74), (142, 116, 92), (80, 62, 70))), .8, .5)
    for k in range(17):
        c.poly([(k * 6 - 1, 64), (k * 6 + 2, 57 - k % 3), (k * 6 + 5, 64)], (70, 52, 64))
    for k in range(26):
        c.ell(R.random() * 96, R.uniform(10, 50), R.uniform(2, 6), 1.5, (92, 112, 82), .75)  # moss
    c.rect(0, 0, 96, 5, (84, 64, 70))
    c = cell("HOUSE", 160, 64, (222, 212, 200))  # farmhouse: plaster over dark boards, a long veranda, paper doors
    boards(c, 0, 40, 160, 64, (108, 78, 74), 5, 4); c.grad(0, 0, 160, 13, (128, 116, 130), (222, 212, 200), bands=3)
    pane(c, 10, 19, 32, 34, "warm", R); pane(c, 136, 19, 152, 34, "dark", R)
    c.rect(41, 13, 129, 60, INK)
    for k in range(6):  # shoji
        x = 43 + k * 14.2
        lit = (255, 226, 158) if k != 4 else (246, 196, 126)
        c.rect(x, 15, x + 12.8, 56, lit); c.rect(x, 15, x + 12.8, 25, mix(lit, W, .35)); c.rect(x, 48, x + 12.8, 56, (120, 84, 76))
        for q in range(1, 3):
            c.rect(x + q * 4.26 - .4, 15, x + q * 4.26 + .4, 48, (150, 106, 84))
        for q in range(1, 4):
            c.rect(x, 15 + q * 8.2, x + 12.8, 15.9 + q * 8.2, (150, 106, 84))
    c.poly([(74, 48), (74, 36), (77, 31), (80, 36), (81, 48)], (190, 120, 92))  # shadow of someone sitting inside
    c.rect(38, 56, 132, 60, (156, 116, 96)); c.rect(38, 60, 132, 64, INK)
    for x in (0, 38, 130, 157):
        c.rect(x, 0, x + 3.4, 64, (76, 54, 62))
    c.rect(0, 10, 160, 13, (76, 54, 62))
    c = cell("SIDE", 80, 64, (214, 204, 198))
    boards(c, 0, 34, 80, 64, (104, 76, 74), 5, 9); c.rect(0, 32, 80, 35, (76, 54, 60)); c.grad(0, 0, 80, 11, (124, 112, 128), (214, 204, 198), bands=3)
    pane(c, 26, 13, 48, 28, "warm", R); c.rect(60, 38, 73, 64, INK); c.rect(61.5, 39.5, 71.5, 64, (134, 98, 86)); c.rect(0, 0, 3, 64, (76, 54, 60)); c.rect(77, 0, 80, 64, (76, 54, 60))
    c = cell("KURA", 80, 64, (236, 232, 232))  # storehouse: thick white plaster over a lattice of tiles
    c.grad(0, 0, 80, 12, (140, 136, 164), (236, 232, 232), bands=3); c.rect(0, 40, 80, 64, (54, 56, 86))
    for k in range(-5, 12):
        c.line(k * 8, 64, k * 8 + 24, 40, 2, (232, 230, 236)); c.line(k * 8 + 24, 64, k * 8, 40, 2, (232, 230, 236))
    c.rect(0, 37, 80, 40.5, (94, 94, 122)); c.rect(30, 12, 50, 32, INK); c.rect(31.4, 13.4, 48.6, 30.6, (200, 196, 208)); c.rect(35, 16, 45, 29, (70, 54, 66))
    for k in range(3):
        c.rect(36.4 + k * 3, 16, 37.4 + k * 3, 29, (160, 120, 100))
    timber_gable("GABLE", (216, 206, 198), (84, 60, 66)); timber_gable("GABLE_W", (234, 230, 232), (140, 136, 158), False, 64, 40)
    hedge_wall("WALL", (150, 146, 160), OAK, 12)
    c = cell("STORE", 128, 56, (150, 120, 104))  # the only shop of the village
    boards(c, 0, 0, 128, 56, (122, 90, 80), 5, 3); c.rect(6, 2, 122, 17, INK); c.rect(7.5, 3.5, 120.5, 15.5, (236, 224, 196)); c.text("よろず屋 まつもと", 58, 9.5, 9.5, (126, 40, 44), fit=90, bold=.014); c.ell(113, 9.5, 5, 5, (206, 52, 56))
    c.rect(6, 20, 122, 54, INK); c.rect(7.5, 21.5, 120.5, 52.5, (255, 224, 146)); c.rect(7.5, 21.5, 120.5, 26, (255, 246, 214))
    for r in range(3):
        for k in range(24):
            c.rect(9 + k * 4.6, 36 + r * 6.4 - R.uniform(1.5, 4.6), 12.8 + k * 4.6, 36.6 + r * 6.4, R.choice(((200, 80, 70), (80, 140, 100), (90, 110, 170), (236, 170, 80), (240, 236, 226), (140, 90, 90))))
    for x in (6, 34, 63, 92, 120):
        c.rect(x, 20, x + 2, 54, (80, 58, 66))
    c = cell("VINYL", 128, 56, (196, 226, 220))  # greenhouse lit from inside
    c.grad(0, 0, 128, 56, (150, 178, 206), (246, 246, 196), bands=6)
    for k in range(40):
        x, h = R.random() * 128, R.uniform(8, 22)
        c.ell(x, 56 - h * .4, 5, h * .55, R.choice(((104, 158, 104), (136, 182, 112), (84, 136, 100))), .9)
        if R.random() < .5:
            c.ell(x + 1, 52 - h * .6, 1.7, 1.7, (232, 90, 70))
    c.rect(0, 0, 128, 3, (226, 236, 246))
    for k in range(9):
        c.rect(k * 15.8, 0, k * 15.8 + 1.7, 56, (116, 128, 156))
    c.rect(0, 25, 128, 26.4, (116, 128, 156)); c.rect(0, 53, 128, 56, (88, 92, 116))
    c = cell("SCARE", 48, 64, (200, 170, 110), 0)  # scarecrow
    c.rect(22.5, 20, 25.5, 64, INK); c.rect(23.2, 20, 24.8, 64, (150, 112, 84)); c.poly([(1, 27), (47, 25), (47, 37), (33, 35), (35, 52), (13, 52), (15, 35), (1, 38)], INK)
    c.poly([(2.4, 28.4), (45.6, 26.4), (45.6, 35), (31, 33.4), (33, 50.4), (15, 50.4), (17, 34), (2.4, 36)], (70, 96, 160))
    for k in range(5):
        c.rect(17 + k * 3.4, 29, 18 + k * 3.4, 50, (150, 176, 220))
    c.ell(24, 18, 8, 8.4, INK); c.ell(24, 18, 6.8, 7.2, (244, 224, 192)); c.poly([(9, 15), (24, 1), (39, 15)], INK); c.poly([(12, 13.6), (24, 3), (36, 13.6)], (222, 184, 104))
    c.text("へのへの", 24, 19, 3.6, INK, fit=9)
    c = cell("RACK", 128, 40, (200, 170, 100), 0)  # sheaves of rice drying on poles
    for x in (6, 64, 122):
        c.line(x - 5, 40, x + 2, 6, 3.4, INK); c.line(x + 5, 40, x - 2, 6, 3.4, INK); c.line(x - 5, 40, x + 2, 6, 1.8, (132, 96, 86)); c.line(x + 5, 40, x - 2, 6, 1.8, (132, 96, 86))
    c.rect(0, 8, 128, 12, INK)
    for k in range(25):
        x, l = 2.5 + k * 5.1, R.uniform(17, 21)
        c.poly([(x - 1.6, 7), (x + 1.6, 7), (x + 4, 9 + l), (x - 4, 9 + l)], INK); c.poly([(x - 1, 8), (x + 1, 8), (x + 2.9, 8 + l), (x - 2.9, 8 + l)], (218, 184, 108) if k % 2 else (196, 158, 92)); c.line(x - 1, 14, x - 2, 7 + l, .8, (250, 226, 150))
    c = cell("CARP", 64, 96, (200, 60, 60), 0)  # carp streamers on their mast
    for k, (col, l) in enumerate((((44, 48, 84), 58), ((206, 58, 62), 48), ((60, 110, 186), 38))):
        y = 14 + k * 26
        c.poly([(3, y - 7), (l * .7, y - 8), (l, y - 13), (l - 5, y), (l, y + 11), (l * .7, y + 7), (3, y + 8)], INK); c.poly([(4.4, y - 5.6), (l * .7, y - 6.4), (l - 3, y - 10), (l - 7, y), (l - 3, y + 8), (l * .7, y + 5.4), (4.4, y + 6.4)], col)
        c.poly([(4.4, y + 2), (l * .7, y + 2), (l * .7, y + 5.4), (4.4, y + 6.4)], (246, 236, 220)); c.ell(9.5, y - 1.5, 3.2, 3.2, W); c.ell(9.5, y - 1.5, 1.6, 1.6, INK)
        for q in range(4):
            c.ell(17 + q * l * .12, y - 1.6, 2.2, 2.6, mix(col, W, .5)); c.ell(17.8 + q * l * .12, y - 1.6, 1.9, 2.3, col)
    smaller(BAMBOO=(112, 112), KAKI=(72, 72), THATCH=(64, 48), VINYL=(104, 48), ZELKOVA=(98, 112), RICE=(112, 112), PADDY=(112, 112), CEDAR2=(56, 128), RACK=(104, 34), CARP=(56, 80))


def shopfront(c, x, w, h, wall, col, name, R, goods=True, upper=("warm", "dark")):
    """one shop of a row: a flat above, sign, striped awning, lit window"""
    c.rect(x, 0, x + w, h, wall); c.grad(x, 0, x + w, 7, mix(wall, INK, .5), wall, bands=3); c.rect(x, 0, x + 1.6, h, INK); c.rect(x + w - 1.6, 0, x + w, h, INK)
    for k, kind in enumerate(upper):
        pane(c, x + 9 + k * (w - 18) / 2, 8, x + 9 + k * (w - 18) / 2 + w * .3, 22, kind, R)
    y = h * .34
    c.rect(x + 2, y, x + w - 2, y + 15, INK); c.rect(x + 3, y + 1, x + w - 3, y + 14, col); c.rect(x + 3, y + 1, x + w - 3, y + 2.6, mix(col, W, .5)); c.text(name, x + w / 2, y + 8, 9.6, (255, 246, 226), fit=w - 12, bold=.014)
    b = y + 16
    c.rect(x + 3, b, x + w - 3, h - 2, (255, 218, 138)); c.rect(x + 3, b, x + w - 3, b + 10, (255, 244, 206))
    if goods:
        for r in range(2):
            for k in range(int((w - 10) / 4.6)):
                q = R.uniform(3, 7.5)
                c.rect(x + 5 + k * 4.6, h - 5 - r * 9 - q, x + 8.8 + k * 4.6, h - 4 - r * 9, R.choice(((196, 80, 70), (80, 134, 92), (90, 104, 156), (226, 152, 70), (240, 236, 220))))
    n = int(w / 8)
    for k in range(n):
        d = (w - 2) / n
        c.poly([(x + 1 + k * d, b - 1), (x + 1 + (k + 1) * d, b - 1), (x + 1 + (k + 1) * d, b + 7), (x + 1 + (k + .5) * d, b + 9), (x + 1 + k * d, b + 7)], (246, 240, 230) if k & 1 else col)
    for q in (3, w / 2, w - 5):
        c.rect(x + q, b + 8, x + q + 1.8, h - 2, (70, 58, 80))
    c.rect(x, h - 2.4, x + w, h, (84, 80, 104))


def town(old):
    old()
    R = random.Random(151)
    c = cell("SHOPS", 256, 72)
    for k, a in enumerate((((206, 192, 178), (46, 116, 82), "八百屋", True, ("warm", "dark")), ((160, 168, 190), (46, 76, 140), "本 ひかり堂", True, ("tv", "blind")), ((220, 202, 184), (190, 60, 52), "お好み焼", False, ("dark", "warm")), ((182, 162, 162), (214, 152, 48), "写真館", True, ("cool", "dark")))):
        shopfront(c, k * 64, 64, 72, a[0], a[1], a[2], R, a[3], a[4])
    c = cell("SHOPS2", 256, 72)
    for k, a in enumerate((((190, 178, 184), (112, 44, 92), "酒の大黒", True, ("blind", "warm")), ((214, 196, 170), (34, 128, 134), "くすり 青空", True, ("dark", "cool")), ((164, 150, 166), (200, 70, 96), "美容室 ルナ", False, ("warm", "tv")), ((204, 208, 206), (62, 92, 70), "金物 たなか", True, ("dark", "blind")))):
        shopfront(c, k * 64, 64, 72, a[0], a[1], a[2], R, a[3], a[4])
    # houses: three families of fronts, two floors each
    for name, up, low, trim, kinds in (("HOME", (222, 204, 184), (184, 160, 150), (92, 70, 78), ("warm", "dark", "blind")), ("HOME_B", (168, 184, 204), (146, 158, 184), (238, 238, 242), ("cool", "warm", "warm")), ("HOME_C", (150, 112, 98), (228, 214, 196), (74, 52, 60), ("blind", "warm", "tv"))):
        c = cell(name, 112, 72, up)
        if name == "HOME":
            c.rect(0, 36, 112, 72, low)
        elif name == "HOME_B":
            boards(c, 0, 0, 112, 72, up, 4, 2, False); c.rect(0, 36, 112, 72, mix(low, W, .1)); boards(c, 0, 36, 112, 72, low, 4, 3, False)
        else:
            boards(c, 0, 0, 112, 36, up, 5, 5); c.rect(0, 36, 112, 72, low); stones(c, 0, 62, 112, 72, (150, 144, 154), R, 6)
        c.grad(0, 0, 112, 7, mix(up, INK, .55), up, bands=3); c.rect(0, 34, 112, 37.5, trim); c.rect(0, 37.5, 112, 41, mix(low, INK, .35))
        pane(c, 9, 10, 36, 27, kinds[0], R); pane(c, 62, 8, 96, 31, kinds[1], R); pane(c, 8, 45, 44, 63, kinds[2], R)
        c.rect(58, 43, 76, 71, INK); c.rect(59.4, 44.4, 74.6, 71, (130, 86, 74) if name != "HOME_B" else (84, 92, 126)); c.rect(62, 48, 66, 66, (255, 220, 150)); c.rect(72, 57, 73.4, 60, (246, 220, 140))
        c.rect(79, 47, 84, 53, INK); c.rect(80, 48, 83, 52, (255, 240, 190)); c.rect(90, 45, 104, 58, INK); c.rect(91.2, 46.2, 102.8, 56.8, NIGHT_IN)
        c.rect(105, 38, 107, 72, mix(low, W, .4)); c.rect(107, 38, 107.8, 72, INK)
    timber_gable("GABLE", (222, 204, 184), (108, 84, 90)); timber_gable("GABLE_B", (168, 184, 204), (236, 236, 242), False, 64, 40)
    c = cell("BALCONY", 96, 32, (120, 116, 140), 0)  # rail with bedding and washing
    c.rect(0, 13, 96, 32, INK); c.rect(1, 14, 95, 17, (226, 226, 236))
    for k in range(20):
        c.rect(2 + k * 4.8, 17, 4 + k * 4.8, 31, (176, 178, 200))
    c.rect(10, 11, 32, 26, INK); c.rect(11, 12, 31, 25, (246, 236, 232)); c.rect(11, 17, 31, 20, (230, 150, 160)); c.line(40, 3, 94, 3, 1.4, INK)
    for x, w, h, col in ((42, 9, 13, (240, 240, 246)), (53, 7, 16, (90, 130, 190)), (62, 10, 11, (232, 110, 100)), (74, 7, 15, (246, 214, 120)), (83, 9, 12, (240, 240, 246))):
        c.rect(x - 1, 2, x + w + 1, 4 + h, INK); c.rect(x, 3, x + w, 3 + h, col); c.rect(x, 3, x + 1.6, 3 + h, mix(col, W, .5))
    c = cell("FLATS", 144, 96, (196, 194, 206))  # block of flats
    for r in range(4):
        y = r * 24
        c.rect(0, y, 144, y + 24, (150, 144, 172)); c.rect(0, y, 144, y + 3, (92, 90, 124))
        for k in range(4):
            x = k * 36
            c.rect(x, y, x + 2.4, y + 24, (138, 134, 158)); pane(c, x + 6, y + 5, x + 21, y + 17, R.choice(("warm", "warm", "blind", "cool", "tv", "dark", "dark")), R); c.rect(x + 25, y + 5, x + 33, y + 22, INK); c.rect(x + 26, y + 6, x + 32, y + 22, R.choice(((104, 124, 160), (150, 104, 104))))
        c.rect(0, y + 16, 144, y + 24, (132, 128, 158)); c.rect(0, y + 16, 144, y + 17.4, (206, 202, 224))
        for k in range(7):
            x = R.uniform(2, 130)
            c.rect(x, y + 14.5, x + R.uniform(6, 12), y + 21, R.choice(((206, 202, 220), (184, 110, 122), (104, 130, 180), (206, 176, 124))))
    hedge_wall("WALL", (164, 160, 172), OAK, 13); shrubs("SHRUB", 5, OAK, ((236, 120, 160), (250, 236, 240)), .3)
    broadleaf("TREE", OAK, 19, 88, 104)
    c = cell("GARDEN", 80, 72, OAK[1], 0)  # clipped garden pine
    limb(c, [(38, 72), (32, 54), (44, 38), (38, 20)], 6, 3); limb(c, [(34, 52), (16, 44)], 3, 2); limb(c, [(43, 40), (64, 36)], 3, 2)
    crown(c, [(16, 42, 11), (63, 34, 12), (38, 17, 13), (52, 52, 10), (24, 27, 10)], ((16, 24, 46), (30, 66, 66), (58, 104, 84), (128, 164, 104)), R, 2, 16)
    c = cell("GAS", 128, 24, (240, 240, 246))  # edge of the roof of the filling station
    c.rect(0, 0, 128, 24, (232, 74, 50)); c.rect(0, 15, 128, 19, W); c.rect(0, 19, 128, 24, (40, 70, 150)); c.text("KAMOME OIL", 72, 7.8, 9, W, fit=84, bold=.02, sx=1.1)
    c.poly([(8, 10), (15, 3), (19, 8), (24, 3), (29, 9), (21, 11), (18, 13)], W)
    c = cell("PUMP", 32, 48, (236, 236, 242)); c.rect(0, 0, 32, 10, (232, 74, 50)); c.text("ハイオク", 16, 5, 5, W, fit=26); c.rect(4, 13, 28, 24, INK); c.rect(5, 14, 27, 23, (190, 240, 190)); c.text("145", 16, 18.5, 6, (30, 60, 50)); c.rect(6, 28, 13, 42, (40, 70, 150)); c.rect(19, 28, 26, 42, (232, 180, 50))
    c = cell("RAMEN", 112, 56, (150, 60, 52))
    c.rect(0, 0, 112, 20, (206, 42, 44)); c.rect(0, 0, 112, 2, (255, 210, 110)); c.rect(0, 18, 112, 20, (255, 210, 110)); c.text("ラーメン 龍神", 56, 10, 12.5, (255, 238, 196), fit=98, bold=.018)
    c.rect(0, 20, 112, 56, (96, 62, 66)); c.rect(5, 23, 107, 50, INK); c.rect(6.4, 24.4, 105.6, 48.6, (255, 206, 116)); c.rect(6.4, 24.4, 105.6, 30, (255, 238, 186))
    for x in (18, 34, 47, 82, 95):  # customers at the counter
        c.ell(x, 38, 3.8, 4.2, (120, 66, 68)); c.rect(x - 5.4, 42, x + 5.4, 49, (120, 66, 68))
    for k in range(5):
        c.rect(56 + k * 4.6, 22, 60 + k * 4.6, 33, (190, 34, 42)); 
    c.text("営業中", 67.5, 27.4, 5.4, W, fit=17); c.rect(55, 22, 57, 50, (70, 48, 58)); c.rect(79, 22, 81, 50, (70, 48, 58)); boards(c, 0, 50, 112, 56, (122, 86, 78), 5)
    c = cell("DINER", 64, 64, (250, 190, 50))  # turning sign of a family restaurant
    c.rect(0, 0, 64, 64, INK); c.rect(2, 2, 62, 62, (255, 196, 60)); c.ell(32, 25, 17, 14, (206, 50, 44)); c.ell(32, 25, 14, 11, (255, 244, 220)); c.text("ひよこ", 32, 25, 9, (206, 50, 44), fit=23, bold=.02); c.text("レストラン", 32, 47, 7.4, (110, 34, 40), fit=50, bold=.014); c.text("24時間", 32, 57, 5, (110, 34, 40))
    c = cell("DINERWALL", 128, 40, (236, 214, 184))
    c.rect(0, 0, 128, 7, (206, 50, 44)); c.rect(0, 7, 128, 9, (255, 220, 120)); c.rect(3, 11, 125, 32, INK); c.rect(4, 12, 124, 31, (255, 222, 146)); c.rect(4, 12, 124, 16, (255, 246, 210))
    for k in range(7):
        x = 11 + k * 17.4
        c.rect(x - .8, 12, x + .8, 17, INK); c.poly([(x - 4, 21), (x + 4, 21), (x + 1.4, 17), (x - 1.4, 17)], (226, 90, 60)); c.rect(x - 7, 26, x + 7, 31, (150, 74, 68)); c.rect(x + 8, 11, x + 9.4, 32, (110, 80, 90))
    stones(c, 0, 33, 128, 40, (170, 128, 116), R, 5)
    c = cell("FLAG", 24, 72, (226, 54, 60)); c.rect(0, 0, 24, 72, (226, 54, 60)); c.rect(2, 2, 22, 70, (255, 238, 200)); c.vtext("大売出し", 12, 4, 68, 13, (206, 36, 50), .02)
    smaller(PACHINKO=(112, 70), SENTO=(48, 80), YARD=(104, 104), KONBINI=(112, 50), FLATS=(128, 86), DINER=(56, 56), TREE=(80, 94), GARDEN=(72, 64), FLAG=(16, 56), ARCH=(112, 28), DINERWALL=(112, 36))
