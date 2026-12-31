"""Pictures of the traffic vehicles, painted into the atlas by paint.paint_all().

Every maker and model is invented: TOTOCAT (ROYAL, ARROW, pickup) and ANKI (SENTINEL).
Sides: left = rear, white where the paint shows through; y runs from 0.94 m (top) to 0.18 m."""
import math
from paint import cell, mix, INK

W = (255, 255, 255)
LINE = (84, 80, 112)
RED, DEEP, AMBER = (255, 48, 44), (150, 16, 32), (255, 160, 50)
GREEN = (30, 96, 74)


def side(name, doors, belt, strip, extra=None):
    """192x48. doors: x of the door edges, rear to front; strip: (y0, y1, colour, chrome line on top)"""
    c = cell(name, 192, 48, W)
    c.rect(0, belt + 5, 192, belt + 6.4, (206, 204, 226))  # crease
    c.rect(0, 36, 192, 48, (206, 204, 222)); c.rect(0, 45.6, 192, 48, (120, 116, 146))
    for x in doors:
        c.line(x, 0, x - 1, 43, 1.3, LINE)
    c.rect(doors[0] - 1, 42.4, doors[-1], 43.6, LINE)
    for x in doors[:-1]:  # handles, chrome over black
        c.rect(x + 4, belt + 1.4, x + 13, belt + 4.6, (52, 50, 72)); c.rect(x + 4, belt + 1.4, x + 13, belt + 2.5, W)
    c.frame(18, belt + 1, 27, belt + 9, 1, (176, 172, 200))  # fuel flap
    y0, y1, col, chrome = strip
    c.rect(0, y0, 192, y1, col)
    if chrome:
        c.rect(0, y0, 192, y0 + 1.2, (232, 234, 246)); c.rect(0, y1 - .9, 192, y1, (176, 180, 200))
    c.rect(179, y0 - .6, 187, y1 + .6, AMBER); c.rect(179, y0 - .6, 187, y0 + .8, (255, 210, 140))
    if extra:
        extra(c)
    return c


def plate(c, x, y, s, bg=(246, 246, 236), fg=GREEN, w=17, h=8):
    c.rect(x - w - 1, y - h - 1, x + w + 1, y + h + 1, INK); c.rect(x - w, y - h, x + w, y + h, bg)
    c.text(s, x, y + 2, h * 1.05, fg, fit=w * 1.7); c.rect(x - w * .4, y - h * .72, x + w * .4, y - h * .45, fg, .8)


def lens(c, x0, y0, x1, y1, col, ribs=0):
    """lit lamp: dark rim, bright core, lighter top"""
    c.rect(x0, y0, x1, y1, INK); c.rect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, col)
    c.rect(x0 + 1, y0 + 1, x1 - 1, y0 + (y1 - y0) * .34, mix(col, W, .38))
    for k in range(1, ribs):
        x = x0 + (x1 - x0) * k / ribs
        c.rect(x - .4, y0 + 1, x + .4, y1 - 1, mix(col, INK, .45))


def both(c, w, fn):
    """fn(x) draws with x mapped, once per side"""
    fn(lambda a, b: (a, b)); fn(lambda a, b: (w - b, w - a))


