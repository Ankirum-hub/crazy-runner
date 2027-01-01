"""Pictures of the three challenge cars (TOTOCAT 86, CAPYBARA VAN, TOTOCAT ARROW of the police): they go to src/gen/cars.png,
whose page still has room. Called by paint.py after paint_cars.py, whose tools and rules it uses. Everything is invented."""
import paint, paint_cars as pc
from paint import INK, mix
from paint_cars import W, K, RED, AMBER, LENS, SEAM, SOFT, SIDE, REAR, NOSE, CHIN, flat

HOT, GREY, LOW, EDGE = (240, 36, 46), (92, 92, 116), (26, 26, 34), (10, 10, 18)
SIDE.update(T86=(-2.10, 2.06, .20, .93), CAPY=(-1.56, 1.52, .26, 1.00), COP=(-2.12, 2.06, .20, .90))
REAR.update(T86=(.745, .53, .80), CAPY=(.66, .42, .92), COP=(.765, .46, .80))
NOSE.update(T86=(.74, .49, .66), CAPY=(.66, .46, .92), COP=(.72, .44, .62))
CHIN.update(T86=(.72, .20, .46))


def low(f, a0, a1, y, bottom=.20):
    """the part under the line is black whatever the paint"""
    f.rect(a0, a1, bottom, y, LOW); f.rect(a0, a1, y - .012, y + .012, EDGE)


def plates():
    for n, t, bg, fg in (("T86", "86-83", (246, 246, 236), (30, 96, 74)), ("CAPY", "24-24", (255, 214, 60), (30, 30, 40)), ("COP", "50-50", (246, 246, 236), (30, 96, 74))):
        c = paint.cell("PLATE_" + n, 56, 24, INK); c.rect(1.4, 1.4, 54.6, 22.6, bg); c.text(t, 28, 12, 13, fg, fit=50, bold=.014)


def t86():
    f = pc.side("T86", .90, .60, (-.52, .78), (-.46,), -1.62)
    low(f, -2.2, 2.2, .50); f.line(-.54, .48, -.54, .32, 1.4, EDGE); f.line(.76, .48, .76, .32, 1.4, EDGE)
    f.rect(1.62, 1.76, .60, .64, AMBER)
    f = flat("REAR", "T86")
    f.rect(-.745, .745, .555, .775, INK); f.rect(-.735, .735, .563, .767, (44, 42, 56))
    for s in (-1, 1):  # wide lamps: amber outside, red, white inside
        for x0, x1, y0, y1, c in ((.60, .725, .575, .755, AMBER), (.36, .59, .645, .755, HOT), (.36, .59, .575, .635, HOT), (.29, .35, .575, .755, LENS)):
            f.lamp(*sorted((s * x0, s * x1)), y0, y1, c)
    f.plate(0, .645, "86-83", .17, .062); f.text("TOTOCAT", -.0, .742, .034, (226, 226, 236), fit=.30, sx=1.5, bold=.03)
    f = flat("NOSE", "T86")
    f.rect(-.735, .735, .505, .645, INK); f.rect(-.725, .725, .515, .635, (40, 40, 54))
    for k in range(3):
        f.rect(-.42, .42, .535 + k * .032, .545 + k * .032, GREY)
    f.both(.46, .715, .53, .62, AMBER); f.both(.46, .715, .595, .62, (255, 214, 140)); f.tag(0, .578, .20, .07, ("86", 0, (255, 80, 80)))
    f = flat("CHIN", "T86")
    f.rect(-.72, .72, .20, .46, LOW); f.rect(-.46, .46, .26, .35, INK)
    for k in range(3):
        f.rect(-.44, .44, .275 + k * .025, .283 + k * .025, (70, 70, 92))
    f.both(.51, .67, .27, .355, INK); f.both(.52, .66, .278, .347, (255, 214, 70)); f.both(.52, .66, .32, .347, (255, 238, 150))
    c = paint.cell("TAG_T86", 176, 44, W, 0)                                                                         # the tofu shop, readable on both doors
    c.text("カピバラ豆腐店", 88, 15, 23, (24, 24, 36), fit=172, bold=.02); c.text("(自家用)", 88, 36, 12, (24, 24, 36), bold=.02)
    c = paint.cell("LAMP_POP", 48, 32, INK)
    c.rect(2, 2, 46, 30, LENS)
    for k in range(6):
        c.rect(8 + k * 6, 2, 9 + k * 6, 30, (176, 188, 214))
    c.ell(24, 17, 10, 10, (255, 236, 176)); c.ell(24, 17, 7, 7, W)


