"""Pictures of what the garage sells for the cars and of the garage itself: rims, lucky charms (omamori), furniture.
They go on the page "cars", called by paint.py after paint_cars.py. Every name and maker is invented."""
import math
import paint
from paint import INK, mix
from paint_cars import wheel

W = (255, 255, 255)
GOLD, CREAM = (255, 206, 84), (252, 244, 226)
turn = lambda n, k, r, off=0.0: (32 + r * math.cos(2 * math.pi * k / n + off), 32 + r * math.sin(2 * math.pi * k / n + off))


def rims():
    def six(c, rim):  # light rally wheel: six thick spokes
        for k in range(6):
            c.line(32, 32, *turn(6, k, 20.5), 7.4, mix(rim, INK, .35), 1, 6.2); c.line(32, 32, *turn(6, k, 20.5), 5.6, rim, 1, 4.6)
        c.ell(32, 32, 8.4, 8.4, rim)
        for k in range(6):
            c.ell(*turn(6, k, 6.3, .52), 1.0, 1.0, INK)

    def mesh(c, rim):  # polished lip round a golden lattice
        c.ell(32, 32, 23.5, 23.5, (238, 240, 250)); c.ell(32, 32, 19.4, 19.4, INK); c.ell(32, 32, 18.4, 18.4, (60, 40, 40))
        for q in range(12):
            b = 2 * math.pi * q / 12
            for d in (-.42, .42):
                c.line(32 + 6 * math.cos(b), 32 + 6 * math.sin(b), 32 + 18.6 * math.cos(b + d), 32 + 18.6 * math.sin(b + d), 2.3, rim)
        for k in range(12):
            c.ell(*turn(12, k, 21.4, .13), .8, .8, (120, 122, 146))
        c.ell(32, 32, 7, 7, mix(rim, W, .3))

    def deep(c, rim):  # a deep lip, everything else far inside
        c.ell(32, 32, 24, 24, (146, 150, 176)); c.ell(32, 32, 23, 23, (246, 248, 255)); c.ell(31, 30.4, 18.5, 18.5, (170, 176, 202)); c.ell(32, 32, 14.6, 14.6, INK)
        for k in range(4):
            c.line(32, 32, *turn(4, k, 14, .785), 7.5, rim, 1, 6)
        c.ell(32, 32, 6.5, 6.5, rim)

    def fan(c, rim):  # racing cover that blows the brakes cool
        c.ell(32, 32, 23.2, 23.2, rim); c.ell(32, 32, 20.6, 20.6, mix(rim, INK, .18))
        for k in range(18):
            c.line(*turn(18, k, 10.5), *turn(18, k, 20.2, .30), 2.3, INK)
        c.ell(32, 32, 10, 10, rim); c.ell(32, 32, 7.6, 7.6, (226, 40, 60))

    def sakura(c, rim):  # five petals
        for k in range(5):
            a = 2 * math.pi * k / 5
            c.ell(*turn(5, k, 12.4), 9.6, 7.4, mix(rim, INK, .4), 1, a); c.ell(*turn(5, k, 12.4), 8.6, 6.4, rim, 1, a)
            c.poly([turn(5, k, 18.2), turn(5, k, 22.6, -.12), turn(5, k, 22.6, .12)], (52, 50, 78))
            c.line(*turn(5, k, 7), *turn(5, k, 14.5), 1.2, (226, 70, 130))
        c.ell(32, 32, 6.4, 6.4, (255, 214, 90))
    wheel("RIM_SIX", (240, 242, 250), six)
    wheel("RIM_MESH", (246, 190, 62), mesh)
    wheel("RIM_DEEP", (226, 230, 242), deep)
    wheel("RIM_FAN", (244, 246, 252), fan)
    wheel("RIM_SAKURA", (255, 176, 208), sakura)


# brocade, pattern, words: in the order of CharmId (cars.h)
CHARMS = [("SAFETY", (36, 74, 170), "交通安全"), ("FORTUNE", (214, 158, 30), "金運上昇"), ("VICTORY", (196, 30, 44), "必勝祈願"),
          ("BONDS", (232, 92, 150), "縁結び"), ("WIND", (34, 150, 160), "疾風"), ("LUCK", (52, 140, 74), "開運招福")]


