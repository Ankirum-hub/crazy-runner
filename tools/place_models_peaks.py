"""Models of the roadside of Aomori, Shirakawa-go and Mount Haruna, for place_models.py, like place_models_north.py."""
import math
import place_models_north as north


def setup(names):
    globals().update({k: v for k, v in names.items() if not k.startswith("__") and k not in globals()})
    globals().update({k: getattr(north, k) for k in ("wall", "picture", "sign", "group")})


def begin(ns):
    global _n
    _n = ns


# ---- Aomori ----------------------------------------------------------------------------------------------
def nebuta(m, cell):
    """giant paper lantern on its float, with the people who pull it"""
    m.box(-5.4, 5.4, .9, 2.7, -3, 3, wall("FLOAT", -5.4, 5.4, .9, 2.7, -5.4, 5.4, "dark", True), .09)
    m.box(-4.6, 4.6, 0, .9, -2.4, 2.4, "black", 0)
    m.box(-6.0, 6.0, 2.7, 3.0, -3.4, 3.4, "black", .06)
    picture(m, cell, -6.6, 6.6, 2.9, 11.7, -3.5)
    for s in (-1, 1):  # its sides, seen while passing by
        m.panel([(s * 3.4, 2.9, -3.3), (s * 3.4, 2.9, 3.4), (s * 3.4, 8.4, 3.4), (s * 3.4, 8.4, -3.3)], T(cell, "x", *((-3.4, 3.4) if s > 0 else (3.4, -3.4)), 2.9, 8.4, SHADE, _n.UNLIT), (s, 0, 0))


def aomori(new):
    m = new("AO_HERO"); nebuta(m, "HERO")
    m = new("AO_DEMON"); nebuta(m, "DEMON")
    m = new("AO_DANCERS"); picture(m, "DANCERS", -4.8, 4.8, 0, 3.0, 0)
    m = new("AO_GOLDFISH")  # lanterns between two poles
    for x in (-3.4, 3.4):
        m.tube([(x, 0, 0), (x, 5.6, 0)], .09, "trunk", 4, .03)
    m.box(-3.4, 3.4, 5.3, 5.44, -.05, .05, "trunk", 0)
    for x in (-2.1, 0, 2.1):
        picture(m, "GOLDFISH", x - 1.05, x + 1.05, 3.2, 5.3, -.1 - abs(x) * .05)
    m = new("AO_LAMPS")
    for x in (-3.6, 3.6):
        m.tube([(x, 0, 0), (x, 4.4, 0)], .08, "trunk", 4, .03)
    picture(m, "LAMPS", -3.6, 3.6, 2.6, 4.4, 0)
    for name, cell in (("AO_SHOP", "SHOP"), ("AO_SHOP2", "SHOP2")):
        m = new(name)
        m.box(-6, 6, 0, 7.4, -4.4, 4.4, wall(cell, -6, 6, 0, 7.4, -6, 6, "night2", True), .09); m.box(-6.3, 6.3, 7.4, 7.8, -4.7, 4.7, "dark", .06)
    m = new("AO_DELTA")  # triangular tower over the harbour
    p = [(-13, 0, -4), (13, 0, -4), (0, 27, -4), (-13, 0, 4), (13, 0, 4), (0, 27, 4)]
    m.part(p, [(0, 1, 2), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (0, 2, 5, 3)], lambda n, c: T("DELTA", "z", -13, 13, 0, 27, cap=_n.UNLIT) if abs(n.z) > .5 else "white" if n.y > -.5 else "dark", .12)
    m.tube([(0, 27, 0), (0, 33, 0)], [.3, .1], "white", 4, .05); m.box(-.4, .4, 33, 33.8, -.4, .4, "red", 0)
    m.box(-15, 15, 0, 2.6, -6.4, -4, wall("DELTA", -15, 15, -20, 7, -13, 13, "white", True), .08)
    m = new("AO_FERRY")  # old railway ferry at its last berth
    m.loft([(-15, [(.2, -.8), (.8, 4.6)]), (-9, [(3.2, -.8), (3.7, 3.9)]), (12, [(3.2, -.8), (3.7, 3.6)]), (15, [(2.6, 0), (3.2, 3.6)])], lambda n, c: T("HULL", "x", *((-15, 15) if n.x > 0 else (15, -15)), -.8, 4.0) if abs(n.x) > .6 else "cream", .1)
    m.box(-2.8, 2.8, 3.6, 5.8, -7, 10, wall("HULL", -4, 4, -.4, 7.4, -8, 11, "white", True), .08); m.box(-2.4, 2.4, 5.8, 7.6, -6.4, -3.4, lambda n, c: "lamp" if n.z < -.5 else "white", .07)
    for z in (0, 5):
        m.cyl("y", 0, 7.2, z, 1.0, 1.4, "yellow", 8, .07); m.cyl("y", 0, 8.4, z, 1.02, .25, "black", 8, 0)
    for z in (-8, 9):
        m.tube([(0, 3, z), (0, 11, z)], [.14, .07], "yellow", 4, .03)
    board(new("AO_SIGN"))