def rears():
    # ROYAL: one dark red band across the whole boot, the plate in the middle
    c = cell("REAR_ROYAL", 192, 30, (24, 22, 38))
    c.rect(0, 0, 192, 1.4, (222, 226, 240)); c.rect(0, 28.6, 192, 30, (150, 152, 172))

    def lamps(m):
        a, b = m(2, 64); lens(c, a, 2, b, 28, DEEP, 10)
        a, b = m(3, 42); lens(c, a, 2.6, b, 15, RED, 6)
        a, b = m(3, 22); lens(c, a, 15.6, b, 27.4, AMBER)
        a, b = m(23, 42); lens(c, a, 15.6, b, 27.4, RED, 3)
        a, b = m(44, 62); lens(c, a, 15.6, b, 27.4, (236, 216, 216))
    both(c, 192, lamps)
    c.rect(66, 2, 126, 28, (48, 46, 66)); plate(c, 96, 17.6, "55-12", w=20, h=8)
    c.text("TOTOCAT", 96, 5.2, 4.4, (226, 210, 160), sx=1.5)
    # ARROW: wide lamps with amber corners, black centre
    c = cell("REAR_ARROW", 192, 44, (60, 60, 74))
    c.rect(0, 0, 192, 33, (44, 44, 56)); c.rect(0, 0, 192, 1.4, (150, 152, 172)); c.rect(0, 33, 192, 44, (96, 98, 112)); c.rect(0, 33, 192, 34.2, INK)

    def lamps(m):
        a, b = m(3, 66); c.rect(a, 5, b, 30, INK)
        a, b = m(4, 21); lens(c, a, 6, b, 29, AMBER)
        a, b = m(21, 64); lens(c, a, 6, b, 29, RED, 3)
        a, b = m(24, 61); c.rect(a, 17, b, 18.2, DEEP)
        a, b = m(48, 63); lens(c, a, 19, b, 28, (240, 226, 226))
    both(c, 192, lamps)
    plate(c, 96, 19, "76-02", w=21, h=9)
    c.text("TOTOCAT", 96, 5.4, 4.4, (206, 210, 226), sx=1.5); c.text("ARROW", 164, 39, 5, (240, 206, 110), sx=1.4)
    # SENTINEL: small plain lamps at the corners, painted boot, no frills. White shows the paint
    c = cell("REAR_SENTINEL", 192, 44, W)
    c.rect(0, 0, 192, 1.4, W); c.rect(38, 3, 39, 40, (170, 166, 192)); c.rect(153, 3, 154, 40, (170, 166, 192)); c.rect(38, 39, 154, 40, (170, 166, 192))
    c.text("ANKI", 54, 9, 5, (110, 106, 136), sx=1.4); c.text("SENTINEL", 134, 9, 5, (110, 106, 136), sx=1.2, fit=32)
    c = cell("LAMP_SENTINEL", 32, 44, INK)  # right-hand one, outer edge to the right
    lens(c, 1, 2, 31, 18, RED, 3); lens(c, 1, 18, 17, 30, (244, 240, 240)); lens(c, 17, 18, 31, 30, AMBER); lens(c, 1, 30, 31, 42, RED, 3)
    c = cell("PLATE", 48, 24, (246, 246, 236))
    c.frame(0, 0, 48, 24, 1.2, INK); c.text("40-23", 24, 14.5, 10, GREEN, fit=38); c.rect(14, 3.4, 34, 5.6, GREEN, .8)
    # the raised black pickup
    c = cell("REAR_TOTOCAT", 192, 44, (26, 26, 34))
    c.grad(0, 0, 192, 44, (54, 54, 68), (20, 20, 28), bands=5)
    c.rect(0, 0, 192, 2.2, (126, 128, 150)); c.frame(24, 4, 168, 41, 1.1, (8, 8, 14)); c.rect(25, 5.1, 167, 6.1, (84, 86, 104))
    c.text("TOTOCAT", 96, 24, 15.5, (222, 224, 234), fit=106, bold=.03, sx=1.06)
    c.rect(86, 34.5, 106, 38, (8, 8, 14)); c.rect(87, 35, 105, 36, (96, 98, 118))

    def lamps(m):
        a, b = m(2, 20); c.rect(a, 3, b, 42, (8, 8, 14)); lens(c, a, 3, b, 15, AMBER); lens(c, a, 15, b, 24, (250, 246, 240)); lens(c, a, 24, b, 42, RED, 2)
    both(c, 192, lamps)
    # the big TOTOCAT 4x4: upright rear with two doors, lamps in the corners
    c = cell("REAR_LAND", 128, 40, W)
    c.rect(0, 33, 128, 40, (206, 204, 222)); c.rect(63.2, 0, 64.8, 40, LINE)
    c.frame(17, 1.5, 111, 38.5, 1.2, LINE)
    for y in (7, 28):
        c.rect(14.5, y, 19.5, y + 4.5, (90, 88, 112)); c.rect(108.5, y, 113.5, y + 4.5, (90, 88, 112))
    c.text("TOTOCAT", 38, 33, 6.6, (40, 38, 58), fit=38, bold=.03)

    def lamps(m):
        a, b = m(2, 12); c.rect(a, 5, b, 37, (8, 8, 14)); lens(c, a, 5, b, 14, AMBER); lens(c, a, 14, b, 28, RED, 2); lens(c, a, 28, b, 37, (250, 246, 240))
    both(c, 128, lamps)
    c = cell("PLATE_ORANGE", 48, 20, (240, 140, 36))
    c.frame(0, 0, 48, 20, 1.2, INK); c.text("88-MPH", 24, 11, 9, (30, 34, 84), fit=40, bold=.012)


