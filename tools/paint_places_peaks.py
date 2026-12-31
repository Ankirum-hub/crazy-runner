"""Pictures of Aomori, Shirakawa-go and Mount Haruna, for paint_places.py, whose shapes it uses, like paint_places_north.py."""
import math, random
import numpy as np
import paint_places_north_rich as rich

PLACES = ["AOMORI", "SHIRAKAWA", "HARUNA"]
SNOWY = {"SHIRAKAWA": ("NIGHT", "STORM")}  # hours with the cold colours of the north


def setup(names):
    globals().update({k: v for k, v in names.items() if not k.startswith("__") and k not in globals()})


# ---- Aomori: the summer night of the giant lantern floats ----------------------------------------------------
def giant(name, skin, line, mane, crown, flames, seed, demon):
    """a lantern of painted paper on wires, lit from inside: a hero or a demon between waves and flames"""
    R = random.Random(seed)
    c = cell(name, 192, 128, (255, 190, 90), 0)
    def both(pts, col, g):  # ink edge, then the paper
        cx, cy = sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)
        c.poly([(cx + (x - cx) * (1 + g / 16), cy + (y - cy) * (1 + g / 16)) for x, y in pts], INK); c.poly(pts, col)
    for k in range(17):  # tongues of fire behind
        a = math.pi * (k + .5) / 17
        r = 60 + 14 * (k % 2) + R.uniform(-4, 4)
        x, y = 96 - 1.38 * r * math.cos(a), 112 - 1.46 * r * math.sin(a)
        bx, by = 96 - 58 * math.cos(a), 104 - 58 * math.sin(a)
        nx, ny = math.sin(a) * 13, -math.cos(a) * 13
        both([(bx - nx, by - ny), ((bx + x) / 2 - nx * .9, (by + y) / 2 - ny * .9), (x, max(2, y)), ((bx + x) / 2 + nx * .5, (by + y) / 2 + ny * .5), (bx + nx, by + ny)], flames[k % len(flames)], 1.6)
        both([(bx - nx * .4, by - ny * .4), (bx * .4 + x * .6, max(4, by * .4 + y * .6)), (bx + nx * .4, by + ny * .4)], (255, 240, 170), 0)
    for s in (-1, 1):  # sleeves and fists
        X = lambda x: 96 + s * x
        both([(X(26), 124), (X(30), 82), (X(58), 66), (X(80), 78), (X(74), 104), (X(60), 124)], (44, 84, 190) if demon else (200, 40, 56), 1.4)
        for k in range(4):
            c.ell(X(44 + k * 9), 92 + (k % 2) * 13, 5, 5, (255, 214, 90)); c.ell(X(44 + k * 9), 92 + (k % 2) * 13, 2.6, 2.6, (255, 250, 220))
        c.line(X(30), 86, X(76), 84, 2.6, (255, 240, 190))
        both([(X(60), 70), (X(60), 48), (X(70), 40), (X(82), 44), (X(85), 60), (X(77), 74)], skin, 1.6)
        for k in range(3):
            c.line(X(64 + k * 6), 45, X(65 + k * 6), 56, 1.8, line)
    if not demon:  # a sword across the sky
        c.line(20, 60, 52, 6, 7, INK, 1, 4); c.line(20, 60, 52, 6, 4, (226, 240, 255), 1, 2); c.line(14, 56, 28, 64, 5, INK); c.line(15, 56.4, 27, 63.4, 3, (255, 206, 70))
    c.ell(96, 66, 47, 50, INK); c.ell(96, 66, 45, 48, mane)
    for k in range(22):  # wild hair
        a = math.pi * (k / 21 * 1.3 - .15)
        x0, y0, q = 96 - 38 * math.cos(a), 66 - 40 * math.sin(a), R.uniform(54, 62)
        c.line(x0, y0, 96 - q * math.cos(a), 66 - q * .98 * math.sin(a), 9, mane, 1, 1)
        c.line(x0, y0, 96 - q * .92 * math.cos(a), 66 - q * .9 * math.sin(a), 1.2, mix(mane, W, .4), .8, .6)
    c.ell(96, 72, 35, 38, INK); c.ell(96, 72, 33, 36, skin); c.ell(96, 66, 24, 24, mix(skin, W, .45), .7)
    for s in (-1, 1):
        X = lambda x: 96 + s * x
        c.poly([(X(3), 58), (X(12), 47), (X(30), 40), (X(33), 47), (X(16), 57), (X(5), 63)], INK)   # brow
        c.ell(X(15), 64, 9.6, 7.6, INK); c.ell(X(15), 64, 8, 6.2, (255, 252, 226)); c.ell(X(12), 64.6, 3.8, 3.8, (240, 170, 30)); c.ell(X(12), 64.6, 2, 2, INK)
        for q in range(3):  # painted lines of the theatre
            c.line(X(20 + q * 4), 74 + q * 1.5, X(30), 58 + q * 11, 3.4, line, 1, 1.2)
        c.line(X(7), 80, X(24), 88, 3, line, 1, 1); c.line(X(4), 50, X(8), 38, 3, line, 1, 1)
        if demon:
            both([(X(12), 36), (X(17), 6), (X(28), 38)], (255, 214, 96), 1.6); c.line(X(16), 26, X(23), 28, 1.6, (180, 110, 30))
    c.poly([(96, 62), (105, 78), (101, 82), (91, 82), (87, 78)], INK); c.poly([(96, 64), (103, 77), (96, 80), (89, 77)], mix(skin, line, .3))
    c.ell(96, 94, 20, 10, INK); c.ell(96, 94, 18, 8.4, (150, 20, 40)); c.rect(81, 88.4, 111, 92, (255, 252, 230)); c.rect(83, 97, 109, 100, (255, 252, 230))
    for k in range(7):
        c.rect(81 + k * 4.6, 88, 82 + k * 4.6, 100, INK, .8)
    if demon:
        for s in (-1, 1):
            c.poly([(96 + s * 17, 88), (96 + s * 13, 88), (96 + s * 15, 99)], W)
    else:
        both([(62, 38), (72, 26), (96, 20), (120, 26), (130, 38), (96, 32)], crown, 1.4)
        for s in (-1, 1):
            both([(96 + s * 8, 24), (96 + s * 28, 4), (96 + s * 40, 2), (96 + s * 26, 14), (96 + s * 16, 27)], crown, 1.4)
        both([(96, 12), (104, 22), (96, 31), (88, 22)], (220, 40, 60), 1.2)
    for k in range(9):  # waves at the foot
        x = 6 + k * 22.5
        c.ell(x, 124, 15, 13, INK); c.ell(x, 124.6, 13.6, 11.6, (50, 110, 210)); c.ell(x, 126, 9, 7.6, (150, 216, 250)); c.ell(x - 8, 115, 3.4, 3.4, W); c.ell(x - 1, 112, 2.6, 2.6, W)


