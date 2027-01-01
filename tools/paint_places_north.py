"""Pictures of Himeji, Nagoya, Morioka and Hakodate, for paint_places.py, whose shapes it uses.
paint_places.py calls setup(its own names), then PAINT[place]() for the page of small pictures and sky(...) for the horizon."""
import math, random
import numpy as np
import paint_places_north_rich as rich

PLACES = ["HIMEJI", "NAGOYA", "MORIOKA", "HAKODATE"]
SNOWY = {"MORIOKA": ("STORM",), "HAKODATE": ("STORM",)}  # hours with the cold colours of the north


def setup(names):
    globals().update({k: v for k, v in names.items() if not k.startswith("__") and k not in globals()}); rich.setup(names)


# ---- Himeji: the white castle, its moat, cherry trees in bloom -------------------------------------------
def himeji():
    R = random.Random(201)
    rail(); kawara("ROOF", (96, 102, 126)); kawara("ROOF2", (70, 78, 108))
    roadsign("姫路", "Himeji", "6 km", "2")
    treeline((104, 66, 104), (206, 132, 164), (255, 212, 224), 205, kind="round", density=17)
    maple_tree("SAKURA", (150, 84, 124), (232, 156, 184), (255, 226, 234), 206)
    c = cell("KEEP", 128, 48, (246, 244, 240))  # one floor of the keep: white plaster, dark barred windows
    c.rect(0, 0, 128, 6, (206, 204, 218)); c.rect(0, 44, 128, 48, (214, 212, 224)); c.rect(0, 22, 128, 23.2, (222, 220, 228))
    for k in range(6):
        x = 8 + k * 20.6
        c.rect(x - 1.4, 10.6, x + 10.4, 38, (206, 204, 216)); c.rect(x, 12, x + 9, 36.6, (46, 44, 74))
        for q in range(3):
            c.rect(x + 1.3 + q * 2.9, 12, x + 2.6 + q * 2.9, 36.6, (238, 236, 236))
    c = cell("CHIDORI", 96, 48, (246, 244, 240), 0)  # curved gable laid on a roof
    pts = [(48 + s * 46 * t, 46 - 42 * (1 - t) ** 1.35) for s, ts in ((-1, np.linspace(1, 0, 14)), (1, np.linspace(0, 1, 14))) for t in ts]
    c.poly(pts, INK)
    c.poly([(48 + (x - 48) * .93, y + 1.6) for x, y in pts], (104, 112, 138))
    c.poly([(48 + (x - 48) * .80, 46 - (46 - y) * .80 + .2) for x, y in pts], (250, 248, 244))
    c.poly([(48 + (x - 48) * .34, 46 - (46 - y) * .36) for x, y in pts], (46, 44, 74))
    c.poly([(48, 12), (53, 18), (48, 25), (43, 18)], (86, 92, 122))
    def stones(name, w, h, seed):
        r = random.Random(seed)
        c = cell(name, w, h, (84, 82, 104))
        y = 0
        while y < h:
            q, x = r.uniform(9, 14), -r.uniform(0, 12)
            while x < w:
                l = r.uniform(10, 21)
                g = r.choice(((156, 152, 160), (138, 134, 148), (172, 166, 168), (126, 124, 142)))
                c.poly([(x + 1.2, y + 2.4), (x + 3, y + .8), (x + l - 3, y + 1.2), (x + l - .6, y + 3), (x + l - 1, y + q - 2), (x + l - 3.4, y + q - .4), (x + 2.6, y + q - .8), (x + .8, y + q - 3)], g)
                c.poly([(x + 2, y + 2.4), (x + 3, y + 1.4), (x + l - 4, y + 1.8), (x + l - 6, y + 3.4)], mix(g, W, .35))
                x += l
            y += q
    stones("STONE", 128, 96, 3)
    c = cell("WALL", 256, 72, (244, 242, 238))  # wall of the castle over the moat: tiles, plaster with loopholes, stones
    c.rect(0, 0, 256, 11, (90, 96, 122)); c.rect(0, 0, 256, 2.4, (54, 58, 90)); c.rect(0, 2.4, 256, 4, (146, 152, 176)); c.rect(0, 11, 256, 13.6, (50, 50, 80))
    for k in range(43):
        c.rect(k * 6, 4, k * 6 + 1.6, 11, (54, 58, 90)); c.ell(k * 6 + 3.8, 11, 1.7, 1.7, (150, 156, 178))
    c.rect(0, 13.6, 256, 17, (204, 202, 216))
    for k in range(10):  # round, square and three-cornered loopholes
        x = 13 + k * 25.6
        if k % 3 == 0: c.ell(x, 26, 3, 3, (52, 50, 80))
        elif k % 3 == 1: c.rect(x - 2, 20.6, x + 2, 31, (52, 50, 80))
        else: c.poly([(x, 21.6), (x + 4, 29.4), (x - 4, 29.4)], (52, 50, 80))
    c.rect(0, 35, 256, 37, (196, 194, 210)); c.rect(0, 37, 256, 72, (84, 82, 104))
    r = random.Random(9)
    for row in range(3):
        x = -r.uniform(0, 14)
        while x < 256:
            l, y = r.uniform(12, 24), 37.6 + row * 11.6
            for dx in (0, 256):
                g = mix((168, 162, 166), (128, 126, 146), r.random())
                c.poly([(x + dx + 1, y + 2), (x + dx + 3, y + .6), (x + dx + l - 2, y + 1), (x + dx + l - .6, y + 9), (x + dx + l - 3, y + 11), (x + dx + 2, y + 10.6)], g)
            x += l
    water("MOAT", (44, 62, 104), (176, 190, 222), 207, tint=((248, 206, 220), (240, 176, 200)))
    c = cell("LAWN", 128, 128, (86, 112, 88))  # grass covered with petals
    for k in range(260):
        c.ell(R.random() * 128, R.random() * 128, R.uniform(3, 7), R.uniform(1.6, 3.4), R.choice(((70, 96, 82), (104, 130, 94), (92, 118, 90))), .7)
    for k in range(420):
        c.ell(R.random() * 128, R.random() * 128, 1.5, .9, R.choice(((250, 206, 220), (240, 170, 196), (255, 234, 240))), 1, R.random() * 3)
    c = cell("STREET", 128, 128, (150, 144, 152))
    for r in range(16):
        c.rect(0, r * 8, 128, r * 8 + 1, (104, 100, 120))
        for k in range(5):
            x = k * 32 + (r & 1) * 16
            c.rect(x, r * 8, x + 1, r * 8 + 8, (104, 100, 120))
            if R.random() < .4: c.rect(x + 1, r * 8 + 1, min(128, x + 32), r * 8 + 8, R.choice(((164, 158, 162), (136, 132, 144))))
    def shop(name, word, sub, cloth, wall):  # merchant house of the castle town
        c = cell(name, 128, 72, wall)
        c.rect(0, 0, 128, 4, (70, 74, 102)); c.rect(0, 29, 128, 36, (76, 82, 110)); c.rect(0, 36, 128, 72, (82, 58, 58))
        for k in range(22):
            c.rect(k * 6, 29, k * 6 + 1.4, 36, (44, 46, 76))
        for x0 in (8, 76):
            c.rect(x0 - 2, 8, x0 + 46, 26, (60, 54, 74)); c.rect(x0, 10, x0 + 44, 24, WARM)
            for k in range(12):
                c.rect(x0 + k * 3.8, 10, x0 + k * 3.8 + 1.6, 24, (70, 54, 66))
        c.rect(24, 37.4, 104, 50, INK); c.rect(25.2, 38.6, 102.8, 48.8, (112, 78, 62)); c.text(word, 64, 43.7, 8, (255, 238, 196), fit=72, bold=.014)
        for x0, x1 in ((4, 36), (92, 124)):
            c.rect(x0, 51, x1, 69, WARM)
            for k in range(7):
                c.rect(x0 + k * 5.2, 51, x0 + k * 5.2 + 1.3, 69, (92, 62, 58))
        c.rect(40, 51, 88, 70, (255, 230, 172)); c.rect(40, 51, 88, 60, cloth); c.text(sub, 64, 55.4, 6.4, W, fit=42, bold=.014)
        for x in (52, 64, 76):
            c.rect(x - .5, 57, x + .5, 60, INK)
        c.rect(0, 69, 128, 72, (126, 122, 138))
    shop("SHOP", "白鷺まんじゅう", "お土産", (52, 74, 140), (240, 238, 234)); shop("SHOP2", "播磨屋 穴子めし", "あなご", (168, 48, 56), (226, 220, 214))
    c = cell("GATE", 96, 64, (96, 70, 66))  # heavy doors with iron bands
    for k in range(13):
        c.rect(k * 8, 0, k * 8 + 1, 64, (64, 46, 54))
    for y in (8, 28, 48):
        c.rect(0, y, 96, y + 6, (52, 50, 76))
        for k in range(12):
            c.ell(4 + k * 8, y + 3, 1.4, 1.4, (150, 150, 172))
    c.rect(46, 0, 50, 64, (40, 32, 48)); c.rect(0, 0, 5, 64, (74, 54, 58)); c.rect(91, 0, 96, 64, (74, 54, 58))
    c = cell("LANTERN", 32, 48, (255, 224, 168))
    c.rect(0, 0, 32, 5, INK); c.rect(0, 43, 32, 48, INK)
    for k in range(6):
        c.rect(0, 8 + k * 6, 32, 8.8 + k * 6, (222, 164, 112))
    c.text("姫", 16, 24, 20, (190, 40, 60), bold=.02)
    c = cell("HERON", 64, 64, (250, 250, 252), 0)  # white heron, whose name the castle bears
    for g, col in ((1.8, INK), (0, (250, 250, 252))):
        c.poly([(16 - g, 34), (30, 25 - g), (44 + g, 30), (46 + g, 36), (30, 43 + g), (10 - g * 2, 45 + g)], col)
        c.line(42, 32, 47, 20, 4 + 2 * g, col, 1, 3 + 2 * g); c.line(47, 20, 42, 12, 3 + 2 * g, col, 1, 3 + 2 * g); c.line(42, 12, 47, 8, 3 + 2 * g, col, 1, 4 + 2 * g); c.ell(48, 8, 4 + g, 3 + g, col)
    c.poly([(51, 6.6), (62, 9), (51, 10)], (250, 180, 60)); c.ell(49.4, 7.4, .9, .9, INK); c.poly([(18, 36), (32, 33), (38, 37), (14, 43)], (196, 204, 226))
    c.line(28, 42, 28, 63, 1.8, INK); c.line(35, 41, 36, 63, 1.8, INK)


