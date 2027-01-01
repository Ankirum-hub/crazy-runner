"""Models of the places other than Tokyo: light ones, because a dozen of them are on screen at once.
build_models.py calls PLACE[page](ns, model) with its own shapes in ns, while ns.PAGE is the texture of that place.
Origin on the ground of the place, not on the road. The road runs along z and is seen from -z: flat trees face that way."""
import math

LIT = (255, 255, 255)
SHADE = (196, 192, 220)
_n = None


def T(*a, **k):
    return _n.T(*a, **k)


def cards(m, cell, x, z, w, h, turn=.42, y=0.0, col=LIT, one=0):
    """a tree: two flat pictures crossing each other, both seen from the road. one = 1 or -1: only one of them, for groups
    of trees, because see-through pictures over each other are what costs the console most"""
    for s, c in ((1, col), (-1, tuple(int(q * .86) for q in col))):
        if one and s != one:
            continue
        dx, dz = math.cos(turn * s) * w / 2, math.sin(turn * s) * w / 2
        m.panel([(x - dx, y, z - dz), (x + dx, y, z + dz), (x + dx, y + h, z + dz), (x - dx, y + h, z - dz)], T(cell, "z", x - dx, x + dx, y, y + h, c, _n.UNLIT), (0, 0, -1))


def house(m, w, d, h, rise, front, side, roof, x=0.0, z=0.0, y=0.0, over=.7, along="x", ink=.07, wall=LIT):
    """w, d: half sizes; the ridge runs along x (roof seen from the road) or z (gable seen from the road)"""
    dim = tuple(int(q * .88) for q in wall)
    m.box(x - w, x + w, y, y + h, z - d, z + d, lambda n, c: T(front, "z", x - w, x + w, y, y + h, wall) if abs(n.z) > .5 else T(side, "x", z - d, z + d, y, y + h, dim), ink)
    a, b, t = w + over, d + over, y + h - .12
    if along == "x":
        p = [(x - a, t, z - b), (x + a, t, z - b), (x + a, t, z + b), (x - a, t, z + b), (x - a, t + rise, z), (x + a, t + rise, z)]
        f = [(0, 1, 5, 4), (2, 3, 4, 5), (0, 4, 3), (1, 2, 5), (0, 3, 2, 1)]
    else:
        p = [(x - a, t, z - b), (x + a, t, z - b), (x + a, t, z + b), (x - a, t, z + b), (x, t + rise, z - b), (x, t + rise, z + b)]
        f = [(0, 3, 5, 4), (1, 4, 5, 2), (0, 4, 1), (3, 2, 5), (0, 1, 2, 3)]

    def pick(n, c):
        if n.y < -.5 or n.y < .1:
            if n.y > -.5 and "GABLE" in rich.cells():  # painted end wall, where the page has one
                return T("GABLE", "x", z - b, z + b, t, t + rise) if along == "x" else T("GABLE", "z", x - a, x + a, t, t + rise)
            return "cream" if n.y > -.5 else "dark"
        if along == "x":
            return T(roof, "z", x - a, x + a, t, t + rise)
        return T(roof, "x", z - b, z + b, t, t + rise)
    m.part(p, f, pick, ink)
    if along == "x":
        m.box(x - a, x + a, t + rise - .12, t + rise + .22, z - .22, z + .22, "dark", .05)
    else:
        m.box(x - .22, x + .22, t + rise - .12, t + rise + .22, z - b, z + b, "dark", .05)


def torii(m, w, h, r, mat="flap", ink=.06, x=0.0, z=0.0):
    for s in (-1, 1):
        m.tube([(x + s * w * 1.10, 0, z), (x + s * w, h, z)], [r * 1.15, r], mat, 6, ink)
        m.box(x + s * w * 1.10 - r * 1.5, x + s * w * 1.10 + r * 1.5, -.2, r * 2, z - r * 1.5, z + r * 1.5, "dark", 0)
    m.box(x - w * 1.35, x + w * 1.35, h * .76, h * .76 + r * 1.8, z - r * .8, z + r * .8, mat, ink)
    n, pts = 3, []
    for k in range(-n, n + 1):  # curved top beam
        up = h + (k / n) ** 2 * r * 1.8
        pts += [(x + k / n * w * 1.62, up, z - r * 1.3), (x + k / n * w * 1.62, up, z + r * 1.3), (x + k / n * w * 1.62, up + r * 2.6, z + r * 1.6), (x + k / n * w * 1.62, up + r * 2.6, z - r * 1.6)]
    f = [(k * 4 + q, k * 4 + (q + 1) % 4, k * 4 + 4 + (q + 1) % 4, k * 4 + 4 + q) for k in range(2 * n) for q in range(4)] + [(0, 1, 2, 3), tuple(8 * n + q for q in range(4))]
    m.part(pts, f, lambda nn, c: "black" if nn.y > .6 else mat, ink)
    m.box(x - r * .9, x + r * .9, h * .76 + r * 1.8, h, z - r * .5, z + r * .5, mat, 0)


def board(m):
    """green sign on two posts beside the road, under the eye line of the traffic"""
    for x in (-1.5, 1.5):
        m.tube([(x, -2, .1), (x, 5.2, .1)], .09, "grey", 5, .025)
    m.box(-2.3, 2.3, 3.0, 5.6, -.06, .04, lambda n, c: T("SIGN", "z", -2.3, 2.3, 3.0, 5.6, cap=_n.UNLIT) if n.z < -.5 else "dark", .05)