def fronts():
    def head(c, x0, y0, x1, y1, d, corner=7):
        """headlight with an amber corner on its outer side (d = -1: outer side is left)"""
        c.rect(x0, y0, x1, y1, (150, 152, 176)); c.rect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, (255, 246, 210)); c.rect(x0 + 1, (y0 + y1) / 2, x1 - 1, y1 - 1, (240, 216, 156))
        a, b = (x0 + 1, x0 + corner) if d < 0 else (x1 - corner, x1 - 1)
        c.rect(a, y0 + 1, b, y1 - 1, AMBER)

    c = cell("FRONT_ROYAL", 128, 26, (214, 214, 226))
    c.rect(37, 2, 91, 24, (232, 234, 246)); c.rect(38.4, 3.4, 89.6, 22.6, (70, 70, 96))
    for k in range(13):
        c.rect(40 + k * 4, 3.4, 40.9 + k * 4, 22.6, (196, 200, 220))
    for k in range(4):
        c.rect(38.4, 6.4 + k * 4.4, 89.6, 7.3 + k * 4.4, (196, 200, 220))
    head(c, 2, 3, 36, 23, -1); head(c, 92, 3, 126, 23, 1)
    c = cell("FRONT_ARROW", 128, 26, (44, 44, 56))
    head(c, 2, 5, 46, 21, -1, 9); head(c, 82, 5, 126, 21, 1, 9)
    c.rect(48, 6, 80, 20, INK); c.rect(48, 6, 80, 7.2, (232, 234, 246))
    for k in range(4):
        c.rect(49, 9 + k * 2.8, 79, 10.2 + k * 2.8, (150, 152, 176))
    c = cell("FRONT_SENTINEL", 128, 26, (24, 24, 36))
    head(c, 2, 2, 36, 24, -1); head(c, 92, 2, 126, 24, 1)
    for k in range(6):
        c.rect(38, 4 + k * 3.5, 90, 5.1 + k * 3.5, (74, 74, 98))
    c.text("ANKI", 64, 13, 5.4, (206, 210, 226), sx=1.4)
    c = cells_front = cell("FRONT_TOTOCAT", 128, 26, (20, 20, 28))
    head(c, 4, 4, 34, 22, -1); head(c, 94, 4, 124, 22, 1)
    c.frame(36, 3, 92, 23, 1.2, (84, 86, 104))
    for k in range(4):
        c.rect(38, 6 + k * 4.2, 90, 7.2 + k * 4.2, (70, 70, 92))
    c = cell("FRONT_LAND", 112, 30, (34, 34, 46))  # round headlights, wide grille with the name
    for x in (15, 97):
        c.ell(x, 15, 12.5, 12.5, (150, 152, 176)); c.ell(x, 15, 11, 11, (255, 246, 210)); c.ell(x, 17.5, 9, 7.5, (246, 224, 164)); c.ell(x - 3, 11, 3.6, 2.6, W)
    c.frame(30, 4, 82, 26, 1.4, (150, 152, 176))
    for k in range(4):
        c.rect(32, 7.5 + k * 4.6, 80, 8.9 + k * 4.6, (84, 86, 104))
    c.rect(37, 10.5, 75, 19.5, (34, 34, 46)); c.text("TOTOCAT", 56, 15, 7.4, (232, 234, 246), fit=36, bold=.03)
    c = cells_front
    for x in (50, 78):  # yellow lamps behind the bull bar
        c.ell(x, 14, 7.5, 7.5, INK); c.ell(x, 14, 6.4, 6.4, (255, 206, 50)); c.ell(x - 1.6, 12, 2.4, 1.8, (255, 246, 190))