def capy():
    f = pc.Flat("SIDE_CAPY", SIDE["CAPY"], 256, W, 64)
    f.rect(-1.6, 1.6, .26, .56, (250, 226, 196)); f.rect(-1.6, 1.6, .55, .575, (150, 92, 62)); f.rect(-1.6, 1.6, .26, .31, (150, 130, 128))  # cream under a brown line
    for x in (-.42, .34, 1.06):
        f.line(x, 1.0, x, .34, 1.5, SEAM)
    f.rect(-.36, -.20, .84, .885, K); f.rect(.40, .56, .84, .885, K); f.rect(-1.50, -.44, .90, .915, SEAM)       # sliding door and its rail
    f.ell(-.95, .735, .16, .125, (150, 92, 62)); f.ell(-.95, .735, .140, .108, (255, 236, 200))                     # badge: the bath mark
    f.poly([(-1.06, .70), (-.84, .70), (-.87, .665), (-1.03, .665)], (60, 120, 170))
    for x in (-1.01, -.95, -.89):
        f.line(x, .715, x + .015, .79, 1.8, (226, 70, 60))
    f.rect(1.36, 1.46, .64, .69, AMBER)
    f = flat("REAR", "CAPY")
    for s in (-1, 1):
        f.lamp(*sorted((s * .53, s * .645)), .50, .62, AMBER); f.lamp(*sorted((s * .53, s * .645)), .62, .80, HOT)
    f.line(-.50, .86, .50, .86, 1.3, SEAM); f.line(-.50, .47, -.50, .92, 1.3, SEAM); f.line(.50, .47, .50, .92, 1.3, SEAM)
    f.plate(0, .53, "24-24", .17, .062, (255, 214, 60), (30, 30, 40)); f.rect(-.09, .09, .638, .662, K)
    c = paint.cell("TAG_CAPY", 144, 36, (92, 56, 42))                                                                # a wooden board: "capybara hot bath"
    c.rect(2, 2, 142, 34, (150, 96, 62)); c.rect(2, 12, 142, 13, (124, 76, 52)); c.rect(2, 24, 142, 25, (124, 76, 52)); c.text("かぴばら湯", 72, 18, 27, (60, 34, 30), fit=134, bold=.05); c.text("かぴばら湯", 72, 17, 27, (255, 240, 210), fit=134, bold=.02)
    f = flat("NOSE", "CAPY")
    f.line(-.66, .50, .66, .50, 1.2, SEAM)
    for y in (.79, .82, .85):
        f.rect(-.22, .22, y, y + .012, (120, 66, 44))
    f.ell(0, .66, .125, .100, INK); f.ell(0, .66, .112, .088, (190, 134, 92))                                        # the badge is a sleepy face
    f.ell(0, .635, .060, .042, (120, 78, 58)); f.both(.012, .030, .640, .655, INK); f.both(.050, .085, .685, .694, INK)
    f.both(.40, .52, .515, .55, AMBER)
    c = paint.cell("LAMP_CAPY", 48, 48, (224, 232, 246))
    c.ell(24, 24, 23.5, 23.5, INK); c.ell(24, 24, 21, 21, (206, 212, 230)); c.ell(24, 24, 18, 18, LENS)
    c.ell(24, 26, 9, 9, (255, 236, 176)); c.ell(24, 26, 6, 6, W); c.ell(16, 14, 4, 2.6, W)
    c = paint.cell("CAPY", 64, 64, (164, 112, 76))
    c.grad(0, 0, 64, 64, (178, 124, 84), (150, 100, 68))
    c.ell(32, 47, 25, 18, (120, 78, 62)); c.ell(32, 45, 23, 15, (150, 102, 76))                                    # the same face as in the bath of Ito
    for x in (24, 40):
        c.ell(x, 41, 3.4, 2.6, (54, 36, 44))
    c.line(32, 46, 32, 52, 1.8, (64, 42, 48)); c.line(32, 52, 25, 55, 1.8, (64, 42, 48)); c.line(32, 52, 39, 55, 1.8, (64, 42, 48))
    for s in (-1, 1):
        x = 32 + s * 21
        c.line(x - 6, 21, x, 25, 3.2, (44, 30, 42)); c.line(x, 25, x + 6, 21, 3.2, (44, 30, 42)); c.ell(32 + s * 24, 32, 5, 3, (226, 128, 104), .7)
    c = paint.cell("TUB", 64, 32, (196, 142, 88))
    for k in range(8):
        c.rect(k * 8, 0, k * 8 + 7, 32, mix((212, 158, 100), (178, 122, 74), (k * 3 % 5) / 5)); c.rect(k * 8 + 7, 0, k * 8 + 8, 32, (110, 70, 48))
    for y in (5, 24):
        c.rect(0, y, 64, y + 3.4, (90, 60, 48)); c.rect(0, y, 64, y + 1, (230, 190, 130))
    c = paint.cell("BATH", 64, 64, (110, 190, 206))
    c.ell(32, 32, 27, 27, (142, 212, 220)); c.ell(32, 32, 21, 21, (122, 200, 214)); c.ell(32, 32, 13, 13, (164, 226, 230)); c.ell(16, 14, 6, 3, W); c.ell(48, 50, 7, 3, W)