def pole(m):  # on the main texture: used everywhere
    m.tube([(0, -1, 0), (0, 9.4, 0)], [.17, .11], "concrete", 6, .035)
    for y, w in ((8.9, 1.1), (8.0, .9)):
        m.box(-w, w, y, y + .14, -.07, .07, "dark", .02)
        for x in (-w + .1, 0, w - .1):
            m.box(x - .06, x + .06, y + .14, y + .34, -.06, .06, "white", 0)
    m.cyl("y", .42, 6.9, 0, .28, .42, "grey", 6, .03)


def country(new):
    m = new("CO_FARM")
    house(m, 6.4, 4.2, 3.0, 3.6, "HOUSE", "SIDE", "THATCH", over=1.1)
    house(m, 3.0, 2.6, 2.6, 1.5, "SIDE", "SIDE", "ROOF", x=9.8, z=1.4)
    m = new("CO_FARM2")
    house(m, 5.6, 4.0, 4.6, 2.3, "HOUSE", "SIDE", "ROOF"); cards(m, "KAKI", -8.6, -2.5, 5, 5)
    m = new("CO_KURA")
    house(m, 3.0, 3.4, 4.8, 1.9, "KURA", "KURA", "ROOF", along="z", over=.5); cards(m, "KAKI", 5.6, -1.5, 4.6, 4.8)
    m = new("CO_CEDARS")
    for x, z, h in ((-4.6, 2, 13), (-1.4, -2.5, 16), (2.0, 1.5, 14.5), (5.2, -1.4, 12)):
        cards(m, "CEDAR", x, z, h * .5, h, .25, one=1 if z > 0 else -1)
    m = new("CO_BAMBOO")
    for x, z, h in ((-3.4, 1.5, 10), (1.8, -1.5, 11.5), (6, 2, 9.5)):
        cards(m, "BAMBOO", x, z, 7.2, h, .2, one=1 if z > 0 else -1)
    m = new("CO_SHRINE")
    torii(m, 1.9, 4.6, .2); house(m, 2.0, 1.8, 2.4, 1.8, "HOUSE", "SIDE", "ROOF", z=8, over=.9, along="z")
    for x, z, h in ((-5.2, 5, 15), (5.0, 7, 16.5), (-3.6, 10, 14), (3.4, 12, 13)):
        cards(m, "CEDAR", x, z, h * .5, h)
    m = new("CO_VENDING")
    m.box(-.6, .6, 0, 1.9, -.4, .4, lambda n, c: T("VENDING", "z", -.6, .6, 0, 1.9, cap=_n.UNLIT) if n.z < -.5 else "flap", .03)
    house(m, 1.9, 1.3, 2.5, .5, "SIDE", "SIDE", "ROOF", z=2.0, over=.5)
    board(new("CO_SIGN"))


def fuji(new):
    m = new("FU_RYOKAN")
    house(m, 7.5, 5, 8.4, 2.8, "RYOKAN", "RYOKAN", "ROOF", over=1.1)
    house(m, 2.2, 1.6, 2.8, 1.2, "RYOKAN", "RYOKAN", "ROOF", z=-6.4, along="z", over=.6)
    m.panel([(-1.5, 1.5, -8.05), (1.5, 1.5, -8.05), (1.5, 2.9, -8.05), (-1.5, 2.9, -8.05)], T("NOREN", "z", -1.5, 1.5, 1.5, 2.9), (0, 0, -1))
    m = new("FU_PINE"); cards(m, "PINE", 0, 0, 9, 9.4)
    m = new("FU_PINES")
    for x, z, h in ((-4.4, 2, 9), (.6, -2, 11), (5.4, 1, 8.4)):
        cards(m, "PINE", x, z, h, h, .2, one=1 if z > 0 else -1)
    m = new("FU_TORII"); torii(m, 3.6, 8.2, .36, ink=.09)
    m = new("FU_HUT"); house(m, 3.6, 2.6, 2.7, 1.7, "RYOKAN", "RYOKAN", "ROOF", over=.8)
    m = new("FU_FAN")  # tall fan that keeps the frost off the tea
    m.tube([(0, 0, 0), (0, 6.6, 0)], [.12, .08], "grey", 5, .03)
    m.box(-.28, .28, 6.5, 6.9, -.5, .3, "cream", .025)
    for k in range(3):
        a = k * 2.094 + .5
        m.panel([(.08 * math.sin(a), 6.7 - .08 * math.cos(a), -.55), (1.1 * math.cos(a) - .13 * math.sin(a), 6.7 + 1.1 * math.sin(a) + .13 * math.cos(a), -.6),
                 (1.1 * math.cos(a) + .13 * math.sin(a), 6.7 + 1.1 * math.sin(a) - .13 * math.cos(a), -.5)], "white", (0, 0, -1))
    board(new("FU_SIGN"))


