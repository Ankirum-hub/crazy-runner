"""Pictures of the cars the player can buy: src/gen/cars.png (1024x1024), called by paint.py.

Positions are in metres, as in player_cars.py: a = left to right in the picture, b = up. Sides show the rear on the
left. REAR_, NOSE_ and CHIN_ pictures are cut out: the painted body shows between lamps, badges and seams.
Parodies: every badge, maker and plate is invented."""
import math
import paint, driver
from paint import INK, mix

W, K, RED, AMBER, LENS = (255, 255, 255), (20, 20, 34), (226, 34, 44), (255, 160, 50), (232, 238, 246)
SEAM, SOFT = (84, 80, 116), (200, 198, 222)
# side picture: rear z, front z, bottom y, top y
SIDE = dict(H33=(-2.32, 2.24, .20, .97), H32=(-2.26, 2.18, .20, .97), MINIMO=(-1.78, 1.72, .30, 1.10), R12=(-2.24, 2.18, .20, .99), P520=(-1.86, 1.78, .22, .98),
            BITE=(-1.72, 1.72, .18, .93), MATATA=(-1.96, 1.94, .18, .92))
# rear, nose and chin pictures: half width, bottom y, top y
REAR = dict(H33=(.77, .55, .91), H32=(.76, .54, .90), MINIMO=(.71, .42, .92), R12=(.76, .55, .91), P520=(.755, .60, .92), BITE=(.66, .42, .78), MATATA=(.70, .44, .78))
NOSE = dict(H33=(.77, .545, .725), H32=(.76, .57, .73), MINIMO=(.70, .72, 1.00), R12=(.76, .56, .78), P520=(.72, .55, .75), BITE=(.68, .42, .60), MATATA=(.66, .36, .54))
CHIN = dict(H33=(.80, .17, .545), H32=(.78, .20, .56), MINIMO=(.72, .36, .66), R12=(.79, .19, .53), P520=(.75, .23, .42))


class Flat:
    def __init__(self, name, r, w, bg=None, h=None):
        self.a0, self.a1, self.b0, self.b1 = r
        self.k = w / (r[1] - r[0])
        h = h or int(round((r[3] - r[2]) * self.k))
        self.ky = h / (r[3] - r[2])
        self.c = paint.cell(name, w, h, bg or INK, 1.0 if bg else 0.0)

    def x(self, a):
        return (a - self.a0) * self.k

    def y(self, b):
        return (self.b1 - b) * self.ky

    def rect(self, a0, a1, b0, b1, col, a=1.0):
        self.c.rect(self.x(a0), self.y(b1), self.x(a1), self.y(b0), col, a)

    def both(self, a0, a1, b0, b1, col, a=1.0):
        self.rect(a0, a1, b0, b1, col, a); self.rect(-a1, -a0, b0, b1, col, a)

    def line(self, a0, b0, a1, b1, px, col, a=1.0):
        self.c.line(self.x(a0), self.y(b0), self.x(a1), self.y(b1), px, col, a)

    def poly(self, pts, col, mirror=False, a=1.0):
        self.c.poly([(self.x(p), self.y(q)) for p, q in pts], col, a)
        if mirror:
            self.c.poly([(self.x(-p), self.y(q)) for p, q in pts], col, a)

    def ell(self, a, b, ra, rb, col, al=1.0):
        self.c.ell(self.x(a), self.y(b), ra * self.k, rb * self.ky, col, al)

    def text(self, s, a, b, h, col, fit=None, align=.5, bold=.014, sx=1.0):
        self.c.text(s, self.x(a), self.y(b), h * self.ky, col, align, bold, sx, fit=fit and fit * self.k)

    def tag(self, a, b, w, h, *parts):
        """a badge on its own dark plate: letters cut out one by one would be ragged. parts: (text, place, colour)"""
        self.rect(a - w / 2, a + w / 2, b - h / 2, b + h / 2, (26, 26, 38))
        for s, x, col in parts:
            self.text(s, a + x, b, h * .62, col, fit=w * .9 / len(parts), sx=1.15, bold=.02)

    def lamp(self, a0, a1, b0, b1, col):
        """a lens in a black frame, brighter at the top"""
        p = 1.2 / self.k
        self.rect(a0, a1, b0, b1, INK); self.rect(a0 + p, a1 - p, b0 + p, b1 - p, col)
        self.rect(a0 + p, a1 - p, b1 - (b1 - b0) * .34, b1 - p, mix(col, W, .42))

    def plate(self, a, b, s, w=.17, h=.085, bg=(246, 246, 236), fg=(30, 96, 74)):
        p = 1.1 / self.k
        self.rect(a - w - p, a + w + p, b - h - p, b + h + p, INK); self.rect(a - w, a + w, b - h, b + h, bg)
        self.text(s, a, b, h * 1.25, fg, fit=w * 1.7)

    def round_lamp(self, a, b, r):
        for q, col in ((1.16, (120, 122, 146)), (1.05, INK), (1, (196, 20, 34)), (.74, (255, 62, 48)), (.4, (255, 190, 130))):
            self.ell(a, b, r * q, r * q, col)
        self.ell(a - r * .3, b + r * .4, r * .22, r * .16, W)