def cop():
    f = pc.side("COP", .87, .56, (-.50, .82), (-.44,), None)
    low(f, -2.2, 2.2, .57); f.rect(-2.2, 2.2, .595, .607, INK)
    f.line(-.52, .55, -.52, .32, 1.4, EDGE); f.line(.80, .55, .80, .32, 1.4, EDGE); f.line(.15, .87, .15, .32, 1.6, SEAM); f.rect(.21, .40, .77, .83, K)
    c = paint.cell("TAG_COP", 176, 20, LOW); c.text("HIGHWAY PATROL", 88, 10, 17, (244, 244, 250), fit=170, bold=.03)
    f.rect(1.78, 1.90, .60, .64, AMBER)
    f = flat("REAR", "COP")
    f.rect(-.765, .765, .575, .775, INK); f.rect(-.755, .755, .583, .767, (44, 44, 58)); f.rect(-.765, .765, .46, .565, LOW)
    for s in (-1, 1):
        f.lamp(*sorted((s * .57, s * .75)), .595, .755, AMBER); f.lamp(*sorted((s * .26, s * .56)), .595, .755, HOT); f.lamp(*sorted((s * .28, s * .40)), .605, .665, LENS)
    f.plate(0, .665, "50-50", .18, .062); f.text("HIGHWAY PATROL", 0, .512, .060, (244, 244, 250), fit=.90, sx=1.2, bold=.03)
    f = flat("NOSE", "COP")
    f.rect(-.72, .72, .45, .61, INK); f.both(.33, .60, .465, .595, LENS); f.both(.33, .60, .465, .50, (176, 188, 214)); f.both(.61, .71, .465, .595, AMBER)
    for k in range(4):
        f.rect(-.29, .29, .47 + k * .032, .482 + k * .032, (150, 152, 176))
    f.ell(0, .53, .055, .055, INK); f.ell(0, .53, .045, .045, (255, 206, 60)); f.ell(0, .53, .022, .022, (200, 150, 30))
    c = paint.cell("BAR_COP", 96, 24, (120, 16, 30))  # turning lamps behind red glass
    for x in (16, 80):
        c.ell(x, 12, 14, 10, (240, 40, 46)); c.ell(x, 12, 8, 6, (255, 120, 100)); c.ell(x, 12, 4, 3, (255, 230, 210))
    c.rect(33, 0, 63, 24, (206, 210, 226)); c.rect(35, 2, 61, 22, (60, 62, 84))
    for k in range(4):
        c.rect(37, 4 + k * 4.6, 59, 6 + k * 4.6, (120, 122, 150))