def town(new):
    m = new("TO_SHOPS")
    house(m, 9.5, 4, 6.0, 1.7, "SHOPS", "HOME", "ROOF", over=.4)
    m = new("TO_KONBINI")
    m.box(-6.4, 6.4, 0, 5.0, -4, 4, lambda n, c: T("KONBINI", "z", -6.4, 6.4, 0, 5.0, cap=_n.UNLIT) if abs(n.z) > .5 else T("KONBINI", "x", *((-4, 9) if n.x > 0 else (4, -9)), 0, 5.0, SHADE) if abs(n.x) > .5 else "grey", .07)
    m.tube([(8.2, 0, -4.5), (8.2, 7, -4.5)], .13, "grey", 5, .03)
    m.box(6.7, 9.7, 6.2, 8.2, -4.7, -4.3, lambda n, c: T("KONBINI", "z", 3, 13.4, 5.6, 8.3, cap=_n.UNLIT) if abs(n.z) > .5 else "white", .05)
    m = new("TO_HOME"); house(m, 5, 4, 5.4, 2.1, "HOME", "HOME", "ROOF")
    m = new("TO_HOME2"); house(m, 4.4, 4.6, 5.4, 2.4, "HOME", "HOME", "ROOF2", along="z", wall=(236, 226, 246)); m.box(-4.4, 4.4, 2.6, 2.9, -5.6, -4.6, "dark", .04)
    m = new("TO_PACHINKO")
    m.box(-8, 8, 0, 9.6, -6, 6, lambda n, c: T("PACHINKO", "z", -8, 8, 0, 9.6, cap=_n.UNLIT) if abs(n.z) > .5 else "night2", .08)
    m.box(-9.4, -8.2, 2, 13, -6.3, -5.5, lambda n, c: T("PACHINKO", "z", -9.6, -8.0, -20, 24, cap=_n.UNLIT) if abs(n.z) > .5 else "red", .06)
    m = new("TO_SENTO")
    house(m, 6, 5, 4.4, 2.8, "HOME", "HOME", "ROOF", along="z", wall=(255, 240, 220), over=1.0)
    m.cyl("y", 7.8, 9, 3, 1.0, 9, lambda n, c: T("SENTO", "z", 6.6, 9.0, 8.5, 17) if n.z < -.3 else "cream", 8, .07, r2=.7)
    m = new("TO_TANK")  # water tower
    for x, z in ((-1.8, -1.8), (1.8, -1.8), (-1.8, 1.8), (1.8, 1.8)):
        m.tube([(x * 1.25, 0, z * 1.25), (x, 11, z)], .13, "grey", 4, .03)
    m.cyl("y", 0, 12.8, 0, 2.7, 1.8, "cream", 10, .07); m.cyl("y", 0, 15.2, 0, 2.8, .6, "blue", 10, .06, r2=.4)
    m = new("TO_ARCH")  # gate of the shopping street, beside the road
    for x in (-4.4, 4.4):
        m.tube([(x, 0, 0), (x, 6.6, 0)], .2, "green", 6, .05)
    m.box(-5, 5, 5.4, 7.9, -.2, .2, lambda n, c: T("ARCH", "z", -5, 5, 5.4, 7.9, cap=_n.UNLIT) if abs(n.z) > .5 else "red", .07)
    board(new("TO_SIGN"))


def hokkaido(new):
    m = new("HO_BARN")  # gambrel roof under snow, silo
    w, h, d = 5.4, 4.4, 8
    prof = [(-w, 0), (w, 0), (w, h), (w * .62, h + 3.1), (0, h + 4.7), (-w * .62, h + 3.1), (-w, h)]
    pts = [(x, y, z) for z in (-d, d) for x, y in prof]
    k = len(prof)
    f = [tuple(range(k)), tuple(range(k, 2 * k))] + [(a, (a + 1) % k, k + (a + 1) % k, k + a) for a in range(k)]
    m.part(pts, f, lambda n, c: T("BARN", "z", -w, w, 0, h + 4.7) if abs(n.z) > .5 else T("BARNSIDE", "x", -d, d, 0, h) if abs(n.x) > .95 else T("SNOWROOF", "x", -d, d, h, h + 4.7), .08)
    m.cyl("y", 8.6, 5, 2, 1.9, 5, "grey", 10, .07); m.ball(8.6, 10, 2, 1.95, .6, "white", 1, .06)
    m = new("HO_HOUSE"); house(m, 4.6, 3.8, 3.4, 3.4, "BARNSIDE", "BARNSIDE", "SNOWROOF", over=.6); m.box(2.2, 3.0, 5.5, 8.0, .4, 1.2, "dark", .05)
    m = new("HO_FIRS")
    for x, z, q in ((-4.8, 2, 11), (-1.2, -2.5, 14), (2.6, 1.5, 12.5), (6, -1.4, 10)):
        cards(m, "FIR", x, z, q * .5, q, .25, one=1 if z > 0 else -1)
    m = new("HO_BIRCHES")
    for x, z, q in ((-3.6, 1.5, 10.5), (3.2, -1, 12)):
        cards(m, "BIRCH", x, z, q, q, .2, one=1 if z > 0 else -1)
    m = new("HO_ARROW")  # arrows that show the edge of the road under the snow
    m.tube([(-1.9, -1, 0), (-1.9, 5.6, 0), (-1.5, 6.1, 0), (0, 6.2, 0)], .07, "grey", 5, .025)
    m.box(-.2, .2, 4.0, 6.1, -.05, .05, lambda n, c: T("ARROW", "z", -.2, .2, 4.0, 6.1, cap=_n.UNLIT) if abs(n.z) > .5 else "red", .03)
    m.panel([(-.45, 4.0, -.05), (.45, 4.0, -.05), (0, 3.2, -.05)], "red", (0, 0, -1))
    m = new("HO_DEER")
    m.tube([(0, -1, .05), (0, 3.4, .05)], .06, "grey", 5, .025)
    m.panel([(-.8, 2.3, 0), (.8, 2.3, 0), (.8, 3.9, 0), (-.8, 3.9, 0)], T("DEER", "z", -.8, .8, 2.3, 3.9, cap=_n.UNLIT), (0, 0, -1))
    board(new("HO_SIGN"))


