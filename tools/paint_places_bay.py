"""Pictures of the places of the Pacific coast: Yokohama, the Wangan with Daikoku, Hamamatsu. Part of paint_places.py, which lends
its tools (use) and calls PAINT[place] for the page and SKY[place] for the skies. Every shop and company is invented."""
import math, random
import numpy as np


def use(tools):
    for k in ("Cell", "INK", "mix", "W", "WARM", "COOL", "DARK", "cell", "rail", "kawara", "conifer", "leafy", "treeline", "roadsign", "windows", "water",
              "HILLS", "base_sky", "orb", "clouds", "ridge", "lights", "skyline", "haze"):
        globals()[k] = tools[k]


NEON = ((255, 96, 130), (255, 200, 90), (110, 226, 255), (150, 250, 170), (220, 130, 255))


def big_wheel(c, x, y, r, time="NIGHT", spokes=16, s=1.0):
    """ferris wheel, all its lights on, a clock in the middle; s: thickness of the lines"""
    leg = (214, 220, 244)
    for d in (-1, 1):
        c.line(x, y, x + d * r * .5, y + r * 1.16, 3.4 * s, INK); c.line(x, y, x + d * r * .5, y + r * 1.16, 1.9 * s, leg)
    for k in range(spokes):
        a = k * 2 * math.pi / spokes
        col = NEON[k * 5 // spokes]
        c.line(x, y, x + r * math.cos(a), y + r * math.sin(a), 1.1 * s, mix(col, INK, .15))
        for q in (.42, .62, .8):
            c.ell(x + r * q * math.cos(a), y + r * q * math.sin(a), 1.25 * s, 1.25 * s, mix(col, W, .5))
    n = spokes * 4
    for q, w, dark in ((1, 4.2, 1), (1, 2.2, 0), (.88, 1.2, 0)):
        for k in range(n):
            a, b = k * 2 * math.pi / n, (k + 1.1) * 2 * math.pi / n
            col = INK if dark else NEON[k * 5 // n]
            c.line(x + r * q * math.cos(a), y + r * q * math.sin(a), x + r * q * math.cos(b), y + r * q * math.sin(b), w * s, col)
    for k in range(spokes):  # cabins
        a = (k + .5) * 2 * math.pi / spokes
        px, py = x + r * 1.06 * math.cos(a), y + r * 1.06 * math.sin(a) + 1.6 * s
        c.ell(px, py, 3.7 * s, 3.9 * s, INK); c.ell(px, py, 2.7 * s, 2.9 * s, NEON[(k * 3) % 5]); c.rect(px - 1.9 * s, py - 1.2 * s, px + 1.9 * s, py + .4 * s, (255, 246, 214))
    c.ell(x, y, r * .27, r * .2, INK); c.ell(x, y, r * .24, r * .17, (28, 30, 70))


def sail(c, x, base, w, h, front, side, lit):
    """hotel in the shape of a sail full of wind"""
    P = [(x - w * .5, base)] + [(x - w * .5 + w * (1 - (1 - t) ** .5) * .95, base - h * t) for t in np.linspace(0, 1, 14)] + [(x + w * .5, base - h * .97), (x + w * .5, base)]
    c.poly(P, front); c.poly([(x + w * .3, base), (x + w * .42, base - h * .985), (x + w * .5, base - h * .97), (x + w * .5, base)], side)
    for r in range(int(h // 4.4) - 1):
        y = base - 4 - r * 4.4
        t = (base - y) / h
        x0 = x - w * .5 + w * (1 - (1 - t) ** .5) * .95 + 2
        q = x0
        while q < x + w * .28:
            if (int(q * 7) * 31 + r * 17) % 10 < 5: c.rect(q, y, q + 2, y + 2, lit)
            q += 3.6


def landmark(c, x, base, w, h, wall, side, lit, R):
    """the great tower: broad foot, notched corners, a crown of light"""
    c.poly([(x - w * .5, base), (x - w * .42, base - h * .5), (x - w * .38, base - h * .86), (x + w * .38, base - h * .86), (x + w * .42, base - h * .5), (x + w * .5, base)], wall)
    c.poly([(x + w * .14, base), (x + w * .12, base - h * .86), (x + w * .38, base - h * .86), (x + w * .42, base - h * .5), (x + w * .5, base)], side)
    c.rect(x - w * .3, base - h, x + w * .3, base - h * .85, wall); c.rect(x + w * .1, base - h, x + w * .3, base - h * .85, side)
    c.rect(x - w * .4, base - h * .885, x + w * .4, base - h * .86, lit); c.rect(x - w * .3, base - h, x + w * .3, base - h * .985, lit)
    y = base - 5
    while y > base - h * .84:
        for q in range(int(w * .8 / 3.4)):
            if R.random() < .46: c.rect(x - w * .38 + q * 3.4, y, x - w * .38 + q * 3.4 + 1.9, y + 2, lit)
        y -= 4.4
    for s in (-1, 1): c.ell(x + s * w * .3, base - h - 1.4, 1.5, 1.5, (255, 80, 70))


# ---- Yokohama: the big wheel, the sail, red brick warehouses, the old white ship -------------------------------------
def yokohama():
    R = random.Random(601)
    rail(); kawara("ROOF", (92, 84, 96)); kawara("ROOF2", (40, 116, 110))
    roadsign("横浜", "Yokohama", "3 km", "K1")
    c = cell("BANK", 256, 112, (24, 26, 62), 0)  # the new town across the water
    for x, w, h in ((0, 22, 34), (22, 18, 46), (118, 20, 38), (138, 16, 30), (222, 18, 42), (240, 16, 30)):
        c.rect(x, 112 - h, x + w, 112, (50, 56, 108)); c.rect(x + w - 4, 112 - h, x + w, 112, (38, 40, 86))
        for r in range(int(h // 5) - 1):
            for q in range(int(w // 4)):
                if R.random() < .5: c.rect(x + 1.6 + q * 4, 112 - h + 4 + r * 5, x + 3.8 + q * 4, 112 - h + 6.4 + r * 5, R.choice((WARM, WARM, COOL)))
    landmark(c, 62, 112, 34, 100, (92, 104, 164), (62, 70, 128), (255, 226, 160), R)
    for k, h in enumerate((74, 62, 50)):  # three towers in steps, tops like waves
        x = 86 + k * 16
        c.poly([(x, 112), (x, 116 - h), (x + 4, 112 - h), (x + 10, 113 - h), (x + 15, 118 - h), (x + 15, 112)], (112, 112, 166)); c.rect(x + 11, 118 - h, x + 15, 112, (76, 76, 134))
        for r in range(int(h // 5) - 2):
            for q in range(3):
                if R.random() < .6: c.rect(x + 1.6 + q * 3.2, 122 - h + r * 5, x + 3.6 + q * 3.2, 124.4 - h + r * 5, WARM)
    sail(c, 196, 112, 44, 66, (214, 218, 240), (150, 154, 200), (255, 206, 120))
    c.rect(0, 106, 256, 112, (112, 82, 90)); 
    for k in range(32): c.rect(k * 8 + 2, 104, k * 8 + 5, 107, (255, 232, 170))
    c = cell("WATER", 128, 128, (22, 34, 82))
    for k in range(40):
        x, col = R.random() * 128, R.choice(NEON + ((255, 226, 160), (120, 150, 220)))
        for r in range(16):
            if R.random() < .5: continue
            y, l = r * 8 + R.uniform(-4, 4), R.uniform(3, 10)
            for dx in (-128, 0, 128): c.poly([(x + dx - l, y), (x + dx, y - 1.2), (x + dx + l, y), (x + dx, y + 1.2)], col, R.uniform(.2, .7))
    c = cell("PAVE", 128, 128, (134, 82, 78))  # quay paved with brick, a line of light stone
    for r in range(16):
        for k in range(8):
            x = k * 16 + (r & 1) * 8
            for dx in (0, -128): c.rect(x + dx + .7, r * 8 + .7, x + dx + 15.3, r * 8 + 7.3, ((150, 92, 84), (136, 82, 78), (122, 74, 76), (158, 104, 92))[R.randrange(4)])
    c.rect(0, 0, 9, 128, (190, 178, 176)); c.rect(9, 0, 10.4, 128, (84, 56, 66))
    c = cell("WARE", 192, 72, (166, 74, 62))  # red brick warehouse: arches, white bands, iron galleries
    for r in range(18):
        for k in range(25):
            x = k * 8 + (r & 1) * 4
            if (k * 7 + r * 13) % 5 < 2: c.rect(x, r * 4, x + 7, r * 4 + 3.2, R.choice(((184, 88, 70), (146, 62, 56), (176, 80, 66))))
    for y in (0, 33, 66): c.rect(0, y, 192, y + 4, (226, 206, 190)); c.rect(0, y + 4, 192, y + 5, (92, 42, 48))
    for k in range(8):
        x = 6 + k * 23.4
        for y0, y1 in ((9, 31), (42, 66)):
            c.ell(x + 8, y0 + 4, 9.4, 5.6, (226, 206, 190)); c.rect(x - 1.4, y0 + 4, x + 17.4, y1, (92, 42, 48)); c.ell(x + 8, y0 + 4.6, 7.8, 4.2, WARM); c.rect(x + .2, y0 + 4.6, x + 15.8, y1 - .6, WARM); c.rect(x + .2, (y0 + y1) / 2 + 2, x + 15.8, y1 - .6, (232, 148, 88))
            for q in (5, 10.4): c.rect(x + q, y0 + 1, x + q + 1, y1, (70, 40, 48))
            c.rect(x, (y0 + y1) / 2 + 1, x + 16, (y0 + y1) / 2 + 2, (70, 40, 48))
    c = cell("WHEEL", 176, 192, W, 0); big_wheel(c, 88, 86, 76, spokes=16); c.text("21:07", 88, 86, 13, (255, 214, 110), fit=30, bold=.02)
    c.rect(38, 178, 138, 192, INK); c.rect(40, 180, 136, 192, (210, 70, 90)); c.text("COSMO LAND", 88, 186, 8, (255, 246, 220), fit=84, bold=.018)
    c = cell("SHIP", 160, 112, W, 0)  # the old four-masted training ship
    c.poly([(4, 84), (156, 80), (146, 106), (18, 106)], INK); c.poly([(8, 85.6), (152, 82), (144, 97), (15, 98)], (244, 244, 250)); c.poly([(15, 98), (144, 97), (143, 104.6), (19, 104.6)], (56, 92, 130)); c.rect(12, 90, 146, 91.4, (210, 176, 90)); c.line(4, 85, -2, 76, 2, INK)
    for x, h in ((34, 66), (66, 78), (98, 78), (128, 62)):
        c.line(x, 84, x, 84 - h, 2.8, INK); c.line(x, 84, x, 85 - h, 1.4, (232, 206, 150))
        for q in range(5):
            y, l = 78 - h * (.12 + q * .17), 15 - q * 2
            c.line(x - l, y, x + l, y, 1.8, INK); c.line(x - l + .5, y, x + l - .5, y, .8, (232, 206, 150)); c.rect(x - l + 2, y + .8, x + l - 2, y + 2.8, (246, 244, 240))
        c.line(x, 84 - h, x - 16, 84, .7, (150, 156, 196)); c.line(x, 84 - h, x + 16, 84, .7, (150, 156, 196))
    for k in range(5):  # lamps from mast to mast
        for q in range(9):
            t = q / 8
            x0, x1 = (4, 34, 66, 98, 128)[k], (34, 66, 98, 128, 156)[k]; y0, y1 = (80, 18, 6, 6, 22)[k], (18, 6, 6, 22, 80)[k]
            c.ell(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t + 9 * t * (1 - t) * 2, 1.3, 1.3, (255, 232, 150))
    c = cell("GATE", 128, 40, (30, 86, 150)); c.frame(0, 0, 128, 40, 3, (250, 204, 90)); c.rect(24, 7, 104, 33, (24, 40, 96)); c.text("中華街", 64, 20, 21, (255, 222, 110), fit=74, bold=.018)
    for x in (13, 115): c.ell(x, 20, 6.6, 6.6, (250, 204, 90)); c.ell(x, 20, 4, 4, (200, 50, 56))
    c = cell("BUN", 96, 56, (255, 226, 150)); c.rect(0, 0, 96, 17, (200, 40, 46)); c.text("豚まん 龍福", 48, 8.6, 11, (255, 240, 200), fit=86, bold=.016); c.rect(0, 40, 96, 56, (150, 44, 46)); c.rect(0, 40, 96, 42, (250, 204, 90))
    for k in range(4):
        x = 13 + k * 23.4
        c.rect(x - 10, 31, x + 10, 40, (186, 130, 76)); c.rect(x - 10, 34.6, x + 10, 35.8, (120, 78, 56)); c.ell(x, 29, 8.4, 6.4, INK); c.ell(x, 29, 7.4, 5.4, (255, 250, 240)); c.line(x, 24, x, 28, 1.4, (206, 190, 190))
    c = cell("BLOCK", 80, 160, (150, 142, 156)); c.grad(0, 0, 80, 160, (112, 112, 152), (168, 156, 164))
    for r in range(13):
        c.rect(0, r * 12.3 + 10, 80, r * 12.3 + 11.4, (206, 196, 204))
        for k in range(5): c.rect(3 + k * 15.6, r * 12.3 + 2, 14 + k * 15.6, r * 12.3 + 9, (WARM if R.random() < .75 else COOL) if R.random() < .55 else (44, 46, 88))
    c = cell("GINKGO", 80, 112, (220, 180, 70), 0)  # avenue of ginkgo trees
    c.line(40, 112, 40, 60, 7, INK); c.line(40, 112, 40, 60, 4.4, (112, 84, 82))
    q = random.Random(6); leafy(c, 40, 48, 34, INK, INK, INK, q, 40, 1.24); q = random.Random(6); leafy(c, 40, 48, 32, (150, 104, 56), (220, 166, 66), (252, 216, 110), q, 60, 1.24)


# ---- Wangan: the bay at night, cranes, refineries, the great bridge, the Daikoku car park --------------------------------
def wangan():
    R = random.Random(701)
    rail()
    roadsign("大黒ふ頭", "Daikoku Futo", "2 km", "B")
    c = cell("WATER", 128, 128, (14, 30, 60))
    for k in range(30):
        x, col = R.random() * 128, R.choice(((255, 170, 80), (255, 200, 120), (120, 220, 220), (255, 110, 70), (90, 130, 190)))
        for r in range(16):
            if R.random() < .5: continue
            y, l = r * 8 + R.uniform(-4, 4), R.uniform(3, 9)
            for dx in (-128, 0, 128): c.poly([(x + dx - l, y), (x + dx, y - 1.1), (x + dx + l, y), (x + dx, y + 1.1)], col, R.uniform(.15, .6))
    c = cell("PLANT", 256, 112, (24, 30, 56), 0)  # refinery: pipes, columns, flare, hundreds of lamps
    def tower(x, w, h, col):
        c.rect(x - w - .8, 112 - h - .8, x + w + .8, 112, INK); c.rect(x - w, 112 - h, x + w, 112, col); c.rect(x - w, 112 - h, x - w * .4, 112, mix(col, W, .3))
        for r in range(int(h // 11)):
            c.rect(x - w - 1.6, 112 - h + 4 + r * 11, x + w + 1.6, 112 - h + 5.2 + r * 11, INK); c.ell(x + w + 1, 112 - h + 3 + r * 11, 1.4, 1.4, (255, 236, 180)); c.ell(x - w - 1, 112 - h + 3 + r * 11, 1.2, 1.2, (255, 200, 110))
    for k in range(26):
        x, h = k * 10 + R.uniform(-2, 2), R.uniform(16, 34)
        c.rect(x, 112 - h, x + 9, 112, (40, 48, 82)); c.line(x, 112 - h, x + 9, 112, .9, (70, 82, 122)); c.line(x + 9, 112 - h, x, 112, .9, (70, 82, 122))
        for q in range(4): c.ell(x + R.uniform(0, 9), 112 - R.uniform(3, h), 1.1, 1.1, R.choice(((255, 226, 160), (255, 180, 90), (180, 240, 240))))
    for x, w, h in ((18, 5, 62), (34, 3.6, 78), (48, 4, 50), (104, 5, 70), (120, 3.4, 58), (168, 6, 54), (184, 3.4, 82), (232, 4.6, 66)): tower(x, w, h, R.choice(((128, 136, 170), (104, 114, 152), (150, 150, 176))))
    for x in (76, 208):  # striped chimneys, one with its flare
        c.poly([(x - 4.6, 112), (x - 2.8, 16), (x + 2.8, 16), (x + 4.6, 112)], INK)
        for q in range(6): c.poly([(x - 3.8 + q * .12, 112 - q * 16), (x - 3.6 + q * .12, 98 - q * 16), (x + 3.6 - q * .12, 98 - q * 16), (x + 3.8 - q * .12, 112 - q * 16)], (230, 232, 244) if q & 1 else (220, 70, 56))
        if x == 76: c.poly([(x - 3, 16), (x - 5, 8), (x, 0), (x + 2, 5), (x + 6, 3), (x + 3, 16)], (255, 130, 50)); c.poly([(x - 1.4, 16), (x - 1, 8), (x + 2, 7), (x + 1.6, 16)], (255, 236, 150))
    for x in (140, 154): c.ell(x, 100, 10, 12, INK); c.ell(x, 100, 9, 11, (176, 184, 208)); c.ell(x - 2, 97, 5, 6, (224, 228, 240))
    for y in (92, 100, 105): c.rect(0, y, 256, y + 1.8, (150, 128, 120)); c.rect(0, y + 1.8, 256, y + 2.6, INK)
    c = cell("PARK", 128, 128, (66, 66, 90))  # car park, white bays, oil and skid marks
    for k in range(5): c.line(R.random() * 128, R.random() * 128, R.random() * 128, R.random() * 128, 3, (50, 50, 74), .6)
    for k in range(4): c.rect(k * 32, 0, k * 32 + 1.8, 52, (214, 214, 226)); c.rect(k * 32, 76, k * 32 + 1.8, 128, (214, 214, 226))
    c.rect(0, 0, 128, 1.8, (214, 214, 226)); c.poly([(60, 60), (78, 60), (78, 57), (88, 64), (78, 71), (78, 68), (60, 68)], (214, 214, 226))
    c = cell("YARD", 128, 128, (88, 88, 104))
    for r in range(4):
        for k in range(4): c.rect(k * 32 + .8, r * 32 + .8, k * 32 + 31.2, r * 32 + 31.2, R.choice(((96, 96, 112), (82, 82, 100), (90, 90, 108))))
    c.rect(20, 0, 23, 128, (226, 186, 70)); c.rect(100, 0, 103, 128, (226, 186, 70))
    c = cell("BOXES", 128, 96, (60, 60, 90))  # stacked containers
    names = ["KUROSHIO", "NEKO LINE", "ORCA", "TANUKI SEA", "KAIDO", "HOSHI", "TSUKI", "RYUGU"]
    for r in range(4):
        for k in range(2):
            col = ((196, 62, 54), (44, 104, 160), (224, 140, 50), (54, 130, 104), (150, 66, 110), (214, 210, 214), (60, 80, 130), (190, 80, 60))[(r * 3 + k * 5) % 8]
            x, y = k * 64, r * 24
            c.rect(x, y, x + 64, y + 24, INK); c.rect(x + 1, y + 1, x + 63, y + 23, col)
            for q in range(12): c.rect(x + 3 + q * 5.1, y + 3, x + 4.8 + q * 5.1, y + 21, mix(col, INK, .22))
            c.rect(x + 10, y + 7, x + 54, y + 17, col); c.text(names[(r * 2 + k) % 8], x + 32, y + 12, 8, (40, 40, 70) if col[0] > 210 and col[1] > 200 else W, fit=42, bold=.02)
    c = cell("CRANE", 176, 160, W, 0)  # gantry crane, red and white, its arm over the water
    def beam(x0, y0, x1, y1, w, col): c.line(x0, y0, x1, y1, w + 2, INK); c.line(x0, y0, x1, y1, w, col)
    RED, WH = (230, 76, 54), (240, 236, 240)
    for x in (66, 112): beam(x, 160, x, 52, 5, RED); beam(x, 52, x, 40, 5, WH)
    beam(66, 118, 112, 118, 4, RED); beam(66, 118, 112, 60, 2, WH); beam(66, 60, 112, 118, 2, WH)
    for k in range(8): beam(4 + k * 21, 54, 25 + k * 21, 54, 6, RED if k & 1 else WH)
    beam(66, 52, 90, 8, 4, RED); beam(112, 52, 90, 8, 4, RED); beam(90, 8, 8, 52, 1.2, WH); beam(90, 8, 168, 52, 1.2, WH); beam(90, 8, 44, 52, 1.2, WH)
    c.rect(120, 40, 146, 52, INK); c.rect(121.4, 41.4, 144.6, 50.6, WH); c.rect(24, 58, 40, 70, INK); c.rect(25.4, 59.4, 38.6, 68.6, WARM)
    for x in (30, 34): c.line(x, 70, x, 104, 1, INK)
    c.rect(18, 104, 46, 116, INK); c.rect(19.4, 105.4, 44.6, 114.6, (44, 104, 160))
    for x, y in ((90, 6), (5, 50), (170, 50)): c.ell(x, y, 3.4, 3.4, INK); c.ell(x, y, 2.4, 2.4, (255, 80, 70))
    for k in range(6): c.ell(14 + k * 28, 60, 1.8, 1.8, (255, 240, 190))
    c = cell("CARGO", 192, 64, W, 0)
    c.poly([(2, 34), (190, 34), (180, 62), (12, 62)], INK); c.poly([(5, 35.6), (187, 35.6), (181, 52), (9, 52)], (40, 74, 110)); c.poly([(9, 52), (181, 52), (178, 60.6), (13, 60.6)], (180, 56, 52)); c.text("NEKO LINE", 70, 44, 10, (236, 240, 250), bold=.02)
    for k in range(14):
        for r in range(1 + (k * 5 % 3)): c.rect(16 + k * 9.4, 27 - r * 7, 25 + k * 9.4, 34.4 - r * 7, INK); c.rect(16.7 + k * 9.4, 27.7 - r * 7, 24.4 + k * 9.4, 33.6 - r * 7, R.choice(((206, 72, 60), (60, 120, 170), (230, 150, 60), (70, 140, 110), (214, 210, 220))))
    c.rect(154, 6, 176, 35, INK); c.rect(155.2, 7.2, 174.8, 35, (240, 240, 248))
    for r in range(4):
        for k in range(4): c.rect(157 + k * 4.4, 10 + r * 6, 160 + k * 4.4, 13 + r * 6, WARM)
    c = cell("PA", 192, 56, (226, 228, 238))  # rest area: glass front, shops, its name in neon
    c.rect(0, 0, 192, 18, (26, 30, 66)); c.text("大黒PA", 50, 9.4, 13, (130, 240, 255), fit=80, bold=.02); c.text("DAIKOKU PARKING", 138, 9.4, 7.6, (255, 130, 180), fit=92, bold=.016); c.rect(0, 17, 192, 18.4, (130, 240, 255)); c.rect(0, 20, 192, 54, (255, 238, 186))
    for k in range(13): c.rect(k * 16 - .8, 18, k * 16 + .8, 56, (70, 74, 110))
    for k, (s, col) in enumerate((("ラーメン", (206, 50, 50)), ("カレー", (220, 130, 40)), ("売店", (40, 120, 120)))): c.rect(18 + k * 52, 24, 58 + k * 52, 33, col); c.text(s, 38 + k * 52, 28.6, 7, W, fit=34, bold=.016)
    for k in range(9): c.ell(12 + k * 21, 42, 2.6, 3, (60, 46, 66)); c.rect(9 + k * 21, 45, 15 + k * 21, 54, R.choice(((60, 70, 120), (150, 60, 70), (70, 70, 80))))
    c = cell("VEND", 96, 48, INK)
    for k in range(4):
        x, col = k * 24, ((210, 54, 54), (50, 110, 190), (236, 236, 244), (40, 150, 120))[k]
        c.rect(x + 1, 1, x + 23, 47, col); c.rect(x + 3, 4, x + 21, 27, (255, 252, 232)); c.rect(x + 4, 37, x + 20, 43, INK)
        for r in range(3):
            for q in range(5): c.rect(x + 4 + q * 3.4, 5.4 + r * 7.2, x + 6.4 + q * 3.4, 10.6 + r * 7.2, R.choice(((210, 60, 60), (50, 120, 180), (240, 180, 60), (60, 150, 100), (120, 70, 50))))
    def tail(name, body, lamp, plate, round_):  # back of a tuned car
        c = cell(name, 64, 32, body); c.rect(0, 0, 64, 3, mix(body, W, .4)); c.rect(0, 24, 64, 32, mix(body, INK, .55)); c.rect(5, 6, 59, 17, (40, 30, 52))
        for x in ((13, 23, 41, 51) if round_ else (12, 52)):
            if round_: c.ell(x, 11.5, 4.6, 4.6, lamp); c.ell(x, 11.5, 2, 2, (255, 210, 170))
            else: c.rect(x - 7, 8, x + 7, 15, lamp); c.rect(x - 5, 10, x + 5, 12, (255, 210, 170))
        c.rect(25, 18, 39, 24.6, (250, 246, 220)); c.text(plate, 32, 21.4, 4.6, (30, 90, 70), fit=12); c.ell(50, 28.6, 4.4, 2.8, INK); c.ell(50, 28.6, 3, 1.8, (170, 176, 196))
    tail("TAIL1", (60, 76, 170), (255, 60, 50), "11-34", True); tail("TAIL2", (236, 232, 236), (255, 70, 50), "8-60", False); tail("TAIL3", (214, 160, 40), (255, 60, 50), "2-54", True)
    c = cell("STEEL", 32, 128, (206, 212, 230))
    for k in range(8): c.rect(0, k * 16, 32, k * 16 + 1.2, (132, 138, 170)); c.rect(3, k * 16 + 4, 5, k * 16 + 12, (238, 242, 250))
    c.rect(26, 0, 32, 128, (156, 162, 192))


# ---- Hamamatsu: the lake and its red gate, kites, eel, mandarins, pianos ---------------------------------------------------
def hamamatsu():
    R = random.Random(801)
    rail(); kawara("ROOF", (70, 88, 112))
    treeline((30, 62, 52), (54, 98, 66), (246, 160, 66), 802, kind="round", density=18)
    roadsign("浜松", "Hamamatsu", "6 km", "E1")
    water("LAKE", (44, 92, 126), (190, 216, 216), 803, n=84)
    c = cell("MIKAN", 128, 128, (134, 118, 92))  # rows of mandarin trees full of fruit
    for r in range(4):
        c.rect(0, r * 32 + 27, 128, r * 32 + 32, (158, 146, 136)); c.rect(0, r * 32 + 31, 128, r * 32 + 32, (84, 74, 84))
        for k in range(5):
            x, y = 12.8 + k * 25.6, r * 32 + 13
            c.ell(x, y + 2, 12.4, 11.6, (50, 52, 58)); leafy(c, x, y, 11, (30, 72, 54), (62, 118, 66), (128, 174, 84), R, 26, .9)
            for q in range(11):
                a, d = R.random() * 6.283, R.random() ** .5 * 9
                c.ell(x + d * math.cos(a), y + d * math.sin(a) * .85, 1.9, 1.8, INK); c.ell(x + d * math.cos(a), y + d * math.sin(a) * .85 - .2, 1.5, 1.4, (255, 150, 40))
    c = cell("POND", 128, 128, (96, 104, 96))  # eel ponds with their paddle wheels
    for x, y in ((4, 4), (68, 4), (4, 68), (68, 68)):
        c.rect(x, y, x + 56, y + 56, INK); c.rect(x + 1.4, y + 1.4, x + 54.6, y + 54.6, (52, 104, 112))
        for q in range(7): c.poly([(x + 6 + q * 3, y + 8 + q * 6), (x + 20 + q * 3, y + 6.8 + q * 6), (x + 32 + q * 2, y + 8 + q * 6), (x + 20 + q * 3, y + 9.2 + q * 6)], (130, 184, 184), .8)
        c.ell(x + 40, y + 16, 7, 5, (220, 240, 240)); c.rect(x + 34, y + 14.6, x + 46, y + 17.4, (70, 70, 90))
    c = cell("EELSHOP", 160, 64, (92, 62, 58))  # eel restaurant: dark wood, white cloth, smoke
    c.rect(0, 0, 160, 5, (56, 38, 46)); 
    for k in range(5): windows(c, 5 + k * 31, 20, 30 + k * 31, 58, WARM, 5)
    for k in range(6): c.rect(46 + k * 11.4, 16, 56.6 + k * 11.4, 34, (36, 52, 104))
    c.ell(80, 25, 9, 8, (244, 240, 228)); c.text("う", 80, 25.4, 13, (36, 52, 104), bold=.02); c.rect(0, 58, 160, 64, (120, 112, 120)); c.rect(0, 13, 160, 15, (56, 38, 46))
    c = cell("EEL", 160, 56, W, 0)  # the eel of the sign, long and proud
    P = [(12 + 136 * t, 30 + 13 * math.sin(t * 9.2 + .4)) for t in np.linspace(0, 1, 44)]
    for g, col, dy in ((3, INK, 0), (0, (66, 76, 108), 0), (-3.4, (244, 214, 150), 3.6)):
        for k, (p, q) in enumerate(zip(P, P[1:])):
            t = k / 43; w = 13.6 * min(1, .75 + t * 6) * (1 - t ** 3 * .8)
            c.line(p[0], p[1] + dy, q[0], q[1] + dy, max(1, w + g * 1.6), col)
    hx, hy = P[0]; c.ell(hx + 2, hy, 11.6, 9.4, INK); c.ell(hx + 2, hy, 10, 7.8, (66, 76, 108)); c.ell(hx, hy + 3.6, 7.6, 3.4, (244, 214, 150)); c.ell(hx - .6, hy - 2.6, 3, 3, W); c.ell(hx - 1.2, hy - 2.4, 1.5, 1.7, INK); c.line(hx - 6, hy + 2.6, hx + 5, hy + 3.4, 1.2, INK); c.poly([(hx + 14, hy + 5), (hx + 22, hy + 13), (hx + 22, hy + 6)], (96, 108, 146))
    c = cell("NOBORI", 32, 96, (36, 52, 104)); c.frame(0, 0, 32, 96, 2, (250, 226, 170)); c.vtext("うなぎ", 16, 8, 88, 24, (255, 246, 220), .02)
    c = cell("NOBORI2", 32, 96, (226, 70, 50)); c.frame(0, 0, 32, 96, 2, (255, 236, 190)); c.vtext("浜松餃子", 16, 6, 90, 19, (255, 246, 214), .018)
    c = cell("KEYS", 128, 40, (250, 248, 242))
    for k in range(15): c.rect(k * 9.14 - .6, 0, k * 9.14 + .6, 40, (110, 106, 126))
    for k in range(14):
        if k % 7 not in (2, 6): c.rect(k * 9.14 + 6.4, 0, k * 9.14 + 12, 24, INK); c.rect(k * 9.14 + 7.4, 0, k * 9.14 + 8.6, 21, (92, 92, 120))
    c.rect(0, 0, 128, 2.4, (190, 40, 60))
    c = cell("BRAND", 128, 32, (20, 20, 40)); c.text("KAWAHA PIANO", 64, 16, 14, (255, 220, 130), fit=114, bold=.018)
    c = cell("HALL", 96, 160, (196, 190, 206))  # the tower in the shape of a harmonica
    c.grad(0, 0, 96, 160, (170, 168, 198), (214, 204, 206))
    for r in range(17):
        for k in range(8):
            c.rect(4 + k * 11.4, 13 + r * 8.6, 12.4 + k * 11.4, 19.6 + r * 8.6, (WARM if R.random() < .7 else COOL) if R.random() < .5 else (52, 54, 96))
    for x in (0, 47, 94): c.rect(x, 0, x + 2.4, 160, (124, 120, 156))
    c.rect(0, 0, 96, 10, (86, 82, 122))
    for k in range(12): c.rect(2 + k * 7.9, 2.4, 7.4 + k * 7.9, 7.6, (255, 226, 150))
    c = cell("HOUSE", 128, 56, (212, 202, 190)); c.rect(0, 36, 128, 56, (104, 84, 84)); c.rect(0, 0, 128, 3, (70, 56, 64))
    windows(c, 8, 12, 40, 50, WARM, 4); windows(c, 52, 12, 84, 50, mix(WARM, W, .3), 4); windows(c, 96, 14, 120, 34, None, 3)
    def kite(name, bg, ink, s, art):  # great square kites of the May festival, one for each quarter of the town
        c = cell(name, 72, 88, W, 0)
        c.rect(1, 1, 71, 71, INK); c.rect(2.6, 2.6, 69.4, 69.4, bg)
        if art == "sun": c.ell(36, 36, 26, 26, (226, 54, 48))
        if art == "wave":
            c.rect(2.6, 58, 69.4, 69.4, (40, 96, 170))
            for k in range(5): c.ell(10 + k * 13, 59, 6, 6, (40, 96, 170)); c.ell(9 + k * 13, 57.4, 3.4, 2.6, W)
        if art == "split": c.poly([(2.6, 2.6), (69.4, 2.6), (2.6, 69.4)], (40, 60, 140))
        c.text(s, 36, 36, 42, ink, fit=56, bold=.012)
        c.line(2, 2, 70, 70, .8, (120, 90, 70), .6); c.line(70, 2, 2, 70, .8, (120, 90, 70), .6)
        for x in (12, 36, 60): c.line(x, 71, x + 4, 87, 2.2, (244, 236, 220), 1, 1)
    kite("KITE1", (52, 104, 176), W, "天", "sun"); kite("KITE2", (246, 200, 70), INK, "凧", "wave"); kite("KITE3", (214, 50, 54), W, "大", "split")
    c = cell("BOAT", 96, 72, W, 0)  # fisherman's punt under its lamp
    c.poly([(4, 48), (92, 44), (80, 62), (18, 62)], INK); c.poly([(8, 49.6), (88, 46), (78.6, 60), (19.4, 60)], (150, 104, 76)); c.rect(14, 53, 82, 54.4, (96, 64, 60)); c.line(66, 48, 66, 14, 2.4, INK); c.ell(62, 16, 4.6, 5, INK); c.ell(62, 16, 3.4, 3.8, (255, 236, 160))
    c.line(44, 40, 24, 4, 2, INK); c.ell(42, 24, 5, 5, (240, 196, 160)); c.poly([(32, 22), (42, 14), (52, 22)], (226, 194, 130)); c.poly([(34, 48), (37, 28), (48, 28), (50, 47)], INK); c.poly([(35.6, 47), (38.4, 29.4), (46.6, 29.4), (48.4, 46.6)], (60, 92, 140))


PAINT = dict(YOKOHAMA=yokohama, WANGAN=wangan, HAMAMATSU=hamamatsu)
import paint_places_shore as shore; PAINT = {p: shore.add(p, f) for p, f in PAINT.items()}

# ---- skies -------------------------------------------------------------------------------------------------------
GRADS = dict(
    WANGAN=dict(  # the bay under sodium lamps
        NIGHT=[(0, (6, 10, 30)), (90, (12, 24, 52)), (160, (30, 44, 76)), (210, (82, 66, 82)), (240, (134, 88, 78)), (256, (112, 80, 86))],
        STORM=[(0, (18, 20, 34)), (120, (34, 38, 56)), (200, (66, 58, 72)), (256, (92, 74, 82))]),
    HAMAMATSU=dict(
        DUSK=[(0, (36, 34, 86)), (80, (92, 62, 116)), (150, (190, 104, 108)), (205, (244, 156, 92)), (236, (255, 204, 118)), (256, (232, 170, 122))]),
)


def stops(place, time):
    return GRADS.get(place, {}).get(time)


CLOUDY = [(90, 60, 380, 70, 1), (420, 40, 420, 76, 2), (780, 70, 420, 72, 3), (250, 130, 400, 54, 4), (640, 124, 420, 56, 5), (960, 140, 360, 50, 6), (480, 178, 360, 34, 7), (60, 184, 300, 32, 8)]
FAIR = [(90, 140, 210, 26, 1), (380, 92, 170, 20, 2), (560, 158, 240, 22, 3), (840, 120, 230, 28, 4), (985, 176, 160, 18, 5)]


def sky_yokohama(time, c, R):
    far, mid, near = HILLS[time]
    orb(c, time, 220, 110 if time == "NIGHT" else 212)
    clouds(c, time, CLOUDY if time == "STORM" else FAIR[::2])
    skyline(c, time, R, ((mix(far, mid, .3), 10, 34, .18), (mid, 8, 28, .28)), (380, 780))
    lit = (255, 220, 150)
    landmark(c, 560, 254, 50, 148, mix(mid, W, .2), mid, lit, R)
    for k, h in enumerate((98, 82, 66)):
        x = 596 + k * 25
        c.poly([(x, 254), (x, 260 - h), (x + 6, 254 - h), (x + 16, 256 - h), (x + 23, 263 - h), (x + 23, 254)], mix(mid, W, .28)); c.rect(x + 17, 263 - h, x + 23, 254, mix(mid, W, .08))
        for r in range(int(h // 6) - 2):
            for q in range(4):
                if R.random() < .6: c.rect(x + 2 + q * 3.8, 268 - h + r * 6, x + 4.2 + q * 3.8, 270.6 - h + r * 6, lit)
    sail(c, 700, 254, 56, 92, mix(far, W, .6), mix(far, W, .3), (240, 170, 90))
    big_wheel(c, 470, 192, 46, spokes=14, s=.72); c.rect(440, 246, 500, 256, near)
    skyline(c, time, R, ((near, 4, 13, .5),), (430, 520))
    x, k3 = 880, mix(far, W, .45)  # white bridge at the mouth of the harbour
    c.rect(x - 130, 231, x + 130, 234, k3)
    for s in (-56, 56):
        for d in (-6, 6): c.rect(x + s + d - 1.4, 172, x + s + d + 1.4, 254, k3)
        for y in (176, 206): c.rect(x + s - 6, y, x + s + 6, y + 3, k3)
        for k in range(1, 8):
            c.line(x + s, 176, x + s - k * 9.4, 231, .8, k3, .85); c.line(x + s, 176, x + s + k * 7.6, 231, .8, k3, .85)
        c.ell(x + s, 170, 1.6, 1.6, (255, 80, 70))
    for k in range(26): c.ell(x - 126 + k * 10, 229.6, 1.1, 1.1, (150, 220, 255))


def sky_wangan(time, c, R):
    far, mid, near = HILLS[time]
    orb(c, time, 330, 96 if time == "NIGHT" else 214)
    clouds(c, time, CLOUDY if time == "STORM" else FAIR[1::2])
    glow = dict(NIGHT=(255, 150, 70), DAWN=(255, 214, 180), DUSK=(255, 170, 90), STORM=(220, 130, 80))[time]
    for x in (120, 480, 820): c.glow(x, 250, 210, 60, glow, .4, 1.4, bands=6)
    skyline(c, time, R, ((mix(far, mid, .4), 8, 28, .2),))
    steel = mix(mid, W, .12)
    for x, h, s in ((70, 62, 1), (112, 70, 1), (160, 60, 1), (640, 66, -1), (690, 74, -1), (742, 62, -1), (950, 70, 1)):  # harbour cranes
        for d in (0, 15): c.line(x + d, 254, x + d, 254 - h * .66, 2.4, steel)
        c.line(x - 30 * s + 7, 254 - h * .66, x + 40 * s + 7, 254 - h * .66 - (12 if h > 68 else 0), 2.8, steel); c.line(x + 7, 254 - h, x, 254 - h * .66, 2, steel); c.line(x + 7, 254 - h, x + 15, 254 - h * .66, 2, steel); c.line(x + 7, 254 - h, x + 40 * s + 7, 254 - h * .66, .8, steel); c.line(x, 254 - h * .3, x + 15, 254 - h * .3, 1.6, steel)
        c.ell(x + 7, 253 - h, 1.6, 1.6, (255, 80, 70)); c.ell(x + 40 * s + 7, 253 - h * .66, 1.4, 1.4, (255, 220, 150))
    for x, h in ((300, 76), (330, 60), (520, 84), (548, 58), (860, 72)):  # chimneys, flares and steam
        c.poly([(x - 3.4, 254), (x - 2, 254 - h), (x + 2, 254 - h), (x + 3.4, 254)], steel)
        for q in range(3): c.rect(x - 2.6, 254 - h + 4 + q * 12, x + 2.6, 254 - h + 9 + q * 12, mix(steel, (230, 70, 56), .7))
        if x in (330, 548): c.glow(x, 250 - h, 34, 26, (255, 140, 60), .8, 1.4, bands=5); c.poly([(x - 2.4, 254 - h), (x - 4, 247 - h), (x + 1, 238 - h), (x + 5, 243 - h), (x + 2.4, 254 - h)], (255, 160, 60)); c.poly([(x - 1, 254 - h), (x, 246 - h), (x + 2, 254 - h)], (255, 240, 170))
        else:
            q = random.Random(x)
            for k in range(16):
                t = k / 15
                c.ell(x + t * 74 + q.uniform(-3, 3), 250 - h - t * 26 + q.uniform(-3, 3), 4 + 9 * t, 3 + 6 * t, mix(far, W, .3), .5 * (1 - t * .7))
    skyline(c, time, R, ((near, 4, 16, .55),))
    lights(c, 236, 251, 180, R, cols=((255, 200, 110), (255, 160, 80), (190, 240, 240)))


def sky_hamamatsu(time, c, R):
    far, mid, near = HILLS[time]
    orb(c, time, 300, 120 if time == "NIGHT" else 204)
    clouds(c, time, CLOUDY if time == "STORM" else FAIR[1:4])
    ridge(c, 226, 44, far, 111); ridge(c, 244, 26, mid, 112, trees=.4)
    skyline(c, time, R, ((mix(mid, near, .4), 5, 18, .35),), (590, 680))
    x, w, h = 636, 25, 112  # the harmonica standing on its end
    a, b = mix(far, W, .4), mix(far, W, .1)
    c.rect(x - w, 254 - h, x + w, 254, a); c.rect(x + w * .55, 254 - h, x + w, 254, b); c.poly([(x - w, 254 - h), (x - w * .7, 246 - h), (x + w * .7, 246 - h), (x + w, 254 - h)], b)
    for k in range(8): c.rect(x - w + 3 + k * 6, 257 - h, x - w + 6.6 + k * 6, 262 - h, (255, 226, 150))
    c.rect(x - 1.2, 254 - h, x + 1.2, 254, b)
    for r in range(17):
        for k in range(8):
            if R.random() < .5: c.rect(x - w + 3 + k * 6, 268 - h + r * 5.6, x - w + 5.8 + k * 6, 270.8 - h + r * 5.6, (255, 212, 140))
    for s in (-1, 1): c.ell(x + s * w * .7, 244 - h, 1.6, 1.6, (255, 80, 70))
    ridge(c, 254, 9, near, 113, trees=.6); lights(c, 246, 252, 70, R, 380, 900)
    if time != "STORM":  # kites far away over the dunes
        for k, (kx, ky, s) in enumerate(((770, 150, 9), (812, 120, 11), (846, 168, 7), (730, 112, 8), (884, 136, 10), (120, 150, 9), (166, 124, 11), (420, 140, 8))):
            q, s = .16 * (-1) ** k, s * .72
            P = [(kx + s * (u * math.cos(q) - v * math.sin(q)), ky + s * (u * math.sin(q) + v * math.cos(q))) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
            c.line(kx, ky + s, kx - 46, 250, .6, near, .7); c.poly([((x0 - kx) * 1.16 + kx, (y0 - ky) * 1.16 + ky) for x0, y0 in P], INK); c.poly(P, ((60, 116, 190), (240, 190, 70), (216, 60, 56))[k % 3]); c.poly([P[0], P[1], (kx, ky)], (250, 240, 226))


SKY = dict(YOKOHAMA=sky_yokohama, WANGAN=sky_wangan, HAMAMATSU=sky_hamamatsu)
HAZE = dict(YOKOHAMA=240, WANGAN=236, HAMAMATSU=241)