def wheels():
    def base(name):
        c = cell(name, 48, 48, (30, 28, 46)); c.ell(24, 24, 24, 24, (36, 34, 50))
        return c
    c = base("WHEEL_ROYAL")  # full-size cover with many thin spokes
    c.ell(24, 24, 17, 17, INK); c.ell(24, 24, 16.2, 16.2, (222, 226, 238)); c.ell(24, 24, 13.6, 13.6, (86, 86, 112))
    for k in range(22):
        a = 2 * math.pi * k / 22
        c.line(24 + 5 * math.cos(a), 24 + 5 * math.sin(a), 24 + 14.4 * math.cos(a), 24 + 14.4 * math.sin(a), 1.5, (222, 226, 238))
    c.ell(24, 24, 5.6, 5.6, (236, 238, 248)); c.ell(24, 24, 2.6, 2.6, (150, 152, 178))
    c = base("WHEEL_ARROW")  # five double spokes
    c.ell(24, 24, 17, 17, INK); c.ell(24, 24, 16.2, 16.2, (206, 210, 226)); c.ell(24, 24, 14, 14, (40, 38, 58))
    for k in range(5):
        a = 2 * math.pi * k / 5 - math.pi / 2
        for d in (-.2, .2):
            c.line(24 + 3 * math.cos(a), 24 + 3 * math.sin(a), 24 + 15 * math.cos(a + d), 24 + 15 * math.sin(a + d), 2.6, (206, 210, 226))
    c.ell(24, 24, 4.4, 4.4, (226, 230, 242)); c.ell(24, 24, 2, 2, (110, 110, 140))
    c = base("WHEEL_SENTINEL")  # plain disc with a ring of holes
    c.ell(24, 24, 16.4, 16.4, INK); c.ell(24, 24, 15.6, 15.6, (206, 208, 222)); c.ell(24, 24, 14.4, 14.4, (182, 184, 204))
    for k in range(12):
        a = 2 * math.pi * k / 12
        c.ell(24 + 11 * math.cos(a), 24 + 11 * math.sin(a), 1.7, 1.7, (44, 42, 62))
    c.ell(24, 24, 6, 6, (214, 216, 230)); c.ell(24, 24, 3, 3, (150, 152, 178))
    c = base("WHEEL_TOTOCAT")  # off-road tyre, white lettering, black rim with a bright ring
    for k in range(14):
        a = 2 * math.pi * k / 14
        if k % 7 not in (0, 6):
            c.line(24 + 19 * math.cos(a - .1), 24 + 19 * math.sin(a - .1), 24 + 19 * math.cos(a + .1), 24 + 19 * math.sin(a + .1), 2.4, (222, 222, 232))
    c.ell(24, 24, 15.4, 15.4, (236, 238, 246)); c.ell(24, 24, 13.2, 13.2, (24, 24, 34))
    for k in range(8):
        a = 2 * math.pi * k / 8
        c.ell(24 + 9.4 * math.cos(a), 24 + 9.4 * math.sin(a), 2.2, 2.2, (92, 94, 114))
    c.ell(24, 24, 5, 5, (150, 152, 172)); c.ell(24, 24, 3, 3, (30, 30, 42))


def paint():
    side("SIDE_ROYAL", (50, 83, 126), 6, (22, 27, (58, 56, 78), True))
    side("SIDE_ARROW", (52, 86, 128), 8, (25, 28.4, (70, 70, 90), True))
    side("SIDE_SENTINEL", (50, 82, 124), 8, (27, 31, (44, 42, 60), False))

    def cop(c):
        c.rect(0, 22, 192, 23.4, INK); c.rect(0, 24.4, 192, 25.6, W)
    side("SIDE_PATROL", (52, 86, 128), 8, (23, 24, INK, False), cop)
    rears(); fronts(); wheels(); paint_specials()


# ---- the special ones ---------------------------------------------------------------------------
PINK, CYAN, GOLD = (255, 92, 176), (92, 232, 244), (255, 206, 84)
WARM, DARK = (255, 214, 140), (24, 24, 44)


def cat(c, x, y, r, col, bg):
    """round cat face, the TOTOCAT badge"""
    for s in (-1, 1):
        c.poly([(x + s * r * .95, y - r * 1.15), (x + s * r * .95, y - r * .1), (x + s * r * .2, y - r * .7)], col)
    c.ell(x, y, r, r * .86, col)
    for s in (-1, 1):
        c.ell(x + s * r * .42, y - r * .1, r * .14, r * .2, bg)
        for k in (0, 1):
            c.line(x + s * r * .5, y + r * (.24 + k * .16), x + s * r * 1.15, y + r * (.16 + k * .26), r * .07, bg)
    c.poly([(x - r * .12, y + r * .2), (x + r * .12, y + r * .2), (x, y + r * .36)], bg)