# ---- Shirakawa-go -----------------------------------------------------------------------------------------
def gassho(m, w, d, h, rise, x=0.0, z=0.0, along="z"):
    """steep thatched house. along z: its point is seen from the road; along x: its roof is"""
    G = (lambda a, y, b: (x + a, y, z + b)) if along == "z" else (lambda a, y, b: (x + b, y, z + a))
    face, side, lo, hi = ("z", "x", z - d, z + d) if along == "z" else ("x", "z", x - d, x + d)
    mid = x if along == "z" else z
    p = [G(a, y, b) for b in (-d, d) for a, y in ((-w, 0), (w, 0), (w, h), (0, h + rise * .95), (-w, h))]
    def pick(n, c):
        k = abs(n.z if along == "z" else n.x)
        return T("GABLE", face, mid - w * 1.08, mid + w * 1.08, 0, h + rise, cap=_n.UNLIT) if k > .6 else "dark" if n.y < -.5 else T("SIDE", side, lo, hi, 0, h, SHADE, _n.UNLIT)
    m.part(p, [(0, 1, 2, 3, 4), (5, 6, 7, 8, 9)] + [(k, (k + 1) % 5, 5 + (k + 1) % 5, 5 + k) for k in range(5)], pick, .09)
    over, e, t = d + 1.2, w + 1.5, .95  # the two slopes, a metre thick
    for s in (-1, 1):
        q = [G(s * a, y, b) for b in (-over, over) for a, y in ((0, h + rise), (e, h - 1.0), (e + .1, h - .1), (0, h + rise + t * 1.7))]
        m.part(q, _n.BOX, lambda n, c: T("THATCH", side, lo - 1.2, hi + 1.2, h - 1.0, h + rise + 1.6) if n.y > .15 else "white" if abs(n.z if along == "z" else n.x) > .6 else "trunk", .1)