def side(key, belt, crease, doors, handles, flap=None):
    """Darkening only, because the paint chosen by the player is multiplied in."""
    f = Flat("SIDE_" + key, SIDE[key], 256, W, 64)
    a0, a1, b0, b1 = SIDE[key]
    f.rect(a0, a1, b0, crease, (222, 220, 238)); f.rect(a0, a1, crease, crease + .02, SOFT)
    f.line(a0, crease - .005, a1, crease - .005, 1.2, SEAM)
    for x in doors:
        f.line(x, b1, x - .02, .34, 1.6, SEAM)
    f.line(doors[0] - .02, .34, doors[-1] - .02, .34, 1.3, SEAM)
    for x in handles:
        f.rect(x, x + .19, belt - .10, belt - .04, K); f.rect(x, x + .19, belt - .055, belt - .04, W)
    if flap:
        f.c.frame(f.x(flap), f.y(belt - .05), f.x(flap + .17), f.y(belt - .21), 1.2, SEAM)
    return f


def flat(kind, key, w=192):
    t = {"REAR": REAR, "NOSE": NOSE, "CHIN": CHIN}[kind][key]
    return Flat(kind + "_" + key, (-t[0], t[0], t[1], t[2]), w)


def badge(name, w, h, bg, parts):
    c = paint.cell(name, w, h, bg or INK, 1.0 if bg else 0.0)
    for s, x, size, col in parts:
        c.text(s, x, h / 2, size, col, bold=.02)
    return c


def plates():  # rear plates that sit on a bumper
    for n, s, bg, fg in (("PLATE_H32", "32-90", (246, 246, 236), (30, 96, 74)), ("PLATE_H33", "33-95", (246, 246, 236), (30, 96, 74)), ("PLATE_P520", "520 PA 75", (28, 28, 36), (240, 240, 244))):
        c = paint.cell(n, 56, 24, INK); c.rect(1.4, 1.4, 54.6, 22.6, bg); c.text(s, 28, 12, 12, fg, fit=48, bold=.014)