def small_cars():
    # TANAKA POUET: small retro car, ribs along the doors, round lamps
    c = cell("SIDE_POUET", 128, 40, W)
    c.rect(0, 11, 128, 12.2, (226, 228, 240))
    for k in range(4):
        c.rect(0, 18 + k * 3.4, 128, 19.2 + k * 3.4, (198, 194, 216))
    c.rect(0, 33, 128, 40, (150, 146, 172))
    c.line(48, 0, 46, 36, 1.2, LINE); c.line(88, 0, 90, 36, 1.2, LINE)
    c.rect(52, 13.4, 60, 15.8, (240, 240, 250)); c.rect(52, 15.8, 60, 16.6, (90, 86, 116))
    c = cell("REAR_POUET", 96, 32, W)
    for k in range(3):
        c.rect(26, 21 + k * 3, 70, 22 + k * 3, (198, 194, 216))
    c.text("POUET", 48, 5, 5, (110, 106, 136), sx=1.3)
    for x in (12, 84):
        c.ell(x, 12, 9, 9, (214, 218, 234)); c.ell(x, 12, 7.6, 7.6, INK); c.ell(x, 12, 6.8, 6.8, RED); c.ell(x, 12, 3, 3, (255, 200, 160))
        c.ell(x, 26, 4.6, 4.6, INK); c.ell(x, 26, 3.8, 3.8, AMBER)
    plate(c, 48, 16, "10-01", w=13, h=6)
    c = cell("FRONT_POUET", 96, 28, W)
    c.rect(28, 7, 68, 20, (214, 218, 234)); c.rect(29.2, 8.2, 66.8, 18.8, (60, 58, 84))
    for k in range(3):
        c.rect(29.2, 10 + k * 3, 66.8, 11 + k * 3, (196, 200, 220))
    for x in (13, 83):
        c.ell(x, 13, 12, 12, (214, 218, 234)); c.ell(x, 13, 10.4, 10.4, (255, 248, 214)); c.ell(x, 13, 6, 6, W)
    c.text("TANAKA", 48, 24, 4, (110, 106, 136), sx=1.3)
    # sticker on the bosozoku wing: an old greeting of the biker gangs
    c = cell("BOSO_TAG", 96, 18, (250, 246, 236))
    c.rect(0, 0, 96, 1.6, (214, 30, 44)); c.rect(0, 16.4, 96, 18, (214, 30, 44)); c.text("夜露死苦", 48, 9, 12, (60, 20, 90), fit=74, bold=.02)


def show_trucks():
    # TOTOCAT DEKOTORA: night sea, moon and cat, framed with neon
    c = cell("BOX_D", 192, 72)
    c.grad(0, 0, 192, 72, (40, 18, 92), (190, 44, 128), bands=6)
    c.ell(142, 28, 21, 21, (255, 226, 140)); cat(c, 142, 30, 11, (60, 24, 96), (255, 226, 140))
    for k in range(9):  # brushed waves
        x, h = 10 + k * 23, 9 + 5 * (k % 3)
        c.ell(x, 72, 16, h + 9, (22, 52, 130)); c.ell(x, 73, 14, h + 5, (40, 120, 196)); c.ell(x + 3, 74, 11, h, (22, 52, 130))
        for q in range(3):
            c.ell(x - 9 + q * 5, 63 - h * .55 + abs(q - 1) * 2, 2.4, 2.4, (240, 246, 255))
    c.text("TOTOCAT", 56, 25, 17, (255, 244, 220), fit=92, bold=.022, outline=(1.8, (120, 16, 80)))
    c.text("一番星", 56, 44, 10, GOLD, fit=50, bold=.014)
    for w, col in ((0, INK), (1.6, PINK), (4, INK), (5, CYAN)):
        c.frame(w, w, 192 - w, 72 - w, 1.2 if col != INK else 1.6, col)
    c = cell("DOOR_D", 96, 96)
    c.grad(0, 0, 96, 96, (60, 24, 110), (170, 40, 120), bands=5)
    c.ell(48, 42, 30, 30, GOLD); c.ell(48, 42, 27.6, 27.6, (40, 16, 78)); cat(c, 48, 45, 17, GOLD, (40, 16, 78))
    c.text("ご意見無用", 48, 82, 10, (255, 244, 220), fit=74, bold=.014)
    c.rect(47.2, 6, 48.8, 14, INK); c.rect(47.2, 70, 48.8, 76, INK)
    for w, col in ((0, INK), (2, CYAN), (4.4, INK), (6, PINK)):
        c.frame(w, w, 96 - w, 96 - w, 1.6, col)
    c = cell("NEON", 128, 10, (30, 26, 50))  # row of marker lamps
    for k in range(16):
        col = (PINK, CYAN, GOLD, (150, 255, 150))[k % 4]
        c.ell(4 + k * 8, 5, 3.6, 4.2, mix(col, INK, .35)); c.ell(4 + k * 8, 5, 2.7, 3.3, col); c.ell(3.4 + k * 8, 3.8, 1.1, 1.2, W)
    # NATSUMI removal truck: tidy, orange; the back is open
    c = cell("BOX_E", 192, 72)
    c.grad(0, 0, 192, 72, (250, 244, 226), (226, 214, 206), bands=3)
    c.poly([(0, 72), (0, 50), (192, 38), (192, 72)], (240, 132, 44)); c.poly([(0, 50), (0, 46), (192, 34), (192, 38)], (46, 128, 120))
    c.text("NATSUMI CARGO", 96, 18, 12, (200, 84, 30), fit=160, bold=.018); c.text("引越センター", 96, 33, 9, (46, 100, 100), fit=84, bold=.01)
    for k in range(25):
        c.rect(k * 8 - .4, 0, k * 8 + .4, 72, INK, .12)
    c = cell("DOOR_E", 96, 96, (26, 22, 38))
    c.frame(0, 0, 96, 96, 4, (240, 132, 44)); c.rect(4, 86, 92, 92, (110, 96, 100))
    for x, y, w, h in ((8, 58, 30, 28), (38, 64, 26, 22), (64, 54, 25, 32), (12, 34, 26, 24), (40, 42, 24, 22), (66, 30, 20, 24)):
        c.rect(x, y, x + w, y + h, (92, 62, 44)); c.rect(x + 1, y + 1, x + w - 1, y + h - 1, (176, 126, 82)); c.rect(x + w * .42, y + 1, x + w * .58, y + h - 1, (214, 176, 120))
    c.rect(4, 4, 92, 14, (18, 14, 28))
    c = cell("CRATE", 48, 48, (196, 142, 92))
    c.frame(0, 0, 48, 48, 1.6, (96, 62, 44)); c.rect(20, 1.6, 28, 46.4, (232, 200, 144)); c.rect(1.6, 1.6, 46.4, 6, (222, 172, 118))
    c.text("NATSUMI", 24, 15, 5.6, (150, 60, 30), fit=34, bold=.014)
    for x in (14, 34):
        c.poly([(x, 24), (x + 6, 31), (x + 2.4, 31), (x + 2.4, 40), (x - 2.4, 40), (x - 2.4, 31), (x - 6, 31)], (150, 60, 30))


