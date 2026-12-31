"""Pictures of the places along the road other than Tokyo: one 512x512 page of small pictures and one 1024x1024 sheet of
skies per place. Loaded by build_models.py after paint.py, whose tools it uses.

A sky sheet holds four skies of 256 rows, one below the other: night, dawn, dusk, storm (rain or snow at night).
Walls are painted in neutral colours: the game adds the light of the hour. Every shop and company is invented."""
import concurrent.futures, json, math, os, random, subprocess, sys
import bpy
import numpy as np
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import paint
from paint import Cell, INK, mix, save

PLACES = ["TOKYO", "COUNTRY", "FUJI", "TOWN", "HOKKAIDO", "OSAKA", "SEA", "ITO", "KYOTO"]  # same order as PlaceId in src/core/places.h
import paint_places_north as north; PLACES += north.PLACES
import paint_places_peaks as peaks; PLACES += peaks.PLACES
import paint_places_south as south
PLACES += list(south.PAINT)
import paint_places_bay as bay
PLACES += list(bay.PAINT)
TIMES = ["NIGHT", "DAWN", "DUSK", "STORM"]
P = 512
W = (255, 255, 255)
WARM, COOL, DARK = (255, 206, 118), (176, 226, 240), (30, 30, 58)


def cell(name, w, h, bg=None, a=1.0):
    paint.CELLS[name] = Cell(w, h, bg, a)
    return paint.CELLS[name]


# ---- pieces shared by several places ------------------------------------------------------------
def rail(snow=False):
    """steel guard rail of a country motorway, see-through between beam and road; 6 m long"""
    c = cell("RAIL", 128, 32, (150, 156, 182), 0)
    for x in (28, 92):
        c.rect(x, 8, x + 7, 32, INK); c.rect(x + 1.2, 8, x + 5.8, 32, (134, 138, 164)); c.rect(x + 1.2, 8, x + 2.6, 32, (196, 200, 218))
    c.rect(0, 4, 128, 20, INK)
    for y0, y1, col in ((5, 8, (238, 240, 246)), (8, 11, (196, 200, 216)), (11, 13, (128, 132, 160)), (13, 16, (226, 228, 238)), (16, 19, (164, 168, 192))):
        c.rect(0, y0, 128, y1, col)
    for x in (30.5, 94.5):  # reflector on every post
        c.rect(x - 1.5, 9, x + 4, 15, INK); c.rect(x - .4, 10, x + 2.9, 14, (255, 168, 52))
    c.rect(0, 4, 1.4, 20, INK, .6)
    if snow:
        for k in range(17):
            c.ell(k * 8, 4.6, 6.4, 3.4, (246, 250, 255))
        c.rect(0, 26, 128, 32, (232, 240, 252))
        for k in range(17):
            c.ell(k * 8 + 3, 26, 6, 3 + (k * 7 % 3), (232, 240, 252))