def horizon31():
    c = paint.cell("SIDE_COUPE", 256, 64, W)  # left = rear, top = belt line
    L = SEAM
    c.rect(0, 0, 256, 5, W); c.rect(0, 25, 256, 27, (196, 194, 220)); c.rect(0, 27, 256, 28.2, L)
    c.line(96, 0, 94, 36, 1.6, L); c.line(171, 0, 172, 36, 1.6, L)
    c.rect(0, 36, 256, 64, (26, 26, 34)); c.rect(0, 35, 256, 38.6, (10, 10, 18)); c.rect(0, 38.6, 256, 39.8, (96, 96, 112))  # always black, whatever the paint
    c.line(94, 40, 94, 55, 1.4, (8, 8, 14)); c.line(172, 40, 172, 55, 1.4, (8, 8, 14)); c.rect(94, 55, 172, 56.2, (8, 8, 14))
    c.rect(100, 11, 114, 17, K); c.rect(100, 11, 114, 12.6, (240, 240, 250))
    c.frame(24, 8, 36, 20, 1.2, L)

    def lamp(c, x, y, r):
        c.ell(x, y, r + 1.8, r + 1.8, (120, 122, 146)); c.ell(x, y, r + .6, r + .6, INK); c.ell(x, y, r, r, (196, 20, 34))
        c.ell(x, y, r * .74, r * .74, (255, 62, 48)); c.ell(x, y, r * .4, r * .4, (255, 190, 130)); c.ell(x - r * .3, y - r * .4, r * .22, r * .16, W)
    c = paint.cell("REAR_COUPE", 192, 48, (22, 22, 38))
    c.rect(0, 0, 192, 2, (96, 96, 130)); c.rect(0, 35, 192, 48, (28, 28, 38)); c.rect(0, 35, 192, 36, INK)
    for k in range(6):  # louvres on each side of the plate
        c.rect(56, 7 + k * 4.4, 136, 8.4 + k * 4.4, (62, 62, 92))
    c.rect(52, 0, 53.4, 35, INK); c.rect(138.6, 0, 140, 35, INK)
    for x in (15, 38, 154, 177):
        lamp(c, x, 17.5, 12)
    for x0, d in ((3, 1), (143, -1)):  # indicator, reversing lamp, reflector
        parts = [((255, 160, 50), 20), ((190, 190, 206), 11), ((210, 30, 40), 14)]
        x = x0
        for col, w in parts if d > 0 else parts[::-1]:
            c.rect(x, 38, x + w, 45, INK); c.rect(x + .8, 38.8, x + w - .8, 44.2, col); c.rect(x + .8, 38.8, x + w - .8, 40.6, mix(col, W, .4)); x += w + .4
    c.rect(70, 5, 78, 27, INK); c.rect(114, 5, 122, 27, INK)
    c.rect(78, 6, 114, 26, INK); c.rect(79, 7, 113, 25, (246, 246, 236)); c.text("31-86", 96, 17.5, 9, (30, 96, 74), fit=30); c.rect(88, 9, 104, 11, (30, 96, 74), .8)
    c.text("HORIZON", 96, 41.6, 6.4, (214, 218, 234), sx=1.5, fit=62)
    c = paint.cell("SPOILER", 192, 16, W)
    c.rect(0, 12, 192, 16, (150, 146, 178)); c.rect(0, 11, 192, 12, (110, 106, 140))
    badge("BADGE", 48, 16, None, (("GT", 14, 11, (226, 230, 244)), ("31", 35, 11, (240, 52, 56))))
    paint.nose_coupe()


def horizon32():
    f = side("H32", .92, .60, (-.62, .78), (-.55,), -1.66)
    f.rect(-1.0, 1.0, .20, .29, (150, 148, 176)); f.rect(-1.0, 1.0, .285, .30, SEAM)
    f = flat("REAR", "H32")
    for x in (-.63, -.41, .41, .63):
        f.round_lamp(x, .745, .092)
    f.rect(-.30, .30, .675, .76, (30, 30, 44)); f.text("HORIZON", 0, .717, .05, (132, 134, 156), fit=.5, sx=1.5)
    f.line(-.76, .605, .76, .605, 1.3, INK); f.tag(-.60, .868, .22, .062, ("ANKI", 0, LENS)); f.tag(.58, .868, .24, .062, ("GT", -.055, LENS), ("32", .055, (255, 70, 70)))
    f = flat("NOSE", "H32")
    for s in (-1, 1):
        f.poly([(s * .30, .575), (s * .76, .59), (s * .76, .725), (s * .30, .715)], INK)
        f.poly([(s * .31, .585), (s * .60, .595), (s * .60, .715), (s * .31, .705)], LENS); f.poly([(s * .61, .597), (s * .76, .602), (s * .76, .718), (s * .61, .716)], AMBER)
        for q in range(5):
            f.rect(s * (.34 + q * .055) - .003, s * (.34 + q * .055) + .003, .59, .705, (164, 176, 204))
        f.ell(s * .45, .65, .05, .05, (120, 130, 160)); f.ell(s * .45, .65, .040, .040, (255, 248, 214))
    f.rect(-.29, .29, .585, .705, (26, 26, 40))
    for q in range(3):
        f.rect(-.29, .29, .605 + q * .034, .617 + q * .034, (92, 92, 116))
    f = flat("CHIN", "H32")
    f.poly([(-.36, .30), (.36, .30), (.40, .46), (-.40, .46)], INK); f.rect(-.34, .34, .32, .33, (62, 62, 88)); f.rect(-.36, .36, .37, .38, (62, 62, 88))
    f.both(.50, .72, .36, .44, INK); f.both(.52, .70, .395, .402, (92, 92, 116)); f.both(.46, .74, .225, .27, INK)
    f.plate(0, .44, "32-90", .15, .07)