def coach_and_tank():
    c = cell("SIDE_COACH", 224, 64)
    c.grad(0, 0, 224, 64, (246, 240, 230), (214, 206, 214), bands=3)
    c.poly([(0, 64), (0, 42), (150, 42), (224, 34), (224, 64)], (226, 78, 60)); c.poly([(0, 42), (0, 38), (150, 38), (224, 30), (224, 34), (150, 42)], (248, 176, 66))
    c.rect(4, 7, 220, 27, INK); c.rect(5, 8, 219, 26, (34, 42, 84))
    for k in range(9):
        x = 6 + k * 23.8
        c.rect(x, 9, x + 22, 25, (70, 78, 122) if k in (2, 6) else (250, 206, 132)); c.rect(x, 9, x + 22, 12, (120, 92, 90) if k in (2, 6) else (214, 150, 92))
        for q in (6, 15):  # heads against the lamps
            c.ell(x + q, 22, 2.6, 3.2, (54, 40, 66)); c.rect(x + q - 4, 23.6, x + q + 4, 25, (54, 40, 66))
    c.text("NATSUMI TOUR", 112, 52, 11, (255, 246, 226), fit=92, bold=.018)
    c.line(196, 28, 196, 64, 1.2, LINE); c.line(214, 28, 214, 64, 1.2, LINE)
    c = cell("REAR_COACH", 96, 96)
    c.grad(0, 0, 96, 96, (246, 240, 230), (222, 214, 218), bands=3)
    c.rect(8, 10, 88, 38, INK); c.grad(9.4, 11.4, 86.6, 36.6, (64, 86, 138), (28, 34, 70), bands=4); c.poly([(24, 36.6), (34, 36.6), (52, 11.4), (42, 11.4)], (134, 170, 214))
    c.rect(0, 46, 96, 68, (226, 78, 60)); c.rect(0, 43, 96, 46, (248, 176, 66))
    c.text("NATSUMI TOUR", 48, 57, 10, (255, 246, 226), fit=84, bold=.016)
    both(c, 96, lambda m: (lens(c, *_xy(m, 4, 22), 80, RED, 3), lens(c, *_xy(m, 4, 22, 81), 88, AMBER)))
    plate(c, 48, 80, "17-70", bg=(36, 112, 82), fg=(240, 246, 236), w=13, h=6)
    for k in range(4):
        c.rect(28, 90 + k * 1.6, 68, 90.8 + k * 1.6, (120, 114, 140))
    c = cell("FRONT_COACH", 96, 72)
    c.rect(0, 0, 96, 72, (236, 230, 226)); c.rect(4, 4, 92, 42, INK); c.grad(5, 12, 91, 41, (64, 86, 138), (28, 34, 70), bands=4)
    c.poly([(20, 41), (34, 41), (52, 12), (38, 12)], (134, 170, 214)); c.rect(47.4, 12, 48.6, 41, INK)
    c.rect(24, 5, 72, 11, (16, 14, 26)); c.text("東京 TOKYO", 48, 8, 4.6, (255, 170, 60), fit=42)
    c.rect(0, 46, 96, 56, (226, 78, 60)); c.rect(0, 44, 96, 46, (248, 176, 66))
    for x in (6, 70):
        c.rect(x, 58, x + 20, 67, INK); c.rect(x + 1, 59, x + 19, 66, (255, 246, 210))
    c = cell("TANK", 128, 40)
    c.grad(0, 0, 128, 40, (232, 236, 246), (150, 154, 180), bands=5)
    c.rect(0, 17, 128, 25, (30, 74, 168)); c.rect(0, 25, 128, 27, (206, 50, 56)); c.text("ANKI", 40, 21, 7, W, bold=.03, sx=1.5); c.text("OIL", 80, 21, 6, W, sx=1.5)
    for x in (2, 42, 84, 124):
        c.rect(x, 0, x + 1.4, 40, (104, 106, 134))
    c = cell("KIKEN", 32, 32, (16, 16, 24))  # the sign every Japanese tanker carries: "danger"
    c.frame(1, 1, 31, 31, 1.4, (255, 206, 60)); c.text("危", 16, 16, 22, (255, 206, 60), bold=.02)