def tower(m, w, h, d, cell, rep=1, base=0):
    for k in range(rep):
        y0, y1 = base + (h - base) * k / rep, base + (h - base) * (k + 1) / rep
        for s, col in ((-1, (206, 200, 232)), (1, (120, 116, 160))):
            m.panel([(-w, y0, s * d), (w, y0, s * d), (w, y1, s * d), (-w, y1, s * d)], T(cell, "z", -w, w, y0, y1, col, _n.UNLIT), (0, 0, s))
        for s in (-1, 1):
            m.panel([(s * w, y0, -d), (s * w, y0, d), (s * w, y1, d), (s * w, y1, -d)], T(cell, "x", -d * s, d * s, y0, y1, (255, 250, 255), _n.UNLIT), (s, 0, 0))
    m.box(-w - .15, w + .15, h, h + .5, -d - .15, d + .15, "night2", 0)


def hang(m, cell, w, d, y0, y1, z=0.0, wide=2.0):
    for s in (-1, 1):
        x0, x1 = sorted((s * (w + .15), s * (w + .15 + wide)))
        m.box(x0, x1, y0, y1, -d + z, -d + z + .35, lambda n, c: T(cell, "z", x0, x1, y0, y1, cap=_n.UNLIT) if n.z < -.5 else "night2", .06)


def front(m, cell, x0, x1, y0, y1, z):
    m.box(x0, x1, y0, y1, z - .4, z, lambda n, c: T(cell, "z", x0, x1, y0, y1, cap=_n.UNLIT) if n.z < -.5 else "night2", .09)


def osaka(new):  # on the elevated road, like Tokyo: the ground is 7 m below
    m = new("OS_BLOCK"); tower(m, 6, 30, 6, "BLOCK", 2); hang(m, "V_KARA", 6, 6, 15, 24); front(m, "SIGNS", -5.4, 5.4, 31, 36.4, -5.6)
    m = new("OS_DINERS"); tower(m, 5, 24, 6, "DINERS", 2); hang(m, "V_KUSHI", 5, 6, 12, 19.6); hang(m, "V_TAKO", 5, 6, 6.5, 11.4, 1.4, 1.5)
    m = new("OS_CAT"); tower(m, 6.6, 20, 6, "BLOCK", 1); front(m, "NEON_CAT", -6.2, 6.2, 9.5, 26, -6.1); hang(m, "V_KUSHI", 6.6, 6, 8, 15)
    m = new("OS_FUGU"); tower(m, 5.2, 19, 6, "DINERS", 1); hang(m, "V_TAKO", 5.2, 6, 9, 16)
    m.tube([(0, 19, -5), (0, 27, -5)], .2, "night", 4, 0)
    m.panel([(-4, 19.8, -6.4), (4, 19.8, -6.4), (4, 27.8, -6.4), (-4, 27.8, -6.4)], T("FUGU", "z", -4, 4, 19.8, 27.8, cap=_n.UNLIT), (0, 0, -1))
    for x in (-3.9, -1.3, 1.3, 3.9):
        m.panel([(x - 1, 8.4, -6.3), (x + 1, 8.4, -6.3), (x + 1, 11, -6.3), (x - 1, 11, -6.3)], T("LANTERN", "z", x - 1, x + 1, 8.4, 11, cap=_n.UNLIT), (0, 0, -1))
    m = new("OS_TAKO"); tower(m, 6, 17, 6, "DINERS", 1)  # a giant octopus sits on the roof
    m.ball(0, 22.4, -2, 3.7, 1.0, "flap", 2, .12)
    for s in (-1, 1):
        m.ball(s * 1.45, 23.0, -5.0, .95, 1.1, "white", 1, .06); m.ball(s * 1.40, 23.0, -5.85, .42, 1.2, "black", 1, 0)
        m.tube([(s * 1.4, 19.6, -4), (s * 4.0, 18.4, -5), (s * 5.4, 19.4, -6), (s * 5.2, 21.2, -6.4)], [1.0, .8, .55, .25], "flap", 6, .1)
        m.tube([(s * 2.4, 19.6, -3), (s * 5.6, 18.6, -2.5), (s * 7.2, 20.6, -3)], [1.0, .7, .3], "flap", 6, .1)
    m.cyl("z", 0, 20.7, -5.7, .62, .4, "orange", 8, .06)
    front(m, "SIGNS", -5.2, 5.2, 11.6, 16.8, -6.0)
    board(new("OS_SIGN"))