def wheels():
    import math
    turn = lambda n, k, r, off=0: (32 + r * math.cos(2 * math.pi * k / n + off), 32 + r * math.sin(2 * math.pi * k / n + off))

    def eight(c, rim):  # eight broad spokes, as on the mountain cars of the time
        for k in range(8):
            c.line(32, 32, *turn(8, k, 20), 5.4, rim, 1, 5.8)
        c.ell(32, 32, 8.6, 8.6, rim)
        for k in range(4):
            c.ell(*turn(4, k, 6.4, .4), 1.2, 1.2, INK)

    def moon(c, rim):  # small steel wheel, cream, with a chrome cap
        c.ell(32, 32, 19, 19, (240, 218, 184))
        for k in range(8):
            c.ell(*turn(8, k, 14.6), 2.1, 2.1, INK)
        c.ell(32, 32, 9.6, 9.6, INK); c.ell(32, 32, 8.6, 8.6, (222, 226, 238))

    def steel(c, rim):  # plain disc
        c.ell(32, 32, 19, 19, (150, 154, 172)); c.ell(32, 32, 15, 15, (182, 186, 202))
        for k in range(10):
            c.ell(*turn(10, k, 15.6), 1.8, 1.8, INK)
        c.ell(32, 32, 8, 8, (212, 216, 230))
    pc.wheel("WHEEL_T86", (222, 226, 236), eight, (30, 28, 44)); pc.wheel("WHEEL_CAPY", (228, 230, 240), moon); pc.wheel("WHEEL_COP", (190, 194, 210), steel)


def gacha():
    """the capsule machine of the garage"""
    import random
    rnd, full = random.Random(8), ((255, 112, 160), (90, 196, 240), (255, 206, 70), (140, 214, 130), (180, 130, 240), (255, 150, 80))
    c = paint.cell("GACHA_GLASS", 112, 104, (30, 34, 70))
    c.grad(0, 0, 112, 104, (62, 78, 132), (34, 36, 78))
    for row in range(6):  # a heap of capsules, higher at the sides
        for k in range(8):
            x, y = 1 + k * 15.6 + (row % 2) * 7.8 + rnd.uniform(-1.5, 1.5), 97 - row * 13.2 + rnd.uniform(-1.5, 1.5)
            if row == 5 and 1 < k < 6:
                continue
            col = full[(row * 5 + k * 7 + rnd.randrange(2)) % 6]
            c.ell(x, y, 9, 9, INK); c.ell(x, y, 7.9, 7.9, (236, 248, 255)); c.ell(x, y + 2.6, 7.2, 5.2, col); c.rect(x - 7.4, y - .9, x + 7.4, y + .7, mix(col, (60, 40, 80), .35))
            c.ell(x - 2.6, y - 4, 2.4, 1.5, W)
    c.line(14, 0, -6, 44, 5, W, .35); c.line(30, 0, 2, 62, 2.5, W, .30)
    c = paint.cell("GACHA_SIGN", 100, 38, (255, 214, 70))
    c.rect(2, 2, 98, 36, (255, 236, 150)); c.text("カプセル", 50, 14, 20, (214, 40, 66), fit=90, bold=.05); c.text("CAPSULES", 50, 30, 9, (40, 34, 70), fit=90, bold=.03)
    c = paint.cell("GACHA_FRONT", 108, 94, (226, 52, 66))
    c.rect(6, 6, 102, 46, (250, 246, 240)); c.rect(6, 6, 102, 8, INK, .3)
    c.ell(54, 26, 19, 19, (206, 212, 230)); c.ell(54, 26, 17.6, 17.6, (150, 156, 184))                      # the plate behind the knob
    for x, col in ((20, full[0]), (88, full[1])):
        c.ell(x, 26, 9, 9, INK); c.ell(x, 26, 7.8, 7.8, (236, 248, 255)); c.ell(x, 28.6, 7.1, 5, col); c.ell(x - 2.5, 22, 2.4, 1.5, W)
    c.rect(28, 54, 80, 90, INK); c.rect(30, 56, 78, 90, (24, 20, 40)); c.rect(30, 56, 78, 60, (70, 60, 96))    # the hatch
    c.text("回す", 20, 41, 8, (214, 40, 66), bold=.03); c.text("TURN", 88, 41, 7, (40, 34, 70), bold=.03)


def draw():
    plates(); t86(); capy(); cop(); wheels(); gacha()