def _xy(m, a, b, y0=72):
    x0, x1 = m(a, b)
    return x0, y0, x1


def workers():
    c = cell("RESCUE_TAG", 96, 22, (255, 200, 40))
    c.rect(0, 18, 96, 22, INK)
    for k in range(-1, 9):
        c.poly([(k * 12, 22), (k * 12 + 6, 22), (k * 12 + 10, 18), (k * 12 + 4, 18)], (255, 200, 40))
    c.text("TANAKA RESCUE", 48, 9.4, 9, (150, 24, 34), fit=86, bold=.018)
    c = cell("CARRIER_TAG", 96, 18, (24, 70, 150))
    c.frame(0, 0, 96, 18, 1.2, (200, 210, 240)); c.text("TOTOCAT CARRIER", 48, 9, 8, (244, 246, 255), fit=86, bold=.016)
    # sweet potato van: little wooden house, warm light, red lanterns
    c = cell("SIDE_SWEET", 96, 64)
    c.rect(0, 0, 96, 64, (222, 224, 232)); c.rect(0, 46, 96, 64, (190, 190, 208)); c.rect(0, 45, 96, 46.2, LINE)
    c.rect(2, 2, 66, 44, (92, 58, 40)); c.rect(4, 8, 64, 28, WARM); c.rect(4, 8, 64, 12, (255, 238, 190))
    for k in range(5):
        c.rect(4 + k * 13, 28, 14.6 + k * 13, 34, (150, 44, 90)); c.ell(9.4 + k * 13, 27, 4.4, 3.2, (150, 52, 92)); c.ell(9.4 + k * 13, 26.4, 2, 1.4, (255, 206, 84))
    c.rect(2, 34, 66, 44, (160, 104, 62)); c.text("TANAKA いも", 34, 39, 6.6, (255, 240, 206), fit=56, bold=.012)
    for k in range(4):
        c.rect(6 + k * 15.4, 2, 18.6 + k * 15.4, 11, (206, 40, 50)); c.text("石焼いも"[k], 12.3 + k * 15.4, 6.6, 7, (255, 244, 220), bold=.02)
    c.line(70, 0, 70, 60, 1.2, LINE); c.rect(74, 30, 81, 32.4, (60, 58, 80))
    c = cell("REAR_SWEET", 64, 64)
    c.rect(0, 0, 64, 64, (222, 224, 232)); c.rect(3, 3, 61, 38, (92, 58, 40)); c.rect(5, 12, 59, 30, WARM); c.rect(5, 12, 59, 16, (255, 238, 190))
    c.ell(32, 25, 6, 7, (246, 206, 170)); c.rect(24, 27, 40, 31, (40, 74, 140)); c.rect(25, 17, 39, 20.4, W); c.rect(24, 19.6, 40, 21, (40, 74, 140))  # the seller
    c.rect(3, 3, 61, 12, (206, 40, 50)); c.text("石焼いも", 32, 7.6, 7, (255, 244, 220), fit=48, bold=.02)
    c.rect(3, 30, 61, 38, (160, 104, 62)); c.text("¥300", 32, 34, 5.6, (255, 240, 206))
    both(c, 64, lambda m: (lens(c, *_xy(m, 3, 13, 42), 52, RED), lens(c, *_xy(m, 3, 13, 52), 58, AMBER)))
    plate(c, 32, 50, "18-60", bg=(250, 214, 60), fg=INK, w=11, h=5)