def kawara(name, base, w=96, h=64):
    """tiled roof; rows run across, the bottom of the picture is the eaves"""
    c = cell(name, w, h, base)
    lo, hi = mix(base, (16, 14, 40), .45), mix(base, (220, 226, 250), .4)
    for r in range(8):
        y = r * h / 8
        c.rect(0, y, w, y + 1.4, lo)
        for k in range(w // 6 + 1):
            c.rect(k * 6, y + 1.4, k * 6 + 1.5, y + h / 8, lo); c.rect(k * 6 + 2.4, y + 2.2, k * 6 + 3.8, y + h / 8 - 1, hi, .7)
    c.rect(0, 0, w, 3, lo); c.rect(0, 3, w, 4.6, hi); c.rect(0, h - 3, w, h, lo)


def conifer(c, x, base, h, w, dark, mid, lit, R, snow=None):
    n = 6
    c.rect(x - w * .05, base - h * .12, x + w * .05, base, (54, 40, 56))
    for k in range(n):
        y1 = base - h * .06 - h * .90 * k / n
        y0 = y1 - h * .90 / n * 1.9
        q = w * .5 * (1 - k / n) ** .8 + w * .05
        j = [R.uniform(-.06, .06) * w for _ in range(4)]
        c.poly([(x, max(y0, base - h)), (x + q * .55, (y0 + y1) / 2 + j[0]), (x + q, y1 + j[1]), (x + q * .3, y1 - h * .02), (x - q * .3, y1 + j[2] * .4), (x - q, y1 + j[3]), (x - q * .5, (y0 + y1) / 2)], dark)
        c.poly([(x, max(y0, base - h)), (x - q * .5, (y0 + y1) / 2), (x - q * .9, y1 + j[3]), (x - q * .2, y1 - h * .04)], mid)
        c.poly([(x - q * .1, max(y0, base - h) + h * .03), (x - q * .5, (y0 + y1) / 2 + 1), (x - q * .8, y1 + j[3] - 1), (x - q * .5, y1 - h * .03)], lit)
        if snow:
            c.poly([(x, max(y0, base - h)), (x + q * .5, (y0 + y1) / 2 + j[0]), (x + q * .75, y1 + j[1] - h * .03), (x + q * .1, (y0 + y1) / 2 + h * .03), (x - q * .75, y1 + j[3] - h * .02), (x - q * .5, (y0 + y1) / 2 - h * .01)], snow, .93)


def leafy(c, x, y, r, dark, mid, lit, R, n=60, squash=.7):
    for col, k, s in ((dark, 1.0, .34), (mid, .82, .24), (lit, .66, .16)):
        for _ in range(n):
            a, d = R.random() * 6.283, math.sqrt(R.random()) * r * k
            c.ell(x + d * math.cos(a) - (1 - k) * r * .35, y + d * math.sin(a) * squash - (1 - k) * r * .5, r * s, r * s * .62, col, 1, R.random() * 3)


def treeline(dark, mid, lit, seed, snow=None, name="TREES", w=256, h=80, density=26, kind="fir"):
    """edge of a forest, 24 m long, repeats"""
    R = random.Random(seed)
    c = cell(name, w, h, dark, 0)
    for layer in range(3):
        for k in range(density):
            x, q = (k + R.random()) * w / density, R.uniform(.62, 1) * (1 - .17 * layer)
            t = (dark, mix(dark, mid, .5), mid)[layer]
            for dx in (-w, 0, w):
                if -30 < x + dx < w + 30:
                    if kind == "fir":
                        conifer(c, x + dx, h, h * q, h * .34, mix(t, INK, .35), t, mix(t, lit, .25 + .25 * layer), random.Random(k + layer * 50), snow if layer else snow and mix(snow, dark, .35))
                    else:
                        leafy(c, x + dx, h * (1 - q * .55), h * q * .42, mix(t, INK, .35), t, mix(t, lit, .3 + .2 * layer), random.Random(k + layer * 50), 16, .9)
    c.grad(0, h * .72, w, h, mix(dark, INK, .5), mix(dark, INK, .5), 0, .9)


def roadsign(ja, en, km, num):
    """green board on two posts at the roadside"""
    G = (12, 92, 80)
    c = cell("SIGN", 128, 72, G)
    c.frame(2, 2, 126, 70, 1.6, (226, 240, 232))
    c.text(ja, 46, 24, 23, (240, 248, 240), fit=78); c.text(en, 46, 48, 10, (240, 248, 240), bold=.004, fit=78)
    c.text(km, 46, 62, 7.5, (240, 248, 240), fit=60)
    c.rect(92, 10, 118, 34, (240, 244, 236)); c.rect(93.6, 11.6, 116.4, 32.4, G); c.text(num, 105, 22, 13, (240, 244, 236), fit=20)
    c.poly([(105, 40), (115, 51), (108, 51), (108, 64), (102, 64), (102, 51), (95, 51)], (240, 248, 240))


def windows(c, x0, y0, x1, y1, on=WARM, bars=2, curtain=None):
    c.rect(x0 - 1, y0 - 1, x1 + 1, y1 + 1, (60, 44, 58)); c.rect(x0, y0, x1, y1, on or DARK)
    if on:
        c.rect(x0, y0 + (y1 - y0) * .6, x1, y1, mix(on, (190, 100, 60), .4))
        if curtain:
            c.rect(x0, y0, x0 + (x1 - x0) * .25, y1, curtain); c.rect(x1 - (x1 - x0) * .25, y0, x1, y1, curtain)
    else:
        c.poly([(x0, y1), (x0 + (x1 - x0) * .4, y0), (x0 + (x1 - x0) * .6, y0), (x0 + (x1 - x0) * .2, y1)], (62, 74, 118), .8)
    for k in range(1, bars):
        x = x0 + (x1 - x0) * k / bars
        c.rect(x - .6, y0, x + .6, y1, (60, 44, 58))


def water(name, deep, light, seed, w=128, h=128, n=70, tint=None):
    R = random.Random(seed)
    c = cell(name, w, h, deep)
    for _ in range(n):
        x, y, l = R.random() * w, R.random() * h, R.uniform(6, 26)
        t = R.random()
        col = mix(deep, light, .2 + .8 * t * t) if not tint or R.random() < .7 else R.choice(tint)
        for dx in (-w, 0, w):
            c.poly([(x + dx - l, y), (x + dx, y - .9 - t), (x + dx + l, y), (x + dx, y + .9 + t)], col, .5 + .4 * t)


# ---- the pages ----------------------------------------------------------------------------------------
def country():
    R = random.Random(31)
    rail(); kawara("ROOF", (84, 92, 122)); kawara("THATCH", (122, 98, 84))
    treeline((26, 48, 62), (40, 76, 78), (92, 134, 108), 5)
    roadsign("甲府", "Kofu", "28 km", "20")
    c = cell("PADDY", 128, 128, (96, 116, 160))  # flooded field: the sky between the rows of young rice
    c.grad(0, 0, 128, 128, (92, 110, 158), (118, 134, 176), bands=4)
    for k in range(9):
        y = R.random() * 128
        c.poly([(R.random() * 40, y), (64, y - 2), (90 + R.random() * 38, y), (64, y + 2)], (164, 176, 208), .6)
    for k in range(12):
        x = 5.3 + k * 10.67
        for r in range(16):
            y = r * 8 + 4 + R.uniform(-1, 1)
            for d in (-2.4, 0, 2.4):
                c.line(x, y + 3, x + d, y - 3.4, 1.6, (52, 104, 84), 1, .5)
            c.line(x, y + 3, x - 1.4, y - 2.4, 1, (150, 190, 120), 1, .4)
    c.rect(0, 0, 128, 5, (92, 104, 78)); c.rect(0, 5, 128, 7, (48, 54, 66)); c.rect(0, 0, 4, 128, (92, 104, 78)); c.rect(4, 0, 5.6, 128, (48, 54, 66))  # earth paths
    c = cell("RICE", 128, 128, (112, 138, 84))  # tall rice
    for k in range(700):
        x, y = R.random() * 128, R.random() * 128
        c.line(x, y + 4, x + R.uniform(-1.5, 1.5), y - 3, 1.7, R.choice(((82, 116, 78), (138, 160, 88), (176, 178, 98), (66, 98, 74))), 1, .5)
    for k in range(12):
        c.rect(k * 10.67, 0, k * 10.67 + 1.8, 128, (54, 78, 70), .7)
    c.rect(0, 0, 128, 5, (92, 104, 78)); c.rect(0, 5, 128, 7, (48, 54, 66)); c.rect(0, 0, 4, 128, (92, 104, 78))
    c = cell("HOUSE", 128, 64, (214, 206, 200))  # farmhouse front: plaster, dark timber, paper doors
    c.rect(0, 44, 128, 64, (104, 76, 72)); c.rect(0, 0, 128, 3, (70, 50, 58))
    for x in (0, 40, 84, 124):
        c.rect(x, 0, x + 4, 64, (76, 54, 60))
    windows(c, 7, 18, 37, 58, WARM, 4); windows(c, 47, 18, 81, 58, mix(WARM, W, .3), 4); windows(c, 91, 18, 120, 40, None, 3)
    for y in (28, 38, 48):
        c.rect(7, y, 37, y + .9, (90, 66, 62)); c.rect(47, y, 81, y + .9, (90, 66, 62))
    c.rect(0, 11, 128, 14, (96, 70, 70)); c.rect(0, 60, 128, 64, (70, 66, 86))
    c = cell("SIDE", 64, 64, (206, 198, 196))
    c.rect(0, 34, 64, 64, (98, 72, 70))
    for k in range(9):
        c.rect(k * 8, 34, k * 8 + 1, 64, (66, 48, 56))
    c.rect(0, 0, 3, 64, (76, 54, 60)); c.rect(61, 0, 64, 64, (76, 54, 60)); c.rect(0, 32, 64, 35, (76, 54, 60))
    windows(c, 22, 12, 42, 28, WARM, 2)
    c = cell("KURA", 64, 64, (232, 230, 230))  # storehouse: white plaster over a lattice of tiles
    c.rect(0, 38, 64, 64, (52, 54, 82))
    for k in range(-5, 10):
        c.line(k * 8, 64, k * 8 + 26, 38, 1.8, (226, 226, 234)); c.line(k * 8 + 26, 64, k * 8, 38, 1.8, (226, 226, 234))
    c.rect(0, 36, 64, 38.5, (92, 94, 120)); c.rect(24, 10, 40, 24, (60, 52, 70)); c.rect(26, 12, 38, 22, (112, 88, 84))
    c = cell("VENDING", 32, 48, (206, 58, 58))  # drinks machine shining alone at night
    c.rect(2, 3, 30, 28, (255, 250, 226))
    for r in range(3):
        for k in range(5):
            c.rect(4 + k * 5, 5 + r * 7.6, 7.4 + k * 5, 10.6 + r * 7.6, R.choice(((210, 60, 60), (50, 120, 180), (240, 180, 60), (60, 150, 100), (120, 70, 50))))
    c.text("つめた〜い", 16, 32.5, 4.6, W, fit=26); c.rect(5, 37, 27, 44, INK); c.rect(6, 38, 26, 40, (90, 90, 120))
    c = cell("CEDAR", 64, 128, (30, 56, 64), 0)
    conifer(c, 32, 128, 126, 54, (22, 42, 56), (40, 78, 76), (98, 140, 110), R)
    c = cell("BAMBOO", 128, 128, (90, 130, 90), 0)
    for k in range(13):
        x = 14 + k * 8.2 + R.uniform(-3, 3); lean = R.uniform(-10, 10); top = R.uniform(2, 26)
        g = R.choice(((104, 146, 92), (82, 124, 88), (132, 168, 98)))
        c.line(x, 128, x + lean, top, 3.4, INK, 1, 1.6); c.line(x, 128, x + lean, top, 2.2, g, 1, .9)
        for r in range(9):
            t = r / 9
            c.rect(x + lean * t - 1.4, 128 - (128 - top) * t - .6, x + lean * t + 1.4, 128 - (128 - top) * t + .4, (190, 206, 150))
        for r in range(20):
            t = R.uniform(.45, 1.02)
            px, py = x + lean * t, 128 - (128 - top) * t
            a = R.uniform(-9, 9)
            c.line(px, py, px + a, py + R.uniform(1, 7), 2.4, R.choice(((60, 100, 80), (98, 144, 92), (146, 180, 104))), 1, .3)
    persimmon()


def persimmon():
    R = random.Random(8)
    c = cell("KAKI", 96, 96, (90, 60, 60), 0)  # bare tree with orange fruit
    def limb(x, y, a, l, w):
        x1, y1 = x + l * math.cos(a), y - l * math.sin(a)
        c.line(x, y, x1, y1, w + 1.6, INK, 1, w * .7 + 1.2); c.line(x, y, x1, y1, w, (98, 72, 80), 1, w * .7)
        if l > 7:
            for d in (-.55, .1, .6):
                limb(x1, y1, a + d + R.uniform(-.15, .15), l * R.uniform(.58, .74), w * .62)
        elif R.random() < .42:
            c.ell(x1, y1 + 2, 3.4, 3.2, INK); c.ell(x1, y1 + 2, 2.6, 2.4, (244, 130, 46)); c.ell(x1 - .8, y1 + 1.2, .9, .8, (255, 206, 130))
    limb(48, 96, 1.57, 25, 6)


def fuji():
    R = random.Random(41)
    rail(); kawara("ROOF", (70, 82, 112))
    treeline((26, 44, 62), (44, 74, 80), (100, 132, 110), 15, kind="round", density=18)
    roadsign("富士吉田", "Fujiyoshida", "7 km", "1")
    c = cell("TEA", 128, 128, (70, 66, 62))  # rows of tea, combed round
    for k in range(6):
        x = k * 21.33 + 10.6
        c.rect(x - 9, 0, x + 9, 128, (34, 66, 62)); c.rect(x - 7.6, 0, x + 6, 128, (58, 102, 74)); c.rect(x - 5.6, 0, x + 1.5, 128, (104, 148, 84))
        for r in range(60):
            y = R.random() * 128
            c.ell(x + R.uniform(-7, 6), y, 1.9, 1.1, R.choice(((44, 84, 68), (128, 170, 94), (160, 192, 108))), .9, R.random() * 3)
    water("LAKE", (66, 84, 138), (196, 204, 232), 42)
    c = cell("SUSUKI", 128, 48, (200, 180, 150), 0)  # pampas grass moving in the wind
    for layer, (stem, plume) in enumerate((((96, 86, 92), (156, 142, 150)), ((128, 112, 96), (206, 190, 176)), ((150, 130, 100), (244, 230, 206)))):
        for k in range(26):
            x, h, l = R.random() * 128, R.uniform(22, 44) - layer * 3, R.uniform(5, 13)
            for dx in (-128, 0, 128):
                c.line(x + dx, 48, x + dx + l * .4, 48 - h * .8, 1.3, stem); c.line(x + dx + l * .4, 48 - h * .8, x + dx + l * 1.3, 48 - h, 3.2, plume, 1, .8)
    c.rect(0, 45, 128, 48, (84, 78, 82))
    c = cell("PINE", 128, 128, (40, 70, 70), 0)  # red pine, flat clouds of needles
    c.line(62, 128, 56, 84, 8, INK, 1, 6.6); c.line(56, 84, 72, 40, 6.6, INK, 1, 4); c.line(62, 128, 56, 84, 5.6, (150, 88, 76), 1, 4.6); c.line(56, 84, 72, 40, 4.6, (150, 88, 76), 1, 2.4)
    c.line(57, 80, 24, 62, 4, INK, 1, 2.4); c.line(64, 60, 100, 48, 4, INK, 1, 2.4)
    for x, y, r in ((24, 58, 21), (100, 45, 22), (72, 26, 25), (46, 40, 17), (86, 66, 14)):
        for col, dy, k in ((INK, 2.5, 1.07), ((28, 54, 62), 1.5, 1), ((48, 88, 80), -1, .88), ((108, 144, 106), -3, .62)):
            c.ell(x - (1 - k) * r * .5, y + dy, r * k, r * .42 * k, col)
        for q in range(26):
            a = R.uniform(-1, 1)
            c.line(x + a * r * .9, y + 1, x + a * r * 1.06, y - r * .5 * (1 - a * a) - R.uniform(0, 3), 1.2, R.choice(((48, 88, 80), (108, 144, 106), (28, 54, 62))), 1, .3)
    c = cell("RYOKAN", 128, 96, (196, 176, 164))  # inn by the lake
    for r in range(3):
        y = 4 + r * 31
        c.rect(0, y + 24, 128, y + 27, (92, 60, 62)); c.rect(0, y + 14, 128, y + 15.2, (110, 74, 70), .8)
        for k in range(4):
            on = WARM if R.random() < .7 else None
            windows(c, 4 + k * 31.5, y + 3, 29 + k * 31.5, y + 23, on, 4)
        for k in range(26):
            c.rect(k * 5, y + 17, k * 5 + 1, y + 24, (92, 60, 62))
    c = cell("NOREN", 64, 32, (36, 52, 104)); c.text("湯の宿", 32, 14, 17, (246, 240, 226), fit=56, bold=.012)
    for x in (16, 32, 48):
        c.rect(x - .6, 20, x + .6, 32, INK)
    c = cell("GRASS", 64, 64, (92, 100, 88))
    for k in range(300):
        x, y = R.random() * 64, R.random() * 64
        c.line(x, y + 3, x + R.uniform(-2, 2), y - 3, 1.5, R.choice(((72, 84, 82), (124, 124, 96), (150, 142, 104), (60, 74, 78))), .9, .4)


def town():
    R = random.Random(51)
    rail(); kawara("ROOF", (74, 98, 140)); kawara("ROOF2", (134, 84, 76))
    roadsign("小田原", "Odawara", "12 km", "1")
    c = cell("SHOPS", 256, 80, (190, 176, 170))  # shopping street: living rooms above, shops below
    S = [("八百屋", (52, 120, 84)), ("本 ひかり堂", (50, 80, 140)), ("お好み焼", (188, 62, 52)), ("写真館", (226, 168, 60))]
    for k, (s, col) in enumerate(S):
        x, wall = k * 64, ((206, 192, 178), (170, 176, 190), (214, 200, 190), (182, 164, 160))[k]
        c.rect(x, 0, x + 64, 80, wall); c.rect(x, 0, x + 1.6, 80, (60, 50, 70)); c.rect(x + 62.4, 0, x + 64, 80, (60, 50, 70))
        windows(c, x + 8, 7, x + 28, 22, WARM if k != 1 else None, 2, (214, 150, 130) if k == 0 else None); windows(c, x + 36, 7, x + 56, 22, None if k != 3 else COOL, 2)
        c.rect(x + 2, 28, x + 62, 41, mix(col, INK, .1)); c.rect(x + 2, 28, x + 62, 29.4, mix(col, W, .5)); c.text(s, x + 32, 35, 9.5, (255, 246, 226), fit=54, bold=.012)
        for q in range(8):  # striped awning
            c.poly([(x + 2 + q * 7.5, 41), (x + 9.5 + q * 7.5, 41), (x + 9.8 + q * 7.5, 49), (x + 1.7 + q * 7.5, 49)], (244, 238, 228) if q & 1 else col)
        c.rect(x + 4, 49, x + 60, 78, (255, 222, 150)); c.rect(x + 4, 49, x + 60, 53, (255, 246, 214))
        for q in range(12):
            h = R.uniform(4, 11)
            c.rect(x + 5 + q * 4.6, 76 - h, x + 8.8 + q * 4.6, 76, R.choice(((190, 80, 70), (80, 130, 90), (90, 100, 150), (220, 150, 70), (130, 90, 90))))
        for q in (4, 31.5, 59):
            c.rect(x + q, 49, x + q + 1.4, 78, (70, 60, 80))
        c.rect(x, 77, x + 64, 80, (84, 80, 104))
    c = cell("KONBINI", 128, 56, (246, 248, 250))
    for y, col in ((2, (232, 96, 44)), (6, (246, 246, 240)), (9, (40, 140, 110))):
        c.rect(0, y, 128, y + 4, col)
    c.rect(40, 1, 88, 15, W); c.text("ニコマート", 64, 6, 7.4, (24, 110, 90), fit=44, bold=.014); c.text("NICOMART 24h", 64, 12, 3.6, (220, 80, 40), fit=42)
    c.rect(2, 17, 126, 53, (214, 246, 250)); c.rect(2, 17, 126, 21, W)
    for k in range(26):
        h = R.uniform(8, 17)
        c.rect(4 + k * 4.7, 52 - h, 7.8 + k * 4.7, 52, R.choice(((210, 90, 80), (240, 200, 90), (90, 150, 190), (110, 170, 120), (240, 240, 250))))
    for k in range(5):
        c.rect(k * 31, 16, k * 31 + 2, 54, (90, 100, 128))
    c.rect(0, 53, 128, 56, (80, 80, 104))
    c = cell("HOME", 96, 64, (208, 196, 184))
    c.rect(0, 32, 96, 64, (176, 158, 152)); c.rect(0, 30, 96, 33, (96, 76, 82))
    windows(c, 8, 8, 30, 24, WARM, 2, (230, 176, 150)); windows(c, 58, 8, 86, 24, None, 2); windows(c, 8, 39, 40, 58, mix(WARM, W, .25), 3)
    c.rect(56, 38, 74, 62, (92, 62, 62)); c.rect(58, 40, 72, 60, (134, 92, 80)); c.rect(76, 40, 80, 50, (240, 220, 160)); c.rect(4, 26, 92, 27.5, (150, 134, 140))
    for k in range(18):
        c.rect(50 + k * 2.3, 24.5, 50.8 + k * 2.3, 30, (120, 104, 116))
    c = cell("PACHINKO", 128, 80, (44, 26, 74))  # the loudest building of a quiet town
    for k in range(9):
        c.poly([(64, 92), (k * 16 - 8, 0), (k * 16 + 2, 0)], (196, 60, 130), .8)
    c.rect(10, 16, 118, 46, INK); c.rect(12, 18, 116, 44, (250, 206, 70)); c.text("パチンコ", 64, 31, 21, (190, 32, 60), fit=96, bold=.018)
    for k in range(26):
        for y in (13, 48):
            c.ell(12 + k * 4.2, y, 1.4, 1.4, (255, 246, 200) if k & 1 else (255, 120, 90))
    c.rect(8, 54, 120, 78, (255, 236, 180)); c.text("ドラゴン会館", 64, 6.5, 7, (255, 230, 200), fit=70)
    for k in range(8):
        c.rect(8 + k * 16, 54, 9.6 + k * 16, 78, (110, 50, 90))
    c = cell("SENTO", 64, 96, (226, 222, 214))  # chimney of the public bath
    for y in range(12):
        c.rect(0, y * 8, 64, y * 8 + 1, (176, 168, 172))
    c.vtext("松の湯", 32, 12, 84, 21, (40, 60, 120), .016)
    c = cell("ROOFS", 256, 64, (50, 54, 92), 0)  # the rest of the town behind
    for layer, col in enumerate(((70, 74, 112), (54, 56, 94))):
        x = -10
        while x < 262:
            w, h = R.uniform(18, 36), R.uniform(20, 42) - layer * 9
            c.rect(x + 2, 64 - h, x + w - 2, 64, col); c.poly([(x - 2, 64 - h), (x + w * .5, 64 - h - 9), (x + w + 2, 64 - h)], mix(col, INK, .3))
            for q in range(int(w // 8)):
                if R.random() < .55:
                    c.rect(x + 5 + q * 7, 64 - h + 5, x + 9.5 + q * 7, 64 - h + 9.5, WARM if R.random() < .75 else COOL)
            if R.random() < .4:
                c.line(x + w * .7, 64 - h - 4, x + w * .7, 64 - h - 15, .9, col); c.line(x + w * .7 - 4, 64 - h - 13, x + w * .7 + 4, 64 - h - 12, .9, col)
            x += w + R.uniform(-1, 4)
    c = cell("YARD", 128, 128, (112, 110, 132))  # car parks, small gardens and streets seen from the road
    c.rect(0, 0, 128, 30, (82, 82, 108)); c.rect(0, 14, 128, 15.4, (206, 206, 214)); c.rect(0, 30, 128, 33, (164, 162, 178))
    for k in range(8):
        c.rect(6 + k * 15, 40, 7.4 + k * 15, 70, (214, 214, 222))
    c.rect(0, 78, 70, 128, (92, 112, 96)); c.rect(76, 82, 124, 124, (138, 130, 138))
    for k in range(70):
        c.ell(R.random() * 68, 80 + R.random() * 46, 2.4, 1.6, R.choice(((70, 94, 88), (122, 142, 104))))
    c = cell("ARCH", 128, 32, (196, 52, 60)); c.frame(0, 0, 128, 32, 2.4, (255, 226, 150)); c.text("さくら通り商店街", 64, 16, 15, (255, 246, 220), fit=112, bold=.014)


def hokkaido():
    R = random.Random(61)
    rail(True)
    treeline((44, 62, 92), (72, 94, 122), (150, 172, 200), 25, (236, 243, 255))
    roadsign("札幌", "Sapporo", "46 km", "5")
    c = cell("SNOW", 128, 128, (222, 232, 248))  # fields under snow: long soft drifts
    for k in range(16):
        x, y, l = R.random() * 128, R.random() * 128, R.uniform(24, 60)
        for dx in (-128, 0, 128):
            for dy in (-128, 0, 128):
                c.poly([(x + dx - l, y + dy), (x + dx, y + dy - 3), (x + dx + l, y + dy + 1), (x + dx, y + dy + 4)], R.choice(((196, 210, 238), (240, 246, 255), (206, 218, 242))), .75)
    for k in range(9):  # tracks of a fox
        c.ell(30 + k * 2.4 + (k & 1) * 3, k * 14 + 4, 1.4, 2, (160, 176, 212))
    c = cell("DRIFT", 128, 24, (236, 243, 255), 0)  # snow pushed to the edge of the road, ragged on one side
    c.rect(0, 0, 128, 12, (236, 243, 255))
    for k in range(17):
        c.ell(k * 8, 12, 6.5, 5 + (k % 16 * 5 % 7), (206, 220, 246)); c.ell(k * 8, 11, 6.5, 4 + (k % 16 * 5 % 7), (240, 246, 255))
    c = cell("BARN", 96, 80, (170, 58, 56))  # red barn, white frames
    for k in range(17):
        c.rect(k * 6, 0, k * 6 + 1, 80, (126, 40, 48))
    c.rect(30, 36, 66, 80, (240, 240, 246)); c.rect(33, 39, 63, 80, (150, 48, 50))
    c.line(33, 39, 63, 80, 3, (240, 240, 246)); c.line(63, 39, 33, 80, 3, (240, 240, 246)); c.rect(46.6, 39, 49.4, 80, (240, 240, 246))
    c.rect(38, 10, 58, 27, (240, 240, 246)); c.rect(40, 12, 56, 25, WARM); c.rect(47.4, 12, 48.6, 25, (240, 240, 246))
    windows(c, 8, 46, 22, 60, WARM, 2); windows(c, 74, 46, 88, 60, WARM, 2)
    for k in range(13):
        c.ell(k * 8, 80, 7, 5, (236, 243, 255))
    c = cell("BARNSIDE", 128, 48, (158, 54, 54))
    for k in range(22):
        c.rect(k * 6, 0, k * 6 + 1, 48, (118, 38, 46))
    for k in range(5):
        windows(c, 8 + k * 25, 14, 20 + k * 25, 26, WARM if k in (1, 2, 4) else None, 2)
    for k in range(17):
        c.ell(k * 8, 48, 7, 5, (236, 243, 255))
    c = cell("SNOWROOF", 64, 64, (236, 243, 255))
    c.grad(0, 0, 64, 64, (246, 250, 255), (206, 218, 244), bands=4); c.rect(0, 58, 64, 60, (170, 184, 220)); c.rect(0, 60, 64, 64, (246, 250, 255))
    c = cell("FIR", 64, 128, (60, 80, 110), 0)
    conifer(c, 32, 127, 125, 58, (32, 50, 80), (62, 88, 114), (120, 148, 170), R, (240, 246, 255))
    c = cell("BIRCH", 128, 128, (220, 220, 230), 0)  # white trunks
    for x, lean, top, w in ((30, 5, 4, 5), (62, -7, 0, 6), (88, 8, 12, 4.4), (108, 3, 26, 3.6)):
        c.line(x, 128, x + lean, top, w + 2, INK, 1, 1.8); c.line(x, 128, x + lean, top, w, (236, 238, 246), 1, .9)
        c.line(x + w * .28, 128, x + lean + .2, top, w * .36, (164, 172, 202), 1, .3)
        for r in range(13):
            t = R.uniform(0, .8)
            q = w * (1 - t) * .5
            c.rect(x + lean * t - q, 128 - (128 - top) * t, x + lean * t - q + R.uniform(1, 3.4) * (1 - t * .5), 128 - (128 - top) * t + 1.5, (52, 50, 74))
        for r in range(9):
            t, s = R.uniform(.42, .95), R.choice((-1, 1))
            px, py = x + lean * t, 128 - (128 - top) * t
            ex, ey = px + s * R.uniform(9, 20), py - R.uniform(9, 20)
            c.line(px, py, ex, ey, 1.6, (98, 92, 118), 1, .5); c.line(px, py - .9, ex, ey - .9, .8, (240, 246, 255), 1, .3)
    c = cell("ARROW", 24, 96, (236, 240, 248))  # sign hanging over the edge of the road: shows it under the snow
    for k in range(3):
        c.rect(0, k * 32, 24, k * 32 + 16, (214, 48, 48))
    c = cell("DEER", 64, 64, (250, 206, 40), 0)
    c.poly([(32, 0), (64, 32), (32, 64), (0, 32)], INK); c.poly([(32, 2.4), (61.6, 32), (32, 61.6), (2.4, 32)], (250, 206, 40))
    c.poly([(18, 34), (38, 30), (42, 20), (48, 22), (46, 28), (43, 40), (45, 50), (42, 50), (39, 41), (26, 42), (22, 51), (19, 51), (21, 42)], INK)
    c.line(43, 21, 39, 12, 1.6, INK); c.line(45, 21, 49, 12, 1.6, INK); c.line(41, 16, 36, 14, 1.3, INK); c.line(47, 16, 53, 15, 1.3, INK)


def osaka():
    R = random.Random(71)
    c = cell("CANAL", 128, 128, (26, 26, 64))  # the canal, full of neon
    for k in range(26):
        x, col = R.random() * 128, R.choice(((255, 90, 80), (255, 180, 70), (80, 200, 230), (240, 90, 170), (120, 230, 150)))
        for r in range(14):
            y = r * 9.2 + R.uniform(-2, 2)
            c.poly([(x - R.uniform(3, 8), y), (x, y - 1.4), (x + R.uniform(3, 8), y), (x, y + 1.4)], col, R.uniform(.25, .75))

    def front(name, base, dens):
        c = cell(name, 128, 160, base)
        c.grad(0, 0, 128, 160, mix(base, INK, .4), base)
        for r in range(10):
            for k in range(6):
                on = R.random() < dens
                c.rect(5 + k * 20.4, 5 + r * 15.6, 21 + k * 20.4, 14 + r * 15.6, (WARM if R.random() < .7 else COOL) if on else (24, 24, 52))
                if on: c.rect(5 + k * 20.4, 11 + r * 15.6, 21 + k * 20.4, 14 + r * 15.6, (214, 130, 80))
            c.rect(0, 16 + r * 15.6, 128, 17.4 + r * 15.6, mix(base, W, .22))
        return c
    front("BLOCK", (66, 54, 90), .5)
    c = front("DINERS", (84, 46, 72), .4)
    for r, (s, bg, fg) in enumerate((("串かつ 大ちゃん", (200, 44, 44), (255, 240, 200)), ("カニ道楽亭"[:0] + "ふぐ・かに 浪花", (30, 60, 130), (255, 226, 130)), ("お好み焼 なにわ", (240, 180, 50), (120, 24, 30)), ("たこ焼 八ちゃん", (210, 60, 90), (255, 250, 226)))):
        y = 30 + r * 33
        c.rect(3, y, 125, y + 18, INK); c.rect(4.4, y + 1.4, 123.6, y + 16.6, bg); c.text(s, 64, y + 9, 11.5, fg, fit=112, bold=.015)
        for q in range(20):
            c.ell(7 + q * 6, y + 20, 1.2, 1.2, (255, 236, 170))
    for n, s, bg, fg in (("V_KUSHI", "串かつ", (196, 34, 40), (255, 240, 206)), ("V_TAKO", "たこ焼", (250, 196, 50), (170, 26, 40)), ("V_KARA", "カラオケ", (40, 40, 120), (130, 236, 255))):
        c = cell(n, 36, 128, bg)
        c.frame(0, 0, 36, 128, 2, fg); c.vtext(s, 18, 6, 122, min(26, 100 / len(s)), fg, .016)
    c = cell("NEON_CAT", 96, 128, (18, 18, 54))  # a lucky cat running through the finish line: invented mascot
    for k in range(12):
        a = k * math.pi / 6
        c.poly([(48, 62), (48 + 90 * math.cos(a), 62 + 90 * math.sin(a)), (48 + 90 * math.cos(a + .26), 62 + 90 * math.sin(a + .26))], (40, 76, 170))
    c.rect(0, 96, 96, 128, (208, 40, 48)); c.text("ナニワ走り", 48, 107, 12, (255, 246, 214), fit=84, bold=.016); c.text("NANIWA NYAN", 48, 120, 7, (255, 214, 90), fit=76)
    G = (255, 250, 236)
    for grow, col in ((2.2, INK), (0, G)):
        c.ell(48, 58, 13 + grow, 17 + grow, col)                                        # body
        for x0, y0, x1, y1 in ((40, 48, 22, 30), (56, 48, 74, 28), (43, 72, 28, 80), (28, 80, 22, 92), (54, 72, 66, 82), (66, 82, 60, 93)):
            c.line(x0, y0, x1, y1, 9 + 2 * grow, col, 1, 7 + 2 * grow)
        c.ell(48, 30, 15 + grow, 12.5 + grow, col)
        c.poly([(34 - grow, 26), (35, 11 - grow), (45, 20)], col); c.poly([(62 + grow, 26), (61, 11 - grow), (51, 20)], col)
    c.poly([(37, 22), (37.4, 15.5), (42, 20)], (240, 130, 150)); c.poly([(59, 22), (58.6, 15.5), (54, 20)], (240, 130, 150))
    c.ell(42, 29, 2, 2.8, INK); c.ell(54, 29, 2, 2.8, INK); c.ell(48, 34, 2, 1.4, (230, 90, 110)); c.rect(37, 41, 59, 45, (208, 40, 48)); c.ell(48, 45, 3.4, 3.4, (250, 190, 50))
    c.rect(6, 50, 90, 53, (255, 90, 90))
    c = cell("LANTERN", 48, 64, (220, 50, 44))
    for k in range(9):
        c.rect(0, 4 + k * 7, 48, 5 + k * 7, (150, 26, 34))
    c.rect(0, 0, 48, 5, INK); c.rect(0, 59, 48, 64, INK); c.vtext("なにわ", 24, 7, 57, 16, (255, 246, 214), .02)
    c = cell("FUGU", 96, 96, (240, 226, 190), 0)  # blowfish lantern
    c.poly([(80, 48), (95, 30), (93, 66)], INK); c.poly([(80, 48), (92.6, 34), (91, 62)], (230, 150, 60))
    c.ell(46, 48, 42, 40, INK); c.ell(46, 48, 40, 38, (250, 236, 196)); c.ell(46, 34, 36, 22, (120, 110, 140)); c.ell(46, 44, 38, 20, (250, 236, 196))
    for k in range(16):
        a = k * .393
        c.line(46 + 40 * math.cos(a), 48 + 38 * math.sin(a), 46 + 47 * math.cos(a), 48 + 45 * math.sin(a), 3, INK, 1, .4)
    for x in (30, 58):
        c.ell(x, 40, 7.4, 7.4, INK); c.ell(x, 40, 6, 6, W); c.ell(x + 1, 41, 3, 3.4, INK)
    c.ell(44, 58, 6, 4.4, INK); c.ell(44, 58, 4.2, 2.8, (230, 90, 100)); c.ell(24, 54, 5, 3, (250, 160, 150)); c.ell(66, 54, 5, 3, (250, 160, 150))
    c = cell("SIGNS", 128, 64, (30, 22, 60))
    c.rect(2, 2, 126, 62, (250, 210, 60)); c.poly([(2, 62), (2, 40), (126, 20), (126, 62)], (210, 40, 60)); c.text("大阪名物", 46, 18, 15, (120, 20, 40), fit=76, bold=.014)
    c.text("粉もん横丁", 66, 45, 17, (255, 246, 214), fit=112, bold=.016); c.frame(0, 0, 128, 64, 2, INK)
    roadsign("難波", "Namba", "3 km", "15")


def sea():
    R = random.Random(81)
    rail(); kawara("ROOF", (66, 80, 116)); kawara("ROOF2", (150, 92, 80))
    treeline((26, 52, 62), (44, 86, 80), (108, 146, 104), 35, kind="round", density=18)
    roadsign("尾道", "Onomichi", "15 km", "2")
    water("WAVES", (48, 74, 132), (206, 214, 238), 82, n=90)
    c = cell("GROVE", 128, 128, (118, 112, 96))  # terraces of orange trees
    for r in range(4):
        c.rect(0, r * 32, 128, r * 32 + 7, (142, 138, 146)); c.rect(0, r * 32 + 7, 128, r * 32 + 8.4, (60, 58, 80))
        for q in range(12):
            c.rect(q * 11 + (r & 1) * 5, r * 32, q * 11 + 1 + (r & 1) * 5, r * 32 + 7, (92, 90, 112))
        for k in range(6):
            x, y = 10 + k * 21.3, r * 32 + 20
            leafy(c, x, y, 9, (32, 64, 62), (58, 104, 76), (112, 150, 88), R, 22, .9)
            for q in range(5):
                c.ell(x + R.uniform(-7, 7), y + R.uniform(-6, 6), 1.7, 1.7, (250, 160, 50))
    c = cell("HOUSE", 96, 64, (218, 212, 204))  # harbour house, burnt cedar boards below
    c.rect(0, 30, 96, 64, (62, 56, 78))
    for k in range(17):
        c.rect(k * 6, 30, k * 6 + 1, 64, (40, 36, 60))
    windows(c, 10, 9, 36, 23, WARM, 3); windows(c, 58, 9, 86, 23, None, 3); windows(c, 8, 38, 40, 58, WARM, 4); c.rect(56, 37, 74, 63, (120, 86, 78)); c.rect(58, 39, 72, 61, (226, 190, 130)); c.rect(64.5, 39, 65.5, 61, (110, 78, 72))
    c.rect(0, 28, 96, 31, (92, 84, 104))
    c = cell("BOAT", 96, 32, (232, 236, 244))
    c.rect(0, 14, 96, 18, (44, 96, 160)); c.rect(0, 24, 96, 32, (150, 48, 52)); c.text("第八 瀬戸丸", 26, 8, 7.5, (34, 50, 110), fit=44, bold=.012)
    c = cell("PINE", 128, 128, (40, 70, 70), 0)
    c.line(40, 128, 58, 78, 8, INK, 1, 6.6); c.line(58, 78, 92, 48, 6.6, INK, 1, 3.4); c.line(40, 128, 58, 78, 5.6, (112, 84, 90), 1, 4.4); c.line(58, 78, 92, 48, 4.4, (112, 84, 90), 1, 2)
    c.line(52, 94, 26, 74, 4, INK, 1, 2); c.line(62, 72, 56, 44, 4, INK, 1, 2)
    for x, y, r in ((24, 70, 18), (100, 44, 24), (56, 36, 22), (80, 62, 16)):
        for col, dy, k in ((INK, 2.5, 1.07), ((26, 56, 62), 1.5, 1), ((46, 92, 80), -1, .88), ((106, 148, 106), -3, .62)):
            c.ell(x - (1 - k) * r * .5, y + dy, r * k, r * .44 * k, col)
    c = cell("STEEL", 32, 128, (188, 196, 214))  # leg of the great bridge
    for k in range(9):
        c.rect(0, k * 16, 32, k * 16 + 1.2, (120, 128, 158))
    c.rect(0, 0, 3, 128, (226, 232, 242)); c.rect(26, 0, 32, 128, (138, 146, 176))


def ito():
    R = random.Random(91)
    rail(); kawara("ROOF", (62, 92, 112))
    treeline((24, 54, 58), (44, 92, 78), (112, 158, 104), 45, kind="round", density=18)
    roadsign("伊東", "Ito", "9 km", "135")
    water("WAVES", (42, 82, 140), (206, 222, 240), 92, n=90)
    c = cell("PALM", 96, 128, (50, 100, 80), 0)  # tall palm of the seafront
    c.line(48, 128, 51, 40, 7.4, INK, 1, 5.6); c.line(48, 128, 51, 40, 5, (142, 116, 108), 1, 3.6)
    for k in range(15):
        c.rect(46 + k * .2, 124 - k * 6, 52 + k * .1, 125.2 - k * 6, (98, 78, 88))
    c.poly([(42, 40), (60, 40), (57, 56), (46, 56)], (150, 118, 88))  # old leaves hanging
    for col, grow in ((INK, 1.6), ((34, 78, 72), 0), ((70, 124, 84), -.6), ((138, 178, 104), -1.3)):
        r = random.Random(7)
        for k in range(15):
            a = math.pi * (k / 14 * 1.36 - .18)
            l, x, y = r.uniform(30, 41), 51, 38
            for q in range(7):
                a2 = a - (1 if math.cos(a) > 0 else -1) * q * .17
                x1, y1 = x + l / 7 * math.cos(a2), y - l / 7 * math.sin(a2)
                c.line(x, y, x1, y1, max(.6, 4.6 - q * .5 + grow), col, 1, max(.5, 4.1 - q * .5 + grow))
                x, y = x1, y1
    c = cell("HOTEL", 128, 160, (232, 228, 226))  # white seaside hotel of the bubble years
    for r in range(8):
        y = 4 + r * 19.5
        for k in range(6):
            on = R.random() < .58
            x = 3 + k * 21
            c.rect(x, y, x + 17, y + 12, WARM if on else DARK)
            if on: c.rect(x, y, x + 5, y + 12, (240, 178, 130))
            c.rect(x + 8, y, x + 9, y + 12, (96, 90, 116))
        c.rect(0, y + 11, 128, y + 17, (246, 244, 244)); c.rect(0, y + 16, 128, y + 18, (168, 164, 188))
    for k in range(7):
        c.rect(k * 21, 0, k * 21 + 1.6, 160, (184, 180, 200))
    c = cell("RYOKAN", 128, 96, (190, 160, 140))  # old wooden inn, a landmark of the river front
    for r in range(3):
        y = 3 + r * 31
        c.rect(0, y + 23, 128, y + 27, (84, 52, 54))
        for k in range(4):
            windows(c, 4 + k * 31.5, y + 3, 29 + k * 31.5, y + 21, WARM if R.random() < .8 else None, 5)
            c.rect(4 + k * 31.5, y + 11, 29 + k * 31.5, y + 12, (100, 62, 56))
        for k in range(32):
            c.rect(k * 4, y + 17, k * 4 + .9, y + 23, (120, 70, 60))
    c = cell("NEON", 128, 36, (24, 30, 80)); c.frame(0, 0, 128, 36, 1.8, (120, 232, 255)); c.text("ホテル 潮騒園", 64, 18, 16, (255, 246, 214), fit=112, bold=.014)
    c = cell("YU", 64, 64, (26, 44, 104)); c.text("ゆ", 32, 30, 44, (250, 246, 232), bold=.02)
    for x in (16, 32, 48):
        c.rect(x - .7, 46, x + .7, 64, INK)
    c = cell("ONSEN", 36, 128, (250, 240, 220)); c.frame(0, 0, 36, 128, 2.2, (200, 50, 50)); c.vtext("伊東温泉", 18, 38, 122, 21, (190, 36, 44), .016)
    for x in (11, 18, 25):  # the mark of hot springs
        c.line(x, 23, x - 1.5, 17, 2, (200, 50, 50)); c.line(x - 1.5, 17, x + 1, 10, 2, (200, 50, 50))
    c.ell(18, 26, 11, 6, (200, 50, 50)); c.ell(18, 23.4, 8.4, 4, (250, 240, 220))
    c = cell("FENCE", 96, 32, (160, 128, 92))  # bamboo fence round a bath
    for k in range(20):
        c.rect(k * 5, 0, k * 5 + 1, 32, (108, 82, 70)); c.rect(k * 5 + 2, 0, k * 5 + 3, 32, (204, 174, 120))
    for y in (6, 24):
        c.rect(0, y, 96, y + 2.6, (92, 64, 62))
    c = cell("FISH", 96, 48, (120, 100, 90), 0)  # fish drying in the sea wind
    for y in (3, 25):
        c.rect(0, y, 96, y + 2, (110, 80, 74))
        for k in range(8):
            x = 7 + k * 12
            c.poly([(x, y + 2), (x + 4.6, y + 8), (x + 3, y + 15), (x + 4.4, y + 19), (x - 4.4, y + 19), (x - 3, y + 15), (x - 4.6, y + 8)], INK)
            c.poly([(x, y + 3.4), (x + 3.4, y + 8), (x + 2, y + 15), (x - 2, y + 15), (x - 3.4, y + 8)], (222, 190, 170)); c.rect(x - .5, y + 6, x + .5, y + 16, (170, 110, 110))
    for x in (1, 93):
        c.rect(x, 0, x + 2.4, 48, (90, 62, 64))
    c = cell("CAPY", 64, 64, (164, 112, 76))  # sleepy face of a capybara
    c.grad(0, 0, 64, 64, (178, 124, 82), (140, 92, 68))
    c.ell(32, 47, 25, 18, (120, 78, 62)); c.ell(32, 45, 23, 15, (150, 102, 76))  # square muzzle
    for x in (24, 40):
        c.ell(x, 41, 3.4, 2.6, (54, 36, 44))
    c.line(32, 46, 32, 52, 1.8, (64, 42, 48)); c.line(32, 52, 25, 55, 1.8, (64, 42, 48)); c.line(32, 52, 39, 55, 1.8, (64, 42, 48))
    for s in (-1, 1):  # eyes shut with pleasure
        x = 32 + s * 21
        c.line(x - 6, 21, x, 25, 3.2, (44, 30, 42)); c.line(x, 25, x + 6, 21, 3.2, (44, 30, 42))
        c.ell(32 + s * 24, 32, 5, 3, (226, 128, 104), .7)
    c = cell("FUR", 64, 64, (156, 106, 74))
    c.grad(0, 0, 64, 64, (180, 126, 84), (122, 80, 64))
    for k in range(70):
        x, y = R.random() * 64, R.random() * 60
        c.line(x, y, x + 1.4, y + 4, 1.1, R.choice(((130, 86, 66), (196, 144, 98))))
    c = cell("YUZU", 128, 96, (112, 190, 190))  # hot water full of floating yuzu
    for k in range(26):
        x, y = R.random() * 128, R.random() * 96
        c.line(x, y, x + R.uniform(8, 20), y, 1.2, (184, 230, 220), .8)
    for k in range(34):
        x, y, r = R.uniform(7, 121), R.uniform(7, 89), R.uniform(3.8, 5.2)
        c.ell(x, y + 1.4, r + 1.6, r + .8, (70, 134, 150)); c.ell(x, y, r, r, (226, 150, 36)); c.ell(x - .5, y - .6, r - .9, r - 1, (255, 212, 62)); c.ell(x - 1.4, y - 1.6, 1.2, 1, (255, 246, 180))
    c = cell("CITRON", 16, 16, (255, 212, 62)); c.rect(0, 11, 16, 16, (242, 176, 44)); c.ell(6, 5, 2.6, 2, (255, 242, 160))
    c = cell("YUZUYU", 40, 112, (255, 214, 74)); c.frame(0, 0, 40, 112, 2.4, (196, 108, 30)); c.vtext("ゆず湯", 20, 8, 104, 30, (120, 52, 34), .018)
    c = cell("TERRACE", 128, 128, (122, 120, 132))  # steep little streets, walls and gardens
    for r in range(4):
        y = r * 32
        c.rect(0, y, 128, y + 8, (156, 150, 156)); c.rect(0, y + 8, 128, y + 9.4, (62, 60, 84))
        for q in range(14):
            c.rect(q * 9.2 + (r & 1) * 4, y, q * 9.2 + 1 + (r & 1) * 4, y + 8, (108, 104, 122))
        for k in range(9):
            leafy(c, R.uniform(6, 122), y + R.uniform(16, 27), R.uniform(4, 7), (34, 68, 62), (62, 110, 78), (124, 162, 92), R, 12, .8)
        for k in range(5):
            c.ell(R.uniform(4, 124), y + R.uniform(14, 28), 1.8, 1.8, R.choice(((240, 110, 130), (250, 170, 60))))


def maple_tree(name, dark, mid, lit, seed, w=128, h=128):
    R = random.Random(seed)
    c = cell(name, w, h, mid, 0)
    def limb(x, y, a, l, t):
        x1, y1 = x + l * math.cos(a), y - l * math.sin(a)
        c.line(x, y, x1, y1, t + 1.8, INK, 1, t * .7 + 1.4); c.line(x, y, x1, y1, t, (96, 66, 74), 1, t * .7)
        if l > 13:
            for d in (-.6, .05, .6):
                limb(x1, y1, a + d + R.uniform(-.1, .1), l * .68, t * .62)
    limb(w * .5, h, 1.57, h * .3, 7)
    for x, y, r in ((.5, .2, .19), (.26, .34, .19), (.74, .34, .19), (.38, .44, .15), (.64, .47, .15)):
        leafy(c, w * x, h * y, w * r * 1.12, INK, dark, dark, R, 26, .72)
        leafy(c, w * x, h * y, w * r, dark, mid, lit, R, 46, .72)


def kyoto():
    R = random.Random(95)
    rail(); kawara("ROOF", (70, 76, 100)); kawara("ROOF2", (96, 74, 78))
    roadsign("京都", "Kyoto", "4 km", "1")
    maple_tree("MAPLE", (120, 26, 44), (198, 46, 50), (246, 116, 64), 3)
    maple_tree("GINKGO", (166, 108, 34), (230, 170, 50), (255, 222, 112), 4)
    c = cell("TREES", 256, 80, (80, 50, 60), 0)  # autumn on the hills
    P4 = (((108, 30, 48), (176, 48, 54), (232, 108, 66)), ((38, 62, 66), (58, 96, 80), (110, 144, 100)), ((146, 88, 44), (206, 140, 56), (246, 200, 100)), ((92, 34, 54), (150, 50, 58), (206, 90, 66)))
    for layer in range(3):
        for k in range(17):
            x, q = (k + R.random()) * 256 / 17, R.uniform(.6, 1) * (1 - .18 * layer)
            d, m, l = R.choice(P4)
            for dx in (-256, 0, 256):
                if -34 < x + dx < 290:
                    leafy(c, x + dx, 80 * (1 - q * .55), 80 * q * .42, mix(d, INK, .3), mix(d, m, .3 + .3 * layer), mix(m, l, .2 + .3 * layer), random.Random(k + layer * 50), 16, .9)
    c.grad(0, 58, 256, 80, (40, 26, 48), (40, 26, 48), 0, .9)
    def machiya(name, wall, seed, noren, word):  # townhouse: dark lattice, blinds, paper light behind
        r = random.Random(seed)
        c = cell(name, 128, 72, wall)
        c.rect(0, 0, 128, 3, (54, 38, 48)); c.rect(0, 30, 128, 36, (72, 78, 104))
        for k in range(22):
            c.rect(k * 6, 30, k * 6 + 1.4, 36, (40, 42, 70))
        for x0 in (6, 70):  # upper floor: slits in the plaster
            c.rect(x0, 9, x0 + 52, 25, (62, 42, 46))
            for k in range(13):
                c.rect(x0 + 1.5 + k * 4, 10.5, x0 + 3.5 + k * 4, 23.5, WARM if r.random() < .8 else (120, 84, 70))
        c.rect(0, 36, 128, 72, (74, 48, 50))
        for x0, x1 in ((4, 46), (84, 124)):
            c.rect(x0, 40, x1, 68, WARM); c.rect(x0, 56, x1, 68, (238, 160, 86))
            for k in range(int((x1 - x0) / 3.4) + 1):
                c.rect(x0 + k * 3.4, 40, x0 + k * 3.4 + 1.5, 68, (84, 50, 48))
            c.rect(x0, 47, x1, 48.4, (84, 50, 48))
        c.rect(50, 38, 80, 70, (255, 224, 160)); c.rect(50, 38, 80, 54, noren); c.text(word, 65, 46, 10, (250, 244, 228), fit=26, bold=.014)
        for x in (57.5, 65, 72.5):
            c.rect(x - .5, 48, x + .5, 54, INK)
        c.rect(0, 69, 128, 72, (118, 114, 132))
    machiya("MACHIYA", (208, 190, 164), 1, (40, 52, 110), "茶房"); machiya("MACHIYA2", (176, 122, 92), 2, (150, 40, 52), "京菓子")
    c = cell("TEMPLE", 128, 48, (232, 224, 210))  # hall: white plaster between vermilion posts
    c.rect(0, 0, 128, 7, (176, 52, 44)); c.rect(0, 40, 128, 48, (150, 142, 150))
    for k in range(16):
        c.rect(k * 8 + 2, 1.5, k * 8 + 5.5, 5.5, (244, 200, 96) if k & 1 else (60, 110, 96))
    for k in range(5):
        c.rect(k * 31 - 2, 6, k * 31 + 4, 42, (190, 58, 46)); c.rect(k * 31 - 2, 6, k * 31 - .6, 42, (236, 116, 84))
    for x0 in (35, 66):
        c.rect(x0, 11, x0 + 26, 41, (100, 40, 40)); c.rect(x0 + 1.5, 12.5, x0 + 24.5, 41, WARM)
        for k in range(6):
            c.rect(x0 + 1.5 + k * 4.6, 12.5, x0 + 2.8 + k * 4.6, 41, (120, 50, 44))
        c.rect(x0, 25, x0 + 26, 26.4, (120, 50, 44))
    for x0 in (6, 98):
        for k in range(8):
            c.rect(x0 + k * 3, 14, x0 + 1.6 + k * 3, 32, (52, 104, 84))
    c = cell("STOREY", 96, 40, (196, 140, 110))  # one floor of the pagoda
    c.rect(0, 0, 96, 12, (128, 70, 58))
    for k in range(12):
        c.rect(k * 8 + 1, 1, k * 8 + 6, 5, (206, 140, 96)); c.rect(k * 8 + 2.4, 6, k * 8 + 4.6, 11, (90, 48, 48))
    for x in (0, 30, 60, 90):
        c.rect(x, 10, x + 6, 40, (116, 62, 54))
    c.rect(38, 14, 58, 36, (84, 44, 46)); c.rect(39.4, 15, 56.6, 36, (252, 190, 104)); c.rect(47.4, 15, 48.6, 36, (84, 44, 46))
    for x0 in (10, 70):
        for k in range(6):
            c.rect(x0 + k * 3, 16, x0 + 1.6 + k * 3, 29, (72, 92, 84))
    for y in (33, 37):
        c.rect(0, y, 96, y + 1.4, (150, 60, 50))
    c = cell("LANTERN", 32, 48, (252, 226, 170))  # paper lantern of the old quarters
    c.rect(0, 0, 32, 5, INK); c.rect(0, 43, 32, 48, INK)
    for k in range(6):
        c.rect(0, 8 + k * 6, 32, 8.8 + k * 6, (214, 160, 110))
    for x, y in ((11, 18), (21, 18), (16, 26)):
        c.ell(x, y, 3.8, 3.8, (206, 48, 48))
    c = cell("GRAVEL", 128, 128, (190, 186, 188))  # raked garden, islands of moss
    for k in range(32):
        c.rect(0, k * 4, 128, k * 4 + 1.3, (150, 146, 160)); c.rect(0, k * 4 + 1.3, 128, k * 4 + 2, (216, 212, 210))
    for x, y, r in ((34, 40, 15), (92, 92, 19), (100, 24, 9)):
        for q in range(4, 0, -1):
            c.ell(x, y, r + q * 3.4, (r + q * 3.4) * .8, (150, 146, 160)); c.ell(x, y, r + q * 3.4 - 1.3, (r + q * 3.4) * .8 - 1.3, (206, 202, 202))
        c.ell(x, y, r, r * .8, (54, 84, 66)); c.ell(x - 1.5, y - 1.5, r * .8, r * .6, (92, 124, 74)); c.ell(x + 1, y, r * .42, r * .36, INK); c.ell(x, y - 1, r * .36, r * .32, (132, 130, 150))
    c = cell("MOSS", 128, 128, (72, 100, 72))  # under the maples: moss and fallen leaves
    for k in range(260):
        c.ell(R.random() * 128, R.random() * 128, R.uniform(2, 6), R.uniform(1.4, 4), R.choice(((56, 84, 66), (92, 120, 78), (112, 136, 82))), .7)
    for k in range(240):
        c.ell(R.random() * 128, R.random() * 128, 1.5, 1.0, R.choice(((206, 56, 50), (240, 116, 60), (250, 190, 80), (160, 36, 48))), 1, R.random() * 3)
    c = cell("PAVING", 128, 128, (138, 132, 144))  # stone street between the houses
    for r in range(16):
        c.rect(0, r * 8, 128, r * 8 + 1, (92, 88, 110))
        for k in range(9):
            x = k * 16 + (r & 1) * 8
            c.rect(x, r * 8, x + 1, r * 8 + 8, (92, 88, 110))
            if R.random() < .4:
                c.rect(x + 1, r * 8 + 1, x + 16, r * 8 + 8, R.choice(((152, 146, 154), (126, 120, 136))))


import paint_places_rich as rich, paint_places_rich2 as rich2; rich.setup(globals()); rich2.setup(globals(), rich)
PAINT = dict(COUNTRY=country, FUJI=fuji, TOWN=town, HOKKAIDO=hokkaido, OSAKA=osaka, SEA=sea, ITO=ito, KYOTO=kyoto)
PAINT.update(south.PAINT)
PAINT.update(bay.PAINT)

north.setup(globals()); PAINT.update(north.PAINT)
peaks.setup(globals()); PAINT.update(peaks.PAINT)

PAINT.update({p: (lambda f=f, old=PAINT[p]: f(old)) for p, f in dict(COUNTRY=rich.country, TOWN=rich.town, **rich2.PAINT).items()})

# ---- skies ----------------------------------------------------------------------------------------------
# from top to horizon; the last colour is also the fog of the place
GRAD = dict(
    NIGHT=[(0, (8, 10, 34)), (90, (15, 20, 60)), (170, (30, 40, 92)), (225, (52, 60, 114)), (256, (70, 76, 128))],
    DAWN=[(0, (34, 50, 104)), (80, (64, 88, 146)), (150, (120, 142, 188)), (205, (190, 186, 204)), (236, (226, 196, 190)), (256, (206, 184, 196))],
    DUSK=[(0, (30, 24, 70)), (80, (66, 42, 98)), (150, (136, 66, 112)), (205, (214, 104, 98)), (236, (246, 156, 100)), (256, (214, 128, 112))],
    STORM=[(0, (20, 22, 40)), (120, (34, 38, 62)), (200, (54, 58, 86)), (256, (74, 78, 106))])
SNOWY = dict(  # the north is colder
    NIGHT=[(0, (8, 14, 40)), (90, (16, 30, 72)), (170, (38, 62, 112)), (225, (74, 100, 146)), (256, (104, 128, 168))],
    STORM=[(0, (40, 48, 76)), (120, (62, 72, 104)), (200, (92, 104, 138)), (256, (122, 136, 168))])
CLOUD = dict(NIGHT=((112, 116, 176), (64, 66, 126), (42, 44, 98)), DAWN=((250, 224, 214), (196, 184, 208), (150, 156, 196)),
             DUSK=((255, 186, 126), (176, 84, 112), (110, 56, 104)), STORM=((92, 98, 128), (62, 66, 94), (44, 46, 72)))
# far, middle and near silhouettes
HILLS = dict(NIGHT=((56, 66, 120), (38, 46, 94), (24, 30, 66)), DAWN=((150, 160, 196), (108, 124, 166), (70, 86, 130)),
             DUSK=((172, 86, 112), (112, 56, 98), (62, 36, 76)), STORM=((66, 72, 102), (48, 52, 80), (34, 36, 60)))


def stops_of(place, time):
    cold = place == "HOKKAIDO" and time in SNOWY or time in {**north.SNOWY, **peaks.SNOWY}.get(place, ())
    return south.stops(place, time) or bay.stops(place, time) or (SNOWY if cold else GRAD)[time]


def foot(place, time):
    return stops_of(place, time)[-1][1]


def base_sky(place, time, seed):
    R = random.Random(seed)
    c = Cell(1024, 256)
    stops = stops_of(place, time)
    n = 30
    for k in range(n):
        y = 256 * (k + .5) / n
        for (y0, c0), (y1, c1) in zip(stops, stops[1:]):
            if y0 <= y <= y1:
                c.rect(0, 256 * k / n, 1024, 256 * (k + 1) / n, mix(c0, c1, (y - y0) / (y1 - y0)))
    if time == "NIGHT":
        for _ in range(240 if place in ("COUNTRY", "HOKKAIDO", "FUJI") else 110):
            x, y, r = R.random() * 1024, R.random() ** 1.3 * 190, R.choice((.55, .55, .7, 1.0))
            c.ell(x, y, r, r, (214, 222, 255), .35 + .65 * R.random())
        if place in ("COUNTRY", "HOKKAIDO"):  # the Milky Way, far from the city lights
            for _ in range(420):
                t = R.random()
                x, y = 140 + t * 420 + R.gauss(0, 16), 170 - t * 170 + R.gauss(0, 11)
                c.ell(x, y, .6, .6, (190, 200, 246), .6)
            for k in range(14):
                t = k / 13
                c.glow(140 + t * 420, 170 - t * 170, 60, 34, (120, 132, 210), .16, 1.4)
    if time == "DAWN":
        for x, y in ((210, 60), (640, 34)):
            c.ell(x, y, 1.3, 1.3, W, .9)
    return c, R


def orb(c, time, x, y):
    if time == "NIGHT":
        c.glow(x, y, 120, 110, (120, 136, 214), .45, 1.6, bands=7); c.ell(x, y, 25, 25, (250, 244, 216)); c.ell(x + 4, y + 3, 21, 21, (255, 252, 236))
        for dx, dy, r in ((-10, -7, 5), (3, 10, 3.6), (-13, 7, 2.8), (10, -10, 2.5)):
            c.ell(x + dx, y + dy, r, r * .9, (228, 220, 196))
    if time == "DUSK":
        c.glow(x, y, 210, 130, (255, 200, 120), .55, 1.5, bands=8); c.ell(x, y, 27, 27, (255, 214, 130)); c.ell(x, y, 23, 23, (255, 238, 186))
    if time == "DAWN":
        c.glow(x, y + 30, 260, 110, (255, 226, 190), .7, 1.4, bands=8)


def clouds(c, time, items):
    top, mid, low = CLOUD[time]
    for cx, cy, w, h, seed in items:
        r = random.Random(seed)
        n = max(3, int(w / 9))
        puffs = []
        for k in range(n):
            t = (k + .5) / n * 2 - 1
            puffs.append((cx + t * w / 2, cy - r.random() * h * .35 * (1 - t * t), h * (.22 + .34 * (1 - t * t)) * (.7 + r.random() * .6)))
        for dx in (-1024, 0, 1024):
            if cx + dx + w < -40 or cx + dx - w > 1064:
                continue
            for dy, col, k in ((0, top, 1.0), (2.4, mid, .97), (6, low, .93)):
                for x, y, q in puffs:
                    if y + dy + q * .5 > 0:
                        c.ell(x + dx, y + dy, q * 1.7 * k, q * k, col)


def ridge(c, y, amp, col, seed, step=8, trees=0.0):
    """a line of hills that joins up at both ends"""
    R = random.Random(seed)
    w = [(R.uniform(.4, 1) / f, f, R.random() * 6.283) for f in (1, 2, 3, 5, 7, 11)]
    top = sum(a for a, _, _ in w)
    H = lambda x: y - amp * (.5 + .5 * sum(a * math.sin(2 * math.pi * f * x / 1024 + p) for a, f, p in w) / top * 1.7)
    c.poly([(0, 256)] + [(k * step, H(k * step)) for k in range(1024 // step + 1)] + [(1024, 256)], col)
    if trees:
        for k in range(int(1024 * trees)):
            x, h = R.random() * 1024, R.uniform(2.5, 6)
            c.poly([(x - 1.6, H(x) + 1.5), (x, H(x) - h), (x + 1.6, H(x) + 1.5)], col)
    return H


def big_fuji(c, time, fx, fy, w, h):
    body = dict(NIGHT=(62, 68, 134), DAWN=(116, 126, 178), DUSK=(150, 70, 96), STORM=(60, 66, 96))[time]
    shade = mix(body, INK, .28)
    snow, snow2 = dict(NIGHT=((204, 212, 244), (132, 142, 200)), DAWN=((255, 236, 230), (200, 198, 224)), DUSK=((255, 206, 170), (220, 130, 130)), STORM=((130, 138, 168), (96, 102, 134)))[time]
    f = lambda t: fy - h * (1 - abs(t)) ** 1.6
    k = .075
    L = [(fx + w * t, f(t)) for t in np.linspace(-1, -k, 40)]
    Rr = [(fx + w * t, f(t)) for t in np.linspace(k, 1, 40)]
    top = f(k)
    rim = [(fx - w * k * .4, top + 2.4), (fx, top + .8), (fx + w * k * .5, top + 2.6)]
    c.poly(L + rim + Rr + [(fx + w, 256), (fx - w, 256)], body)
    c.poly([(fx + w * .02, top + 1.6), (fx + w * k * .5, top + 2.6)] + Rr + [(fx + w, 256), (fx + w * .30, 256), (fx + w * .12, fy - h * .45), (fx + w * .06, fy - h * .7)], shade)
    R = random.Random(4)  # snow running down the gullies
    def cap(a, b, col, deep):
        pts = [(fx + w * t, f(t) if abs(t) > k else top + 1.6) for t in np.linspace(a, b, 24)]
        low, n = [], 15
        for q in range(n + 1):
            t = b + (a - b) * q / n
            y = f(max(abs(t), k))
            low.append((fx + w * t * (1.0 if q in (0, n) else 1.02), y + (0 if q in (0, n) else h * (deep if q & 1 else deep * .38) * R.uniform(.7, 1.15))))
        c.poly(pts + low, col)
    cap(-.30, .03, snow, .30); cap(.03, .30, snow2, .28)


def lights(c, y0, y1, n, R, x0=0, x1=1024, cols=((255, 212, 140), (170, 216, 240), (255, 150, 90))):
    for _ in range(n):
        x, y = R.uniform(x0, x1), R.uniform(y0, y1)
        c.rect(x, y, x + 1.5, y + 1.5, R.choice(cols), .85)


def skyline(c, time, R, rows, gap=None):
    """rows of blocks with lit windows: (colour, lowest, tallest, share of lit windows)"""
    for row, (col, h0, h1, dens) in enumerate(rows):
        x = 0.0
        while x < 1024:
            w, h = R.uniform(9, 26), R.uniform(h0, h1) * (1.3 if R.random() < .12 else 1)
            if gap and gap[0] < x + w / 2 < gap[1]:
                h *= .4
            c.rect(x, 252 - h, x + w, 256, col)
            yy = 252 - h + 2.5
            while yy < 254:
                xx = x + 1.8
                while xx < x + w - 2:
                    if R.random() < dens:
                        c.rect(xx, yy, xx + 1.5, yy + 1.5, (255, 212, 140) if R.random() < .75 else (170, 216, 240), .6 + .13 * row)
                    xx += 3
                yy += 3.4
            x += w + R.choice((0, 0, 2))


def haze(c, place, time, y=222, a=.75):
    f = foot(place, time)
    c.grad(0, y, 1024, 256, f, f, 0, a); c.rect(0, 252, 1024, 256, f)


def sky(place, time):
    if place == "TOKYO" and time == "NIGHT":
        return paint.paint_sky()
    i = PLACES.index(place) * 10 + TIMES.index(time)
    c, R = base_sky(place, time, 100 + i)
    if place in south.SKY:
        south.SKY[place](time, c, R); haze(c, place, time, south.HAZE[place])
        return c.done()
    if place in bay.SKY:
        bay.SKY[place](time, c, R); haze(c, place, time, bay.HAZE[place])
        return c.done()
    far, mid, near = HILLS[time]
    if place == "HOKKAIDO":
        snowy = dict(NIGHT=(150, 168, 214), DAWN=(226, 222, 234), DUSK=(240, 168, 150), STORM=(136, 148, 178))[time]
        far, mid = mix(far, snowy, .55), mix(mid, snowy, .4)
    orb(c, time, dict(FUJI=690, SEA=300, ITO=250, OSAKA=560, **north.ORB, **peaks.ORB).get(place, 640), 182 if time == "NIGHT" else 214)
    if time == "STORM":
        clouds(c, time, [(90, 60, 380, 70, 1), (420, 40, 420, 76, 2), (780, 70, 420, 72, 3), (250, 130, 400, 54, 4), (640, 124, 420, 56, 5), (960, 140, 360, 50, 6), (480, 178, 360, 34, 7), (60, 184, 300, 32, 8)])
    elif place == "FUJI":
        clouds(c, time, [(60, 176, 170, 18, 1), (930, 190, 200, 18, 3), (640, 150, 150, 16, 5)])
    else:
        clouds(c, time, [(90, 140, 210, 26, 1), (380, 92, 170, 20, 2), (560, 168, 240, 22, 3), (840, 120, 230, 28, 4), (985, 176, 160, 18, 5)][i % 2:])
    if place == "TOKYO" or place == "OSAKA":
        big_fuji(c, time, 262, 246, 190, 92) if place == "TOKYO" else ridge(c, 236, 30, far, 7)
        cols = [mix(far, W, .0), mid, near]
        skyline(c, time, R, ((cols[0], 14, 44, .12), (cols[1], 10, 38, .2), (cols[2], 5, 26, .3)), (130, 390) if place == "TOKYO" else (380, 480))
        if place == "TOKYO":
            tx = 846
            for s in (-1, 1):
                c.line(tx + s * 17, 252, tx + s * 5, 200, 3, (238, 96, 44), 1, 2.4); c.line(tx + s * 5, 200, tx, 146, 2.4, (238, 96, 44), 1, 1)
            for y, w in ((236, 13), (222, 10), (210, 7.4), (200, 5.6), (188, 4), (176, 3)):
                c.rect(tx - w, y - .8, tx + w, y + .8, (255, 150, 70))
            c.rect(tx - 9, 214, tx + 9, 219, (255, 214, 140)); c.rect(tx - 4.4, 181, tx + 4.4, 184.5, (255, 214, 140)); c.rect(tx - .6, 132, tx + .6, 148, (255, 240, 220))
        else:
            osaka_marks(c, time)
    elif place == "FUJI":
        big_fuji(c, time, 430, 248, 270, 96)
        ridge(c, 246, 22, mid, 17); ridge(c, 252, 12, near, 19, trees=.5); lights(c, 243, 251, 46, R, 180, 700)
        clouds(c, time, [(340, 222, 120, 8, 11), (545, 212, 100, 7, 12)] if time != "STORM" else [(300, 150, 420, 46, 9), (560, 170, 380, 40, 10)])
    elif place == "COUNTRY":
        ridge(c, 222, 62, far, 21); ridge(c, 238, 46, mid, 22); ridge(c, 250, 28, near, 23, trees=.7); lights(c, 243, 251, 30, R)
    elif place == "TOWN":
        ridge(c, 228, 50, far, 31); ridge(c, 243, 30, mid, 32, trees=.4)
        skyline(c, time, R, ((mix(mid, near, .5), 5, 13, .3), (near, 3, 9, .4)))
    elif place == "HOKKAIDO":
        H = ridge(c, 216, 74, far, 41)
        for k in range(150):  # shaded gullies in the snow
            x = R.random() * 1024
            c.poly([(x, H(x) + 1), (x + R.uniform(3, 9), H(x) + R.uniform(12, 30)), (x + 1, H(x) + 9)], mix(far, HILLS[time][1], .6), .7)
        ridge(c, 242, 30, mid, 42); ridge(c, 252, 14, near, 43, trees=.9); lights(c, 246, 251, 18, R)
    elif place == "ITO":
        cone = mix(far, dict(NIGHT=(70, 104, 116), DAWN=(150, 180, 150), DUSK=(196, 120, 96), STORM=(74, 88, 96))[time], .6)
        ridge(c, 250, 34, far, 51)
        f = lambda t: 250 - 66 * min(1, (1 - abs(t)) * 1.18) ** 1.25  # Mount Omuro, a grassy cone with a flat top
        c.poly([(610 + 150 * t, f(t)) for t in np.linspace(-1, 1, 60)], cone)
        c.poly([(610 + 150 * t, f(t)) for t in np.linspace(.04, 1, 40)] + [(670, 250)], mix(cone, INK, .22))
        ridge(c, 252, 16, mid, 52, trees=.5)
        for x, w, h, col in ((200, 74, 17, mid), (90, 210, 9, far), (330, 26, 9, near)):  # islands
            c.poly([(x + w * t, 250 - h * max(0, 1 - t * t) ** .6) for t in np.linspace(-1, 1, 40)], col)
        lights(c, 238, 249, 90, R, 440, 820)
    elif place == "KYOTO":
        ridge(c, 226, 48, far, 61); ridge(c, 240, 40, mid, 62, trees=.6)
        if time in ("NIGHT", "STORM"):  # the great character lit with fires on the hill
            c.glow(470, 212, 46, 30, (255, 130, 60), .4, 1.6)
            for x0, y0, x1, y1 in ((452, 206, 488, 206), (470, 193, 470, 206), (470, 206, 452, 227), (470, 206, 489, 227)):
                n = 9
                for q in range(n + 1):
                    c.ell(x0 + (x1 - x0) * q / n, y0 + (y1 - y0) * q / n, 1.5, 1.6, (255, 196, 104))
        skyline(c, time, R, ((mix(mid, near, .5), 4, 11, .3), (near, 3, 9, .4)))
        body, roof = mix(near, (150, 80, 70), .35), mix(near, INK, .35)
        for x, k0 in ((640, 1.0), (250, .62)):  # pagodas over the roofs
            y, w = 252, 13 * k0
            for q in range(5):
                h = 11.5 * k0
                c.rect(x - w * .62, y - h, x + w * .62, y, body); c.rect(x - w * .2, y - h * .7, x + w * .2, y, WARM)
                c.poly([(x - w * 1.35, y - h + 1.5 * k0), (x - w * .5, y - h - 4 * k0), (x + w * .5, y - h - 4 * k0), (x + w * 1.35, y - h + 1.5 * k0)], roof)
                y -= h + 2 * k0; w *= .9
            c.line(x, y, x, y - 15 * k0, 1.6 * k0, roof)
    elif place == "SEA":
        for k, (x, w, h, col) in enumerate(((120, 150, 34, far), (420, 220, 46, far), (800, 180, 38, far), (980, 130, 26, far), (250, 120, 26, mid), (600, 160, 32, mid), (900, 110, 22, mid), (40, 90, 18, near), (720, 100, 17, near))):
            for dx in (-1024, 0, 1024):  # islands, one behind the other
                q = random.Random(k)
                c.poly([(x + dx + w * t, 250 - h * max(0, 1 - t * t) ** .8 * (1 + .16 * math.sin(t * 7 + k) + .06 * math.sin(t * 23))) for t in np.linspace(-1, 1, 40)], col)
            lights(c, 246, 249, 10, R, max(0, x - w * .8), min(1020, x + w * .8))
        sea_marks(c, time)
    elif place in north.PLACES:
        north.sky(c, place, time, R, (far, mid, near))
    elif place in peaks.PLACES:
        peaks.sky(c, place, time, R, (far, mid, near))
    haze(c, place, time, {**dict(SEA=238, ITO=238), **north.HAZE, **peaks.HAZE}.get(place, 226))
    return c.done()


def osaka_marks(c, time):
    near = HILLS[time][2]
    x = 430  # the castle on its stone base
    wall, roof = dict(NIGHT=((214, 222, 226), (62, 118, 112)), DAWN=((240, 238, 236), (92, 140, 136)), DUSK=((255, 220, 190), (110, 100, 110)), STORM=((150, 158, 172), (60, 88, 96)))[time]
    c.poly([(x - 44, 254), (x - 33, 228), (x + 33, 228), (x + 44, 254)], mix(near, W, .22))
    y, w = 228, 27
    for k in range(5):
        h = 10 - k * .6
        c.rect(x - w, y - h, x + w, y, wall); c.poly([(x - w - 6, y - h + 1.5), (x - w + 3, y - h - 5), (x + w - 3, y - h - 5), (x + w + 6, y - h + 1.5)], roof); c.rect(x - w - 6, y - h + 1.2, x + w + 6, y - h + 2.4, INK, .7)
        for q in range(int(w // 5)):
            c.rect(x - w + 4 + q * 10, y - h + 4, x - w + 7 + q * 10, y - 2, INK, .75)
        y -= h + 4; w -= 4.6
    c.poly([(x - 9, y + 1), (x, y - 8), (x + 9, y + 1)], roof); c.ell(x - 7, y - 1, 1.6, 2.4, (255, 206, 90)); c.ell(x + 7, y - 1, 1.6, 2.4, (255, 206, 90))
    x = 760  # an entertainment-district tower: legs, shaft, round deck
    for s in (-1, 1):
        c.line(x + s * 17, 254, x + s * 7, 214, 4, (70, 76, 130)); c.line(x + s * 7, 214, x + s * 5, 160, 3, (110, 120, 180))
    for k in range(9):
        c.rect(x - 6.5, 212 - k * 6, x + 6.5, 213.4 - k * 6, (180, 196, 240))
    c.rect(x - 14, 212, x + 14, 217, (255, 206, 120)); c.rect(x - 13, 150, x + 13, 160, INK); c.rect(x - 12, 151.5, x + 12, 155.5, (255, 220, 140)); c.rect(x - 8, 142, x + 8, 150, (90, 210, 236)); c.rect(x - .8, 126, x + .8, 142, W)
    c.glow(x, 180, 46, 60, (90, 170, 240), .2, 1.5)
    x, y = 120, 196  # big wheel on a roof
    c.ell(x, y, 35, 35, (236, 60, 70)); 
    inner = dict(NIGHT=(28, 36, 88), DAWN=(168, 172, 200), DUSK=(196, 92, 104), STORM=(48, 52, 80))[time]
    c.ell(x, y, 32, 32, inner)
    for k in range(12):
        a = k * math.pi / 6
        c.line(x, y, x + 33 * math.cos(a), y + 33 * math.sin(a), 1.2, (236, 60, 70)); c.ell(x + 34 * math.cos(a), y + 34 * math.sin(a), 3, 3, (255, 236, 190))
    c.line(x - 20, 254, x, y, 3, (190, 40, 56)); c.line(x + 20, 254, x, y, 3, (190, 40, 56))


def sea_marks(c, time):
    line = dict(NIGHT=(150, 162, 206), DAWN=(214, 220, 234), DUSK=(120, 60, 90), STORM=(98, 106, 138))[time]
    x0, x1, y = 470, 760, 238  # a suspension bridge between two islands
    c.rect(x0 - 40, y, x1 + 40, y + 2, line)
    for x in (x0 + 40, x1 - 40):
        c.rect(x - 5, y - 52, x - 2.6, 252, line); c.rect(x + 2.6, y - 52, x + 5, 252, line)
        for q in (50, 34, 17):
            c.rect(x - 5, y - q, x + 5, y - q + 2, line)
        c.ell(x, y - 54, 1.4, 1.4, (255, 80, 70))
    a, b = x0 + 40, x1 - 40
    for k in range(43):
        t = k / 42
        x = a + (b - a) * t
        yy = y - 50 + 46 * (1 - (2 * t - 1) ** 2)
        c.rect(x - .4, yy, x + .4, y, line, .7); c.rect(x - 2.6, yy - .8, x + 2.6, yy + .8, line)
    for s, e in ((a, x0 - 40), (b, x1 + 40)):
        c.line(s, y - 50, e, y, 1.6, line)
    x = 880  # the port on the mainland: a red tower, cranes, lights
    for dx in np.linspace(-1, 1, 7):
        for t in np.linspace(0, 1, 14):
            c.rect(x + dx * (4 + 8 * abs(t - .45) ** 1.3) - .5, 196 + t * 54, x + dx * (4 + 8 * abs(t - .45) ** 1.3) + .7, 200.4 + t * 54, (226, 62, 58))
    c.rect(x - 9, 190, x + 9, 196, (255, 214, 150)); c.rect(x - .7, 180, x + .7, 190, W)
    R = random.Random(3)
    lights(c, 240, 249, 60, R, 830, 960)


south.use(globals())
bay.use(globals())


def paint_one(gen, p):
    if p in PAINT:
        paint.PAGES[p], paint.UVS[p] = {}, {}
        paint.CELLS = paint.PAGES[p]
        cell("WHITE", 8, 8, W)
        PAINT[p]()
        save(os.path.join(gen, "place_%s.png" % p.lower()), paint.pack(p, P, P))
    save(os.path.join(gen, "sky_%s.png" % p.lower()), np.concatenate([sky(p, t) for t in TIMES]))
    json.dump(paint.UVS.get(p, {}), open(os.path.join(os.path.dirname(os.path.dirname(gen)), "build", "uv_%s.json" % p.lower()), "w"))


def paint_all(gen, only=None):
    """one Blender per place, a few at a time: painting them one after the other takes minutes"""
    todo = [p for p in PLACES if not only or p in only]
    def run(p):
        r = subprocess.run([bpy.app.binary_path, "--background", "--factory-startup", "--python-exit-code", "1", "--python", os.path.abspath(__file__), "--", gen, p], capture_output=True, text=True)
        assert r.returncode == 0, p + "\n" + r.stdout[-3000:] + r.stderr[-1000:]
        print("PAINTED", p)
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        list(pool.map(run, todo))
    load_places(gen)


def load_places(gen):
    for p in PAINT:
        paint.UVS[p] = {k: tuple(v) for k, v in json.load(open(os.path.join(os.path.dirname(os.path.dirname(gen)), "build", "uv_%s.json" % p.lower()))).items()}


north.setup(globals()); peaks.setup(globals())
if __name__ == "__main__":
    paint_one(*sys.argv[sys.argv.index("--") + 1:][:2])