def shirakawa(new):
    m = new("SG_HOUSE"); gassho(m, 5.4, 6.5, 2.7, 8.6)
    m = new("SG_HOUSE2"); gassho(m, 5.0, 7.5, 2.6, 7.8, along="x")
    m = new("SG_HOUSES"); gassho(m, 5.6, 6.5, 2.7, 9.0); gassho(m, 3.4, 4.2, 2.0, 5.2, x=10.6, z=-1.5)
    m = new("SG_CEDARS"); group(m, "CEDAR", ((-4.8, 2, 6.0, 12), (-1.0, -2.5, 7.4, 15.5), (3.0, 1.5, 6.6, 13.5), (6.4, -1.4, 5.4, 11)), .25)
    m = new("SG_CEDAR"); cards(m, "CEDAR", 0, 0, 6.4, 13)
    m = new("SG_LAMPS")  # snow huts with a candle
    for x, z, h in ((-1.9, 0, 1.5), (0, -.5, 1.8), (1.9, .2, 1.4)):
        picture(m, "SNOWLAMP", x - h / 2, x + h / 2, 0, h, z)
    m = new("SG_MILL")  # water mill
    house(m, 2.6, 2.4, 2.6, 2.6, "SIDE", "SIDE", "THATCH", along="z", over=.9)
    n = 10
    m.cyl("x", -3.4, 1.9, 0, 2.0, .35, "trunk", 12, .08); m.cyl("x", -3.4, 1.9, 0, 1.5, .37, "dark", 12, 0); m.cyl("x", -3.4, 1.9, 0, .35, .5, "trunk", 6, .04)
    for k in range(n // 2):
        a = k * math.pi / (n // 2)
        m.tube([(-3.78, 1.9 - 1.9 * math.sin(a), -1.9 * math.cos(a)), (-3.78, 1.9 + 1.9 * math.sin(a), 1.9 * math.cos(a))], .08, "trunk", 4, 0)
    m = new("SG_TEA"); gassho(m, 3.4, 4.0, 2.2, 5.0); sign(m, "TEA", 4.2, 7.6, 1.4, 2.9, -4.4, "trunk", .05)
    for x in (4.5, 7.3):
        m.tube([(x, 0, -4.2), (x, 3.2, -4.2)], .1, "trunk", 4, .03)
    m = new("SG_BRIDGE")  # footbridge over the river, to the village
    for x in (-1.5, 1.5):
        m.box(x - .3, x + .3, -4, 6.4, -.5, .5, "concrete", .06)
    m.box(-1.9, 1.9, 6.2, 6.8, -.5, .5, "concrete", .06); m.box(-1.2, 1.2, .2, .5, -.6, 26, "white", .05)
    for x in (-1.3, 1.3):
        m.tube([(x, 6.3, 0), (x, 3.2, 7), (x, 1.9, 14), (x, 2.2, 20), (x, 3.6, 26)], .08, "grey", 4, .02)
        for z, y in ((4, 4.6), (9, 2.8), (14, 1.9), (20, 2.2)):
            m.box(x - .04, x + .04, .5, y, z - .04, z + .04, "grey", 0)
    board(new("SG_SIGN"))


# ---- Mount Haruna -----------------------------------------------------------------------------------------
def haruna(new):
    m = new("HR_MAPLE"); cards(m, "MAPLE", 0, 0, 8.4, 8.4)
    m = new("HR_MAPLES"); group(m, "MAPLE", ((-3.8, 1.5, 9.0, 9.0), (3.4, -1.2, 8.4, 8.0)))
    m = new("HR_CEDARS"); group(m, "CEDAR", ((-4.6, 2, 7, 13), (-1.4, -2.5, 8.4, 16), (2.2, 1.5, 7.6, 14.5), (5.6, -1.4, 6.4, 12)), .25)
    m = new("HR_CHEVRON")
    for x in (-2.0, 2.0):
        m.tube([(x, 0, .1), (x, 1.6, .1)], .09, "grey", 4, .03)
    sign(m, "CHEVRON", -2.7, 2.7, 1.1, 2.9, 0, "grey", .06)
    m = new("HR_HAIRPIN"); m.tube([(0, -1, .1), (0, 4.6, .1)], .09, "grey", 5, .03); picture(m, "HAIRPIN", -1.25, 1.25, 1.9, 5.0, 0)
    m = new("HR_FANS")  # spectators and their banners
    picture(m, "FANS", -4.6, 4.6, 0, 3.4, 0)
    for x in (-5.4, 5.3):
        m.tube([(x, 0, .1), (x, 5.8, .1)], .06, "white", 4, .02); picture(m, "BANNER", x, x + 1.4, 1.6, 5.6, 0)
    m = new("HR_TOFU"); house(m, 5.4, 4, 5.8, 2.2, "TOFU", "TOFU", "ROOF", over=.6)
    m = new("HR_INN"); house(m, 6.4, 4.6, 7.4, 2.6, "INN", "INN", "ROOF", over=.9)
    for x in (-5, 5):
        m.box(x - .5, x + .5, 2.0, 3.7, -5.5, -4.7, lambda n, c: T("LANTERN", "z", x - .5, x + .5, 2.0, 3.7, cap=_n.UNLIT) if abs(n.z) > .5 else "lamp", .05)
    m = new("HR_STEPS")  # the long stone steps between the inns
    m.part([(-3, 0, -9), (3, 0, -9), (3, 9, 9), (-3, 9, 9), (-3, 0, 9), (3, 0, 9)], [(0, 1, 2, 3), (2, 3, 4, 5), (0, 3, 4), (1, 2, 5), (0, 1, 5, 4)], lambda n, c: T("STEPS", "z", -3, 3, 0, 9) if n.y > .3 else "concrete", .08)
    for s in (-1, 1):
        house(m, 3.4, 3.4, 6.4, 2.2, "INN", "INN", "ROOF2" if s < 0 else "ROOF", x=s * 7.0, z=-5, along="z"); house(m, 3.4, 3.4, 6.4, 2.2, "INN", "INN", "ROOF" if s < 0 else "ROOF2", x=s * 7.0, z=4, y=4.6, along="z")
        for q in range(3):
            y, z = 1.2 + q * 3, -6.6 + q * 6
            m.box(s * 3.1 - .4, s * 3.1 + .4, y + 1.2, y + 2.6, z - .4, z + .4, lambda n, c: T("LANTERN", "z", s * 3.1 - .4, s * 3.1 + .4, y + 1.2, y + 2.6, cap=_n.UNLIT) if abs(n.z) > .5 else "lamp", .04)
    torii(m, 2.0, 5.0, .24, z=-9.4)
    m = new("HR_SWANS")
    for x, z, h in ((-2.6, 0, 3.0), (1.2, 1.2, 3.0), (4.4, -.6, 2.8)):
        picture(m, "SWAN", x - h / 2, x + h / 2, -.2, h - .2, z)
    board(new("HR_SIGN"))


PLACE = dict(AOMORI=aomori, SHIRAKAWA=shirakawa, HARUNA=haruna)