def horizon33():  # 500L: dark stripe with bars, wide smoked lamps, a bumper full of openings
    f = side("H33", .93, .58, (-.58, .86), (-.50,))
    f.rect(-1.0, 1.0, .20, .30, (150, 148, 176)); f.rect(-1.0, 1.0, .295, .31, SEAM)
    f.poly([(-1.30, .765), (1.55, .80), (1.55, .815), (-1.30, .845)], (40, 38, 58))
    for q in range(4):
        f.rect(-1.40 - q * .085, -1.35 - q * .085, .765, .845, (40, 38, 58))
    c = paint.cell("LOGO_H33", 48, 14, (26, 26, 38)); c.text("500L", 24, 7, 11, (255, 206, 60), fit=42, bold=.03, sx=1.2)
    f = flat("REAR", "H33")
    for s in (-1, 1):
        f.rect(*sorted((s * .29, s * .765)), .575, .63, INK); f.rect(*sorted((s * .30, s * .755)), .585, .622, (206, 210, 226)); f.rect(*sorted((s * .30, s * .755)), .605, .622, W)
    for x in (-.63, -.42, .42, .63):
        f.round_lamp(x, .745, .098)
    f.tag(-.13, .845, .22, .062, ("ANKI", 0, LENS)); f.tag(.15, .845, .26, .062, ("500", -.05, LENS), ("L", .09, (255, 70, 70)))
    f.text("HORIZON", 0, .70, .05, (70, 60, 40), fit=.46, sx=1.5)
    f = flat("NOSE", "H33")
    for s in (-1, 1):
        f.poly([(s * .33, .555), (s * .77, .575), (s * .77, .70), (s * .60, .715), (s * .30, .69)], INK)
        f.poly([(s * .345, .567), (s * .765, .587), (s * .765, .69), (s * .60, .703), (s * .32, .68)], (74, 88, 128))
        f.poly([(s * .345, .64), (s * .765, .655), (s * .765, .69), (s * .60, .703), (s * .32, .68)], (150, 168, 208))
        for x in (.44, .60):
            f.ell(s * x, .632, .052, .052, INK); f.ell(s * x, .632, .042, .042, (255, 248, 214))
    f.poly([(-.285, .57), (.285, .57), (.255, .685), (-.255, .685)], INK); f.rect(-.25, .25, .615, .622, (74, 74, 100)); f.tag(0, .645, .15, .05, ("500", 0, (255, 70, 70)))
    f = flat("CHIN", "H33")
    f.poly([(-.36, .29), (.36, .29), (.38, .475), (-.38, .475)], INK)
    for q in range(4):
        f.rect(-.33, .33, .305 + q * .035, .318 + q * .035, (112, 116, 140))
    f.both(.42, .54, .465, .505, INK); f.both(.62, .77, .33, .455, INK)
    for s in (-1, 1):
        f.ell(s * .50, .385, .058, .058, INK); f.ell(s * .50, .385, .046, .046, AMBER); f.ell(s * .485, .40, .016, .014, W)
    f.both(.06, .34, .20, .245, INK); f.both(.42, .72, .20, .24, INK); f.line(-.80, .272, .80, .272, 1.3, INK)
    f.plate(0, .455, "33-95", .15, .07)