def sea(new):
    m = new("SE_HOUSES")
    house(m, 4.6, 3.8, 5.2, 2.0, "HOUSE", "HOUSE", "ROOF"); house(m, 3.6, 3.4, 4.6, 1.9, "HOUSE", "HOUSE", "ROOF2", x=9.6, z=3, y=2.2, along="z", wall=(255, 240, 226))
    m = new("SE_HOUSE"); house(m, 4.2, 3.6, 3.2, 2.0, "HOUSE", "HOUSE", "ROOF2")
    m = new("SE_PINE"); cards(m, "PINE", 0, 0, 9, 9.4)
    m = new("SE_TORII"); torii(m, 5.4, 13, .62, ink=.14)  # the great gate standing in the sea
    for s in (-1, 1):
        for z in (-3, 3):
            m.tube([(s * 5.8, -1, z), (s * 5.8, 6.4, z)], .36, "flap", 6, .1)
        m.box(s * 5.8 - .2, s * 5.8 + .2, 4.4, 5.0, -3.6, 3.6, "flap", .08)
    m = new("SE_BOAT")
    m.loft([(-5.5, [(1.3, -.4), (1.7, 1.3)]), (1.5, [(1.5, -.5), (1.9, 1.3)]), (5.8, [(.1, -.1), (.5, 2.2)])], lambda n, c: T("BOAT", "x", *((-5.5, 5.8) if n.x > 0 else (5.8, -5.5)), -.4, 1.9) if abs(n.x) > .6 else "cream", .06)
    m.box(-1.1, 1.1, 1.2, 3.3, -3.4, -.4, lambda n, c: "lamp" if n.z < -.5 else "white", .05); m.tube([(0, 3.3, -2), (0, 6.6, -2)], .08, "grey", 4, .02)
    for z in (1, 3, -2):
        m.box(-.2, .2, 5.2 if z == -2 else 2.8, 5.6 if z == -2 else 3.2, z - .2, z + .2, "lamp", 0)
    m = new("SE_LIGHT")  # lighthouse at the end of its rocks
    m.box(-4, 4, -2, 1.2, -4, 4, "concrete", .1, top=(1.2, 1.2, 1.2)); m.cyl("y", 0, 6.2, 0, 1.7, 5.2, "white", 10, .08, r2=1.15)
    m.cyl("y", 0, 5.4, 0, 1.68, .7, "flap", 10, 0, r2=1.55); m.cyl("y", 0, 11.6, 0, 1.7, .2, "dark", 10, .05); m.cyl("y", 0, 12.7, 0, .95, .95, "lamp", 8, .04); m.cyl("y", 0, 14.1, 0, 1.3, .5, "flap", 8, .06, r2=.1)
    m = new("SE_RAFT")  # oyster rafts
    for k in range(6):
        m.box(-8, 8, .1, .4, -5 + k * 2, -4.7 + k * 2, "trunk", 0)
    for x in (-7, -2.4, 2.4, 7):
        m.box(x - .15, x + .15, .3, .6, -5.4, 5.6, "trunk", 0)
    m = new("SE_PYLON")  # tower of the great bridge: the road and the other carriageway pass between its legs. Its foot is at the road's height
    for x in (-11.4, 19.6):
        m.box(x - 1.0, x + 1.0, -12, 44, -1.3, 1.3, lambda n, c: T("STEEL", "z", x - 1, x + 1, -12, 44) if abs(n.z) > .5 else T("STEEL", "x", -1.3, 1.3, -12, 44, SHADE), .09)
    for y in (16.5, 29, 41):
        m.box(-10.4, 18.6, y, y + 2, -.9, .9, lambda n, c: T("STEEL", "z", -100, 100, y - 20, y + 30) if abs(n.z) > .5 else "grey", .09)
    for x in (-11.4, 19.6):
        m.box(x - .3, x + .3, 44, 44.6, -.3, .3, "red", 0)
    board(new("SE_SIGN"))


def turned(m, x, y, z, yaw, w0, w1, h, l0, l1, mat, ink=.05, y0=0.0, inset=(.16, .1)):
    """box turned by yaw round (x, z), narrower on top; w0..w1 across, l0..l1 along"""
    ix, il = inset
    c, s = math.cos(yaw), math.sin(yaw)
    p = [(a, b, d) for a, b, d in ((w0, y0, l0), (w1, y0, l0), (w1, y0, l1), (w0, y0, l1), (w0 + ix, y0 + h, l0 + il), (w1 - ix, y0 + h, l0 + il), (w1 - ix, y0 + h, l1 - il), (w0 + ix, y0 + h, l1 - il))]
    m.part([(x + a * c + d * s, y + b, z - a * s + d * c) for a, b, d in p], _n.BOX, mat, ink, .08)


def capybara(m, x, y, z, k, yaw, fruit=True):
    """in the water up to the chest, much larger than life: it must be recognised at 150 km/h. yaw 0 looks at the player coming"""
    fx, fz = -math.sin(yaw), -math.cos(yaw)
    fur = lambda n, c: T("FUR", "z", x - 1.4 * k, x + 1.4 * k, y - .2, y + 1.9 * k, cap=_n.UNLIT) if abs(n.z) > abs(n.x) else T("FUR", "x", z - 1.6 * k, z + 1.6 * k, y - .2, y + 1.9 * k, (222, 208, 224), _n.UNLIT)
    turned(m, x, y, z, yaw, -.75 * k, .75 * k, .95 * k, -.2 * k, 1.7 * k, fur, inset=(.22 * k, .3 * k))
    hx, hz, hw = x + fx * .45 * k, z + fz * .45 * k, .58 * k
    px = hw * abs(math.cos(yaw)) + .02
    fx0 = hx + fx * .55 * k
    def head(n, c):
        if n.x * fx + n.z * fz > .75:
            return T("CAPY", "z", fx0 - px, fx0 + px, y + .35 * k, y + 1.6 * k, cap=_n.UNLIT)
        return fur(n, c)
    turned(m, hx, y, hz, yaw, -hw, hw, 1.25 * k, -.6 * k, .75 * k, head, y0=.35 * k, inset=(.05 * k, .05 * k))
    for s in (-1, 1):
        ex, ez = hx + s * .42 * k * math.cos(yaw) - fx * .5 * k, hz - s * .42 * k * math.sin(yaw) - fz * .5 * k
        m.ball(ex, y + 1.68 * k, ez, .17 * k, 1.1, "trunk", 1, .03)
    if fruit:
        m.ball(hx, y + 1.86 * k, hz, .36 * k, .84, lambda n, c: T("CITRON", "z", hx - .36 * k, hx + .36 * k, y + 1.55 * k, y + 2.17 * k, cap=_n.UNLIT), 2, .045)