# ---- Nagoya: the television tower, the golden dolphins, the factories ----------------------------------------
def nagoya():
    R = random.Random(211)
    rail(); kawara("ROOF", (74, 128, 118))
    roadsign("名古屋", "Nagoya", "3 km", "1")
    c = cell("LATTICE", 64, 128, (186, 196, 214), 0)  # steel of the tower: holes between the bars
    for y in range(0, 128, 32):
        c.line(3, y, 61, y + 32, 4.2, (150, 162, 190)); c.line(61, y, 3, y + 32, 4.2, (206, 214, 230)); c.rect(0, y, 64, y + 4.4, (222, 228, 240))
    c.rect(0, 0, 6, 128, (232, 236, 246)); c.rect(58, 0, 64, 128, (150, 160, 190)); c.rect(0, 124, 64, 128, (222, 228, 240))
    c = cell("DECK", 128, 32, (52, 60, 104))  # viewing floor
    c.rect(0, 0, 128, 4, (232, 236, 246)); c.rect(0, 5, 128, 18, (255, 226, 150)); c.rect(0, 20, 128, 32, (232, 236, 246))
    for k in range(17):
        c.rect(k * 8 - .7, 5, k * 8 + .7, 18, (60, 66, 110))
    c.text("NAGOYA TOWER", 64, 26, 6.4, (206, 52, 62), fit=96, bold=.02)
    c = cell("CLOCK", 64, 32, INK); c.frame(0, 0, 64, 32, 1.8, (200, 208, 226)); c.text("21:45", 32, 16, 17, (255, 120, 50), fit=52, bold=.02)
    def office(name, base, lit, dens, cols, band):
        c = cell(name, 128, 160, base)
        c.grad(0, 0, 128, 160, mix(base, INK, .35), base)
        for r in range(12):
            y = 4 + r * 13
            on = None
            for k in range(cols):
                if k % 3 == 0: on = lit[R.randrange(len(lit))] if R.random() < dens else None
                w = 124 / cols
                c.rect(3 + k * w, y, 1.6 + (k + 1) * w, y + 8, on or (26, 30, 62))
                if on: c.rect(3 + k * w, y + 5, 1.6 + (k + 1) * w, y + 8, mix(on, (150, 100, 90), .35))
            c.rect(0, y + 9, 128, y + 11, band)
    office("OFFICE", (62, 70, 112), (WARM, WARM, COOL), .62, 12, (106, 114, 158))
    c = cell("FOOD", 128, 128, (70, 48, 62))  # one restaurant on each floor
    for r, (s, bg, fg) in enumerate((("味噌かつ 金鯱", (196, 40, 44), (255, 226, 120)), ("手羽先 風来亭", (240, 184, 48), (110, 26, 34)), ("きしめん 熱田屋", (38, 74, 140), (255, 246, 226)), ("喫茶 モーニング", (92, 58, 48), (255, 224, 160)))):
        y = r * 32
        c.rect(3, y + 1, 125, y + 18, INK); c.rect(4.4, y + 2.4, 123.6, y + 16.6, bg); c.text(s, 64, y + 9.5, 10.5, fg, fit=112, bold=.016)
        for k in range(5):
            on = WARM if R.random() < .85 else COOL
            c.rect(5 + k * 24, y + 19.6, 26 + k * 24, y + 29, on); c.rect(5 + k * 24, y + 25, 26 + k * 24, y + 29, mix(on, (170, 80, 60), .45)); c.rect(15 + k * 24, y + 19.6, 16 + k * 24, y + 29, (90, 60, 70))
        c.rect(0, y + 30, 128, y + 32, (124, 96, 104))
    for n, s, bg, fg in (("V_MISO", "味噌かつ", (190, 32, 40), (255, 224, 120)), ("V_EBI", "エビフライ", (250, 194, 60), (170, 30, 36))):
        c = cell(n, 36, 128, bg); c.frame(0, 0, 36, 128, 2, fg); c.vtext(s, 18, 6, 122, min(26, 104 / len(s)), fg, .018)
    c = cell("NEON", 128, 40, (20, 24, 64)); c.frame(0, 0, 128, 40, 2, (255, 206, 80)); c.text("ANKI", 64, 16, 21, (255, 246, 226), fit=74, bold=.03); c.text("NAGOYA WORKS", 64, 33, 6, (255, 206, 80), fit=84, bold=.02)
    c = cell("WORKS", 128, 64, (138, 146, 172))  # corrugated wall of the car factory
    for k in range(33):
        c.rect(k * 4, 0, k * 4 + 1.2, 64, (112, 120, 150))
    c.rect(0, 0, 128, 3, (196, 202, 220)); c.rect(0, 44, 128, 50, (206, 60, 56))
    for k in range(4):
        x = 4 + k * 31.5
        c.rect(x, 10, x + 26, 26, (50, 56, 92)); on = R.random() < .8
        for q in range(4):
            c.rect(x + 1 + q * 6.3, 11, x + 6.4 + q * 6.3, 25, (255, 230, 160) if on else (76, 90, 136))
    for x in (12, 76):
        c.rect(x, 34, x + 40, 64, (60, 64, 96)); c.rect(x + 1.6, 36, x + 38.4, 64, (255, 224, 150))
        for q in range(3):
            c.rect(x + 1.6, 36 + q * 4, x + 38.4, 37.2 + q * 4, (176, 150, 130))
    c = cell("NEWCARS", 256, 40, (60, 64, 96), 0)  # rows of new cars waiting for their ship
    for row, (y, k) in enumerate(((21, .82), (38, 1.0))):
        n = 11 if row else 13
        for q in range(n):
            x, w = (q + .5) * 256 / n, 19 * k
            col = R.choice(((226, 228, 236), (226, 228, 236), (184, 48, 54), (52, 76, 140), (150, 156, 172), (44, 44, 64), (230, 190, 80)))
            for g, cc in ((1.2, INK), (0, col)):
                c.rect(x - w / 2 - g * .8, y - 9 * k - g, x + w / 2 + g * .8, y - 2.4 * k, cc)
                c.poly([(x - w * .36 - g, y - 8.6 * k), (x - w * .25, y - 15 * k - g), (x + w * .25, y - 15 * k - g), (x + w * .36 + g, y - 8.6 * k)], cc)
            c.poly([(x - w * .29, y - 9 * k), (x - w * .21, y - 13.8 * k), (x + w * .21, y - 13.8 * k), (x + w * .29, y - 9 * k)], (70, 90, 140))
            for s in (-1, 1):
                c.rect(x + s * w * .36 - 2, y - 7.4 * k, x + s * w * .36 + 2, y - 5.2 * k, (255, 244, 206)); c.rect(x + s * w * .34 - 1.8, y - 2.6 * k, x + s * w * .34 + 1.8, y, INK)
    c = cell("CITY", 256, 96, (40, 46, 90), 0)  # the town behind
    for layer, (col, h0, h1) in enumerate((((62, 70, 122), 50, 92), ((46, 52, 100), 26, 62))):
        x = -4
        while x < 256:
            w, h = R.uniform(16, 30), R.uniform(h0, h1)
            w = min(w, 256 - x) if x + w > 246 else w
            c.rect(x, 96 - h, x + w, 96, col); c.rect(x, 96 - h, x + w, 97.6 - h, mix(col, W, .25))
            for a in range(int((w - 3) / 4.4)):
                for b in range(int(h / 6)):
                    if R.random() < .42: c.rect(x + 2.6 + a * 4.4, 100 - h + b * 6, x + 5.2 + a * 4.4, 103 - h + b * 6, WARM if R.random() < .7 else COOL)
            x += w + R.choice((0, 1, 3))
    c = cell("AVENUE", 128, 128, (120, 118, 142))  # wide pavements, flower beds
    for r in range(16):
        c.rect(0, r * 8, 128, r * 8 + .9, (98, 96, 122))
        for k in range(17):
            c.rect(k * 8, r * 8, k * 8 + .9, r * 8 + 8, (98, 96, 122))
    for y in (18, 82):
        c.rect(20, y, 108, y + 26, (170, 166, 180)); c.rect(22, y + 2, 106, y + 24, (62, 96, 82))
        for k in range(120):
            c.ell(R.uniform(24, 104), y + R.uniform(4, 22), 1.7, 1.4, R.choice(((240, 90, 100), (255, 206, 90), (250, 246, 240), (96, 136, 92))))
    c = cell("LOT", 128, 128, (78, 80, 108))  # yard of the factory
    for k in range(9):
        c.rect(k * 16, 8, k * 16 + 1.4, 56, (206, 206, 218)); c.rect(k * 16, 72, k * 16 + 1.4, 120, (206, 206, 218))
    c.rect(0, 62, 128, 66, (240, 196, 80)); 
    for k in range(60):
        c.ell(R.random() * 128, R.random() * 128, R.uniform(2, 7), 1.4, (66, 68, 96), .7)
    c = cell("SCALES", 64, 64, (246, 190, 50))  # gold
    for r in range(9):
        for k in range(9):
            x, y = k * 8 + (r & 1) * 4, r * 7.6
            c.ell(x, y, 5, 5.4, (150, 88, 30)); c.ell(x, y - 1, 4.4, 4.8, (236, 168, 38)); c.ell(x - .6, y - 2, 3, 3, (255, 220, 100)); c.ell(x - 1, y - 2.8, 1.3, 1.1, (255, 250, 210))
    c = cell("TREE", 96, 96, (60, 90, 90), 0)  # street tree wound with small lights
    c.line(48, 96, 48, 50, 6, INK, 1, 5); c.line(48, 96, 48, 50, 3.6, (112, 86, 92), 1, 2.6)
    leafy(c, 48, 36, 36, INK, (30, 52, 66), (30, 52, 66), R, 34, .86); leafy(c, 48, 35, 33, (34, 60, 70), (54, 92, 86), (92, 134, 100), R, 60, .86)
    for k in range(90):
        a, d = R.random() * 6.283, math.sqrt(R.random()) * 38
        x, y = 48 + d * math.cos(a), 36 + d * math.sin(a) * .84
        c.ell(x, y, 1.9, 1.9, (255, 214, 120), .45); c.ell(x, y, 1.1, 1.1, (255, 250, 220))