def minimo():
    a0, a1, b0, b1 = SIDE["MINIMO"]
    f = Flat("SIDE_MINIMO", (a0, .36, .60, .96), 160, W, 32)  # drop side of the bed
    f.rect(a0, .36, .60, .64, SOFT); f.line(a0, .91, .36, .91, 1.2, SEAM); f.line(a0, .70, .36, .70, 1.2, SOFT)
    for q in range(5):
        x = a0 + .1 + q * .48
        f.rect(x, x + .05, .60, .72, SEAM)
    f = Flat("CAB_MINIMO", (.40, 1.72, .30, 1.10), 96, W, 64)
    f.rect(.40, 1.72, .30, .62, (222, 220, 238)); f.line(.40, .62, 1.72, .62, 1.2, SEAM)
    f.line(.50, 1.10, .50, .52, 1.5, SEAM); f.line(1.42, 1.10, 1.42, .72, 1.5, SEAM); f.line(.50, .52, 1.0, .52, 1.4, SEAM)
    f.rect(.56, .66, .80, .92, K); f.rect(.59, .63, .83, .85, (120, 120, 150))
    f = flat("REAR", "MINIMO")  # the tailgate, then the lamps hanging under it
    f.line(-.71, .905, .71, .905, 1.2, SEAM); f.line(-.71, .635, .71, .635, 1.4, SEAM)
    f.text("TANAKA", 0, .78, .13, (60, 60, 84), fit=.62, sx=1.25)
    f.both(.60, .66, .84, .88, SEAM)
    for s in (-1, 1):
        q = sorted((s * .42, s * .69)); f.rect(q[0], q[1], .44, .575, INK)
        for x0, x1, col in ((.43, .51, (240, 240, 244)), (.515, .595, AMBER), (.60, .68, (240, 40, 44))):
            q = sorted((s * x0, s * x1)); f.lamp(q[0], q[1], .45, .565, col)
    f.plate(0, .51, "軽 660", .16, .066, (250, 214, 40), (30, 30, 40))
    f = flat("NOSE", "MINIMO")
    for s in (-1, 1):
        f.poly([(s * .40, .73), (s * .70, .75), (s * .68, .98), (s * .46, .95)], INK)
        f.poly([(s * .425, .75), (s * .58, .76), (s * .57, .955), (s * .475, .935)], LENS); f.poly([(s * .59, .762), (s * .685, .77), (s * .668, .965), (s * .58, .957)], AMBER)
        f.ell(s * .515, .845, .055, .055, (120, 130, 160)); f.ell(s * .515, .845, .044, .044, (255, 248, 214))
    f.ell(0, .90, .055, .055, (120, 122, 146)); f.text("T", 0, .90, .07, (40, 40, 60))
    f = flat("CHIN", "MINIMO", 160)
    f.rect(-.42, .42, .42, .58, INK)
    for q in range(3):
        f.rect(-.40, .40, .445 + q * .045, .457 + q * .045, (96, 96, 116))
    f.plate(0, .50, "軽 660", .16, .07, (250, 214, 40), (30, 30, 40))
    c = paint.cell("CRATE", 64, 32, (176, 124, 78))
    for q in range(3):
        c.rect(0, 9.6 + q * 11, 64, 11 + q * 11, (92, 58, 44)); c.rect(0, q * 11, 64, 1.6 + q * 11, (210, 160, 106))
    c.rect(4, 0, 9, 32, (146, 98, 62)); c.rect(55, 0, 60, 32, (146, 98, 62)); c.text("野菜", 32, 16, 13, (178, 40, 40))
    c = paint.cell("CABBACK", 96, 48, W, 0)  # rear window behind its bars
    c.rect(6, 6, 90, 42, INK); c.grad(8, 8, 88, 40, (64, 86, 138), (22, 28, 60), bands=4)
    for x in (30, 66):
        c.ell(x, 31, 8, 8, (16, 16, 38)); c.rect(x - 11, 34, x + 11, 40, (16, 16, 38))
    for q in range(4):
        c.rect(6, 12 + q * 7.5, 90, 13.6 + q * 7.5, (200, 202, 220))