def ito(new):
    m = new("IT_PALM"); cards(m, "PALM", 0, 0, 7.6, 10.2)
    m = new("IT_PALMS")
    for x, z, h in ((-2.4, 1, 9.4), (2.6, -1, 11.4)):
        cards(m, "PALM", x, z, h * .75, h, .2, one=1 if z > 0 else -1)
    m = new("IT_HOTEL")  # white hotel, its name in neon on the roof
    m.box(-9, 9, 0, 27, -5, 5, lambda n, c: T("HOTEL", "z", -9, 9, 0, 27) if abs(n.z) > .5 else T("HOTEL", "x", -5, 5, 0, 27, SHADE) if abs(n.x) > .5 else "grey", .1)
    m.box(-7, 7, 27.8, 31.6, -4.6, -4.2, lambda n, c: T("NEON", "z", -7, 7, 27.8, 31.6, cap=_n.UNLIT) if n.z < -.5 else "night", .08)
    m.box(-10, 10, 0, 3.4, -7.4, 5.2, lambda n, c: "lamp" if n.z < -.5 else "cream", .08)
    m = new("IT_HOTEL2")  # stepped down the slope
    m.box(-7, 7, 0, 15, -4, 4, lambda n, c: T("HOTEL", "z", -7, 7, -6, 15) if abs(n.z) > .5 else T("HOTEL", "x", -6, 6, -6, 15, SHADE) if abs(n.x) > .5 else "grey", .09)
    m.box(-2, 10, 0, 21, 1, 8, lambda n, c: T("HOTEL", "z", -2, 12, 0, 21) if abs(n.z) > .5 else T("HOTEL", "x", -2, 10, 0, 21, SHADE) if abs(n.x) > .5 else "grey", .09)
    m.box(-8.4, -7.1, 5, 12.4, -4.6, -4.1, lambda n, c: T("ONSEN", "z", -8.6, -6.9, 5, 12.4, cap=_n.UNLIT) if n.z < -.5 else "red", .06)
    m = new("IT_RYOKAN")  # three wooden floors and a lookout tower
    house(m, 7.0, 4.4, 8.2, 2.4, "RYOKAN", "RYOKAN", "ROOF", over=1.0)
    house(m, 1.9, 1.9, 13.4, 1.8, "RYOKAN", "RYOKAN", "ROOF", x=4.6, z=.5, along="z", over=.7)
    house(m, 1.9, 1.4, 2.6, 1.1, "RYOKAN", "RYOKAN", "ROOF", x=-2, z=-5.6, along="z", over=.5)
    m.panel([(-3.3, .9, -7.1), (-.7, .9, -7.1), (-.7, 2.7, -7.1), (-3.3, 2.7, -7.1)], T("YU", "z", -3.3, -.7, .9, 2.7, cap=_n.UNLIT), (0, 0, -1))
    m = new("IT_BATH")  # open-air bath behind its fence, on a stone terrace to show above the rail
    m.box(-4.7, 9.0, -1.7, 0, -3.2, 3.2, "concrete", .06)
    m.box(-4.4, 4.4, 0, 2.1, -3, -2.8, lambda n, c: T("FENCE", "z", -4.4, 4.4, 0, 2.1) if abs(n.z) > .5 else "trunk", .05)
    for s in (-1, 1):
        m.box(s * 4.3 - .1, s * 4.3 + .1, 0, 2.1, -2.8, 3, lambda n, c: T("FENCE", "x", -3, 3, 0, 2.1, SHADE) if abs(n.x) > .5 else "trunk", .05)
    m.box(-4.2, 4.2, .2, .7, -2.7, 3, "blue", 0)
    house(m, 1.8, 1.5, 2.4, 1.3, "RYOKAN", "RYOKAN", "ROOF", x=6.8, z=0, along="z", over=.5)
    m.box(-5.5, -4.6, .6, 4.6, -3.1, -2.8, lambda n, c: T("ONSEN", "z", -5.6, -4.5, .6, 4.6, cap=_n.UNLIT) if n.z < -.5 else "red", .04)
    m = new("IT_CAPY")  # yuzu bath of the capybaras, on a quay in the sea
    m.box(-5.6, 5.6, -9.2, 0, -4, 4.4, "concrete", .07)
    for x0, x1, z0, z1 in ((-5, 5, -3.4, -3), (-5, 5, 3, 3.4), (-5, -4.6, -3, 3), (4.6, 5, -3, 3)):
        m.box(x0, x1, 0, 1.0, z0, z1, "trunk", .05)
    m.panel([(-4.6, .8, -3), (4.6, .8, -3), (4.6, .8, 3), (-4.6, .8, 3)], T("YUZU", "y", -4.6, 4.6, -3, 3, cap=_n.UNLIT), (0, 1, 0))
    capybara(m, 2.8, .55, -.6, 1.25, -.4); capybara(m, -.6, .55, -.1, 1.45, -.25); capybara(m, -3.4, .55, -1.0, .95, -.35)
    capybara(m, 1.1, .55, -2.0, .6, -.45, False)
    m.box(-5.4, 5.4, 0, 3.0, 3.9, 4.1, lambda n, c: T("FENCE", "z", -5.4, 5.4, 0, 3.0) if abs(n.z) > .5 else "trunk", .05)
    m.tube([(-5.2, 0, 3.4), (-5.2, 8.4, 3.4)], .1, "trunk", 5, .03)
    m.box(-5.0, -3.0, 3.2, 8.4, 3.3, 3.5, lambda n, c: T("YUZUYU", "z", -5.0, -3.0, 3.2, 8.4, cap=_n.UNLIT) if n.z < -.5 else "orange", .05)
    m = new("IT_FISH")
    for x, z in ((-1.9, 1.2), (1.9, -.6)):
        m.panel([(x - 1.7, 0, z), (x + 1.7, 0, z), (x + 1.7, 1.9, z), (x - 1.7, 1.9, z)], T("FISH", "z", x - 1.7, x + 1.7, 0, 1.9, cap=_n.UNLIT), (0, 0, -1))
    board(new("IT_SIGN"))