def aomori():
    R = random.Random(301)
    rail(); kawara("ROOF", (74, 80, 112))
    roadsign("青森", "Aomori", "4 km", "4")
    giant("HERO", (255, 226, 200), (222, 40, 50), (30, 26, 50), (255, 206, 70), ((240, 80, 50), (255, 150, 50), (230, 50, 90)), 1, False)
    giant("DEMON", (96, 176, 226), (26, 50, 130), (214, 50, 40), (255, 206, 70), ((130, 70, 190), (240, 90, 110), (70, 170, 170)), 2, True)
    c = cell("FLOAT", 192, 32, (200, 40, 48))  # skirt of the float, lit too
    c.rect(0, 0, 192, 3, INK); c.rect(0, 28, 192, 32, INK)
    for k in range(8):
        x = 12 + k * 24
        c.ell(x, 15.6, 9, 9.6, (255, 206, 90)); c.ell(x, 15.6, 7.6, 8.2, (255, 246, 214)); c.text("青森ねぶた祭り☆"[k] if k < 7 else "祭", x, 16, 10.5, (170, 26, 40), bold=.03)
    c = cell("GOLDFISH", 64, 64, (255, 90, 70), 0)  # paper goldfish hung over the street
    for g, a, b in ((1.8, INK, INK), (0, (255, 84, 66), (255, 236, 214))):
        for s in (-1, 1):
            c.poly([(32 + s * 3, 40), (32 + s * (15 + g), 46), (32 + s * (13 + g), 61 + g), (32 + s * 4, 55 + g)], b); c.poly([(32 + s * 16, 28), (32 + s * (28 + g), 34), (32 + s * (22 + g), 43 + g), (32 + s * 13, 38)], b)
        c.ell(32, 27, 20 + g, 19 + g, a)
    c.ell(32, 33, 13, 11, (255, 236, 210)); c.ell(32, 18, 12, 7, (255, 150, 110))
    for s in (-1, 1):
        c.ell(32 + s * 12, 26, 5.4, 5.4, INK); c.ell(32 + s * 12, 26, 4.2, 4.2, W); c.ell(32 + s * 12.6, 26.6, 2.2, 2.2, INK)
    c.ell(32, 36, 3, 2.4, (190, 30, 50)); c.rect(31, 0, 33, 8, INK)
    c = cell("DANCERS", 128, 40, (240, 90, 90), 0)  # dancers with their flowered hats
    for k in range(9):
        x, y = 8 + k * 14, R.uniform(8, 13)
        robe, sash = R.choice((((250, 246, 240), (230, 60, 90)), ((250, 246, 240), (60, 120, 210)), ((250, 226, 236), (240, 150, 40))))
        up = R.choice((-1, 1))
        for g in (1.1, 0):
            q = lambda col: INK if g else col
            c.poly([(x - 4 - g, y + 6), (x + 4 + g, y + 6), (x + 6 + g, y + 21 + g), (x - 6 - g, y + 21 + g)], q(robe)); c.line(x - 2.6, y + 20, x - 4, 39, 2.6 + 2 * g, q((255, 220, 196))); c.line(x + 2.6, y + 20, x + 4 + up, 37, 2.6 + 2 * g, q((255, 220, 196)))
            c.line(x + up * 3, y + 8, x + up * 8, y - 2, 2.8 + 2 * g, q(robe)); c.line(x - up * 3, y + 8, x - up * 7, y + 13, 2.8 + 2 * g, q(robe)); c.ell(x, y + 2.4, 3.4 + g, 3.6 + g, q((255, 220, 196)))
        c.rect(x - 4.6, y + 12, x + 4.6, y + 15, sash); c.line(x + 3, y + 7, x - 4, y + 12, 1.8, sash)
        c.ell(x, y - 1, 6, 2.8, INK); c.ell(x, y - 1.4, 5, 2.2, (255, 214, 90))
        for d in (-3, 0, 3):
            c.ell(x + d, y - 3, 1.7, 1.7, R.choice(((255, 90, 130), (90, 190, 240), (250, 240, 110))))
    def shop(name, word, sub, bg, fg, wall):
        c = cell(name, 128, 80, wall)
        c.rect(0, 0, 128, 4, mix(wall, INK, .5)); c.rect(6, 33, 122, 48, INK); c.rect(7.4, 34.4, 120.6, 46.6, bg); c.text(word, 64, 40.8, 9.6, fg, fit=104, bold=.02)
        for k in range(4):
            windows(c, 8 + k * 30, 9, 30 + k * 30, 27, WARM if R.random() < .75 else None, 2)
        c.rect(4, 51, 124, 78, (255, 230, 172)); c.rect(4, 68, 124, 78, mix(WARM, (170, 80, 60), .4))
        for k in range(9):
            c.rect(4 + k * 15, 51, 5.2 + k * 15, 78, (84, 58, 64))
        c.rect(34, 51, 94, 60, bg); c.text(sub, 64, 55.6, 6.6, fg, fit=54, bold=.016); c.rect(0, 78, 128, 80, (110, 108, 126))
    shop("SHOP", "ほたて 陸奥湾食堂", "帆立貝焼き", (36, 84, 160), (255, 246, 226), (176, 170, 184)); shop("SHOP2", "りんごジュース 津軽屋", "地酒・土産", (190, 40, 48), (255, 236, 190), (206, 188, 172))
    c = cell("LAMPS", 128, 32, (255, 255, 255), 0)  # paper lamps on a rope
    c.line(0, 3, 64, 6, 1.6, INK); c.line(64, 6, 128, 3, 1.6, INK)
    for k in range(6):
        x, col = 11 + k * 21.3, ((255, 90, 70), (255, 244, 214))[k % 2]
        c.ell(x, 18, 8.4, 11, INK); c.ell(x, 18, 7.2, 9.8, col); c.ell(x - 1, 17, 4, 7, mix(col, (255, 250, 200), .6)); c.rect(x - 4, 6, x + 4, 8.6, INK); c.rect(x - 4, 27, x + 4, 29.6, INK); c.text("祭", x, 18, 8, (170, 26, 40) if k % 2 else (120, 10, 30), bold=.03)
    c = cell("STREET", 128, 128, (118, 114, 134))
    for r in range(8):
        c.rect(0, r * 16, 128, r * 16 + 1.2, (92, 90, 114))
        for k in range(8):
            x = k * 16 + (r & 1) * 8
            c.rect(x, r * 16, x + 1.2, r * 16 + 16, (92, 90, 114))
            if R.random() < .3: c.rect(x + 1.2, r * 16 + 1.2, min(128, x + 16), r * 16 + 16, R.choice(((134, 128, 144), (108, 104, 126))))
    for k in range(90):
        c.ell(R.random() * 128, R.random() * 128, 1.2, .9, R.choice(((255, 130, 120), (255, 226, 130), (150, 210, 250))), .9)
    water("BAY", (24, 40, 86), (120, 150, 206), 302, tint=((255, 170, 90), (255, 110, 100), (255, 226, 150)))
    c = cell("DELTA", 128, 128, (70, 84, 130))  # the triangular tower of the waterfront
    c.grad(0, 0, 128, 128, (90, 104, 150), (58, 70, 118), bands=4)
    for r in range(15):
        y = 4 + r * 8.2
        c.rect(0, y + 5.6, 128, y + 7, (150, 162, 200))
        for k in range(21):
            if R.random() < .7: c.rect(1 + k * 6.1, y, 5.8 + k * 6.1, y + 5, R.choice((WARM, WARM, COOL, (255, 236, 180))))
    c = cell("HULL", 128, 40, (242, 244, 250))  # old railway ferry kept as a museum
    c.rect(0, 20, 128, 40, (246, 196, 50)); c.rect(0, 19, 128, 21, (40, 50, 100)); c.rect(0, 36, 128, 40, (170, 50, 50)); c.text("陸奥丸", 100, 29, 8, (40, 50, 100), fit=36, bold=.02)
    for k in range(16):
        c.ell(6 + k * 7.8, 13.4, 2.2, 2.2, INK); c.ell(6 + k * 7.8, 13.4, 1.6, 1.6, WARM)
    c.rect(0, 5, 128, 6, (170, 176, 200))
    c = cell("CITY", 256, 72, (40, 46, 90), 0)
    x = -4
    while x < 256:
        w, h = R.uniform(16, 32), R.uniform(24, 66)
        w = min(w, 256 - x) if x + w > 246 else w
        col = R.choice(((52, 58, 106), (60, 66, 116), (46, 52, 98)))
        c.rect(x, 72 - h, x + w, 72, col); c.rect(x, 72 - h, x + w, 73.4 - h, mix(col, W, .25))
        for a in range(int((w - 3) / 5)):
            for b in range(int(h / 7)):
                if R.random() < .45: c.rect(x + 2.6 + a * 5, 76 - h + b * 7, x + 5.6 + a * 5, 79.4 - h + b * 7, WARM if R.random() < .75 else COOL)
        x += w + R.choice((0, 1, 2))