def rene12():
    f = side("R12", .94, .60, (-.86, -.06, .96), (-.78, .04))
    f.rect(-2.24, 2.18, .56, .60, (110, 106, 140)); f.rect(-.98, 1.0, .20, .30, (170, 168, 196)); f.line(-.98, .305, 1.0, .305, 1.3, SEAM)
    f = flat("REAR", "R12")  # one long smoked band
    f.rect(-.75, .75, .575, .765, INK); f.rect(-.74, .74, .585, .755, (44, 16, 34))
    f.both(.47, .73, .675, .745, (240, 36, 48)); f.both(.235, .46, .675, .745, (206, 26, 42)); f.both(.47, .73, .72, .745, (255, 130, 112))
    f.both(.61, .73, .595, .665, (124, 22, 40)); f.both(.48, .60, .595, .665, (178, 92, 40))
    f.plate(0, .67, "12 LF 90", .205, .062, (28, 28, 36), (240, 240, 244))
    f.line(-.76, .80, .76, .80, 1.2, INK)
    f.tag(-.58, .856, .28, .078, ("RENÉ", 0, LENS)); f.tag(.52, .856, .40, .078, ("12 TURBO", 0, LENS))
    f = flat("NOSE", "R12")
    f.rect(-.76, .76, .565, .775, INK)
    for s in (-1, 1):
        q = sorted((s * .33, s * .75)); f.rect(q[0], q[1], .58, .76, LENS)
        for n in range(8):
            f.rect(s * (.36 + n * .05) - .003, s * (.36 + n * .05) + .003, .58, .76, (164, 176, 204))
        f.ell(s * .44, .67, .062, .062, (120, 130, 160)); f.ell(s * .44, .67, .05, .05, (255, 248, 214)); q = sorted((s * .67, s * .75)); f.rect(q[0], q[1], .58, .76, (250, 214, 170))
    for n in range(3):
        f.rect(-.31, .31, .59 + n * .03, .60 + n * .03, (74, 74, 104))
    f.text("RENÉ", 0, .725, .055, LENS, sx=1.2)
    f = flat("CHIN", "R12")
    f.rect(-.62, .62, .265, .425, INK); f.both(.40, .54, .30, .38, (120, 90, 20)); f.both(.41, .53, .31, .37, (255, 206, 30)); f.both(.41, .53, .345, .37, (255, 238, 130))
    f.both(.48, .72, .205, .238, INK); f.line(-.79, .46, .79, .46, 1.3, INK); f.plate(0, .40, "12 LF 90", .21, .058)


def paulo520():
    f = side("P520", .92, .57, (-.42, .70), (-.34,), -1.5)
    f = flat("REAR", "P520")
    f.rect(-.52, .52, .605, .765, (34, 34, 48))
    for q in range(5):
        f.rect(-.52, .52, .622 + q * .029, .630 + q * .029, (92, 92, 118))
    f.rect(-.44, -.13, .665, .735, (34, 34, 48)); f.text("PAULO", -.285, .70, .056, LENS, fit=.28, sx=1.2)
    f.rect(.14, .47, .665, .735, (34, 34, 48)); f.text("520", .215, .70, .056, LENS); f.text("GTX", .37, .70, .056, (250, 50, 56))
    for s in (-1, 1):
        q = lambda a, b: sorted((s * a, s * b))
        f.rect(*q(.525, .75), .603, .772, INK); f.lamp(*q(.64, .745), .61, .765, AMBER); f.lamp(*q(.53, .635), .69, .765, (240, 40, 44)); f.lamp(*q(.53, .635), .61, .685, (240, 240, 244))
    f.line(-.755, .80, .755, .80, 1.2, INK)
    f = flat("NOSE", "P520")
    f.rect(-.44, .44, .565, .735, INK)
    for s in (-1, 1):
        f.poly([(s * .36, .56), (s * .72, .56), (s * .72, .745), (s * .43, .74)], INK)
        f.poly([(s * .385, .572), (s * .62, .572), (s * .62, .732), (s * .445, .728)], LENS); f.poly([(s * .63, .572), (s * .72, .572), (s * .72, .732), (s * .63, .732)], AMBER)
        for n in range(4):
            f.rect(s * (.45 + n * .045) - .003, s * (.45 + n * .045) + .003, .575, .725, (164, 176, 204))
        f.ell(s * .52, .65, .052, .052, (120, 130, 160)); f.ell(s * .52, .65, .042, .042, (255, 248, 214))
    for n in range(3):  # slats across the grille
        f.rect(-.35, .35, .592 + n * .05, .615 + n * .05, (112, 114, 138))
    f.rect(-.10, .10, .60, .70, INK); f.text("P", 0, .65, .075, LENS)
    f = flat("CHIN", "P520")
    f.both(.52, .70, .27, .38, INK); f.both(.535, .685, .282, .368, LENS); f.both(.535, .685, .282, .315, (190, 200, 216)); f.rect(-.42, .42, .25, .33, INK)
    f.plate(0, .345, "520 PA 75", .22, .055, (246, 246, 236), (30, 30, 40))
    badge("TAG_P520", 64, 32, (44, 44, 58), (("GTX", 32, 15, (250, 50, 56)),)).frame(1, 1, 63, 31, 1.6, (150, 152, 170))