def hip_roof(m, w, d, y, rise, top, mat="ROOF", ink=.07, x=0.0, z=0.0):
    """roof with four slopes and corners that turn up; top: share of the width that stays flat at the top"""
    up = rise * .16
    p = [(x - w, y + up, z - d), (x + w, y + up, z - d), (x + w, y + up, z + d), (x - w, y + up, z + d), (x, y, z - d), (x + w, y, z), (x, y, z + d), (x - w, y, z),
         (x - w * top, y + rise, z - d * top), (x + w * top, y + rise, z - d * top), (x + w * top, y + rise, z + d * top), (x - w * top, y + rise, z + d * top)]
    f = [(0, 4, 8), (4, 9, 8), (4, 1, 9), (1, 5, 9), (5, 10, 9), (5, 2, 10), (2, 6, 10), (6, 11, 10), (6, 3, 11), (3, 7, 11), (7, 8, 11), (7, 0, 8), (8, 9, 10, 11), (0, 7, 3, 6, 2, 5, 1, 4)]
    m.part(p, f, lambda n, c: "dark" if n.y < -.3 or n.y > .97 else T(mat, "z", x - w, x + w, y, y + rise) if abs(n.z) > abs(n.x) else T(mat, "x", z - d, z + d, y, y + rise, SHADE), ink)


def kyoto(new):
    for name, cell, roof in (("KY_MACHIYA", "MACHIYA", "ROOF"), ("KY_MACHIYA2", "MACHIYA2", "ROOF2")):
        m = new(name); house(m, 6.4, 4.4, 5.6, 2.0, cell, cell, roof, over=.6)
        for x in (-1.6, 1.6):
            m.box(x - .3, x + .3, 1.9, 2.9, -5.1, -4.6, lambda n, c: T("LANTERN", "z", x - .3, x + .3, 1.9, 2.9, cap=_n.UNLIT) if abs(n.z) > .5 else "lamp", .03)
    def pagoda(m, far):
        y, w = 1.0, 3.5
        m.box(-4.4, 4.4, 0, 1, -4.4, 4.4, "concrete", .07)
        for k in range(5):
            h = 3.3 - k * .12
            m.box(-w, w, y, y + h, -w, w, lambda n, c: T("STOREY", "z", -w, w, y, y + h) if abs(n.z) > .5 else T("STOREY", "x", -w, w, y, y + h, SHADE) if abs(n.x) > .5 else "dark", 0 if far else .07)
            hip_roof(m, w + 2.1, w + 2.1, y + h - .3, 1.5, .52)
            y += h + 1.0; w *= .92
        m.tube([(0, y - .4, 0), (0, y + 5.4, 0)], [.2, .1] if far else [.16, .06], "orange", 5, .04)
        for k in range(0 if far else 5):
            m.cyl("y", 0, y + 1 + k * .75, 0, .42 - k * .04, .07, "orange", 6, 0)
    rich.both(new, "KY_PAGODA", pagoda)
    m = new("KY_TEMPLE")
    m.box(-9, 9, 0, 1.1, -6, 6, "concrete", .08)
    m.box(-7, 7, 1.1, 5.4, -4.4, 4.4, lambda n, c: T("TEMPLE", "z", -7, 7, 1.1, 5.4) if abs(n.z) > .5 else T("TEMPLE", "x", -4.4, 4.4, 1.1, 5.4, SHADE), .08)
    hip_roof(m, 9.6, 7.0, 5.0, 4.4, .5, ink=.1); m.box(-5.2, 5.2, 9.3, 9.9, -.5, .5, "dark", .07)
    for s in (-1, 1):
        m.box(s * 5.2 - .25, s * 5.2 + .25, 9.4, 10.6, -.4, .4, "orange", .04)
    m.box(-1.8, 1.8, 0, .6, -7.4, -6, "concrete", .05)
    def torii(m, far):  # a tunnel of vermilion gates, placed along the road; from afar a few pixels wide
        for k in range(5):
            z, w, h, line = -7 + k * 3.5, 1.7, 3.9, 0 if far else .05
            for s in (-1, 1):
                m.box(s * w - .2, s * w + .2, 0, h, z - .2, z + .2, "flap", line)
                if not far:
                    m.box(s * w - .26, s * w + .26, 0, .5, z - .26, z + .26, "dark", 0)
            m.box(-w * 1.5, w * 1.5, h, h + .42, z - .28, z + .28, lambda n, c: "black" if n.y > .5 else "flap", line)
            m.box(-w * 1.2, w * 1.2, h * .78, h * .78 + .28, z - .14, z + .14, "flap", 0)
    rich.both(new, "KY_TORII", torii)
    m = new("KY_MAPLE"); cards(m, "MAPLE", 0, 0, 8.4, 8.4)
    m = new("KY_MAPLES")
    for x, z, h in ((-3.6, 1.5, 9.4), (3.2, -1.2, 8.2)):
        cards(m, "MAPLE", x, z, h, h, .2, one=1 if z > 0 else -1)
    m = new("KY_GINKGO"); cards(m, "GINKGO", 0, 0, 9, 10.6)
    def lanterns(m, far):  # two stone lanterns
        ink = 0 if far else .03
        for x in (-1.6, 1.6):
            if not far:
                m.box(x - .42, x + .42, 0, .3, -.42, .42, "concrete", ink)
            m.cyl("y", x, .9, 0, .2 if far else .17, .9 if far else .6, "concrete", 4 if far else 6, ink)
            m.box(x - .34, x + .34, 1.5, 2.1, -.34, .34, lambda n, c: "lamp" if abs(n.y) < .5 else "concrete", ink); hip_roof(m, .62, .62, 2.1, .5, .2, ink=ink, x=x)
    rich.both(new, "KY_LANTERN", lanterns)
    board(new("KY_SIGN"))