# ---- Shirakawa-go: thatched roofs as steep as praying hands, under the snow ----------------------------------------
def shirakawa():
    R = random.Random(311)
    rail(True)
    roadsign("白川郷", "Shirakawa-go", "2 km", "156")
    SNOW, BLUE = (240, 246, 255), (178, 194, 230)
    treeline((40, 60, 86), (74, 100, 122), (190, 208, 232), 315, snow=(238, 244, 255))
    c = cell("CEDAR", 64, 128, (40, 60, 80), 0)
    conifer(c, 32, 128, 126, 56, (34, 54, 76), (62, 90, 106), (110, 140, 146), R, SNOW)
    c = cell("FRONT", 128, 128, (118, 86, 74))  # front of the house: four floors of paper windows under the point
    for k in range(33):
        c.rect(k * 4, 0, k * 4 + .8, 128, (92, 66, 62))
    for y, n, w in ((97, 5, 20), (68, 4, 17), (43, 2, 18), (22, 1, 15)):
        c.rect(0, y + 21, 128, y + 25, (66, 46, 52)); c.rect(0, y - 4, 128, y - 1.6, (66, 46, 52))
        for k in range(n):
            x = 64 + (k - (n - 1) / 2) * (w + 5) - w / 2
            h = 20 if y > 60 else 16
            c.rect(x - 1.6, y - 1.6, x + w + 1.6, y + h + 1.6, (54, 38, 48)); c.rect(x, y, x + w, y + h, (255, 220, 142)); c.rect(x, y + h * .6, x + w, y + h, (255, 190, 104)); c.ell(x + w / 2, y + h * .5, w * .3, h * .3, (255, 246, 206), .8)
            for q in range(1, 4):
                c.rect(x + w * q / 4 - .5, y, x + w * q / 4 + .5, y + h, (104, 70, 62))
            for q in (1, 2):
                c.rect(x, y + h * q / 3 - .4, x + w, y + h * q / 3 + .4, (104, 70, 62))
    c.rect(0, 121, 128, 128, SNOW)
    for k in range(9):
        c.ell(k * 16, 121, 10, 3.4 + k % 3, SNOW)
    c = cell("SIDE", 128, 32, (112, 82, 72))
    for k in range(6):
        windows(c, 6 + k * 21, 6, 20 + k * 21, 22, (255, 214, 134) if k % 3 != 1 else None, 3)
    c.rect(0, 26, 128, 32, SNOW)
    c = cell("THATCH", 128, 96, SNOW)  # a metre of snow, straw showing at the eaves
    for k in range(60):
        x, y = R.random() * 128, R.random() * 78
        c.poly([(x, y), (x + 3, y + 9), (x + 1, y + 18), (x - 2, y + 9)], BLUE, .4)
    c.rect(0, 0, 128, 4, W)
    pts = [(x, 78 + 5 * math.sin(x * .21) + 2.4 * math.sin(x * .57 + 1)) for x in range(0, 129, 4)]
    c.poly([(x, y - 3) for x, y in pts] + [(128, 96), (0, 96)], BLUE); c.poly(pts + [(128, 96), (0, 96)], (120, 96, 86))
    for k in range(110):
        x = R.random() * 128
        c.line(x, 88, x + R.uniform(-1, 1), 96, 1, R.choice(((86, 66, 68), (160, 130, 106))), .9)
    for k in range(20):  # icicles
        x = 3 + k * 6.4
        c.poly([(x - 1, 90), (x + 1, 90), (x, 96)], (226, 240, 255))
    c = cell("SNOW", 128, 128, (222, 230, 248))
    for k in range(60):
        x, y, r = R.random() * 128, R.random() * 128, R.uniform(6, 18)
        for dx in (-128, 0, 128):
            for dy in (-128, 0, 128):
                c.ell(x + dx, y + dy, r, r * .4, R.choice(((236, 242, 254), (206, 218, 242), (244, 248, 255))), .6)
    for k in range(40):
        c.ell(R.random() * 128, R.random() * 128, .9, .7, W)
    c = cell("FIELD", 128, 128, (228, 236, 250))  # rice fields asleep: long pillows of snow
    for r in range(4):
        y = r * 32
        c.rect(0, y, 128, y + 5, (176, 192, 226)); c.rect(0, y + 5, 128, y + 9, (206, 218, 242)); c.rect(0, y + 27, 128, y + 32, (246, 250, 255))
    for k in range(26):
        x, y = R.random() * 128, R.random() * 128
        c.line(x, y, x + 1, y - 4, 1, (130, 110, 100)); c.line(x + 1, y, x + 3, y - 3, 1, (130, 110, 100))
    water("RIVER", (36, 82, 108), (170, 214, 226), 312)
    c = cell("BANK", 128, 32, (120, 124, 150))  # boulders of the river with their caps
    for k in range(22):
        x, r = k * 6 + R.uniform(-2, 2), R.uniform(6, 11)
        for dx in (-128, 0, 128):
            c.ell(x + dx, 28, r, r * .9, INK); c.ell(x + dx, 28, r - 1, r * .9 - 1, (124, 128, 156)); c.ell(x + dx, 28 - r * .4, r - 1.4, r * .5, SNOW)
    c.rect(0, 0, 128, 14, SNOW); c.rect(0, 13, 128, 15, BLUE)
    c = cell("SNOWLAMP", 48, 48, SNOW, 0)  # little snow hut with a candle
    c.ell(24, 40, 23, 34, INK); c.ell(24, 40, 21.6, 32.6, SNOW); c.poly([(30, 9), (44, 26), (45, 48), (33, 48)], BLUE, .7)
    c.glow(24, 36, 20, 18, (255, 190, 90), .8, 1.3); c.ell(24, 40, 11, 13, (255, 180, 80)); c.ell(24, 42, 7, 9, (255, 236, 160)); c.rect(0, 47, 48, 48, SNOW)
    c = cell("TEA", 96, 40, (112, 78, 64)); c.frame(0, 0, 96, 40, 2.2, (62, 42, 48)); c.text("合掌茶屋", 48, 15, 17, (255, 240, 206), fit=80, bold=.018); c.text("五平餅・甘酒", 48, 31, 7.4, (255, 206, 130), fit=70, bold=.014)