def city_taxi():
    c = cell("TAXI_BAND", 128, 14, (250, 244, 222))  # along the doors
    c.rect(0, 0, 128, 1.6, (22, 74, 58)); c.rect(0, 12.4, 128, 14, (22, 74, 58))
    c.text("TOTOCAT", 34, 7, 7.4, (20, 84, 62), fit=46, bold=.03); c.text("無線タクシー", 94, 7, 8, (20, 84, 62), fit=54, bold=.02)
    c = cell("TAXI_REAR", 64, 12, (250, 244, 222))  # under the rear window
    c.frame(0, 0, 64, 12, 1, INK); c.text("東京 TAXI", 32, 6, 7.4, (20, 84, 62), fit=56, bold=.03)


def country(atlas, page):
    """crop sprayer and timber truck. The atlas is full: their pictures go with the player's cars, in cars2.png (paint.paint_all)"""
    for k in ("HAZARD", "TAIL_TRUCK", "WHEEL_TRUCK", "FRONT"):
        page[k] = atlas[k]
    c = cell("FARM_TAG", 72, 24, (238, 234, 220))
    c.rect(0, 0, 72, 2, INK); c.rect(0, 19.5, 72, 24, (236, 150, 40)); c.rect(0, 18.4, 72, 19.5, INK)
    c.text("TANAKA AGRI", 36, 10.2, 9, (36, 84, 52), fit=62, bold=.014)
    c = cell("SLOW", 28, 26, INK)  # the reflecting triangle of slow vehicles
    c.rect(0, 0, 28, 26, (238, 234, 220)); c.poly([(14, 1), (27.4, 25), (.6, 25)], (186, 24, 36)); c.poly([(14, 8), (21.4, 21.4), (6.6, 21.4)], (255, 150, 44))
    c = cell("WHEEL_FARM", 48, 48, (30, 28, 46))  # tall thin tyre with lugs, yellow rim
    c.ell(24, 24, 24, 24, (26, 24, 38))
    for k in range(16):
        a = 2 * math.pi * k / 16
        c.line(24 + 17 * math.cos(a), 24 + 17 * math.sin(a), 24 + 24 * math.cos(a + .16), 24 + 24 * math.sin(a + .16), 2.6, (76, 72, 98))
    c.ell(24, 24, 16.6, 16.6, INK); c.ell(24, 24, 15.4, 15.4, (246, 190, 52)); c.ell(24, 24, 12, 12, (206, 138, 34))
    for k in range(6):
        a = 2 * math.pi * k / 6
        c.ell(24 + 8 * math.cos(a), 24 + 8 * math.sin(a), 2.1, 2.1, (52, 40, 44))
    c.ell(24, 24, 4.6, 4.6, (246, 190, 52)); c.ell(24, 24, 2.2, 2.2, (92, 62, 40))
    c = cell("BARK", 64, 24)  # cedar: long brushed strips, both ends match
    c.grad(0, 0, 64, 24, (226, 158, 108), (164, 102, 78), bands=4)
    r = __import__("random").Random(7)
    for k in range(15):
        x, y, l = r.random() * 64, r.random() * 24, 10 + r.random() * 22
        for q in (-64, 0, 64):
            c.line(x + q, y, x + q + l, y + r.uniform(-.2, .2), 1.5, (104, 60, 56) if k % 3 else (250, 198, 142), .85, .4)
    c = cell("LOG_END", 32, 32, (92, 54, 50))
    for rad, col in ((16, (92, 54, 50)), (14, (246, 208, 150)), (11, (206, 150, 96)), (9.8, (246, 208, 150)), (6.8, (206, 150, 96)), (5.6, (240, 196, 138)), (2.4, (190, 128, 82))):
        c.ell(16, 16, rad, rad, col)
    c.line(16, 16, 27, 11, 1, (150, 96, 66)); c.line(16, 16, 9, 26, 1, (150, 96, 66))
    c = cell("LOGS_TAG", 72, 12, (24, 70, 58))
    c.text("NATSUMI 林業", 36, 6, 8, (250, 240, 214), fit=64, bold=.02)


def paint_specials():
    __import__("paint_itasha").paint(rear=True)
    small_cars(); show_trucks(); coach_and_tank(); workers(); city_taxi()