PLACE = dict(COUNTRY=country, FUJI=fuji, TOWN=town, HOKKAIDO=hokkaido, OSAKA=osaka, SEA=sea, ITO=ito, KYOTO=kyoto)
import place_models_rich as rich, place_models_rich2 as rich2; rich.setup(globals()); rich2.setup(globals(), rich)
import place_models_north as north; north.setup(globals()); PLACE.update(north.PLACE)
import place_models_peaks as peaks; peaks.setup(globals()); PLACE.update(peaks.PLACE)
import place_models_south as south
south.use(globals()); PLACE.update(south.PLACE)
import place_models_bay as bay
bay.use(globals()); PLACE.update(bay.PLACE)


# replaced by the richer models: no longer written, the console has little memory
GONE = set("""CO_FARM CO_FARM2 CO_KURA CO_CEDARS CO_BAMBOO CO_SHRINE CO_VENDING FU_RYOKAN FU_PINE FU_PINES TO_SHOPS TO_HOME TO_HOME2 HO_BARN HO_HOUSE
    SE_HOUSE IT_HOTEL KY_MACHIYA KY_MACHIYA2 KY_MAPLE KY_MAPLES KY_GINKGO MO_APPLE""".split())


def build(ns, page, new):
    global _n
    _n = south._g["_n"] = ns
    north.begin(ns); peaks.begin(ns)
    rich.begin(ns); rich2.begin(ns)
    PLACE[page](new)
    if page in rich.PLACE:
        rich.PLACE[page](new)
    if page in rich2.PLACE:
        rich2.PLACE[page](new)


def shared(ns, new):
    """on the main texture: poles, mouth of a tunnel"""
    global _n
    _n = ns
    rich.begin(ns); rich.both(new, "POLE", lambda m, far: pole(m))
    rich2.begin(ns); rich2.trains(new); rich2.tokyo(new, ns.tower, ns.blade, ns.advert)
    m = new("PORTAL")  # concrete face with two round openings under a wooded hill; the wide one is TUBE_HW in scenery.h
    arch = lambda cx, r, wall, n, h: [(cx - r, -1)] + [(cx - r * math.cos(math.pi * k / n), wall + (h * math.sin(math.pi * k / n)) * TUNNEL_FLAT) for k in range(n + 1)] + [(cx + r, -1)]
    a, b = arch(0, 9.55, 6.6, 8, 7.75), arch(14.4, 4.3, 6.6, 8, 4.3)
    top = 17.0
    def face(pts, x0, x1, z, mat):
        """wall from x0 to x1 with an opening"""
        up = [p for p in pts]
        m.panel([(x0, -1, z), (up[0][0], -1, z), (up[1][0], up[1][1], z), (x0, top, z)], mat, (0, 0, -1))
        for p, q in zip(up[1:-2], up[2:-1]):
            f = lambda x: x0 + (x1 - x0) * (x - up[0][0]) / (up[-1][0] - up[0][0])
            m.panel([(p[0], p[1], z), (q[0], q[1], z), (f(q[0]), top, z), (f(p[0]), top, z)], mat, (0, 0, -1))
        m.panel([(up[-1][0], -1, z), (x1, -1, z), (x1, top, z), (up[-2][0], up[-2][1], z)], mat, (0, 0, -1))
    face(a, -13.8, 9.78, 0, "concrete"); face(b, 9.78, 22.8, 0, "concrete")
    for pts, w in ((a, .55), (b, .45)):  # lit rim round each opening
        c = (pts[0][0] + pts[-1][0]) / 2
        for p, q in zip(pts[1:-2], pts[2:-1]):
            o = lambda s: (c + (s[0] - c) * (1 + w / 7), s[1] + w * (.35 + .65 * (s[1] - 6.6) / 7), -.12)
            m.panel([(p[0], p[1], -.12), (q[0], q[1], -.12), o(q), o(p)], "cream", (0, 0, -1))
    m.box(-14.4, 23.4, top, top + .9, -.6, .8, "grey", .1)
    # the hill: slopes away on both sides and above
    R = [(-95, -10, 34), (-58, 13, 22), (-35, 21, 10), (-13.8, 19, 1.2), (4.5, 27, 7), (22.8, 19, 1.2), (45, 22, 10), (70, 12, 24), (110, -10, 36)]
    green, deep = "hill", "hill2"
    for (x0, y0, z0), (x1, y1, z1) in zip(R, R[1:]):
        inner = x0 >= -13.8 and x1 <= 22.8
        lo = top + .6 if inner else -12
        m.panel([(x0, lo, z0 if not inner else .9), (x1, lo, z1 if not inner else .9), (x1, y1, z1), (x0, y0, z0)], green if (x0 + x1) < 0 or inner else deep, (0, .2, -1))
        m.panel([(x0, y0, z0), (x1, y1, z1), (x1 * 1.05, y1 + 6, z1 + 22), (x0 * 1.05, y0 + 6, z0 + 22)], deep if (x0 + x1) < 0 or inner else green, (0, .8, -1))
    for s, x in ((-1, -13.8), (1, 22.8)):  # walls holding back the slope
        m.panel([(x, -10, 0), (x, top, 0), (x + s * 10, 8, -9), (x + s * 10, -10, -9)], "concrete", (-s, 0, -.6))


TUNNEL_FLAT = .92