# ---- Mount Haruna: the pass, its hairpins, the lake at the top ---------------------------------------------------
def haruna():
    R = random.Random(321)
    rail(); kawara("ROOF", (72, 78, 106)); kawara("ROOF2", (104, 74, 76))
    roadsign("榛名山", "Mt. Haruna", "3 km", "33")
    treeline((44, 40, 62), (110, 62, 58), (206, 120, 70), 325, kind="round", density=20)
    maple_tree("MAPLE", (110, 44, 50), (200, 82, 52), (252, 168, 84), 326)
    c = cell("CEDAR", 64, 128, (30, 56, 64), 0)
    conifer(c, 32, 128, 126, 52, (24, 40, 58), (44, 74, 78), (96, 130, 108), R)
    c = cell("SLOPE", 128, 96, (136, 136, 152))  # hillside held by a grid of concrete
    for r in range(4):
        for k in range(5):
            x, y = 4 + k * 25.6, 3 + r * 24
            c.rect(x, y, x + 19, y + 18, (54, 62, 66))
            for q in range(26):
                c.ell(x + R.uniform(2, 17), y + R.uniform(2, 16), 3, 2, R.choice(((72, 92, 76), (96, 108, 78), (150, 96, 62), (62, 78, 74))))
            c.rect(x, y, x + 19, y + 2, (38, 40, 56))
    for k in range(5):
        c.rect(k * 25.6 - 3, 0, k * 25.6 - 1.6, 96, (170, 170, 184))
    c = cell("CHEVRON", 96, 32, (255, 206, 50))
    for k in range(4):
        x = 4 + k * 24
        c.poly([(x, 3), (x + 9, 3), (x + 19, 16), (x + 9, 29), (x, 29), (x + 10, 16)], (30, 28, 44))
    c.frame(0, 0, 96, 32, 1.4, (30, 28, 44))
    c = cell("HAIRPIN", 64, 80, (250, 250, 250), 0)  # warning diamond and the number of the bend
    c.poly([(32, 0), (62, 30), (32, 60), (2, 30)], INK); c.poly([(32, 2.4), (59.6, 30), (32, 57.6), (4.4, 30)], (255, 206, 50))
    c.line(25, 45, 25, 24, 5, INK); c.ell(32, 23, 9.4, 9.4, INK); c.ell(32, 23.6, 4.6, 4.8, (255, 206, 50)); c.rect(27.4, 24, 36.6, 32, (255, 206, 50)); c.line(39, 23, 39, 34, 5, INK); c.poly([(32.6, 33), (45.4, 33), (39, 43)], INK)
    c.rect(4, 61, 60, 79, INK); c.rect(5.4, 62.4, 58.6, 77.6, (240, 244, 250)); c.text("急カーブ", 32, 70.2, 9.6, (30, 40, 90), fit=48, bold=.024)
    c = cell("FANS", 128, 48, (90, 90, 120), 0)  # night owls who came to watch the cars go down
    for k in range(10):
        x, y = 7 + k * 12.6, R.uniform(9, 15)
        coat = R.choice(((206, 52, 60), (60, 92, 170), (236, 232, 226), (70, 70, 96), (240, 180, 60), (80, 140, 120)))
        hair = R.choice(((40, 32, 46), (110, 66, 50), (40, 32, 46), (190, 120, 60)))
        up = R.random() < .5
        for g in (1.2, 0):
            q = lambda col: INK if g else col
            c.rect(x - 3.8 - g, y + 17, x + 3.8 + g, 48, q((50, 56, 90))); c.rect(x - 5.4 - g, y + 5 - g, x + 5.4 + g, y + 20 + g, q(coat)); c.ell(x, y, 4.6 + g, 5 + g, q((250, 214, 188)))
            if up: c.line(x + 4.6, y + 8, x + 7.4, y - 5, 3 + 2 * g, q(coat)); c.ell(x + 7.6, y - 6, 1.8 + g, 1.8 + g, q((250, 214, 188)))
        c.ell(x, y - 2.2, 4.8, 3.6, hair); c.rect(x - .5, y + 6, x + .5, y + 19, mix(coat, INK, .4)); c.ell(x - 1.6, y + 1, .7, .9, INK); c.ell(x + 1.6, y + 1, .7, .9, INK)
    c = cell("BANNER", 32, 96, (206, 40, 50)); c.frame(0, 0, 32, 96, 1.8, W); c.vtext("峠最速", 16, 6, 90, 25, W, .024)
    c = cell("TOFU", 128, 72, (190, 178, 170))  # small tofu shop, already lit before dawn
    c.rect(0, 0, 128, 4, (70, 60, 74)); c.rect(4, 26, 124, 41, INK); c.rect(5.4, 27.4, 122.6, 39.6, (246, 244, 236)); c.text("白木とうふ店", 64, 33.8, 11, (30, 40, 80), fit=100, bold=.024)
    for k in range(3):
        windows(c, 10 + k * 40, 8, 36 + k * 40, 22, WARM if k == 1 else None, 3)
    c.rect(6, 44, 122, 70, (255, 232, 176))
    for k in range(6):
        c.rect(6 + k * 23, 44, 7.4 + k * 23, 70, (90, 66, 66))
    c.rect(31, 44, 76, 53, (40, 74, 150)); c.text("とうふ", 53, 48.8, 7.4, W, fit=36, bold=.02); c.rect(80, 58, 120, 70, (150, 170, 190)); c.rect(80, 57, 120, 60, W)
    c = cell("INN", 128, 72, (112, 76, 70))  # hot-spring inn of the stone steps
    for r in range(2):
        y = 5 + r * 34
        c.rect(0, y - 5, 128, y - 1, (62, 44, 54)); c.rect(0, y + 24, 128, y + 28, (150, 104, 84)); 
        for k in range(5):
            x = 4 + k * 25
            c.rect(x - 1, y, x + 21, y + 23, (60, 42, 50)); c.rect(x, y + 1, x + 20, y + 22, WARM if R.random() < .86 else (110, 90, 100)); c.rect(x, y + 14, x + 20, y + 22, (240, 160, 90), .6)
            for q in range(1, 4):
                c.rect(x + q * 5 - .5, y + 1, x + q * 5 + .5, y + 22, (92, 62, 60))
        for k in range(26):
            c.rect(k * 5, y + 24, k * 5 + 1, y + 28, (80, 54, 58))
    c.rect(40, 42, 88, 52, (40, 62, 120)); c.text("石段の湯", 64, 47, 8, (255, 244, 220), fit=42, bold=.02)
    c = cell("STEPS", 128, 128, (156, 150, 158))
    for r in range(16):
        c.rect(0, r * 8, 128, r * 8 + 2.6, (96, 92, 114)); c.rect(0, r * 8 + 2.6, 128, r * 8 + 4, (190, 184, 186))
        for k in range(5):
            x = k * 28 + (r % 3) * 8
            c.rect(x, r * 8 + 2.6, x + .9, r * 8 + 8, (110, 106, 126))
    c = cell("GRASS", 128, 128, (92, 104, 82))  # grass under a carpet of leaves
    for k in range(260):
        c.ell(R.random() * 128, R.random() * 128, R.uniform(3, 8), R.uniform(1.4, 3), R.choice(((76, 90, 76), (108, 116, 84), (120, 110, 78))), .7)
    for k in range(300):
        c.ell(R.random() * 128, R.random() * 128, 1.7, 1, R.choice(((214, 104, 58), (240, 164, 78), (170, 70, 54))), 1, R.random() * 3)
    water("LAKE", (30, 46, 90), (150, 166, 214), 322, tint=((255, 226, 160), (206, 214, 250)))
    c = cell("SWAN", 64, 64, W, 0)  # pedal boats asleep on the lake
    for g, col in ((1.8, INK), (0, (250, 250, 254))):
        c.poly([(4 - g, 44), (14, 36 - g), (52 + g, 38), (60 + g, 46), (52, 60 + g), (12, 60 + g)], col); c.line(48, 44, 50, 18, 7 + 2 * g, col, 1, 6 + 2 * g); c.line(50, 18, 56, 14, 7 + 2 * g, col, 1, 6 + 2 * g); c.rect(12 - g, 20 - g, 40 + g, 24 + g, col)
    c.rect(14, 24, 16, 38, INK); c.rect(36, 24, 38, 38, INK); c.rect(17, 30, 35, 38, (60, 80, 140)); c.rect(12, 20, 40, 24, (240, 100, 110)); c.poly([(57, 12), (63, 16), (57, 18)], (250, 170, 50)); c.ell(54, 12.6, 1.2, 1.2, INK); c.poly([(8, 48), (34, 46), (40, 54), (14, 56)], (200, 208, 232))
    c = cell("LANTERN", 24, 40, (255, 222, 150)); c.rect(0, 0, 24, 4, INK); c.rect(0, 36, 24, 40, INK); c.frame(0, 0, 24, 40, 1.4, INK); c.vtext("伊香保", 12, 5, 35, 9.6, (180, 36, 44), .03)