# ---- Morioka: a snow-capped volcano, apple orchards, iron kettles, golden larches ----------------------------
def morioka():
    R = random.Random(221)
    rail(); kawara("THATCH", (128, 104, 92)); kawara("ROOF", (78, 84, 110))
    roadsign("盛岡", "Morioka", "8 km", "4")
    treeline((84, 60, 60), (160, 110, 62), (222, 178, 100), 225)
    c = cell("LARCH", 64, 128, (200, 140, 60), 0)
    conifer(c, 32, 128, 126, 50, (104, 68, 56), (172, 118, 62), (226, 182, 100), R)
    c = cell("APPLE", 128, 128, (70, 110, 80), 0)  # apple tree on its props, heavy with fruit
    for x, y, w in ((26, 70, 5), (100, 66, 5)):
        c.line(64, 100, x, y, w + 2.4, INK, 1, 4); c.line(64, 100, x, y, w, (112, 84, 84), 1, 2.4)
    c.line(64, 128, 63, 72, 11, INK, 1, 9); c.line(64, 128, 63, 72, 8, (118, 90, 90), 1, 6)
    B = ((34, 50, 26), (92, 48, 27), (62, 34, 28), (62, 58, 25), (18, 66, 15), (110, 64, 15))
    for x, y, r in B:
        leafy(c, x, y, r * 1.09, INK, (30, 60, 62), (30, 60, 62), R, 26, .74)
    for x, y, r in B:
        leafy(c, x, y, r, (34, 70, 66), (66, 112, 78), (122, 160, 92), R, 44, .74)
    for k in range(64):
        x, y, r = B[k % 6]
        a, d = R.random() * 6.283, math.sqrt(R.random()) * r * .92
        px, py = x + d * math.cos(a), y + d * math.sin(a) * .76 + 2
        c.ell(px, py, 4.3, 4.3, INK); c.ell(px, py, 3.4, 3.4, (206, 34, 44)); c.ell(px - 1, py - 1.1, 1.7, 1.5, (255, 122, 96)); c.line(px, py - 3, px + 1, py - 5, 1, INK)
    c = cell("ORCHARD", 128, 128, (104, 118, 92))  # short grass, first frost, fallen apples
    for k in range(300):
        c.ell(R.random() * 128, R.random() * 128, R.uniform(3, 8), R.uniform(1.4, 3.2), R.choice(((86, 102, 86), (124, 134, 98), (150, 142, 98))), .7)
    for k in range(60):
        x, y = R.random() * 128, R.random() * 128
        for dx in (-128, 0, 128):
            c.ell(x + dx, y, 1 + k % 4, 2 + k % 3 * 1.5, (206, 216, 236), .32)
    for k in range(30):
        x, y = R.random() * 128, R.random() * 128
        c.ell(x, y, 1.9, 1.6, (92, 26, 40)); c.ell(x - .2, y - .3, 1.4, 1.1, (218, 50, 50))
    c = cell("MEADOW", 128, 128, (146, 136, 98))  # pasture at the foot of the volcano
    for k in range(420):
        x, y = R.random() * 128, R.random() * 128
        c.line(x, y + 3, x + R.uniform(-2, 2), y - 3, 1.7, R.choice(((120, 112, 88), (176, 160, 108), (206, 184, 122), (104, 108, 86))), .9, .5)
    for k in range(90):
        x, y = R.random() * 128, R.random() * 128
        for dx in (-128, 0, 128):
            c.ell(x + dx, y, 1.5 + k % 5, 2 + k % 4 * 1.7, (214, 224, 242), .4)
    c = cell("BANK", 128, 96, (170, 66, 58))  # old bank: red brick, white stone bands
    for r in range(24):
        c.rect(0, r * 4, 128, r * 4 + .7, (134, 46, 50))
    for y in (2, 26, 46, 70, 90):
        c.rect(0, y, 128, y + 4, (238, 232, 226)); c.rect(0, y + 4, 128, y + 5, (112, 40, 48))
    for r in range(2):
        for k in range(5):
            x, y = 7 + k * 25, 12 + r * 44
            c.ell(x + 7, y + 3, 9, 9, (238, 232, 226)); c.rect(x - 2, y + 3, x + 16, y + 26, (238, 232, 226)); c.ell(x + 7, y + 3.4, 7, 7, (52, 50, 80)); c.rect(x, y + 3, x + 14, y + 24, WARM)
            c.ell(x + 7, y + 4, 6, 6, WARM); c.rect(x + 6.3, y - 2, x + 7.7, y + 24, (92, 60, 60)); c.rect(x, y + 10, x + 14, y + 11.2, (92, 60, 60)); c.rect(x, y + 17, x + 14, y + 24, mix(WARM, (190, 100, 60), .4))
    c = cell("FARM", 128, 64, (206, 192, 174))  # farmhouse with its stable
    c.rect(0, 0, 128, 3, (72, 52, 56)); c.rect(0, 38, 128, 64, (116, 84, 74))
    for x in (0, 32, 64, 96, 124):
        c.rect(x, 0, x + 4, 64, (84, 60, 60))
    windows(c, 7, 16, 29, 56, WARM, 4); windows(c, 39, 16, 61, 56, mix(WARM, W, .3), 4); windows(c, 71, 14, 93, 32, WARM, 3)
    c.rect(101, 22, 122, 62, (56, 42, 52)); c.rect(103, 24, 120, 40, (222, 160, 90)); c.rect(101, 40, 122, 43, (150, 108, 84)); c.rect(0, 60, 128, 64, (92, 88, 104))
    c = cell("HORSE", 96, 96, (150, 90, 60), 0)  # horse of the festival, all bells and tassels
    BODY, DARK_, RED, GOLD, BLUE = (142, 86, 62), (100, 58, 52), (214, 44, 56), (255, 206, 84), (44, 84, 170)
    for g, col in ((1.9, INK), (0, BODY)):
        c.ell(46, 48, 25 + g, 14 + g, col)
        for x0, x1 in ((27, 25), (35, 36), (59, 58), (67, 69)):
            c.line(x0, 52, x1, 90, 7.4 + 2 * g, col, 1, 4.4 + 2 * g); c.rect(x1 - 3.4 - g, 87, x1 + 3.6 + g, 92 + g, INK)
        c.line(62, 46, 76, 22, 15 + 2 * g, col, 1, 10 + 2 * g); c.line(74, 21, 88, 31, 10 + 2 * g, col, 1, 7 + 2 * g); c.poly([(72 - g, 18), (74, 9 - g), (79 + g, 17)], col)
        c.line(23, 42, 15, 66, 6 + 2 * g, col if g else DARK_, 1, 3 + 2 * g)
    c.poly([(24, 34), (62, 32), (66, 56), (60, 66), (26, 67), (21, 54)], INK); c.poly([(25.6, 35.6), (61, 33.6), (64.4, 55.6), (59, 64.4), (27, 65.4), (22.8, 54)], RED)
    c.poly([(26, 40), (62.4, 38), (63.4, 45), (24.6, 47)], GOLD); c.poly([(24.4, 50), (64, 48), (64.2, 53), (23.6, 55)], BLUE)
    for k in range(9):
        c.ell(27 + k * 4.4, 65.4, 2.4, 2.4, INK); c.ell(27 + k * 4.4, 65.2, 1.6, 1.6, GOLD)
    c.line(62, 32, 78, 14, 3, RED, 1, 2); c.line(75, 14, 82, 30, 3, RED, 1, 3); c.line(80, 32, 90, 27, 2.6, GOLD)
    for x, y in ((66, 44), (70, 38), (74, 31), (77, 11), (84, 36)):
        c.ell(x, y, 3.4, 3.4, INK); c.ell(x, y, 2.5, 2.5, GOLD)
    c.ell(80, 22.4, 1.4, 1.6, INK)
    c = cell("FENCE", 128, 32, (240, 240, 246), 0)
    for y in (8, 20):
        c.rect(0, y - 1, 128, y + 5, INK); c.rect(0, y, 128, y + 4, (236, 238, 246))
    for x in (13, 45, 77, 109):
        c.rect(x - 1, 1, x + 7, 32, INK); c.rect(x, 2, x + 6, 32, (246, 246, 250)); c.rect(x + 4, 2, x + 6, 32, (186, 192, 214))
    c = cell("IRON", 96, 64, (46, 46, 62))  # cast iron covered with small points
    c.grad(0, 0, 96, 64, (84, 84, 104), (34, 34, 52), bands=5)
    for r in range(8):
        for k in range(17):
            x, y = k * 6 + (r & 1) * 3, 10 + r * 6
            c.ell(x + .6, y + .7, 1.9, 1.9, (24, 24, 40)); c.ell(x, y, 1.5, 1.5, (128, 128, 150))
    c.rect(0, 0, 96, 5, (30, 30, 46)); c.rect(0, 58, 96, 64, (30, 30, 46))
    c = cell("TETSUBIN", 128, 40, (112, 76, 62)); c.frame(0, 0, 128, 40, 2.4, (66, 44, 50)); c.text("南部鉄器", 64, 14, 17, (255, 240, 206), fit=104, bold=.018); c.text("NAMBU IRONWARE", 64, 32, 6, (255, 214, 140), fit=84, bold=.014)
    c = cell("STALL", 128, 64, (150, 108, 80))  # apples sold at the roadside
    for q in range(16):
        c.poly([(q * 8, 0), (q * 8 + 8, 0), (q * 8 + 8.4, 14), (q * 8 - .4, 14)], (250, 244, 232) if q & 1 else (206, 46, 50))
    c.rect(0, 14, 128, 40, (255, 226, 160)); c.rect(26, 15.6, 102, 27, (206, 40, 48)); c.text("りんご直売所", 64, 21.4, 8.6, (255, 246, 224), fit=68, bold=.018)
    for k in range(4):
        c.rect(2 + k * 32, 40, 30 + k * 32, 62, (176, 128, 88)); c.rect(2 + k * 32, 50, 30 + k * 32, 52, (118, 82, 70))
        for r in range(3):
            for q in range(6 - r):
                x, y, cc = 5.6 + k * 32 + q * 4.2 + r * 2, 39.4 - r * 3.4, (206, 40, 46) if k != 2 else (236, 196, 70)
                c.ell(x, y, 2.9, 2.9, INK); c.ell(x, y, 2.2, 2.2, cc); c.ell(x - .6, y - .7, .9, .8, (255, 220, 190))
    c = cell("SOBA", 48, 96, (34, 38, 74)); c.frame(0, 0, 48, 96, 2.2, (255, 214, 130)); c.vtext("わんこそば", 24, 6, 90, 17, (255, 244, 220), .016)


