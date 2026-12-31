"""Pictures of the places of the south: Shikoku, Fukuoka, Nagasaki, Kagoshima, Okinawa. Part of paint_places.py, which lends its
tools (use) and calls PAINT[place] for the page and SKY[place] for the skies. Every shop and company is invented."""
import math, random
import numpy as np


def use(tools):
    for k in ("Cell", "INK", "mix", "W", "WARM", "COOL", "DARK", "cell", "rail", "kawara", "conifer", "leafy", "treeline", "roadsign", "windows", "water",
              "HILLS", "base_sky", "orb", "clouds", "ridge", "lights", "skyline", "haze"):
        globals()[k] = tools[k]


# ---- Shikoku: gorge with an emerald river, pilgrims, udon ------------------------------------------------
def shikoku():
    R = random.Random(201)
    rail(); kawara("ROOF", (74, 86, 98))
    treeline((20, 50, 52), (36, 84, 70), (96, 146, 96), 202)
    roadsign("祖谷渓", "Iya Valley", "9 km", "32")
    c = cell("RIVER", 128, 128, (22, 104, 108))  # emerald water, rapids round pale boulders
    c.grad(0, 0, 128, 128, (20, 98, 106), (34, 128, 120), bands=4)
    for _ in range(80):
        x, y, l, t = R.random() * 128, R.random() * 128, R.uniform(6, 22), R.random()
        for dx in (-128, 0, 128):
            c.poly([(x + dx - l, y), (x + dx, y - 1 - t), (x + dx + l, y), (x + dx, y + 1 + t)], mix((40, 142, 132), (190, 236, 220), t * t), .5 + .4 * t)
    for x, y, r in ((20, 28, 9), (34, 38, 6), (96, 18, 7), (74, 74, 10), (90, 84, 6), (22, 100, 7), (112, 108, 9)):
        c.ell(x + 1, y + 2, r * 1.5, r * .86, (206, 244, 234), .8); c.ell(x, y, r * 1.14, r * .72, INK); c.ell(x, y - .6, r, r * .6, (116, 122, 138)); c.ell(x - r * .2, y - r * .2, r * .7, r * .34, (178, 184, 192))
    c = cell("ROCK", 128, 48, (104, 108, 122))  # wall of the gorge
    for k in range(34):
        x, w, y, h = R.random() * 128, R.uniform(8, 20), R.random() * 48, R.uniform(8, 20)
        col = R.choice(((86, 88, 108), (128, 132, 142), (70, 74, 96), (146, 150, 156)))
        for dx in (-128, 0, 128):
            c.poly([(x + dx, y), (x + dx + w, y - 3), (x + dx + w * .8, y + h), (x + dx + w * .1, y + h * .8)], col, .85)
    for k in range(40):
        c.ell(R.random() * 128, R.random() ** 2 * 26, R.uniform(3, 6), 2.2, R.choice(((40, 78, 70), (66, 112, 82))), .9)
    c = cell("TERRACE", 128, 128, (92, 110, 78))  # steep fields held by dry stone walls
    for r in range(4):
        y = r * 32
        c.rect(0, y, 128, y + 10, (124, 122, 132)); c.rect(0, y + 10, 128, y + 11.6, (46, 48, 66))
        for q in range(16):
            c.ell(q * 8.4 + (r & 1) * 4, y + 3, 3.6, 2.6, (148, 146, 152)); c.ell(q * 8.4 + 4 - (r & 1) * 4, y + 7.6, 3.6, 2.4, (100, 98, 114))
        for k in range(16):
            for q in range(3):
                leafy(c, 5 + k * 8, y + 16 + q * 6, 2.6, (36, 72, 58), (74, 120, 74), (138, 172, 92), R, 4, .8)
    c = cell("CEDAR", 64, 128, (30, 56, 64), 0)
    conifer(c, 32, 128, 126, 50, (16, 44, 50), (34, 82, 70), (98, 150, 104), R)
    c = cell("HENRO", 64, 96, W, 0)  # a pilgrim seen from behind: straw hat, white coat, bell and staff
    c.line(55, 95, 50, 24, 4.4, INK); c.line(55, 95, 50, 24, 2.4, (176, 124, 84)); c.rect(47.5, 20, 53.5, 30, (206, 60, 56))
    c.rect(20, 74, 31, 95, INK); c.rect(33, 74, 44, 95, INK); c.rect(21.6, 74, 29.6, 91, (232, 232, 240)); c.rect(34.4, 74, 42.4, 91, (206, 208, 224))
    c.poly([(16, 38), (48, 38), (52, 80), (12, 80)], INK); c.poly([(17.6, 38), (46.4, 38), (50, 78), (14, 78)], (244, 244, 248)); c.poly([(38, 38), (46.4, 38), (50, 78), (42, 78)], (200, 204, 226))
    c.line(44, 44, 52, 58, 7, INK); c.line(44, 44, 52, 58, 4.6, (244, 244, 248)); c.ell(52, 58, 3, 3, (240, 196, 160))
    c.vtext("同行二人", 28, 42, 74, 8.4, (40, 40, 70), .016); c.rect(14, 62, 50, 64, (176, 124, 84), .0)
    c.poly([(32, 8), (58, 36), (52, 41), (32, 43), (12, 41), (6, 36)], INK); c.poly([(32, 10.5), (55, 35.4), (32, 40.6), (9, 35.4)], (226, 194, 130)); c.poly([(32, 10.5), (55, 35.4), (42, 39)], (186, 148, 98))
    for x in (17, 25, 32, 40, 48):
        c.line(32, 11, x, 38, .8, (150, 112, 76))
    c = cell("NOBORI", 32, 96, (250, 248, 244)); c.frame(0, 0, 32, 96, 2, (196, 44, 50)); c.vtext("南無大師", 16, 6, 92, 19, (190, 34, 44), .018)
    c = cell("GATE", 128, 48, (168, 72, 60))  # lower floor of a temple gate: guardians behind bars
    c.rect(0, 0, 128, 6, (116, 46, 46))
    for x0 in (4, 88):
        c.rect(x0, 8, x0 + 36, 46, (44, 28, 44)); c.ell(x0 + 18, 18, 6.6, 6.4, (212, 88, 66)); c.poly([(x0 + 5, 46), (x0 + 9, 24), (x0 + 27, 24), (x0 + 31, 46)], (190, 66, 56)); c.poly([(x0 + 8, 46), (x0 + 28, 30), (x0 + 30, 46)], (60, 120, 100))
        c.rect(x0 + 13.4, 16.4, x0 + 16.4, 18, W); c.rect(x0 + 19.6, 16.4, x0 + 22.6, 18, W); c.rect(x0 + 14, 21, x0 + 22, 22.4, (60, 20, 30))
        for k in range(8):
            c.rect(x0 + k * 5, 8, x0 + 1.4 + k * 5, 46, (206, 108, 80))
    c.rect(44, 8, 84, 48, (30, 24, 44)); c.rect(48, 14, 80, 48, (255, 214, 140)); c.rect(48, 30, 80, 48, (214, 140, 92))
    for x in (0, 42, 84, 124):
        c.rect(x, 0, x + 4, 48, (196, 88, 70)); c.rect(x, 0, x + 1.2, 48, (236, 140, 104))
    c = cell("BATH", 128, 64, (206, 190, 172))  # old bath house: dark wood, white screens, red glass
    c.rect(0, 0, 128, 4, (60, 44, 54)); c.rect(0, 52, 128, 64, (84, 58, 58))
    for k in range(6):
        x = 3 + k * 21
        windows(c, x + 1, 9, x + 18, 29, WARM, 4); c.rect(x, 18, x + 19, 19, (84, 56, 56))
        windows(c, x + 1, 36, x + 18, 52, mix(WARM, W, .4), 5)
    for k in range(32):
        c.rect(k * 4, 29.5, k * 4 + 1.2, 35, (96, 62, 58))
    c.rect(0, 29, 128, 30.6, (72, 48, 52)); c.rect(0, 34.6, 128, 36, (72, 48, 52))
    c = cell("SHOP", 128, 56, (226, 214, 196))  # udon shop
    c.rect(0, 0, 128, 17, (36, 48, 96)); c.text("讃岐うどん", 64, 8.6, 12, (250, 244, 228), fit=108, bold=.016)
    c.rect(4, 22, 124, 54, (255, 224, 156)); c.rect(4, 42, 124, 54, (222, 146, 88))
    for k in range(9):
        c.rect(4 + k * 14.8, 22, 5.6 + k * 14.8, 54, (92, 62, 60))
    for k in range(5):  # noren
        c.rect(34 + k * 12.4, 20, 45.4 + k * 12.4, 34, (200, 48, 52)); c.ell(39.8 + k * 12.4, 27, 3.4, 3.4, (250, 240, 220))
    for x in (14, 114):
        c.ell(x, 30, 6, 8, INK); c.ell(x, 30, 5, 7, (230, 64, 50)); c.rect(x - 3, 22, x + 3, 24, INK)
    c = cell("NARUTO", 32, 32, (255, 246, 240))  # slice of fish cake with its pink whirl
    for k in range(60):
        a, r = k * .24, 1 + k * .17
        c.ell(16 + r * math.cos(a), 16 + r * math.sin(a), 1.7, 1.7, (246, 120, 146))
    c = cell("VINE", 128, 40, (120, 84, 66), 0)  # side of a bridge of woven vines
    for y in (2, 34):
        for dy, col, w in ((0, INK, 5.6), (0, (128, 92, 66), 3.6), (-1, (176, 134, 88), 1.2)):
            c.rect(0, y + dy + 1 - w / 2, 128, y + dy + 1 + w / 2, col)
    for k in range(16):
        x = k * 8
        for x1 in (x + 12, x - 12):
            c.line(x, 3, x1, 35, 2.8, INK); c.line(x, 3, x1, 35, 1.5, R.choice(((146, 106, 74), (108, 78, 60), (92, 116, 72))))
    for k in range(20):
        c.ell(R.random() * 128, R.choice((3, 35)) + R.uniform(-2, 3), 2.6, 1.8, (76, 128, 78))