PAINT = rich.wrap(dict(AOMORI=aomori, SHIRAKAWA=shirakawa, HARUNA=haruna))

# ---- skies --------------------------------------------------------------------------------------------------------
ORB = dict(AOMORI=880, SHIRAKAWA=440, HARUNA=800)
HAZE = dict(AOMORI=240)


def firework(c, x, y, r, col, seed):
    R = random.Random(seed)
    c.glow(x, y, r * 1.5, r * 1.4, col, .4, 1.5, bands=6)
    for ring, n in ((1.0, 26), (.62, 16)):
        for k in range(n):
            a = 2 * math.pi * (k + R.random() * .4) / n
            q = r * ring
            x1, y1 = x + q * math.cos(a), y + q * math.sin(a) + r * .08
            c.line(x + q * .34 * math.cos(a), y + q * .34 * math.sin(a), x1, y1, .8, mix(col, W, .3), .9, 1.7); c.ell(x1, y1, 1.6, 1.6, mix(col, W, .75))
    c.ell(x, y, 2.4, 2.4, W)


def sky(c, place, time, R, colours):
    far, mid, near = colours
    dark = time in ("NIGHT", "STORM")
    if place == "AOMORI":
        ridge(c, 230, 34, far, 111); ridge(c, 243, 18, mid, 112)
        if time == "NIGHT":
            for k, (x, y, r, col) in enumerate(((350, 192, 27, (255, 110, 90)), (540, 176, 26, (255, 206, 90)), (292, 162, 22, (110, 190, 255)), (404, 164, 15, (150, 240, 170)), (610, 168, 17, (240, 130, 230)), (720, 190, 20, (255, 150, 90)))):
                firework(c, x, y, r, col, k)
        skyline(c, time, R, ((mix(mid, near, .4), 8, 30, .2), (near, 4, 16, .34)), (380, 520))
        x, y, line = 640, 236, dict(NIGHT=(206, 214, 246), DAWN=(226, 228, 240), DUSK=(120, 60, 90), STORM=(130, 136, 166))[time]
        c.rect(x - 90, y, x + 90, y + 2.4, line)  # the bay bridge: tall slender masts
        for s in (-1, 1):
            p = x + s * 36
            c.line(p - 5, 254, p, y - 44, 2.6, line, 1, 1.8); c.line(p + 5, 254, p, y - 44, 2.6, line, 1, 1.8)
            for q in range(8):
                for d in (-1, 1):
                    c.line(p, y - 42 + q * 2.6, p + d * (36 - q * 4), y, .7, line, .8)
        h = 82  # the triangular tower
        c.poly([(450 - 46, 254), (450, 254 - h), (450 + 46, 254)], mix(near, (90, 110, 180), .4)); c.poly([(450 + 8, 254), (450, 254 - h), (450 + 46, 254)], near)
        for q in range(14):
            y0 = 250 - q * 5.4
            w = 44 * (1 - (254 - y0) / h)
            for k in range(int(w * 2 / 4)):
                if R.random() < .72: c.rect(450 - w + 2 + k * 4, y0, 450 - w + 4.4 + k * 4, y0 + 2.2, WARM if R.random() < .7 else COOL, 1 if dark else .7)
        c.line(450, 254 - h, 450, 238 - h, 1.6, line); c.ell(450, 238 - h, 1.6, 1.6, (255, 80, 70))
        lights(c, 246, 252, 120, R, 60, 960)
    elif place == "SHIRAKAWA":
        snowy = dict(NIGHT=(170, 188, 230), DAWN=(236, 230, 240), DUSK=(246, 178, 156), STORM=(140, 152, 184))[time]
        H = ridge(c, 206, 84, mix(far, snowy, .7), 121)
        for k in range(230):
            x = R.random() * 1024
            c.poly([(x, H(x) + 1), (x + R.uniform(3, 10), H(x) + R.uniform(14, 40)), (x + 1, H(x) + 11)], mix(far, mid, .5), .6)
        ridge(c, 236, 50, mix(mid, snowy, .22), 122, trees=1.0); ridge(c, 250, 26, near, 123, trees=1.0)
        for k in range(17):  # the village at the foot of the mountains
            x, q = 300 + k * 18 + R.uniform(-5, 5), R.uniform(8, 13)
            c.poly([(x - q * .72, 254), (x, 254 - q * 1.7), (x + q * .72, 254)], INK); c.poly([(x - q * .5, 254), (x, 254 - q * 1.2), (x + q * .5, 254)], (255, 206, 120)); c.line(x, 254 - q * 1.75, x - q * .74, 254, 2.4, snowy); c.line(x, 254 - q * 1.75, x + q * .74, 254, 2.4, mix(snowy, mid, .3))
    elif place == "HARUNA":
        ridge(c, 236, 40, far, 131); ridge(c, 246, 26, mid, 132, trees=.5)
        body = dict(NIGHT=(66, 76, 140), DAWN=(120, 134, 170), DUSK=(150, 74, 92), STORM=(66, 74, 104))[time]
        X, w, h = 450, 170, 80  # the round cone over the lake, a small Fuji without snow
        f = lambda t: 254 - h * (math.exp(-(t / .46) ** 2) * .93 + .07 * max(0, 1 - abs(t)))
        c.poly([(X + w * t, f(t)) for t in np.linspace(-1, 1, 80)] + [(X + w, 256), (X - w, 256)], body)
        c.poly([(X + w * t, f(t)) for t in np.linspace(.02, 1, 50)] + [(X + w, 256), (X + w * .3, 256)], mix(body, INK, .25))
        for k in range(200):  # woods on its sides
            t = R.uniform(-.85, .85)
            y = f(t) + (254 - f(t)) * R.uniform(.12, 1)
            c.poly([(X + w * t - 2, y), (X + w * t, y - 5), (X + w * t + 2, y)], mix(body, near, .5), .7)
        c.line(X + 6, f(.03), X + 92, 250, .9, (214, 220, 240), .9); c.rect(X + 40, 208, X + 47, 213, (255, 110, 80)); c.rect(X - 6, f(0) - 4, X + 8, f(0) + 2, WARM)
        if dark:  # the plain far below, full of lights
            c.glow(800, 250, 260, 26, (255, 190, 110), .4, 1.2); lights(c, 243, 253, 900, R, 600, 1010)
        ridge(c, 254, 9, near, 133, trees=1.0)