def bite():
    f = side("BITE", .80, .50, (-.40, .56), (-.32,))
    f.poly([(-.62, .80), (-.50, .80), (-.56, .36), (-.64, .36)], SOFT); f.poly([(-.585, .76), (-.52, .76), (-.565, .42), (-.60, .42)], INK)  # air for the engine
    f = flat("REAR", "BITE", 176)
    for s in (-1, 1):
        f.ell(s * .47, .665, .165, .092, INK); f.ell(s * .47, .665, .150, .078, (226, 30, 42)); f.ell(s * .41, .665, .068, .05, (255, 176, 120)); f.ell(s * .52, .665, .075, .052, (255, 74, 60)); f.ell(s * .50, .70, .05, .015, W)
        for n in range(2):
            f.both(.27, .60, .455 + n * .05, .485 + n * .05, INK)
    f.plate(0, .545, "軽 656", .17, .075, (250, 214, 40), (30, 30, 40)); f.line(-.30, .755, .30, .755, 1.2, SEAM)
    f.tag(0, .685, .32, .066, ("TANAKA", 0, LENS))
    f = flat("NOSE", "BITE", 160)
    for s in (-1, 1):
        f.poly([(s * .24, .50), (s * .32, .455), (s * .68, .46), (s * .68, .592), (s * .50, .582)], INK)
        f.poly([(s * .275, .50), (s * .33, .468), (s * .54, .47), (s * .54, .568), (s * .49, .566)], LENS); f.poly([(s * .555, .472), (s * .68, .474), (s * .68, .578), (s * .555, .57)], AMBER)
        f.ell(s * .44, .515, .040, .040, (120, 130, 160)); f.ell(s * .44, .515, .032, .032, (255, 248, 214))
    f.ell(0, .52, .038, .034, (120, 122, 146)); f.text("T", 0, .52, .044, (40, 40, 60))
    f = Flat("CHIN_BITE", (-.62, .62, .20, .40), 160)
    f.both(.20, .55, .315, .345, INK); f.both(.20, .53, .255, .285, INK); f.plate(0, .30, "軽 656", .155, .07, (250, 214, 40), (30, 30, 40))


def matata():
    f = side("MATATA", .82, .50, (-.44, .62), ())
    f.rect(-.36, -.20, .68, .74, INK); f.rect(-.345, -.215, .69, .73, (240, 240, 250)); f.line(-1.96, .495, 1.94, .495, 1.6, (240, 200, 206))
    f.rect(-.9, .92, .18, .25, (90, 88, 112))
    f = flat("REAR", "MATATA")
    for s in (-1, 1):  # smoked ovals: round lamp inside, indicator outside
        f.ell(s * .49, .635, .20, .092, INK); f.ell(s * .49, .635, .188, .080, (112, 14, 34))
        f.ell(s * .40, .635, .074, .068, (240, 36, 46)); f.ell(s * .40, .635, .044, .042, (232, 226, 232)); f.ell(s * .575, .635, .062, .056, (255, 140, 44)); f.ell(s * .54, .69, .08, .012, (255, 200, 200))
    f.plate(0, .605, "57-05", .17, .072); f.tag(0, .728, .36, .066, ("NATSUMI", 0, LENS))
    f.rect(-.10, .02, .445, .485, INK); f.rect(-.09, .01, .45, .48, (200, 24, 38))
    f = flat("NOSE", "MATATA", 160)  # indicators beside a smiling mouth
    for s in (-1, 1):
        f.poly([(s * .34, .455), (s * .62, .47), (s * .62, .525), (s * .36, .515)], INK); f.poly([(s * .355, .463), (s * .52, .472), (s * .52, .515), (s * .37, .507)], LENS); f.poly([(s * .53, .472), (s * .615, .477), (s * .615, .518), (s * .53, .515)], AMBER)
    f = Flat("CHIN_MATATA", (-.62, .62, .20, .40), 160)
    f.ell(0, .30, .36, .072, INK); f.rect(-.30, .30, .296, .304, (84, 84, 110)); f.plate(0, .355, "57-05", .16, .042)
    c = paint.cell("SCREEN", 96, 48, (150, 184, 224), 0)  # windscreen seen from inside: only its reflections
    for x, w in ((20, 7), (34, 3), (70, 4)):
        c.poly([(x, 48), (x + w, 48), (x + w + 18, 0), (x + 18, 0)], (150, 184, 224))
    c = paint.cell("SEAT", 32, 48, (46, 44, 62))
    for q in range(4):
        c.rect(6, 14 + q * 8, 26, 15.4 + q * 8, (24, 22, 36))
    c.rect(0, 0, 32, 2, (92, 90, 116))