def charms():
    for n, (name, col, words) in enumerate(CHARMS):
        c = paint.cell("CHARM_" + name, 64, 88, col)
        light, dark = mix(col, W, .34), mix(col, INK, .30)
        if n % 3 == 0:  # waves
            for y in range(8, 96, 12):
                for x in range((y // 12 % 2) * 8, 72, 16):
                    c.ell(x, y, 7.6, 7.6, light); c.ell(x, y + .8, 5.6, 5.6, col); c.ell(x, y + 1.4, 3.4, 3.4, light); c.ell(x, y + 2, 1.7, 1.7, col)
        elif n % 3 == 1:  # hemp leaves
            for y in range(0, 100, 16):
                for x in range((y // 16 % 2) * 8, 76, 16):
                    for k in range(6):
                        c.line(x, y, x + 8.6 * math.cos(k * math.pi / 3 + .52), y + 8.6 * math.sin(k * math.pi / 3 + .52), 1.3, light)
        else:  # arrow feathers
            for x in range(-4, 72, 12):
                for y in range(-8, 100, 12):
                    c.poly([(x, y), (x + 6, y + 6), (x + 12, y), (x + 12, y + 5), (x + 6, y + 11), (x, y + 5)], light)
        c.rect(0, 84, 64, 88, dark); c.rect(0, 0, 64, 5, GOLD); c.rect(0, 5, 64, 6.4, dark)
        c.rect(16, 20, 48, 82, dark); c.rect(17.4, 21.4, 46.6, 80.6, GOLD); c.rect(19, 23, 45, 79, CREAM)
        c.vtext(words, 32, 24, 78, 20 if len(words) < 3 else 17 if len(words) < 4 else 13.6, (150, 24, 36) if n != 2 else (30, 28, 50), .012)
    c = paint.cell("CHARM_BACK", 16, 16, GOLD); c.rect(0, 12, 16, 16, mix(GOLD, INK, .3))


def furniture():
    c = paint.cell("VENDING", 80, 144, (214, 40, 58))  # drinks, warm and cold
    c.rect(0, 0, 80, 3, (255, 120, 120)); c.rect(5, 6, 75, 22, W); c.text("ひえひえ", 40, 14, 12, (214, 40, 58), fit=62, bold=.03)
    c.rect(5, 25, 58, 100, (24, 30, 66)); c.grad(7, 27, 56, 98, (196, 232, 255), (142, 186, 236), bands=3)
    cans = [(230, 60, 60), (40, 120, 220), (250, 200, 50), (60, 170, 100), (244, 244, 250), (240, 130, 50), (130, 80, 190)]
    for r in range(3):
        for k in range(5):
            x, y, q = 9.5 + k * 9.2, 31 + r * 23, cans[(k + r * 3) % 7]
            c.rect(x, y, x + 6.6, y + 13, mix(q, INK, .25)); c.rect(x, y, x + 4.8, y + 13, q); c.rect(x, y + 4.4, x + 6.6, y + 8, CREAM); c.rect(x, y, x + 6.6, y + 1.4, (206, 212, 230))
        c.rect(7, 45 + r * 23, 56, 48.4 + r * 23, (60, 70, 120))
        for k in range(5):
            c.rect(10.4 + k * 9.2, 46 + r * 23, 15 + k * 9.2, 47.6 + r * 23, (255, 90, 90) if r == 2 else (110, 230, 255))
    c.rect(61, 27, 75, 45, (30, 30, 46)); c.rect(63, 30, 73, 35, (90, 255, 150)); c.rect(63, 38, 73, 40, (150, 150, 176)); c.rect(63, 50, 73, 60, (150, 150, 176)); c.rect(66, 53, 70, 57, INK)
    c.rect(8, 108, 72, 130, (120, 20, 36)); c.rect(11, 111, 69, 127, (22, 20, 36)); c.rect(0, 138, 80, 144, (90, 16, 30))
    c = paint.cell("ARCADE", 64, 128, (34, 30, 66))  # a cabinet with this very game on it
    c.rect(0, 0, 64, 20, (255, 90, 170)); c.text("CRAZY", 32, 7, 9, (255, 226, 70), fit=48, bold=.03); c.text("RUNNER", 32, 15, 7.5, W, fit=48, bold=.03)
    c.rect(5, 25, 59, 69, INK); c.grad(8, 28, 56, 66, (30, 24, 80), (240, 110, 150), bands=5)
    c.ell(32, 47, 9, 9, (255, 206, 84)); c.poly([(8, 66), (56, 66), (36, 47), (28, 47)], (44, 40, 70))
    c.line(32, 49, 32, 65, 1.4, W); c.rect(26, 57, 38, 62, (226, 40, 52)); c.rect(28, 54, 36, 57.5, (120, 160, 220)); c.rect(26, 60, 38, 62.4, INK)
    c.rect(0, 73, 64, 92, (58, 52, 104)); c.ell(16, 82, 3.6, 3.6, (240, 60, 70)); c.rect(15.2, 82, 16.8, 88, W)
    for k in range(3):
        c.ell(34 + k * 9, 83, 3.2, 3.2, [(255, 206, 84), (90, 226, 232), (120, 230, 120)][k])
    c.rect(20, 100, 44, 118, INK); c.rect(24, 104, 30, 112, (255, 90, 90)); c.rect(34, 104, 40, 112, (255, 90, 90))
    c = paint.cell("NEON_SIGN", 224, 56, (24, 18, 48))
    c.frame(3, 3, 221, 53, 2.4, (90, 226, 255)); c.frame(6.4, 6.4, 217.6, 49.6, 1.0, (40, 110, 160))
    for off, col in ((1.4, (150, 20, 100)), (0, (255, 120, 200))):
        c.text("CRAZY", 62 + off, 28 + off, 27, col, fit=92, bold=.02)
    for off, col in ((1.4, (150, 90, 10)), (0, (255, 224, 110))):
        c.text("GARAGE", 160 + off, 28 + off, 27, col, fit=100, bold=.02)
    c = paint.cell("TOOL_BOARD", 128, 64, (190, 136, 88))  # tools hung on a peg board
    for y in range(5, 64, 6):
        for x in range(5, 128, 6):
            c.ell(x, y, .9, .9, (140, 94, 64))
    c.frame(0, 0, 128, 64, 2.4, (96, 62, 48))
    steel, dark = (214, 220, 236), (60, 58, 88)
    for k in range(6):  # spanners, longer and longer
        x, h = 12 + k * 8.4, 18 + k * 4.4
        c.line(x, 10, x, 10 + h, 3.0, dark); c.line(x, 10, x, 10 + h, 2.0, steel); c.ell(x, 10, 3.2, 3.2, steel); c.rect(x - 1.1, 6, x + 1.1, 9.6, (190, 136, 88)); c.ell(x, 10 + h, 2.8, 2.8, steel); c.ell(x, 10 + h, 1.2, 1.2, dark)
    for k, col in enumerate(((226, 50, 60), (250, 200, 60), (60, 140, 220), (60, 170, 110))):  # screwdrivers
        c.rect(66 + k * 7, 8, 69.4 + k * 7, 21, col); c.rect(67.2 + k * 7, 21, 68.2 + k * 7, 36, steel)
    c.rect(101, 8, 118, 16, dark); c.rect(107, 16, 111, 42, (214, 140, 70))                           # hammer
    c.line(68, 50, 116, 50, 4.4, dark); c.line(68, 50, 116, 50, 3, (226, 50, 60)); c.ell(116, 50, 4.6, 4.6, steel); c.ell(116, 50, 2, 2, dark)
    c = paint.cell("POSTER_PASS", 64, 88, (250, 232, 200))  # race night on the mountain
    c.grad(3, 3, 61, 60, (40, 30, 96), (250, 120, 110), bands=6); c.ell(45, 20, 8, 8, (255, 240, 190))
    c.poly([(3, 60), (3, 44), (20, 24), (32, 40), (42, 30), (61, 50), (61, 60)], (28, 24, 60)); c.poly([(15, 30), (20, 24), (25, 31), (20, 33)], W)
    c.poly([(10, 60), (54, 60), (36, 46), (40, 40), (34, 40), (28, 47)], (70, 62, 100)); c.line(32, 59, 32, 50, 1.4, W)
    c.rect(24, 50, 40, 57, (246, 246, 250)); c.rect(26.5, 46, 37.5, 50.4, (60, 90, 150)); c.rect(25, 52, 28.5, 54.4, (226, 34, 44)); c.rect(35.5, 52, 39, 54.4, (226, 34, 44)); c.rect(24, 56, 40, 58.6, INK)
    c.text("峠の夜", 32, 69, 14, (196, 30, 44), fit=50, bold=.03); c.text("PASS NIGHT", 32, 81, 7, INK, fit=52, bold=.02)
    c = paint.cell("FLAG", 32, 32, W)
    for y in range(4):
        for x in range(4):
            if (x + y) % 2:
                c.rect(x * 8, y * 8, x * 8 + 8, y * 8 + 8, (30, 28, 48))


def draw():
    rims(); charms(); furniture()