# ---- Hakodate: red-brick warehouses on the harbour, squid boats with their lamps, the night view ------------------
def hakodate():
    R = random.Random(231)
    rail(); kawara("ROOF", (64, 74, 104)); kawara("ROOF2", (86, 130, 128))
    roadsign("函館", "Hakodate", "5 km", "5")
    c = cell("HARBOUR", 128, 128, (20, 34, 74))  # dark water, streaks of lamps
    for k in range(80):
        x, y, l, t = R.random() * 128, R.random() * 128, R.uniform(8, 26), R.random()
        for dx in (-128, 0, 128):
            c.poly([(x + dx - l, y), (x + dx, y - 1), (x + dx + l, y), (x + dx, y + 1)], mix((34, 54, 104), (120, 146, 196), t * t), .7)
    for k in range(9):
        x, col = R.random() * 128, R.choice(((214, 240, 255), (255, 220, 150), (255, 196, 110)))
        for r in range(12):
            y = r * 10.7 + R.uniform(-2, 2)
            q = R.uniform(2, 7)
            c.poly([(x - q, y), (x, y - 1.6), (x + q, y), (x, y + 1.6)], col, R.uniform(.3, .85))
    c = cell("BRICKS", 128, 80, (164, 70, 56))  # gable wall of a warehouse
    for r in range(20):
        c.rect(0, r * 4, 128, r * 4 + .7, (126, 48, 48))
        for k in range(17):
            x = k * 8 + (r & 1) * 4
            c.rect(x, r * 4, x + .7, r * 4 + 4, (126, 48, 48))
            if R.random() < .16: c.rect(x + .7, r * 4 + .7, x + 8, r * 4 + 4, R.choice(((186, 88, 66), (146, 58, 52))))
    c.ell(64, 18, 12.5, 12.5, INK); c.ell(64, 18, 11, 11, (244, 238, 226)); c.text("北", 64, 18.4, 13, (150, 40, 44), bold=.024)
    c.text("函館赤煉瓦倉庫", 64, 38, 8.4, (255, 244, 224), fit=78, bold=.02)
    for x in (12, 92):
        c.ell(x + 12, 52, 14, 10, (214, 190, 170)); c.rect(x - 2, 52, x + 26, 80, (214, 190, 170)); c.ell(x + 12, 53, 11.4, 8, (255, 210, 120)); c.rect(x + .6, 53, x + 23.4, 80, (255, 210, 120)); c.rect(x + 11, 45, x + 13, 80, (60, 48, 66)); c.rect(x + .6, 60, x + 23.4, 61.4, (60, 48, 66))
    c.ell(64, 54, 16, 9, (40, 60, 72)); c.rect(48, 54, 80, 80, (40, 60, 72)); c.ell(64, 55, 13.4, 7, (255, 230, 160)); c.rect(50.6, 55, 77.4, 80, (255, 230, 160)); c.rect(63, 48, 65, 80, (40, 60, 72))
    for k in range(5):
        c.rect(52 + k * 5, 70, 55.4 + k * 5, 78, R.choice(((190, 70, 60), (70, 110, 150), (230, 180, 80))))
    c = cell("BRICKSIDE", 128, 48, (152, 62, 54))
    for r in range(12):
        c.rect(0, r * 4, 128, r * 4 + .7, (118, 44, 48))
        for k in range(17):
            c.rect(k * 8 + (r & 1) * 4, r * 4, k * 8 + (r & 1) * 4 + .7, r * 4 + 4, (118, 44, 48))
    for k in range(4):
        x = 8 + k * 32
        c.ell(x + 8, 16, 10, 7, (206, 180, 160)); c.rect(x - 2, 16, x + 18, 34, (206, 180, 160)); c.ell(x + 8, 17, 8, 5.4, WARM); c.rect(x, 17, x + 16, 32, WARM); c.rect(x + 7.2, 11, x + 8.8, 32, (60, 48, 66)); c.rect(x, 23, x + 16, 24.2, (60, 48, 66))
    def western(name, wall, trim):  # painted wooden house of the open port
        c = cell(name, 128, 72, wall)
        for r in range(18):
            c.rect(0, r * 4, 128, r * 4 + .8, mix(wall, INK, .2))
        c.rect(0, 0, 128, 4, trim); c.rect(0, 32, 128, 38, trim); c.rect(0, 38, 128, 39.4, mix(trim, INK, .4)); c.rect(0, 66, 128, 72, (134, 130, 148))
        for x in (0, 62, 123):
            c.rect(x, 0, x + 5, 68, trim)
        for r in range(2):
            for k in range(4):
                x, y = 11 + (k * 14 + (0 if k < 2 else 34)) * 1.12 + (0 if k < 2 else -2), 9 + r * 34
                on = WARM if R.random() < .85 else (60, 74, 120)
                c.rect(x - 2, y - 2.4, x + 13, y + 21, trim); c.rect(x, y, x + 11, y + 18.6, on); c.rect(x + 5, y, x + 6, y + 18.6, trim); c.rect(x, y + 8.6, x + 11, y + 9.6, trim)
    western("HALL", (112, 142, 178), (250, 214, 112)); western("HOUSE", (226, 178, 156), (250, 246, 240))
    c = cell("CHURCH", 96, 96, (244, 244, 246))  # white walls of the Orthodox church
    c.rect(0, 0, 96, 5, (92, 150, 142)); c.rect(0, 44, 96, 48, (206, 208, 224)); c.rect(0, 90, 96, 96, (150, 148, 166))
    for r in range(2):
        for k in range(3):
            x, y = 10 + k * 28, 18 + r * 42
            c.ell(x + 10, y, 12, 9, (200, 204, 222)); c.rect(x - 2, y, x + 22, y + 24, (200, 204, 222)); c.ell(x + 10, y + 1, 9, 6.6, WARM); c.rect(x + 1, y + 1, x + 19, y + 22, WARM); c.rect(x + 9.2, y - 6, x + 10.8, y + 22, (120, 100, 110)); c.rect(x + 1, y + 9, x + 19, y + 10.2, (120, 100, 110))
    c = cell("BOAT", 96, 32, (240, 244, 250))
    c.rect(0, 14, 96, 18, (36, 78, 160)); c.rect(0, 24, 96, 32, (160, 44, 50)); c.text("第二十一 北斗丸", 30, 8, 7.4, (30, 44, 104), fit=52, bold=.014)
    c = cell("BULBS", 128, 32, (255, 255, 255), 0)  # row of lamps over a squid boat
    c.rect(0, 1, 128, 4, INK)
    for k in range(8):
        x = 8 + k * 16
        c.rect(x - 2, 3, x + 2, 9, (90, 96, 130)); c.ell(x, 17, 7.6, 9.6, (130, 190, 230)); c.ell(x, 17, 6.4, 8.4, (226, 246, 255)); c.ell(x - 1, 16, 3.6, 5, W)
    c = cell("SQUID", 64, 96, (24, 26, 74))  # neon squid
    c.frame(0, 0, 64, 96, 2, (120, 226, 255))
    for g, col in ((1.8, INK), (0, (255, 120, 120))):
        c.poly([(32, 7 - g), (48 + g, 25 + g), (16 - g, 25 + g)], col); c.ell(32, 33, 11 + g, 19 + g, col)
        for k in range(6):
            x = 23.5 + k * 3.4
            c.line(x, 49, x + (k - 2.5) * 3.6, 68 - (k in (0, 5)) * 6, 3 + 2 * g, col, 1, 2 + 2 * g)
    for x in (27, 37):
        c.ell(x, 43, 3.6, 3.8, W); c.ell(x + .6, 43.6, 1.8, 2, INK)
    c.text("いか", 32, 83, 16, (255, 246, 226), fit=44, bold=.024)
    c = cell("MARKET", 128, 64, (90, 72, 86))  # the morning market never quite sleeps
    c.rect(0, 0, 128, 18, (30, 74, 146)); c.text("函館朝市 かに・いくら", 64, 9.4, 10.5, (255, 246, 226), fit=118, bold=.018)
    for q in range(16):
        c.poly([(q * 8, 18), (q * 8 + 8, 18), (q * 8 + 8.4, 26), (q * 8 - .4, 26)], (250, 246, 238) if q & 1 else (206, 52, 50))
    c.rect(0, 26, 128, 48, (255, 230, 170)); c.rect(0, 48, 128, 64, (110, 150, 184)); c.rect(0, 48, 128, 50, (220, 236, 246))
    for k in range(7):
        x = 11 + k * 18
        c.ell(x, 27.6, 3.6, 4.2, (255, 252, 230)); c.ell(x, 45, 6.6, 4, INK); c.ell(x, 45, 5.6, 3.2, (226, 60, 44))
        for s in (-1, 1):
            for q in range(3):
                c.line(x + s * 4, 45, x + s * (8.4 - q), 41 + q * 3, 1.6, (206, 44, 40))
    c = cell("TRAM", 128, 48, (60, 116, 98))  # side of the tramcar
    c.rect(0, 0, 128, 5, (206, 208, 220)); c.rect(0, 5, 128, 30, (246, 232, 196)); c.rect(0, 28, 128, 31, (206, 60, 50)); c.rect(0, 43, 128, 48, INK)
    for k in range(7):
        c.rect(5 + k * 17.4, 9, 18.6 + k * 17.4, 25, (70, 50, 56)); c.rect(6.2 + k * 17.4, 10.2, 17.4 + k * 17.4, 24, (255, 226, 150))
    c.text("函館市街電車", 64, 37, 6.6, (255, 244, 214), fit=60, bold=.014)
    c = cell("TRAMFRONT", 48, 48, (60, 116, 98))
    c.rect(0, 0, 48, 4, (206, 208, 220)); c.rect(0, 4, 48, 29, (246, 232, 196)); c.rect(12, 5, 36, 11, INK); c.text("湯の川", 24, 8, 4.8, (255, 190, 70), fit=20); c.rect(0, 28, 48, 31, (206, 60, 50))
    for x0, x1 in ((3, 14), (16, 32), (34, 45)):
        c.rect(x0 - 1, 12, x1 + 1, 27, (70, 50, 56)); c.rect(x0, 13, x1, 26, (255, 226, 150))
    c.ell(24, 36, 4, 4, INK); c.ell(24, 36, 3, 3, (255, 250, 214)); c.rect(0, 43, 48, 48, INK)
    c = cell("SLOPE", 256, 80, (30, 40, 74), 0)  # the town climbing the foot of the mountain
    for row in range(4):
        base, x = 80 - (3 - row) * 16, -6
        c.rect(0, base - 6, 256, 80, ((46, 60, 92), (42, 54, 86), (36, 46, 78), (30, 38, 70))[row])
        while x < 256:
            w, h = R.uniform(13, 24), R.uniform(11, 19)
            wall = R.choice(((136, 132, 160), (112, 126, 160), (150, 122, 132), (118, 140, 150)))
            for dx in (0, 256):
                c.rect(x + dx - (256 if x + w > 256 else 0), base - h, x + dx + w - (256 if x + w > 256 else 0), base, mix(wall, (30, 34, 70), .5 - .1 * row))
            c.poly([(x - 1.6, base - h + .6), (x + w * .5, base - h - 7), (x + w + 1.6, base - h + .6)], mix(R.choice(((60, 80, 120), (110, 60, 70), (70, 100, 104))), INK, .25))
            for q in range(int(w // 6)):
                if R.random() < .8: c.rect(x + 3 + q * 6, base - h + 5, x + 6.4 + q * 6, base - h + 9.4, WARM if R.random() < .85 else COOL)
            x += w + R.uniform(-1, 3)
        for k in range(9):
            x = (k + R.random()) * 28
            c.glow(x, base - 3, 6, 6, (255, 206, 120), .7, 1.4); c.ell(x, base - 3, 1.3, 1.3, (255, 246, 210))
    c = cell("QUAY", 128, 128, (122, 118, 134))  # wet stones of the quay
    for r in range(16):
        c.rect(0, r * 8, 128, r * 8 + 1, (78, 76, 100))
        for k in range(9):
            x = k * 16 + (r % 3) * 5
            c.rect(x, r * 8, x + 1, r * 8 + 8, (78, 76, 100))
            if R.random() < .35: c.rect(x + 1, r * 8 + 1, x + 16, r * 8 + 8, R.choice(((140, 136, 148), (106, 104, 124), (150, 134, 134))))
    for k in range(9):
        c.ell(R.random() * 128, R.random() * 128, R.uniform(6, 16), R.uniform(2, 4), (170, 178, 206), .5)


PAINT = rich.wrap(dict(HIMEJI=himeji, NAGOYA=nagoya, MORIOKA=morioka, HAKODATE=hakodate))


# ---- skies --------------------------------------------------------------------------------------------------
ORB = dict(HIMEJI=760, NAGOYA=880, MORIOKA=860, HAKODATE=800)  # where the moon or the sun stands
HAZE = dict(HAKODATE=246)                                      # lower where the horizon is the sea


def white_keep(c, time, x, y, k):
    """the castle on its hill, lit by lamps; y: its foot, k: size"""
    wall, side, roof = dict(NIGHT=((255, 252, 240), (190, 194, 226), (74, 84, 126)), DAWN=((255, 246, 240), (206, 204, 226), (112, 120, 154)),
                            DUSK=((255, 226, 200), (222, 158, 160), (104, 70, 106)), STORM=((204, 210, 226), (140, 146, 178), (62, 68, 100)))[time]
    stone = mix(side, INK, .42)
    if time in ("NIGHT", "STORM"): c.glow(x, y - 40 * k, 150 * k, 92 * k, (190, 206, 255), .42, 1.5, bands=7)
    def keep(x, y, w, floors, h, k):
        c.poly([(x - w - 7 * k, y), (x - w - 1.5 * k, y - 12 * k), (x + w + 1.5 * k, y - 12 * k), (x + w + 7 * k, y)], stone)
        c.poly([(x + w * .4, y), (x + w * .3, y - 12 * k), (x + w + 1.5 * k, y - 12 * k), (x + w + 7 * k, y)], mix(stone, INK, .25))
        y -= 12 * k
        for q in range(floors):
            c.rect(x - w, y - h, x + w, y, wall); c.rect(x + w * .42, y - h, x + w, y, side)
            for a in range(int(w * 2 / (5.4 * k))):
                c.rect(x - w + (2.4 + a * 5.4) * k, y - h * .72, x - w + (4.4 + a * 5.4) * k, y - h * .22, mix(roof, INK, .5))
            e, t = w + 5.6 * k, y - h
            c.poly([(x - e, t + .6 * k), (x - e + 1.4 * k, t - 1.6 * k), (x - w * .84, t - 6 * k), (x + w * .84, t - 6 * k), (x + e - 1.4 * k, t - 1.6 * k), (x + e, t + .6 * k), (x + w, t + 1.9 * k), (x - w, t + 1.9 * k)], roof)
            c.rect(x - w, t + 1.2 * k, x + w, t + 2.3 * k, mix(roof, INK, .55))
            if q % 2 == (1 if floors > 3 else 0) and q < floors - 1:  # gable
                g = w * .5
                c.poly([(x - g - 2 * k, t + .4 * k), (x, t - 11 * k), (x + g + 2 * k, t + .4 * k)], mix(roof, INK, .35)); c.poly([(x - g * .8, t), (x, t - 8 * k), (x + g * .8, t)], wall)
            y = t - 5.6 * k; w *= .83; h *= .95
        c.poly([(x - w * 1.35, y + 1.5 * k), (x - w * .8, y - 5 * k), (x + w * .8, y - 5 * k), (x + w * 1.35, y + 1.5 * k)], roof)
        for s in (-1, 1):
            c.line(x + s * w * .74, y - 4.6 * k, x + s * w * .9, y - 8.4 * k, 1.7 * k, (240, 214, 150), 1, .8 * k)
    keep(x - 47 * k, y, 11 * k, 3, 8 * k, k * .8); keep(x + 47 * k, y, 12 * k, 3, 9 * k, k * .8)
    c.rect(x - 44 * k, y - 21 * k, x + 44 * k, y - 11 * k, wall); c.rect(x - 46 * k, y - 23.6 * k, x + 46 * k, y - 20.4 * k, roof); c.rect(x - 46 * k, y - 11 * k, x + 46 * k, y, stone)
    keep(x, y, 27 * k, 5, 11.6 * k, k)


def volcano(c, time, fx, fy, w, h):
    """Mount Iwate: a long gentle slope on the left with the shoulder of an older crater, a steep one on the right"""
    body = dict(NIGHT=(58, 70, 130), DAWN=(110, 124, 172), DUSK=(138, 70, 104), STORM=(70, 80, 112))[time]
    snow, snow2 = dict(NIGHT=((222, 230, 252), (138, 152, 206)), DAWN=((255, 240, 234), (196, 200, 226)), DUSK=((255, 212, 180), (216, 128, 136)), STORM=((168, 178, 204), (116, 126, 158)))[time]
    def f(t):
        if t < 0:
            u = 1 + t / 1.5
            return fy - h * (max(0, u) ** 1.75 + .10 * math.exp(-((t + .52) / .10) ** 2) + .035 * math.sin(t * 19) * (t < -.2))
        return fy - h * max(0, 1 - t / .95) ** 1.42
    L = [(fx + w * t, f(t)) for t in np.linspace(-1.5, -.07, 60)]
    Q = [(fx + w * t, f(t)) for t in np.linspace(.06, .95, 40)]
    c.poly(L + [(fx, f(-.07) + 3)] + Q + [(fx + w, 256), (fx - 1.5 * w, 256)], body)
    c.poly([(fx + w * .02, f(-.07) + 3)] + Q + [(fx + w * .95, 256), (fx + w * .34, 256), (fx + w * .15, fy - h * .42)], mix(body, INK, .26))
    R = random.Random(12)
    def cap(a, b, col, deep, n):
        top = [(fx + w * t, min(f(t), 256) if abs(t) > .06 else f(-.07) + 3) for t in np.linspace(a, b, 40)]
        low = []
        for q in range(n + 1):
            t = b + (a - b) * q / n
            thin = math.sin(math.pi * q / n) ** .6  # the snow thins out at both ends
            low.append((fx + w * t, (f(t) if abs(t) > .06 else f(-.07) + 3) + (0 if q in (0, n) else thin * h * (deep if q & 1 else deep * .3) * R.uniform(.6, 1.2))))
        c.poly(top + low, col)
    cap(-.72, .03, snow, .30, 25); cap(.02, .46, snow2, .30, 15)
    for k in range(16):  # ribs of rock in the snow
        t = -.62 + k * .058 + R.uniform(-.01, .01)
        y = f(t)
        c.poly([(fx + w * t, y + h * .05), (fx + w * (t + .012), y + h * R.uniform(.16, .27)), (fx + w * (t - .016), y + h * .13)], mix(snow, snow2, .85), .8)


def cable_bridge(c, x, y, k, tower, line):
    """bridge held by slanting cables, one of the three of the port"""
    c.rect(x - 78 * k, y, x + 78 * k, y + 2.2 * k, line)
    for s in (-1, 1):
        p = x + s * 32 * k
        c.line(p - 7 * k, y + 14 * k, p - 1.4 * k, y - 40 * k, 2.4 * k, tower, 1, 1.6 * k); c.line(p + 7 * k, y + 14 * k, p + 1.4 * k, y - 40 * k, 2.4 * k, tower, 1, 1.6 * k); c.rect(p - 5 * k, y + 2 * k, p + 5 * k, y + 4 * k, tower)
        for q in range(7):
            for d in (-1, 1):
                c.line(p, y - (38 - q * 2.6) * k, p + d * (31 - q * 4) * k, y, .7, line, .8)


def television(c, time, x, y, h, dark):
    """the tower of the avenue, its steel lit from below"""
    steel = dict(NIGHT=(255, 226, 170), DAWN=(206, 212, 230), DUSK=(255, 190, 150), STORM=(214, 198, 176))[time]
    if time in ("NIGHT", "STORM"): c.glow(x, y - h * .45, h * .6, h * .7, (255, 190, 110), .34, 1.5, bands=6)
    P = ((0, 17), (.22, 9.5), (.52, 4.6), (.82, 2))
    for (a, u), (b, v) in zip(P, P[1:]):
        for s in (-1, 1):
            c.line(x + s * u, y - a * h, x + s * v, y - b * h, 2.4, steel, 1, 1.8)
        n = 3
        for q in range(n):
            t0, t1 = q / n, (q + 1) / n
            w0, w1, y0, y1 = u + (v - u) * t0, u + (v - u) * t1, y - (a + (b - a) * t0) * h, y - (a + (b - a) * t1) * h
            c.line(x - w0, y0, x + w1, y1, 1, mix(steel, dark, .3)); c.line(x + w0, y0, x - w1, y1, 1, mix(steel, dark, .3))
    for a, w, k in ((.22, 13, 5), (.52, 8, 4.4)):
        c.rect(x - w, y - a * h - k, x + w, y - a * h, dark); c.rect(x - w + 1, y - a * h - k + 1, x + w - 1, y - a * h - 1.4, (255, 240, 190))
    c.line(x, y - .82 * h, x, y - h * 1.02, 2, (236, 80, 70), 1, .8)


def sky(c, place, time, R, colours):
    far, mid, near = colours
    dark = time in ("NIGHT", "STORM")
    if place == "HIMEJI":
        ridge(c, 236, 34, far, 71); ridge(c, 246, 22, mid, 72, trees=.4)
        x = 430
        petals = dict(NIGHT=(168, 120, 168), DAWN=(236, 184, 200), DUSK=(226, 116, 136), STORM=(110, 92, 126))[time]
        hill = mix(near, petals, .25)
        c.poly([(x + 190 * t, 254 - 27 * (1 - t * t) ** 1.4) for t in np.linspace(-1, 1, 50)], hill)
        white_keep(c, time, x, 232, .74)
        for k in range(130):  # cherry trees round the hill
            t = R.uniform(-1, 1)
            y = 255 - 24 * (1 - t * t) ** 1.4 * R.random() ** .6
            r = R.uniform(3, 6.4)
            col = mix(petals, R.choice((W, near, near)), R.uniform(0, .35))
            c.ell(x + 186 * t, y + 1.5, r, r * .7, mix(col, INK, .35)); c.ell(x + 186 * t - .6, y, r * .9, r * .55, col)
        skyline(c, time, R, ((near, 3, 8, .4),), (300, 560))
    elif place == "NAGOYA":
        ridge(c, 238, 22, far, 81)
        cable_bridge(c, 735, 234, 1.0, dict(NIGHT=(236, 74, 66), DAWN=(206, 86, 84), DUSK=(150, 40, 60), STORM=(150, 60, 70))[time], dict(NIGHT=(196, 204, 236), DAWN=(224, 226, 238), DUSK=(120, 60, 90), STORM=(120, 126, 156))[time])
        skyline(c, time, R, ((far, 20, 56, .16), (mid, 14, 42, .26), (near, 6, 24, .34)), (425, 830))
        television(c, time, 470, 254, 100, near)
        for x, h, w in ((584, 88, 10.5), (611, 76, 10.5)):  # the twin round towers of the station
            col = mix(mid, W, .12)
            c.rect(x - w, 252 - h, x + w, 256, col); c.rect(x + w * .35, 252 - h, x + w, 256, mix(col, INK, .25)); c.ell(x, 252 - h, w, 3.4, mix(col, W, .3))
            for q in range(int(h / 4.4)):
                if q % 9 != 8: c.rect(x - w + 1.5, 256 - h + q * 4.4, x + w - 1.5, 257.8 - h + q * 4.4, (255, 220, 150), .35 + .5 * (R.random() < .6) if dark else .3)
            c.rect(x - .6, 238 - h, x + .6, 250 - h, col); c.ell(x, 238 - h, 1.6, 1.6, (255, 80, 70))
        for x, h in ((150, 60), (174, 48), (198, 56)):  # chimneys of the works
            for q in range(6):
                c.rect(x - 2.6, 252 - h + q * h / 6, x + 2.6, 252 - h + (q + 1) * h / 6, (222, 70, 64) if q % 2 == 0 else (230, 230, 240))
            clouds_at = mix(foot(place, time), W, .25)
            for q in range(7):
                c.ell(x + 5 + q * 7, 248 - h - q * 3.6, 4 + q * 1.9, 3 + q * 1.2, clouds_at, .55 - q * .05)
    elif place == "MORIOKA":
        ridge(c, 238, 26, far, 91)
        volcano(c, time, 450, 250, 270, 92)
        ridge(c, 247, 16, mid, 92, trees=.7)
        gold = dict(NIGHT=(96, 74, 80), DAWN=(196, 158, 116), DUSK=(168, 84, 70), STORM=(84, 74, 80))[time]
        ridge(c, 253, 11, mix(near, gold, .7), 93, trees=1.0); lights(c, 246, 252, 60, R, 560, 1000)
    elif place == "HAKODATE":
        sea = mix(foot(place, time), near, .5)
        ridge(c, 246, 22, far, 101)
        x, body = 440, mix(near, mid, .35)  # the mountain lying like a cow at the end of its isthmus
        H = lambda t: 247 - 66 * (max(0, 1 - ((t + .12) / .62) ** 2) ** .8 * (1 + .05 * math.sin(t * 21)) * .92 + .34 * math.exp(-((t - .52) / .17) ** 2) + .2 * math.exp(-((t + .72) / .12) ** 2))
        c.rect(0, 246, 1024, 256, sea)
        c.poly([(x + 210 * t, H(t)) for t in np.linspace(-1, 1, 90)] + [(x + 210, 253), (x - 210, 253)], body)
        c.poly([(x + 210 * t, H(t)) for t in np.linspace(-.1, 1, 60)] + [(x + 210, 253), (x + 60, 253)], mix(body, INK, .2))
        top = H(-.12)
        c.rect(x - 39, top - 5, x - 11, top + 2, (255, 226, 156)); c.rect(x - 39, top - 6.4, x - 11, top - 4.6, (232, 236, 246)); c.line(x - 32, top - 6, x - 32, top - 24, 1.2, (236, 90, 80)); c.line(x - 19, top - 6, x - 19, top - 20, 1.2, (236, 90, 80))
        if dark: c.glow(x - 25, top - 2, 40, 22, (255, 220, 150), .55, 1.5)
        c.line(x - 14, top, x + 118, 240, .8, (206, 214, 236), .8); c.rect(x + 40, 207, x + 47, 212, (255, 90, 70))  # the ropeway
        n = 1500 if dark else 420
        for _ in range(n):  # the famous view: a waist of lights between two bays
            u = R.uniform(-1, 1)
            wide = .16 + .84 * abs(u) ** 1.25
            y = 246 + R.uniform(-1, 1) * 9 * wide
            px = x + 250 + u * 285
            c.rect(px % 1024, y, px % 1024 + 1.5, y + 1.4, R.choice(((255, 216, 140), (255, 190, 100), (255, 244, 206), (190, 226, 246))), .95 if dark else .6)
        if dark: c.glow(x + 250, 247, 300, 30, (255, 196, 110), .34, 1.2)
        for px, py in ((40, 247), (92, 250), (150, 246), (214, 251), (980, 248)):  # squid boats out at sea
            c.glow(px, py, 26, 16, (196, 236, 255), .8 if dark else .4, 1.5); c.rect(px - 5, py, px + 5, py + 2, near); c.rect(px - 4.4, py - 2.4, px + 4.4, py - .8, (240, 252, 255))