# ---- Fukuoka: food stalls along the river, neon, festival float ----------------------------------------------
def fukuoka():
    R = random.Random(301)
    rail(); kawara("ROOF", (72, 76, 104))
    roadsign("福岡", "Fukuoka", "2 km", "3")
    c = cell("BANK", 256, 112, (24, 22, 58), 0)  # the other bank of the river: hotels and bars, all neon
    N = [("ホテル中洲川", (255, 86, 120)), ("博多の夜", (255, 190, 70)), ("BAR 銀河", (110, 226, 255)), ("明太子 福太", (255, 96, 70)), ("クラブ 花", (240, 110, 220)), ("焼鳥 とり吉", (255, 220, 110)), ("SNACK 夢", (130, 240, 170))]
    x, k = 0, 0
    for w in (34, 40, 30, 44, 34, 38, 36):
        h, (s, neon) = R.uniform(62, 98), N[k]
        base = R.choice(((58, 48, 92), (72, 52, 86), (48, 52, 98), (84, 60, 88)))
        c.rect(x, 112 - h, x + w, 112, base); c.rect(x, 112 - h, x + 1.4, 112, mix(base, W, .25)); c.rect(x + w - 1.4, 112 - h, x + w, 112, INK)
        for r in range(int((h - 24) // 9)):
            for q in range(int((w - 6) // 7)):
                if R.random() < .62:
                    c.rect(x + 4 + q * 7, 112 - h + 20 + r * 9, x + 9 + q * 7, 112 - h + 25.6 + r * 9, WARM if R.random() < .7 else COOL)
        c.rect(x + 2, 112 - h + 2, x + w - 2, 112 - h + 15, INK); c.frame(x + 2, 112 - h + 2, x + w - 2, 112 - h + 15, 1.2, neon); c.text(s, x + w / 2, 112 - h + 8.6, 6.8, mix(neon, W, .45), fit=w - 9, bold=.016)
        c.rect(x + 2, 99, x + w - 2, 109, (255, 226, 150)); c.rect(x + 2, 96, x + w - 2, 99, neon)
        if k % 2 == 0:
            c.rect(x + w - 9, 112 - h + 18, x + w - 2, 92, neon); c.vtext("酒場", x + w - 5.5, 112 - h + 20, 90, 5.6, INK, .016)
        x += w; k += 1
    c.rect(0, 109, 256, 112, (92, 90, 122))
    c = cell("WATER", 128, 128, (22, 26, 66))  # their colours on the river
    for k in range(34):
        x, col = R.random() * 128, R.choice(((255, 90, 110), (255, 190, 80), (90, 210, 240), (240, 110, 210), (255, 220, 130)))
        for r in range(16):
            if R.random() < .45: continue
            y, l = r * 8 + R.uniform(-4, 4), R.uniform(3, 9)
            for dx in (-128, 0, 128):
                c.poly([(x + dx - l, y), (x + dx, y - 1.3), (x + dx + l, y), (x + dx, y + 1.3)], col, R.uniform(.25, .8))
    c = cell("PLAZA", 128, 128, (104, 98, 122))  # pavement of the town
    for r in range(8):
        for k in range(8):
            c.rect(k * 16 + 1, r * 16 + 1, k * 16 + 15, r * 16 + 15, R.choice(((112, 106, 130), (98, 92, 116), (122, 114, 134), (112, 106, 130))))
    c.rect(0, 0, 6, 128, (222, 184, 84))
    c = cell("STALL", 96, 72, (120, 74, 60))  # a yatai: counter, customers on their stools, cloth, menu
    c.rect(0, 0, 96, 72, (255, 206, 124)); c.rect(0, 0, 96, 30, (255, 232, 168))
    for k in range(9):  # bottles, pots
        c.rect(5 + k * 10, 24 - (k * 7 % 5), 10 + k * 10, 34, R.choice(((60, 110, 80), (150, 70, 50), (200, 200, 210), (90, 60, 60))))
    c.ell(48, 24, 6, 6.6, (240, 196, 160)); c.rect(41, 15, 55, 20, W); c.rect(40, 30, 56, 38, W)  # the cook
    c.rect(0, 40, 96, 46, (150, 94, 66)); c.rect(0, 46, 96, 60, (110, 66, 58))
    for x, col in ((14, (52, 60, 110)), (33, (124, 54, 62)), (62, (62, 66, 84)), (82, (58, 98, 96))):  # backs
        c.ell(x, 32, 5.6, 6, INK); c.poly([(x - 9, 60), (x - 7.6, 39), (x + 7.6, 39), (x + 9, 60)], INK); c.poly([(x - 7.6, 60), (x - 6.4, 40.4), (x + 6.4, 40.4), (x + 7.6, 60)], col); c.rect(x - 6, 60, x + 6, 62.6, (150, 60, 50)); c.rect(x - .9, 62, x + .9, 72, INK)
    c.rect(0, 0, 96, 3, INK)
    for k in range(6):  # red cloth cut in strips
        c.rect(k * 16 + .6, 2, k * 16 + 15.4, 17, (206, 40, 46)); c.rect(k * 16 + .6, 2, k * 16 + 15.4, 4, (244, 96, 80)); c.text("中洲の屋台街"[k], k * 16 + 8, 10, 10, (255, 246, 222), bold=.016)
    c = cell("STALLSIDE", 48, 64, (150, 60, 56)); c.rect(0, 0, 48, 30, (236, 216, 170), 1); c.text("おでん", 24, 16, 13, (170, 36, 40), fit=42, bold=.016); c.rect(0, 30, 48, 32, INK)
    for k in range(6):
        c.rect(k * 8, 32, k * 8 + 1, 64, (100, 38, 44))
    c = cell("LANTERN", 32, 48, (226, 46, 40)); c.rect(0, 0, 32, 5, INK); c.rect(0, 43, 32, 48, INK)
    for k in range(6):
        c.rect(0, 9 + k * 6, 32, 10 + k * 6, (156, 24, 32))
    c.rect(4, 6, 10, 42, (255, 120, 90), .7); c.vtext("博多", 17, 7, 41, 15, (255, 246, 214), .02)
    c = cell("BLOCK", 96, 160, (74, 62, 96))
    c.grad(0, 0, 96, 160, (56, 48, 82), (92, 72, 104))
    for r in range(10):
        y = 5 + r * 15.6
        c.rect(0, y + 11, 96, y + 13, (118, 100, 130))
        for k in range(5):
            on = R.random() < .5
            c.rect(4 + k * 18.4, y, 18 + k * 18.4, y + 9, (WARM if R.random() < .7 else COOL) if on else (28, 28, 58))
            if on: c.rect(4 + k * 18.4, y + 6, 18 + k * 18.4, y + 9, (220, 140, 88))
    c = cell("RAMEN", 96, 48, (250, 214, 76)); c.frame(0, 0, 96, 48, 2.4, (190, 30, 40)); c.text("博多", 24, 24, 26, (190, 30, 40), fit=36, bold=.02); c.text("豚骨", 68, 14, 13, INK, fit=40, bold=.016); c.text("ラーメン", 68, 33, 14, (190, 30, 40), fit=46, bold=.016)
    c = cell("V_MOTSU", 32, 96, (200, 36, 44)); c.frame(0, 0, 32, 96, 2, (255, 236, 200)); c.vtext("もつ鍋", 16, 6, 90, 24, (255, 246, 214), .018)
    c = cell("YAMA", 96, 128, W, 0)  # festival float: warriors, waves, blossom, a castle on top
    for grow, dark in ((2.4, True), (0, False)):
        col = lambda q: INK if dark else q
        c.poly([(8 - grow, 128), (4 - grow, 70), (20 - grow, 30), (38, 6 - grow), (58, 6 - grow), (76 + grow, 30), (92 + grow, 70), (88 + grow, 128)], col((190, 40, 46)))
        for x, y, r in ((12, 58, 11), (84, 58, 11), (20, 36, 9), (76, 36, 9), (6, 82, 9), (90, 82, 9), (30, 20, 8), (66, 20, 8)):
            c.ell(x, y, r + grow, r * .84 + grow, col((250, 176, 200)))
    for k in range(120):
        a, r = R.random() * 6.283, R.uniform(28, 48)
        x, y = 48 + r * math.cos(a) * .95, 56 + r * math.sin(a) * 1.05
        if y < 92: c.ell(x, y, 2.4, 2, R.choice(((255, 214, 226), (244, 130, 168), (255, 244, 246))))
    c.rect(34, 12, 62, 26, (250, 246, 236)); c.poly([(28, 14), (36, 5), (60, 5), (68, 14)], (50, 110, 104)); c.poly([(30, 27), (38, 20), (58, 20), (66, 27)], (50, 110, 104)); c.rect(38, 14, 42, 19, INK); c.rect(54, 14, 58, 19, INK)
    for x, y, col, col2 in ((32, 62, (40, 80, 170), (250, 200, 70)), (64, 56, (40, 130, 90), (250, 120, 60)), (48, 92, (240, 180, 50), (190, 40, 50))):  # warriors
        c.poly([(x - 17, y + 24), (x - 13, y + 4), (x + 13, y + 4), (x + 17, y + 24)], INK); c.poly([(x - 14.6, y + 23), (x - 11.4, y + 5), (x + 11.4, y + 5), (x + 14.6, y + 23)], col)
        for q in range(4):
            c.rect(x - 11, y + 8 + q * 4, x + 11, y + 9.4 + q * 4, col2)
        c.ell(x, y - 2, 8.4, 8.4, INK); c.ell(x, y - 1.4, 7, 7, (255, 236, 220)); c.poly([(x - 9, y - 4), (x, y - 14), (x + 9, y - 4)], col2); c.line(x - 3, y - 10, x - 10, y - 17, 2.4, (255, 226, 110)); c.line(x + 3, y - 10, x + 10, y - 17, 2.4, (255, 226, 110))
        c.rect(x - 4.6, y - 2.4, x - 1.4, y - .6, INK); c.rect(x + 1.4, y - 2.4, x + 4.6, y - .6, INK); c.rect(x - 2, y + 2.4, x + 2, y + 3.6, (190, 40, 50))
        c.line(x + 12, y + 14, x + 21, y - 10, 2.6, INK); c.line(x + 12, y + 14, x + 21, y - 10, 1.4, (226, 232, 246))
    for k in range(12):  # waves
        x = 6 + k * 7.6
        c.ell(x, 122, 6.4, 7, INK); c.ell(x, 122.4, 5.2, 5.8, (60, 130, 200)); c.ell(x - 1, 119.6, 2.8, 2, W)
    c = cell("MIRROR", 64, 192, (70, 110, 170))  # glass tower with its lights
    c.grad(0, 0, 64, 192, (130, 190, 230), (52, 72, 140), bands=12)
    for r in range(48):
        c.rect(0, r * 4, 64, r * 4 + .8, (40, 56, 110))
    for k in range(5):
        c.rect(k * 16, 0, k * 16 + 1, 192, (40, 56, 110))
    for r in range(24):  # a wave of light climbing
        x = 32 + 22 * math.sin(r * .5)
        for q in (-1, 0, 1):
            c.ell(x + q * 6, 186 - r * 7.6, 2.8 - abs(q), 2.4 - abs(q) * .8, ((255, 226, 130), (255, 140, 190), (160, 246, 255))[(r // 4) % 3])
    c.rect(0, 40, 64, 50, (255, 238, 180))


# ---- Nagasaki: lights on the hills, spectacles bridge, lanterns ------------------------------------------------
def nagasaki():
    R = random.Random(401)
    rail(); kawara("ROOF", (62, 74, 104)); kawara("ROOF2", (156, 78, 66))
    roadsign("長崎", "Nagasaki", "4 km", "34")
    c = cell("SLOPE", 256, 128, (30, 40, 70), 0)  # houses climbing the hill, windows alight up to the top
    top = lambda x: 30 + 13 * math.sin(x * 2 * math.pi / 256) + 7 * math.sin(x * 6 * math.pi / 256 + 1)
    c.poly([(0, 128)] + [(k * 4, top(k * 4)) for k in range(65)] + [(256, 128)], (34, 50, 70))
    for k in range(150):
        x = R.random() * 256
        c.ell(x, top(x) + R.uniform(-2, 4), R.uniform(3, 6), R.uniform(2, 4), R.choice(((30, 52, 66), (44, 74, 78), (24, 40, 62))))
    for r in range(11):
        n = 10 + r
        for k in range(n):
            x, s = (k + (r & 1) * .5 + R.uniform(-.2, .2)) * 256 / n, .62 + r * .05
            y = top(x) + 12 + r * 8.2 + R.uniform(-2, 2)
            w, h = R.uniform(8, 13) * s, R.uniform(6, 9) * s
            wall, roof = R.choice(((206, 196, 190), (176, 172, 190), (222, 206, 180), (150, 152, 178))), R.choice(((62, 70, 104), (112, 66, 70), (54, 84, 98), (62, 70, 104)))
            wall = mix(wall, (70, 76, 130), .42 - r * .02)
            for dx in (-256, 0, 256):
                c.rect(x + dx - w - .7, y - h, x + dx + w + .7, y + 1, INK, .8); c.rect(x + dx - w, y - h, x + dx + w, y, wall); c.poly([(x + dx - w - 2, y - h + .6), (x + dx - w * .6, y - h - 4 * s), (x + dx + w * .6, y - h - 4 * s), (x + dx + w + 2, y - h + .6)], roof)
            for q in range(3):
                if R.random() < .72:
                    a = x - w + 1.6 + q * w * .66
                    for dx in (-256, 0, 256):
                        c.rect(a + dx, y - h + 1.8, a + dx + w * .42, y - 1.8, WARM if R.random() < .85 else COOL)
        for k in range(8):
            c.ell(R.random() * 256, top(0) + 14 + r * 8.2 + R.uniform(-3, 3), 1.3, 1.3, (255, 240, 190))
    water("WATER", (30, 48, 98), (150, 166, 214), 402, n=70, tint=[(255, 214, 140), (255, 190, 110), (255, 236, 190)])
    c = cell("STONES", 128, 128, (122, 116, 130))  # stone-paved slopes and flower beds
    for r in range(12):
        for k in range(10):
            x, y = k * 12.8 + (r & 1) * 6.4, r * 10.67
            for dx in (0, -128):
                c.rect(x + dx + .8, y + .8, x + dx + 12, y + 9.8, R.choice(((134, 128, 140), (112, 106, 122), (146, 138, 146), (122, 116, 130))))
    c = cell("VILLA", 128, 56, (226, 234, 226))  # house of a foreign merchant: green and white wood, veranda
    for k in range(14):
        c.rect(0, k * 4, 128, k * 4 + .8, (190, 204, 202))
    c.rect(0, 0, 128, 5, (54, 112, 98)); c.rect(0, 50, 128, 56, (120, 112, 124))
    for k in range(5):
        x = 6 + k * 24
        c.rect(x - 1.4, 14, x + 17.4, 48, (54, 112, 98)); c.rect(x, 16, x + 16, 48, WARM); c.rect(x, 34, x + 16, 48, (238, 168, 100)); c.ell(x + 8, 16, 8, 6, (54, 112, 98)); c.ell(x + 8, 17, 6.6, 5, (255, 232, 170))
        c.rect(x + 7.3, 12, x + 8.7, 48, (54, 112, 98)); c.rect(x, 26, x + 16, 27.2, (54, 112, 98))
    c = cell("CHURCH", 80, 112, (236, 234, 238))  # white wooden church, pointed windows of coloured glass
    for k in range(10):
        c.rect(0, 10 + k * 11, 80, 10.8 + k * 11, (206, 206, 220))
    for x in (0, 24, 52, 77):
        c.rect(x, 0, x + 3, 112, (196, 198, 218)); c.rect(x, 0, x + 1, 112, W)
    def lancet(x, y0, y1, w):
        for g, col in ((1.8, (96, 92, 124)), (0, (70, 60, 120))):
            c.rect(x - w - g, y0 + w, x + w + g, y1 + g, col); c.poly([(x - w - g, y0 + w + 1), (x, y0 - w * .6 - g), (x + w + g, y0 + w + 1)], col)
        for r in range(int((y1 - y0 - w) // 5)):
            for q in range(3):
                c.rect(x - w + .6 + q * w * .66, y0 + w + 1 + r * 5, x - w + w * .6 + q * w * .66, y0 + w + 5 + r * 5, R.choice(((255, 206, 90), (240, 90, 90), (90, 170, 230), (120, 210, 140), (255, 236, 170))))
        c.poly([(x - w * .6, y0 + w), (x, y0), (x + w * .6, y0 + w)], (255, 206, 90))
    lancet(13, 52, 92, 5); lancet(67, 52, 92, 5); lancet(40, 14, 46, 8)
    c.rect(29, 76, 51, 112, (96, 92, 124)); c.poly([(29, 77), (40, 60), (51, 77)], (96, 92, 124)); c.rect(31, 78, 49, 112, (120, 72, 62)); c.poly([(31, 78), (40, 63), (49, 78)], (255, 222, 150)); c.rect(39.4, 78, 40.6, 112, (70, 42, 46))
    c = cell("ARCHES", 192, 72, (138, 132, 144), 0)  # stone bridge with two arches, like a pair of glasses
    c.rect(0, 14, 192, 72, (138, 132, 144)); 
    for r in range(8):
        for k in range(16):
            x, y = k * 12.8 + (r & 1) * 6, 14 + r * 7.4
            c.rect(x, y, x + 12, y + 6.6, R.choice(((150, 144, 154), (122, 116, 134), (164, 156, 160), (138, 132, 144))))
    for x in (50, 142):
        c.ell(x, 72, 41, 47, INK); c.ell(x, 72, 38.6, 44.6, (176, 168, 168)); c.ell(x, 72, 34.4, 40.4, INK)
    for x in (50, 142):  # the hole
        b = c._box(x - 36, 28, x + 36, 72)
        sl, X, Y = b
        c.px[sl][((X - x) / 33) ** 2 + ((Y - 72) / 39) ** 2 <= 1] = 0
    c.rect(0, 12, 192, 17, INK); c.rect(0, 13, 192, 16, (186, 178, 178)); c.rect(0, 0, 192, 3.4, INK); c.rect(0, .8, 192, 2.6, (186, 178, 178))
    for k in range(17):
        c.rect(k * 12 - 1.6, 0, k * 12 + 1.6, 14, INK); c.rect(k * 12 - .7, 1, k * 12 + .9, 13, (170, 162, 166))
    c = cell("LAMPS", 192, 48, (230, 50, 44), 0)  # garland of the lantern festival; repeats
    c.line(0, 2, 192, 2, 1.8, INK)
    for k in range(8):
        x, yel = 12 + k * 24, k % 4 == 2
        a, b, d = ((255, 206, 70), (255, 240, 160), (206, 120, 40)) if yel else ((236, 48, 44), (255, 128, 90), (160, 24, 40))
        c.line(x, 2, x, 9, 1.4, INK); c.ell(x, 21, 10.6, 12, INK); c.ell(x, 21, 9.2, 10.6, a); c.ell(x - 1.6, 20, 5, 8.6, b); c.ell(x, 21, 3, 10, mix(a, b, .5))
        for s in (-1, 1):
            c.line(x + s * 6.4, 13, x + s * 6.4, 29, .9, d)
        c.rect(x - 5, 8.6, x + 5, 11.4, (250, 196, 70)); c.rect(x - 5, 31, x + 5, 33.8, (250, 196, 70))
        for q in (-2, 0, 2):
            c.line(x + q, 34, x + q, 45, 1.1, (250, 196, 70))
    c = cell("CHINA", 128, 40, (28, 110, 88)); c.frame(0, 0, 128, 40, 3, (250, 200, 80)); c.rect(26, 7, 102, 33, (196, 34, 42)); c.text("新地門", 64, 20, 20, (255, 226, 120), fit=70, bold=.018)
    for x in (14, 114):
        c.ell(x, 20, 7, 7, (250, 200, 80)); c.ell(x, 20, 4.4, 4.4, (28, 110, 88))
    c = cell("TRAM", 160, 56, (242, 232, 200))  # the old tram
    c.rect(0, 30, 160, 56, (40, 104, 78)); c.rect(0, 28, 160, 31, (220, 170, 70)); c.rect(0, 0, 160, 5, (120, 126, 146)); c.rect(0, 50, 160, 56, (50, 48, 70))
    for k in range(8):
        x = 5 + k * 19.4
        c.rect(x, 8, x + 16, 27 if k not in (1, 6) else 49, (60, 54, 70)); c.rect(x + 1.2, 9.2, x + 14.8, 25.6 if k not in (1, 6) else 48, WARM); c.rect(x + 1.2, 9.2, x + 14.8, 13, W)
        if k in (2, 4, 5):
            c.ell(x + 8, 19, 3, 3.4, (70, 50, 60)); c.rect(x + 4, 22, x + 12, 25.6, (70, 50, 60))
    c.text("長崎", 80, 40, 11, (250, 240, 210), bold=.014); c.text("No.360", 122, 40, 7, (250, 240, 210))
    c = cell("TRAMFRONT", 48, 56, (242, 232, 200)); c.rect(0, 30, 48, 56, (40, 104, 78)); c.rect(0, 28, 48, 31, (220, 170, 70)); c.rect(3, 9, 45, 27, INK); c.rect(4.4, 10.4, 16, 25.6, (255, 236, 180)); c.rect(17.4, 10.4, 30.6, 25.6, (255, 236, 180)); c.rect(32, 10.4, 43.6, 25.6, (255, 236, 180))
    c.rect(12, 1, 36, 8, INK); c.text("5 石橋", 24, 4.6, 5.4, (255, 200, 90), fit=22); c.ell(24, 40, 5.4, 5.4, INK); c.ell(24, 40, 4.2, 4.2, (255, 250, 220)); c.rect(0, 50, 48, 56, (50, 48, 70))
    c = cell("SHIP", 160, 48, W, 0)  # white liner, all lights on
    c.poly([(2, 28), (158, 28), (150, 47), (12, 47)], INK); c.poly([(5, 29.4), (155, 29.4), (148, 40), (9, 40)], (240, 240, 248)); c.poly([(9, 40), (148, 40), (146, 46), (12, 46)], (56, 72, 130))
    for y, x0, x1 in ((20, 18, 138), (12, 28, 122), (5, 40, 100)):
        c.rect(x0 - 1, y - 1, x1 + 1, y + 9, INK); c.rect(x0, y, x1, y + 8, (246, 246, 250))
        for k in range(int((x1 - x0) // 6)):
            c.rect(x0 + 2 + k * 6, y + 2.4, x0 + 5.6 + k * 6, y + 5.6, WARM)
    c.poly([(66, 5), (69, 0), (82, 0), (82, 5)], (220, 60, 60))
    for k in range(22):
        c.ell(14 + k * 6.2, 33, 1.3, 1.3, (255, 226, 150))


# ---- Kagoshima: the volcano over the bay, ash, black jars -----------------------------------------------------
def kagoshima():
    R = random.Random(501)
    rail(); kawara("ROOF", (84, 82, 96))
    treeline((34, 46, 52), (62, 78, 72), (134, 144, 116), 502, kind="round", density=18)
    roadsign("鹿児島", "Kagoshima", "11 km", "10")
    water("WAVES", (40, 58, 108), (176, 176, 206), 503, n=80)
    c = cell("ASH", 128, 128, (104, 100, 110))  # ground grey with ash, drifts combed by the wind
    for k in range(60):
        x, y, l = R.random() * 128, R.random() * 128, R.uniform(10, 34)
        for dx in (-128, 0, 128):
            c.poly([(x + dx - l, y), (x + dx, y - 2.4), (x + dx + l, y + .6), (x + dx, y + 1.6)], R.choice(((88, 84, 98), (124, 120, 126), (76, 74, 90), (138, 134, 138))), .7)
    for k in range(46):
        c.line(*(lambda x, y: (x, y + 3, x + R.uniform(-2, 2), y - 3))(R.random() * 128, R.random() * 128), 1.5, R.choice(((86, 106, 78), (112, 128, 88))), .9, .4)
    c = cell("JARS", 128, 128, (118, 112, 112))  # rows of black jars where vinegar ages in the open
    for r in range(8):
        for k in range(8):
            x, y = 8 + k * 16 + (r & 1) * 8, r * 16 + 9
            for dx in (0, -128):
                c.ell(x + dx + 1.4, y + 2.4, 7.4, 5.4, (72, 68, 82)); c.ell(x + dx, y, 6.8, 5.6, INK); c.ell(x + dx - .4, y - .4, 5.6, 4.6, (62, 50, 56)); c.ell(x + dx - .6, y - 1.2, 3.8, 2.8, (176, 168, 164)); c.ell(x + dx - 1.2, y - 1.8, 1.6, 1, (222, 216, 208))
    c = cell("DAIKON", 128, 128, (96, 88, 88))  # rows of giant radishes in black soil
    for r in range(4):
        c.rect(0, r * 32 + 26, 128, r * 32 + 31, (66, 60, 72))
        for k in range(6):
            x, y = 10 + k * 21.3, r * 32 + 12
            for q in range(9):
                a = q * .698
                c.line(x, y, x + 10 * math.cos(a), y + 8 * math.sin(a), 3.6, (36, 72, 60), 1, 2.4); c.line(x, y, x + 9 * math.cos(a), y + 7 * math.sin(a), 1.8, R.choice(((86, 146, 82), (122, 172, 96))), 1, 1)
            c.ell(x, y + 1, 4.8, 3.6, INK); c.ell(x, y + .6, 3.8, 2.8, (246, 246, 244))
    c = cell("HOUSE", 128, 64, (204, 192, 180))
    c.rect(0, 40, 128, 64, (110, 88, 84)); c.rect(0, 0, 128, 3, (70, 56, 64))
    windows(c, 8, 16, 38, 56, WARM, 4); windows(c, 48, 16, 80, 56, mix(WARM, W, .3), 4); windows(c, 90, 16, 120, 38, None, 3)
    for x in (0, 42, 84, 124):
        c.rect(x, 0, x + 4, 64, (82, 64, 66))
    c.rect(0, 58, 128, 64, (128, 122, 126)); c.rect(0, 9, 128, 11, (96, 76, 74))
    c = cell("BREW", 160, 72, (232, 226, 218))  # shochu distillery: white walls, lattice, its name in large letters
    c.rect(0, 44, 160, 72, (58, 56, 80))
    for k in range(-5, 24):
        c.line(k * 8, 72, k * 8 + 28, 44, 1.8, (222, 220, 226)); c.line(k * 8 + 28, 72, k * 8, 44, 1.8, (222, 220, 226))
    c.rect(0, 42, 160, 45, (88, 82, 100)); c.text("薩摩焼酎 黒煙", 80, 22, 21, (44, 34, 48), fit=136, bold=.02)
    c.rect(60, 48, 100, 72, (70, 46, 50)); c.rect(62, 50, 98, 72, WARM)
    for k in range(6):
        c.rect(62 + k * 7, 50, 63.4 + k * 7, 72, (92, 60, 58))
    c = cell("CASK", 32, 48, (206, 176, 120)); c.vtext("芋", 16, 8, 40, 22, (60, 34, 40), .02)
    for y in (4, 41):
        c.rect(0, y, 32, y + 3, (110, 82, 60))
    c = cell("IMO", 32, 96, (120, 50, 104)); c.frame(0, 0, 32, 96, 2, (250, 210, 100)); c.vtext("安納いも", 16, 6, 90, 18, (255, 236, 180), .018)
    c = cell("WARN", 64, 64, (250, 206, 50), 0)  # beware of falling stones from the volcano
    c.poly([(32, 0), (64, 32), (32, 64), (0, 32)], INK); c.poly([(32, 2.6), (61.4, 32), (32, 61.4), (2.6, 32)], (250, 206, 50)); c.poly([(14, 44), (26, 26), (37, 26), (50, 44)], INK)
    c.ell(28, 18, 5, 4, INK); c.ell(35, 14, 5.6, 4.6, INK); c.ell(33, 21, 4.4, 4, INK); c.ell(47, 27, 2, 2, INK); c.ell(18, 27, 1.8, 1.8, INK)
    c = cell("FERRY", 160, 56, W, 0)
    c.poly([(2, 32), (158, 32), (150, 55), (10, 55)], INK); c.poly([(5, 33.4), (155, 33.4), (148, 48), (11, 48)], (244, 240, 230)); c.poly([(11, 48), (148, 48), (146, 54), (13, 54)], (230, 120, 50)); c.rect(7, 38, 152, 41, (230, 120, 50))
    for y, x0, x1 in ((22, 14, 146), (12, 26, 134)):
        c.rect(x0 - 1, y - 1, x1 + 1, y + 11, INK); c.rect(x0, y, x1, y + 10, (246, 244, 238))
        for k in range(int((x1 - x0) // 8)):
            c.rect(x0 + 2 + k * 8, y + 2.6, x0 + 7.4 + k * 8, y + 7.4, WARM)
    c.rect(70, 3, 90, 12, INK); c.rect(71, 4, 89, 11, (230, 120, 50)); c.rect(40, 4, 41.4, 12, INK); c.rect(116, 4, 117.4, 12, INK)
    c = cell("LAVA", 96, 48, (58, 52, 66), 0)  # rocks of an old flow along the shore
    for grow, dark in ((1.8, 1), (0, 0)):
        for x, y, r in ((12, 42, 13), (32, 36, 17), (56, 40, 15), (76, 34, 16), (90, 44, 10), (46, 28, 10)):
            q = random.Random(int(x))
            c.poly([(x + (r + grow) * q.uniform(.8, 1.1) * math.cos(a * .7), min(48, y + (r + grow) * .8 * q.uniform(.8, 1.1) * math.sin(a * .7))) for a in range(9)], INK if dark else (76, 68, 84))
            if not dark: c.poly([(x - r * .7, y - r * .1), (x - r * .2, y - r * .7), (x + r * .3, y - r * .5), (x - r * .1, y)], (128, 120, 132))
    c = cell("PALM", 96, 128, (70, 130, 90), 0)  # stout phoenix palm
    c.poly([(40, 128), (43, 56), (53, 56), (56, 128)], INK); c.poly([(42, 128), (44.6, 56), (51.4, 56), (54, 128)], (118, 90, 82))
    for k in range(12):
        c.poly([(42, 60 + k * 6), (48, 63.4 + k * 6), (54, 60 + k * 6), (54, 62 + k * 6), (48, 65.6 + k * 6), (42, 62 + k * 6)], (72, 54, 62))
    for grow, sh in ((2, 0), (0, 1)):
        for k in range(17):
            a = -.5 + k * (math.pi + 1) / 16
            l = 45 - 6 * abs(math.sin(k * 2.1))
            px, py = 48, 50
            for q in range(6):
                t = (q + 1) / 6
                nx, ny = 48 + l * math.cos(a) * t, 50 - l * math.sin(a) * t * .9 + 17 * t * t
                c.line(px, py, nx, ny, (7 + grow * 2) * (1 - t * .7) + grow, INK if not sh else R.choice(((56, 104, 78), (88, 140, 90), (126, 166, 100))), 1, (7 + grow * 2) * (1 - t * .85) + grow); px, py = nx, ny


# ---- Okinawa: red roofs and lions, coral walls, lagoon ------------------------------------------------------------
def okinawa():
    R = random.Random(601)
    rail()
    roadsign("那覇", "Naha", "6 km", "58")
    c = cell("ROOF", 96, 64, (196, 84, 60))  # red tiles held with white mortar
    for r in range(8):
        c.rect(0, r * 8, 96, r * 8 + 1.6, (130, 48, 48))
        for k in range(13):
            c.rect(k * 8, r * 8, k * 8 + 3, r * 8 + 8, (238, 226, 216)); c.rect(k * 8 + 2.4, r * 8, k * 8 + 3.2, r * 8 + 8, (150, 100, 100)); c.rect(k * 8 + 3.6, r * 8 + 2, k * 8 + 6, r * 8 + 7.4, (228, 116, 78), .8)
    c.rect(0, 0, 96, 4, (238, 226, 216)); c.rect(0, 60, 96, 64, (120, 44, 46))
    c = cell("LAGOON", 128, 128, (24, 150, 166))  # shallow water over sand and coral; the left edge is the beach
    c.grad(0, 0, 128, 128, (90, 214, 200), (18, 104, 152), horiz=True, bands=7)
    for k in range(26):
        x, y, r = R.uniform(28, 128), R.random() * 128, R.uniform(4, 10)
        c.ell(x, y, r, r * .6, (30, 104, 130), .55); c.ell(x + r * .4, y + 2, r * .5, r * .3, (120, 90, 140), .4)
    for k in range(54):
        x, y, l = R.uniform(4, 128), R.random() * 128, R.uniform(4, 15)
        c.line(x, y - l / 2, x + R.uniform(-2, 2), y + l / 2, 1.4, (206, 252, 240), .75, .4)
    for y in range(0, 128, 2):  # foam
        x = 7 + 3 * math.sin(y * 2 * math.pi / 64) + 1.6 * math.sin(y * 2 * math.pi / 32)
        c.rect(0, y, x, y + 2, (238, 226, 204)); c.rect(x, y, x + 3.4, y + 2, (250, 255, 252))
    c = cell("SAND", 64, 64, (232, 216, 190))
    for k in range(70):
        c.ell(R.random() * 64, R.random() * 64, R.uniform(.7, 3), R.uniform(.5, 1), R.choice(((210, 190, 170), (246, 236, 214), (196, 176, 164))), .8)
    c = cell("YARD", 128, 128, (206, 194, 176))  # coral sand lanes, lawns, flowers
    c.rect(0, 0, 52, 128, (96, 132, 88)); c.rect(74, 14, 128, 128, (88, 124, 86)); c.rect(50, 0, 53, 128, (150, 146, 144)); c.rect(73, 14, 76, 128, (150, 146, 144)); c.rect(73, 12, 128, 15, (150, 146, 144))
    for k in range(150):
        x = R.choice((R.uniform(2, 49), R.uniform(78, 126)))
        c.ell(x, R.uniform(18, 126), R.uniform(1.6, 3.4), 1.6, R.choice(((70, 108, 78), (122, 158, 94), (240, 70, 90), (246, 120, 170))) if R.random() < .7 else (122, 158, 94))
    c = cell("CANE", 128, 80, (110, 150, 90), 0)  # tall sugar cane with silver plumes; repeats
    c.rect(0, 40, 128, 80, (44, 76, 62))
    for layer, cols in enumerate((((44, 82, 66), (58, 100, 72)), ((76, 124, 78), (98, 146, 84)), ((130, 172, 96), (112, 158, 90)))):
        for k in range(34):
            x, h, l = R.random() * 128, R.uniform(46, 66) - layer * 5, R.uniform(-8, 8)
            for dx in (-128, 0, 128):
                c.line(x + dx, 80, x + dx + l * .3, 80 - h, 2.2, cols[0], 1, 1)
                for q in (.5, .72, .9):
                    c.line(x + dx + l * .3 * q, 80 - h * q, x + dx + l * .3 * q + (l + 9 if (k + int(q * 10)) & 1 else l - 9), 80 - h * q - 5, 2.4, cols[1], 1, .3)
                if layer < 2 and k % 3 == 0: c.line(x + dx + l * .3, 80 - h, x + dx + l * .3 + 3, 80 - h - 12, 4.4, (216, 204, 216), 1, 1)
    c = cell("HOUSE", 128, 56, (150, 104, 80))  # open wooden house in the shade of its eaves
    c.rect(0, 0, 128, 6, (84, 54, 54)); c.rect(0, 48, 128, 56, (176, 168, 166))
    for k in range(4):
        x = 5 + k * 31
        c.rect(x, 9, x + 26, 47, (70, 44, 50)); c.rect(x + 1.4, 10.4, x + 24.6, 47, WARM if k != 2 else (96, 66, 62)); c.rect(x + 1.4, 34, x + 24.6, 47, (232, 156, 92) if k != 2 else (84, 56, 58)); c.rect(x + 12.2, 9, x + 13.8, 47, (70, 44, 50))
    c = cell("CORAL", 128, 32, (170, 166, 160))  # dry wall of coral limestone with bougainvillea
    for k in range(60):
        x, y, r = R.random() * 128, R.random() * 32, R.uniform(4, 8)
        for dx in (-128, 0, 128):
            c.ell(x + dx, y, r + .9, r * .7 + .9, (92, 90, 106)); c.ell(x + dx, y, r, r * .7, R.choice(((186, 182, 172), (158, 154, 152), (204, 200, 186), (142, 140, 146))))
    for cx in (30, 96):
        for k in range(46):
            c.ell(cx + R.gauss(0, 11), abs(R.gauss(0, 7)), 2.8, 2.2, R.choice(((226, 50, 130), (250, 104, 170), (170, 30, 106), (70, 116, 78))))
    def shisa(name, open_mouth):
        c = cell(name, 64, 80, W, 0)
        o, b, l, d = INK, (216, 116, 72), (246, 164, 104), (156, 70, 58)
        for g, col in ((2, o), (0, b)):
            c.ell(32, 60, 17 + g, 18 + g, col); c.rect(18 - g, 58, 27 + g, 78 + g, col); c.rect(37 - g, 58, 46 + g, 78 + g, col); c.ell(50, 48, 6 + g, 11 + g, col, 1, .4)
            for k in range(11):
                a = k * .571
                c.ell(32 + 19 * math.cos(a), 28 + 17 * math.sin(a), 7.6 + g, 7.6 + g, col if g else mix(b, d, .55 if k & 1 else .2))
        c.ell(32, 28, 18, 16.6, l); c.ell(32, 55, 10, 13, l)
        for k in range(3):
            c.ell(32, 48 + k * 6, 6 - k, 1.2, d)
        for s in (-1, 1):
            c.ell(32 + s * 8, 23, 5.6, 5.6, o); c.ell(32 + s * 8, 23, 4.4, 4.4, W); c.ell(32 + s * 7, 23.6, 2.2, 2.4, o); c.line(32 + s * 3, 15.4, 32 + s * 14, 13.6, 3.6, d, 1, 1.4)
        c.ell(32, 30, 5.6, 3.8, d); c.ell(30, 30.4, 1, 1, o); c.ell(34, 30.4, 1, 1, o)
        if open_mouth:
            c.ell(32, 38.6, 11, 6, o); c.ell(32, 39.6, 9, 4, (196, 44, 56))
            for s in (-1, 1): c.poly([(32 + s * 8, 34.4), (32 + s * 4, 34.4), (32 + s * 6, 39)], W); c.poly([(32 + s * 6.6, 43), (32 + s * 3, 43.6), (32 + s * 5, 39.6)], W)
        else:
            c.rect(21, 36.4, 43, 41, o); c.rect(22, 37.4, 42, 40, W)
            for k in range(6): c.rect(24.6 + k * 3.2, 37.4, 25.2 + k * 3.2, 40, o)
        for x in (18.6, 37.6):
            for k in range(2): c.line(x + 2.6 + k * 3, 73, x + 2.6 + k * 3, 78, 1, d)
    shisa("SHISA", True); shisa("SHISA2", False)
    c = cell("CASTLE", 160, 64, (196, 44, 44))  # vermilion hall of a southern kingdom
    c.rect(0, 0, 160, 8, (140, 28, 38))
    for k in range(20):
        c.rect(k * 8 + 1.6, 2, k * 8 + 6, 6, (250, 200, 84) if k & 1 else (60, 130, 116))
    for k in range(9):
        x = k * 19.5
        c.rect(x, 8, x + 4, 58, (232, 78, 60)); c.rect(x, 8, x + 1.2, 58, (255, 140, 100))
        if k < 8:
            c.rect(x + 5.4, 14, x + 18, 56, (110, 22, 36)); c.rect(x + 6.4, 15, x + 17, 56, (255, 206, 120)); c.rect(x + 6.4, 40, x + 17, 56, (222, 134, 82))
            for q in range(4): c.rect(x + 8.4 + q * 2.4, 15, x + 9.2 + q * 2.4, 56, (130, 30, 40))
            c.rect(x + 6.4, 28, x + 17, 29.2, (130, 30, 40))
    c.rect(0, 58, 160, 64, (196, 190, 184))
    c = cell("GABLE", 96, 40, W, 0)  # curved gable over the door, dragons in gold
    c.poly([(0, 38), (12, 32), (26, 18), (48, 3), (70, 18), (84, 32), (96, 38), (84, 40), (12, 40)], INK)
    c.poly([(6, 37), (16, 32), (29, 20), (48, 6), (67, 20), (80, 32), (90, 37)], (206, 44, 46)); c.poly([(26, 37), (36, 24), (48, 15), (60, 24), (70, 37)], (60, 120, 130))
    c.ell(48, 29, 6, 6, (250, 200, 84)); c.ell(48, 29, 3, 3, (206, 44, 46))
    for s in (-1, 1):
        c.line(48 + s * 8, 33, 48 + s * 15, 26, 3, (250, 200, 84), 1, 2); c.line(48 + s * 15, 26, 48 + s * 20, 34, 2.6, (250, 200, 84), 1, 1)
        c.line(48 + s * 22, 22, 48 + s * 38, 35, 1.8, (250, 200, 84))
    c = cell("PLAQUE", 96, 32, (170, 34, 42)); c.frame(0, 0, 96, 32, 2.6, (250, 200, 84)); c.text("守礼之邦", 48, 16, 17, (255, 220, 120), fit=82, bold=.016)
    c = cell("SOBA", 96, 56, (250, 244, 230)); c.rect(0, 0, 96, 18, (30, 130, 150)); c.text("沖縄そば", 48, 9, 12, W, fit=84, bold=.016); c.rect(4, 22, 92, 54, (255, 226, 150)); c.rect(4, 42, 92, 54, (96, 66, 62))
    for k in range(12):
        c.ell(9 + k * 7, 39, 3.4, 3.4, R.choice(((250, 190, 50), (240, 100, 60), (110, 170, 70), (230, 70, 110))))
    for x in (4, 47, 90): c.rect(x, 18, x + 2, 56, (84, 56, 58))
    c = cell("COCO", 96, 144, (70, 150, 100), 0)  # coconut palm bent by the sea wind
    P = [(36 + 22 * (t / 10) ** 1.7, 144 - 96 * t / 10) for t in range(11)]
    for w, col in ((8, INK), (5.2, (164, 130, 110)), (1.6, (206, 176, 146))):
        for (x0, y0), (x1, y1) in zip(P, P[1:]): c.line(x0, y0, x1, y1, w * (1 - (144 - y0) / 330), col, 1, w * (1 - (144 - y1) / 330))
    for k in range(10):
        c.line(P[k][0] - 2.4, P[k][1] - 4, P[k][0] + 2.6, P[k][1] - 5, 1, (104, 78, 80))
    hx, hy = P[-1]
    for g, sh in ((1.6, 0), (0, 1)):
        for k, (a, l) in enumerate(((3.5, 42), (3.0, 48), (2.55, 45), (2.1, 40), (1.55, 38), (1.0, 38), (.5, 38), (.05, 36), (-.35, 32), (3.9, 32))):
            px, py = hx, hy
            for q in range(7):
                t = (q + 1) / 7
                nx, ny = hx + l * math.cos(a) * t, hy - l * math.sin(a) * t + 26 * t * t
                w = 9 * math.sin(math.pi * min(1, t * .8 + .15)) + 1
                c.line(px, py, nx, ny, w + g * 2, INK if not sh else ((60, 122, 88), (92, 160, 98))[k & 1], 1, w * .86 + g * 2)
                if sh: c.line(px, py, nx, ny, 1.4, (168, 204, 120))
                px, py = nx, ny
    for x, y in ((-4, 4), (3, 5), (0, 1)):
        c.ell(hx + x, hy + y, 4.2, 4.4, INK); c.ell(hx + x, hy + y, 3, 3.2, (132, 86, 62))
    c = cell("SAIL", 48, 64, (236, 214, 176)); c.grad(0, 0, 48, 64, (250, 234, 200), (216, 178, 140))
    for k in range(8):
        c.rect(0, 4 + k * 8, 48, 5.4 + k * 8, (150, 96, 76))


PAINT = dict(SHIKOKU=shikoku, FUKUOKA=fukuoka, NAGASAKI=nagasaki, KAGOSHIMA=kagoshima, OKINAWA=okinawa)
import paint_places_shore as shore; PAINT = {p: shore.add(p, f) for p, f in PAINT.items()}

# ---- skies -------------------------------------------------------------------------------------------------------
GRADS = dict(  # same meaning as GRAD; the other hours keep the common colours
    OKINAWA=dict(
        NIGHT=[(0, (6, 14, 44)), (90, (10, 34, 78)), (170, (18, 70, 116)), (225, (36, 106, 142)), (256, (56, 126, 154))],
        DAWN=[(0, (30, 74, 130)), (80, (66, 130, 172)), (150, (130, 190, 204)), (205, (214, 216, 206)), (236, (250, 206, 178)), (256, (226, 196, 188))],
        DUSK=[(0, (40, 26, 92)), (80, (104, 46, 126)), (150, (206, 72, 120)), (205, (250, 124, 92)), (236, (255, 184, 104)), (256, (236, 150, 112))]),
    KAGOSHIMA=dict(
        DUSK=[(0, (34, 24, 56)), (80, (78, 38, 74)), (150, (154, 62, 80)), (205, (224, 98, 70)), (236, (246, 142, 78)), (256, (206, 116, 92))]),
)


def stops(place, time):
    return GRADS.get(place, {}).get(time)


CLOUDY = [(90, 60, 380, 70, 1), (420, 40, 420, 76, 2), (780, 70, 420, 72, 3), (250, 130, 400, 54, 4), (640, 124, 420, 56, 5), (960, 140, 360, 50, 6), (480, 178, 360, 34, 7), (60, 184, 300, 32, 8)]
FAIR = [(90, 140, 210, 26, 1), (380, 92, 170, 20, 2), (560, 158, 240, 22, 3), (840, 120, 230, 28, 4), (985, 176, 160, 18, 5)]


def sky_shikoku(time, c, R):
    far, mid, near = HILLS[time]
    fog = dict(NIGHT=(92, 104, 158), DAWN=(232, 214, 214), DUSK=(238, 150, 122), STORM=(104, 110, 140))[time]
    orb(c, time, 520, 70 if time == "NIGHT" else 150)
    clouds(c, time, CLOUDY if time == "STORM" else FAIR[1:4:2])
    def crags(y, amp, col, seed, n):  # steep valley sides, broken lines from peak to pass
        q = random.Random(seed)
        P = []
        for k in range(n):
            w = 1024 / n
            P += [((k + q.uniform(.1, .3)) * w, y - amp * q.uniform(0, .2)), ((k + q.uniform(.5, .75)) * w, y - amp * q.uniform(.6, 1))]
        first = P[0]
        P.append((first[0] + 1024, first[1]))
        L = [P[0]]
        for (x0, y0), (x1, y1) in zip(P, P[1:]):
            m = 6
            for j in range(1, m + 1):
                t = j / m
                L.append((x0 + (x1 - x0) * t, y0 + (y1 - y0) * t + (0 if j == m else q.uniform(-1, 1) * amp * .06)))
        for dx in (-1024, 0):
            c.poly([(x + dx, h) for x, h in L] + [(L[-1][0] + dx, 256), (L[0][0] + dx, 256)], col)
            for k in range(1, len(P) - 1, 2):  # the side away from the light, with its spurs
                (x, h), (x1, h1) = P[k], P[k + 1]
                c.poly([(x + dx, h)] + [(a + dx, b) for a, b in L if x < a <= x1] + [(x1 + dx, 256), (x + dx + (x1 - x) * .45, 256), (x + dx + (x1 - x) * .2, h + (256 - h) * .62), (x + dx + (x1 - x) * .34, h + (256 - h) * .4), (x + dx + 2, h + (256 - h) * .2)], mix(col, INK, .17))
        for k in range(420):  # firs along the crest
            x = q.random() * 1024
            i = min(range(len(L) - 1), key=lambda i: 0 if L[i][0] <= x + (1024 if x < L[0][0] else 0) <= L[i + 1][0] else 1)
            (x0, y0), (x1, y1) = L[i], L[i + 1]
            xx = x + (1024 if x < L[0][0] else 0)
            h = y0 + (y1 - y0) * (xx - x0) / max(1, x1 - x0); t = q.uniform(2.5, 5.5)
            c.poly([(x - 1.5, h + 2), (x, h - t), (x + 1.5, h + 2)], col)
    crags(206, 128, far, 5, 7)
    for x, y, w in ((140, 196, 200), (520, 188, 240), (900, 200, 220)):
        c.glow(x, y, w, 15, fog, .75, .8, bands=4)
    crags(238, 92, mid, 9, 9); lights(c, 196, 226, 34, R, 200, 420); lights(c, 200, 226, 26, R, 660, 830)
    for x, y, w in ((300, 226, 230), (720, 222, 260), (1000, 228, 160)):
        c.glow(x, y, w, 13, fog, .8, .8, bands=4)
    ridge(c, 250, 34, near, 23, trees=.9)


def sky_fukuoka(time, c, R):
    far, mid, near = HILLS[time]
    orb(c, time, 300, 176 if time == "NIGHT" else 214)
    clouds(c, time, CLOUDY if time == "STORM" else FAIR[::2])
    ridge(c, 234, 30, far, 71)
    skyline(c, time, R, ((mix(far, mid, .4), 14, 40, .16), (mid, 10, 34, .26), (near, 5, 24, .36)), (560, 760))
    x = 640  # the tower by the sea: a tall mirror cut on the slant
    body = dict(NIGHT=((116, 176, 232), (58, 92, 170)), DAWN=((206, 226, 240), (136, 160, 200)), DUSK=((255, 190, 150), (170, 90, 120)), STORM=((120, 140, 176), (74, 88, 128)))[time]
    c.glow(x, 180, 60, 90, (130, 190, 250), .25, 1.5)
    c.poly([(x - 13, 254), (x - 11, 120), (x, 98), (x, 254)], body[0]); c.poly([(x, 254), (x, 98), (x + 11, 120), (x + 13, 254)], body[1])
    for k in range(18):
        c.rect(x - 12, 130 + k * 7, x + 12, 131 + k * 7, mix(body[1], INK, .4), .7)
    c.rect(x - 11.4, 150, x + 11.4, 158, (255, 226, 150)); c.line(x, 98, x, 62, 1.8, body[0], 1, .8)
    for y in (62, 80):
        c.ell(x, y, 1.6, 1.6, (255, 80, 70))
    for k in range(9):
        c.ell(x + 7 * math.sin(k * .9), 246 - k * 9.6, 2, 1.6, ((255, 226, 130), (255, 140, 190), (160, 246, 255))[k % 3])
    x = 716  # the dome of the ball club
    c.poly([(x + 44 * math.cos(a), 252 - 27 * math.sin(a)) for a in np.linspace(0, math.pi, 24)], mix(near, W, .34)); c.poly([(x + 44 * math.cos(a), 252 - 27 * math.sin(a)) for a in np.linspace(0, 1.3, 14)] + [(x + 8, 252)], mix(near, W, .2)); c.rect(x - 46, 246, x + 46, 256, near)
    for k in range(14):
        c.rect(x - 43 + k * 6.4, 247.6, x - 40 + k * 6.4, 250, WARM)


def sky_nagasaki(time, c, R):
    far, mid, near = HILLS[time]
    orb(c, time, 700, 120 if time == "NIGHT" else 206)
    clouds(c, time, CLOUDY if time == "STORM" else FAIR[1::2])
    H0 = ridge(c, 218, 70, far, 81); H = ridge(c, 240, 66, mid, 82); H2 = ridge(c, 254, 40, near, 83)
    dim = dict(NIGHT=1, DAWN=.45, DUSK=.8, STORM=.75)[time]
    for _ in range(1500):  # lights all the way up the hills: the view the town is known for
        x = R.random() * 1024
        h = R.choice((H, H, H2))
        y = h(x) + 5 + R.random() ** 1.25 * (250 - h(x))
        if y < 250:
            c.rect(x, y, x + 1.7, y + 1.5, R.choice(((255, 212, 140), (255, 236, 190), (255, 180, 100), (180, 222, 250))), dim * R.uniform(.55, 1))
    for x0 in (170, 610, 880):  # streets winding up
        for k in range(24):
            x = x0 + 15 * math.sin(k * .55) + k * 1.2
            if 249 - k * 2.1 > H(x) + 3: c.ell(x, 249 - k * 2.1, 1.2, 1.1, (255, 244, 200), dim)
    x = 395  # masts on the summit
    for dx, h in ((0, 30), (9, 24), (-8, 20)):
        y = H0(x + dx); c.line(x + dx, y + 2, x + dx, y - h, 1.8, mix(far, W, .3)); c.ell(x + dx, y - h, 1.8, 1.8, (255, 80, 70))
    x, y, k3 = 520, 214, mix(near, W, .3)  # cable-stayed bridge across the mouth of the harbour, and the giant crane
    c.rect(x - 110, 238, x + 110, 240.4, k3)
    for s in (-46, 46):
        c.line(x + s - 5, 252, x + s, 196, 2.2, k3); c.line(x + s + 5, 252, x + s, 196, 2.2, k3)
        for k in range(1, 8):
            c.line(x + s, 199, x + s - k * 7.6, 238, .7, k3, .8); c.line(x + s, 199, x + s + k * 6, 238, .7, k3, .8)
        c.ell(x + s, 195, 1.5, 1.5, (255, 80, 70))
    x = 800
    c.line(x - 7, 254, x - 4, 200, 3, k3); c.line(x + 7, 254, x + 4, 200, 3, k3); c.line(x - 6, 240, x + 5, 218, 1.4, k3); c.line(x + 6, 240, x - 5, 218, 1.4, k3)
    c.rect(x - 24, 194, x + 50, 200, k3); c.rect(x - 24, 200, x - 12, 208, k3); c.poly([(x - 4, 194), (x, 184), (x + 4, 194)], k3); c.line(x + 38, 200, x + 38, 222, .9, k3); c.ell(x, 183, 1.5, 1.5, (255, 80, 70))


def sky_kagoshima(time, c, R):
    far, mid, near = HILLS[time]
    orb(c, time, 760, 120 if time == "NIGHT" else 214)
    clouds(c, time, CLOUDY[:4] if time == "STORM" else [(930, 176, 200, 18, 3), (690, 176, 150, 16, 5)])
    fx, w, h = 430, 250, 92
    body, lit = dict(NIGHT=((52, 54, 104), (84, 88, 150)), DAWN=((104, 110, 160), (150, 152, 192)), DUSK=((96, 44, 82), (166, 80, 98)), STORM=((50, 54, 84), (76, 80, 114)))[time]
    prof = [(-1, 0), (-.8, .10), (-.6, .28), (-.42, .55), (-.28, .82), (-.2, .93), (-.14, .90), (-.08, .96), (-.02, .88), (.05, .92), (.12, 1.0), (.18, .97), (.26, .84), (.42, .52), (.62, .26), (.82, .09), (1, 0)]
    pts = [(fx + w * a, 248 - h * b) for a, b in prof]
    vx, vy = fx - 4, 248 - h * .9
    # the column of ash, leaning with the wind
    smoke = dict(NIGHT=((72, 66, 104), (104, 98, 138), (150, 142, 176)), DAWN=((132, 126, 154), (182, 172, 186), (238, 214, 208)), DUSK=((84, 46, 78), (146, 82, 98), (244, 148, 112)), STORM=((52, 52, 74), (78, 78, 102), (112, 112, 136)))[time]
    q = random.Random(12)
    puffs = []
    for k in range(64):
        t = (k / 63) ** 1.1
        r = 6 + 36 * t
        puffs.append((vx + 230 * t ** 1.4 + q.gauss(0, 1) * r * .42, vy - 106 * t ** .8 + q.gauss(0, 1) * r * .24, r * q.uniform(.55, .95)))
    for x, y, r in puffs: c.ell(x + 2, y + 3, r + 1.6, r * .86 + 1.6, mix(smoke[0], INK, .3))
    for x, y, r in puffs: c.ell(x, y, r, r * .86, smoke[0])
    for x, y, r in puffs: c.ell(x - r * .14, y - r * .16, r * .74, r * .6, smoke[1])
    for x, y, r in puffs[::2]: c.ell(x - r * .3, y - r * .34, r * .36, r * .26, smoke[2])
    if time in ("NIGHT", "STORM", "DUSK"):  # fire under it, lightning inside
        c.glow(vx, vy - 6, 66, 58, (255, 110, 50), .75, 1.5, bands=7)
        for bx, by, s in ((vx + 22, vy - 74, 1), (vx + 74, vy - 104, -1)) if time != "DUSK" else ():
            z = [(bx, by), (bx + 6 * s, by + 13), (bx - 1 * s, by + 16), (bx + 8 * s, by + 34), (bx + 3 * s, by + 37), (bx + 10 * s, by + 54)]
            for ww, col, a in ((4.4, (190, 150, 255), .45), (1.7, (255, 246, 255), 1)):
                for p, r in zip(z, z[1:]): c.line(*p, *r, ww, col, a)
    c.poly(pts + [(fx + w, 256), (fx - w, 256)], body)
    c.poly([(fx + w * a, 248 - h * b) for a, b in prof[:7]] + [(fx - w * .10, 248 - h * .6), (fx - w * .2, 248 - h * .3), (fx - w * .3, 252), (fx - w, 252)], lit)
    for k in range(17):  # gullies
        a = -.8 + k * .1
        b = np.interp(a, [p[0] for p in prof], [p[1] for p in prof])
        c.poly([(fx + w * a * .7, 248 - h * (b * .55 + .3) * .92), (fx + w * a * 1.02 + 4, 248 - h * b * .25), (fx + w * a * 1.02 - 5, 248 - h * b * .2)], mix(body, INK, .25), .8)
    if time != "DAWN":
        for s, k in ((-1, .9), (1, 1.2), (0, .6)):  # red-hot rock running down
            x, y = vx + s * 5, vy + 2
            for q2 in range(9):
                nx, ny = x + s * 2.2 * k + R.uniform(-1.6, 1.6), y + 4.6 * k
                c.line(x, y, nx, ny, 3.4 - q2 * .3, (255, 90, 40), .9); c.line(x, y, nx, ny, 1.5 - q2 * .13, (255, 220, 120)); x, y = nx, ny
        c.ell(vx, vy + 1, 13, 3, (255, 150, 60)); c.ell(vx, vy + 1, 8, 1.8, (255, 236, 160))
        for k in range(26):
            a, r = R.uniform(.5, 2.64), R.uniform(8, 48)
            c.ell(vx + r * math.cos(a), vy - r * math.sin(a), 1.2, 1.2, (255, 190, 90))
    ridge(c, 253, 13, mid, 91, trees=.3)
    lights(c, 243, 250, 60, R, 200, 660)


def sky_okinawa(time, c, R):
    far, mid, near = HILLS[time]
    if time == "NIGHT":  # stars down to the sea, the Milky Way
        for _ in range(260):
            x, y, r = R.random() * 1024, R.random() * 226, R.choice((.55, .7, 1.0))
            c.ell(x, y, r, r, (220, 240, 255), .35 + .6 * R.random())
        for k in range(16):
            t = k / 15
            c.glow(520 + t * 330, 232 - t * 236, 66, 40, (110, 170, 226), .2, 1.3)
        for _ in range(620):
            t = R.random()
            c.ell(520 + t * 330 + R.gauss(0, 19), 232 - t * 236 + R.gauss(0, 13), .65, .65, R.choice(((210, 236, 255), (255, 226, 230), (190, 214, 255))), .75)
    orb(c, time, 260, 150 if time == "NIGHT" else 212)
    if time == "STORM":
        clouds(c, time, CLOUDY)
    else:
        clouds(c, time, [(110, 214, 170, 58, 21), (150, 190, 100, 50, 22), (420, 226, 150, 34, 23), (900, 210, 210, 66, 24), (870, 182, 110, 52, 25), (690, 100, 160, 14, 26)])
    sea = dict(NIGHT=(24, 92, 128), DAWN=(120, 178, 192), DUSK=(150, 76, 120), STORM=(52, 66, 92))[time]
    for x, w, h, col in ((330, 120, 9, mix(far, sea, .3)), (600, 190, 13, far), (820, 70, 7, mid), (60, 90, 8, mid)):  # flat islands
        c.poly([(x + w * t, 250 - h * max(0, 1 - t ** 4) ** .7 * (1 + .1 * math.sin(t * 17))) for t in np.linspace(-1, 1, 40)], col)
    c.rect(0, 249, 1024, 256, sea)
    lights(c, 244, 248, 24, R, 480, 720)


SKY = dict(SHIKOKU=sky_shikoku, FUKUOKA=sky_fukuoka, NAGASAKI=sky_nagasaki, KAGOSHIMA=sky_kagoshima, OKINAWA=sky_okinawa)
HAZE = dict(SHIKOKU=230, FUKUOKA=228, NAGASAKI=240, KAGOSHIMA=240, OKINAWA=241)