def wheel(name, rim, draw, back=(52, 50, 78)):
    c = paint.cell(name, 64, 64, (30, 28, 46))
    c.ell(32, 32, 23.5, 23.5, INK); c.ell(32, 32, 22, 22, rim); c.ell(32, 32, 18.8, 18.8, back)
    draw(c, rim)
    c.ell(32, 32, 5, 5, (90, 90, 120)); c.ell(32, 32, 3.4, 3.4, W)


def wheels():
    turn = lambda n, k, r, off=0: (32 + r * math.cos(2 * math.pi * k / n + off), 32 + r * math.sin(2 * math.pi * k / n + off))

    def mesh(c, rim):  # crossed wires
        for q in range(16):
            b = 2 * math.pi * q / 16
            for d in (-.62, .62):
                c.line(32 + 5 * math.cos(b), 32 + 5 * math.sin(b), 32 + 19 * math.cos(b + d), 32 + 19 * math.sin(b + d), 1.35, rim)

    def five(c, rim):
        for k in range(5):
            c.line(32, 32, *turn(5, k, 20), 9, rim, 1, 6.5); c.line(*turn(5, k, 7), *turn(5, k, 19), 1.6, mix(rim, INK, .45))
        c.ell(32, 32, 8.5, 8.5, rim)
        for k in range(5):
            c.ell(*turn(5, k, 6.2, .628), 1.1, 1.1, INK)

    def disc(n, r, hole, size):  # a disc with holes
        def f(c, rim):
            c.ell(32, 32, 19, 19, rim); c.ell(32, 32, 19, 19, mix(rim, (120, 120, 150), .22)); c.ell(31.4, 31.4, 17, 17, rim)
            for k in range(n):
                a = 2 * math.pi * k / n
                c.ell(*turn(n, k, r), size[0], size[1], hole, 1, a)
            c.ell(32, 32, 6.6, 6.6, mix(rim, INK, .3))
        return f

    def turbine(c, rim):  # five broad blades
        c.ell(32, 32, 19, 19, rim)
        for k in range(5):
            c.poly([turn(5, k, 9, .3), turn(5, k, 17.5, .10), turn(5, k, 17.5, .40), turn(5, k, 9.5, .42)], (52, 50, 78))
            c.ell(*turn(5, k, 7.6, .9), 1.1, 1.1, INK)

    def seven(c, rim):
        for k in range(7):
            c.line(32, 32, *turn(7, k, 20), 5, rim, 1, 5.4)
        c.ell(32, 32, 8, 8, rim)
    wheel("WHEEL_SPORT", (232, 236, 246), mesh)
    wheel("WHEEL_H32", (176, 180, 196), five)
    wheel("WHEEL_H33", (244, 246, 252), five)
    wheel("WHEEL_MINIMO", (170, 172, 184), disc(8, 13.6, INK, (2.4, 2.4)))
    wheel("WHEEL_R12", (222, 226, 236), turbine)
    wheel("WHEEL_P520", (236, 238, 244), disc(9, 13.8, INK, (4.2, 2.3)))
    wheel("WHEEL_BITE", (214, 218, 228), disc(12, 14.2, INK, (2.2, 2.2)))
    wheel("WHEEL_MATATA", (214, 218, 230), seven)


def draw():
    paint.cell("WHITE", 8, 8, W)
    paint.glass(); plates(); horizon31(); horizon32(); minimo(); rene12(); paulo520(); bite(); matata(); horizon33(); wheels(); driver.paint_face(paint.cell)
    __import__("paint_works").draw()
    __import__("paint_street").draw()
