"""More models for the places of the south and of the Pacific coast, on the pages of paint_places_shore.py: houses, streets of
shops, trees and what is found nowhere else. Built with the shapes of place_models_rich.py, so each has a plain version
(..._FAR) for the distance. Same rules: origin on the ground of the place, the road runs along z and is seen from -z."""
import math
import place_models_rich as rich
from place_models_rich import body, gable_roof, pent, aerial, cooler, hedge, hedge_across, lantern, face, tree

UNLIT = 3
_g = {}
rich.GLOW.setdefault("CUBE", rich.GLOW["HOME_C"])


def T(*a, **k):
    return rich.T(*a, **k)


def hip_roof(*a, **k):
    return _g["hip_roof"](*a, **k)


def tower(*a, **k):
    return _g["tower"](*a, **k)


def flat(m, cell, x0, x1, y0, y1, z=0.0, back=True):
    """a picture standing across the road"""
    m.panel([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], T(cell, "z", x0, x1, y0, y1, cap=UNLIT), (0, 0, -1))
    if back:
        m.panel([(x0, y0, z + .1), (x1, y0, z + .1), (x1, y1, z + .1), (x0, y1, z + .1)], T(cell, "z", x0, x1, y0, y1, (196, 192, 220), UNLIT), (0, 0, 1))


# ---- shapes shared by several places --------------------------------------------------------------------------
def homes(new, a, b, roof2="ROOF", cell="HOME", wall=True, plant=None):
    """two houses of two floors: a long one with a lower wing, and one with its gable to the road"""
    def one(m, far):
        body(m, -5.2, 4.4, 0, 5.4, -3.2, 3.8, cell, cell, .065, far=far); gable_roof(m, -5.2, 4.4, -3.2, 3.8, 5.4, 2.3, "ROOF", "GABLE", far=far)
        body(m, 1.6, 7.0, 0, 2.9, -5.8, -1, cell, cell, .055, glow=False); gable_roof(m, 1.6, 7.0, -5.8, -1, 2.9, 1.8, "ROOF", "GABLE", "z", .6, far=far)
        pent(m, -5.8, 1.4, -4.7, -3.2, 2.5, .8, "ROOF")
        if wall: hedge_across(m, -7.6, 0, -7.2)
        if plant: tree(m, plant, -7.6, -1.6, 5.4, 6.4, one=1)
        if not far: aerial(m, -3.0, 7.4, .4); cooler(m, .6, 3.4, -3.5)
    rich.both(new, a, one)

    def two(m, far):
        body(m, -4.2, 4.2, 0, 5.4, -4.2, 4.2, cell, cell, .065, (255, 246, 232), far=far); gable_roof(m, -4.2, 4.2, -4.2, 4.2, 5.4, 2.5, roof2, "GABLE", "z", far=far)
        pent(m, -4.6, 4.6, -5.6, -4.2, 2.6, .8, roof2)
        if wall: hedge_across(m, 1.2, 7.2, -7.0)
        if plant: tree(m, plant, 7.0, -2.4, 5.0, 5.8, one=-1)
        if not far:
            m.box(-7.0, -4.6, 2.4, 2.6, -4.4, .6, "cream", .04); m.box(-6.9, -6.7, 0, 2.4, -4.2, -4.0, "grey", .03); aerial(m, 1.6, 7.0, 1.2)
    rich.both(new, b, two)


def street(new, name, H, roofs, sign=None, lamps=False, side="HOME", blocks=None):
    """four shops side by side along the road, awnings, hanging signs. blocks: picture of the floors above, for a city"""
    L, w = 5.4, 4.4

    def shape(m, far):
        for k in range(4):
            z0, z1, h = -2 * L + k * L, -L + k * L, H[k]
            m.box(-w, w, 0, h, z0, z1, lambda n, c: "dark" if n.y > .5 else T("SHOPS", "x", -2 * L, 2 * L, 0, 6.4) if n.x > .5 else T("SHOPS", "x", 2 * L, -2 * L, 0, 6.4) if n.x < -.5 else T(side, "z", -w, w, 0, h), .06)
            for s in () if far else (-1, 1):
                j = k if s > 0 else 3 - k
                for lo, hi in ((.05, .34), (.46, .66)):
                    m.panel([(s * (w + .03), 6.4 * lo, z0 + .1), (s * (w + .03), 6.4 * lo, z1 - .1), (s * (w + .03), 6.4 * hi, z1 - .1), (s * (w + .03), 6.4 * hi, z0 + .1)], T("SHOPS", "x", *((-2 * L, 2 * L) if s > 0 else (2 * L, -2 * L)), 0, 6.4, cap=UNLIT), (s, 0, 0))
                x0, x1 = sorted((s * w, s * (w + 1.2)))
                m.box(x0, x1, 2.5, 2.72, z0 + .15, z1 - .15, ("flap", "blue", "green", "yellow")[j], .04)
                if lamps:
                    lantern(m, s * (w + .7), 3.6, (z0 + z1) / 2, .36)
            if blocks and h > 6.4:
                for s in (-1, 1):
                    m.panel([(s * (w + .04), 6.4, z0), (s * (w + .04), 6.4, z1), (s * (w + .04), h, z1), (s * (w + .04), h, z0)], T(blocks, "x", z0, z1, h - 14, h, cap=UNLIT), (s, 0, 0))
                m.panel([(-w, 6.4, z0 - .04), (w, 6.4, z0 - .04), (w, h, z0 - .04), (-w, h, z0 - .04)], T(blocks, "z", -w, w, h - 14, h, (206, 200, 232), UNLIT), (0, 0, -1))
            if roofs[k] == "flat":
                if not far: m.box(-w - .1, w + .1, h, h + .45, z0, z1, "grey", .05); m.box(-1.2, 1.4, h + .4, h + 1.8, z0 + 1.2, z0 + 3.4, "cream", .05)
            else:
                gable_roof(m, -w, w, z0 + .2, z1 - .2, h, 1.7, roofs[k], "GABLE", over=.35, far=far)
        if sign:
            for s in (-1, 1):
                x0, x1 = sorted((s * 4.5, s * 5.9))
                m.box(x0, x1, 3.4, 7.6, -2.2, -1.95, lambda n, c: T(sign, "z", x0, x1, 3.4, 7.6, cap=UNLIT) if n.z < -.5 else "red", .05)
    rich.both(new, name, shape)


def grove(new, name, spec):
    """trees that hide each other as little as possible: (cell, x, z, width, height)"""
    m = new(name)
    for k, (c, x, z, w, h) in enumerate(spec):
        tree(m, c, x, z, w, h, one=1 if k % 2 == 0 else -1, turn=.2, col=(255, 255, 255) if k % 2 == 0 else (232, 236, 222))


def roadwall(new, name, h=1.7):
    rich.both(new, name, lambda m, far: hedge(m, 0, -6, 6, h))


# ---- Shikoku ---------------------------------------------------------------------------------------------------
def shikoku(new):
    homes(new, "SK_HOME", "SK_HOME2", plant="TREE")
    street(new, "SK_SHOPS", (6.4, 6.9, 6.4, 7.2), ("ROOF", "ROOF", "ROOF", "ROOF"), "NOBORI", True)
    grove(new, "SK_OAKS", (("TREE", -2.6, 1.2, 6.4, 7.6), ("TREE", 2.6, -1, 5.4, 6.2)))
    grove(new, "SK_PINES", (("PINE", -2.8, 1, 7.4, 6.6), ("PINE", 3.0, -1, 6.4, 5.6))); roadwall(new, "SK_WALL")

    def inn(m, far):  # wooden inn of the hot springs: three floors, one gable over the door, lanterns
        body(m, -7.5, 7.5, 0, 6.4, -4, 4, "BATH", "BATH", .07); pent(m, -8.2, 8.2, -5.6, -4, 3.0, .8, "ROOF")
        body(m, -6.4, 6.4, 6.4, 9.4, -3.2, 3.6, "BATH", "BATH", .06); m.box(-8, 8, 6.2, 6.5, -4.6, 4.4, "dark", .05); gable_roof(m, -6.4, 6.4, -3.2, 3.6, 9.4, 2.6, "ROOF", "GABLE", over=1.1, far=far)
        body(m, -2.4, 2.4, 0, 4.2, -6.8, -4, "SHOP", "BATH", .05); gable_roof(m, -2.4, 2.4, -6.8, -4, 4.2, 1.9, "ROOF", "GABLE", "z", .8, far=far)
        for x in () if far else (-6.4, -4.4, 4.4, 6.4): lantern(m, x, 2.3, -5.9, .42)
        tree(m, "PINE", -9.6, -4.4, 5.6, 5.0)
    rich.both(new, "SK_INN", inn)

    def pagoda(m, far):
        y, w = 1.0, 3.1
        m.box(-4.0, 4.0, 0, 1, -4.0, 4.0, "concrete", .07)
        for k in range(5):
            h = 2.9 - k * .1
            m.box(-w, w, y, y + h, -w, w, lambda n, c: face("GATE", n, -w, w, y, y + h, -w, w) if abs(n.y) < .5 else "dark", .06); hip_roof(m, w + 2.0, w + 2.0, y + h - .3, 1.4, .5, ink=.07)
            y += h + .9; w *= .91
        m.tube([(0, y - .4, 0), (0, y + 5, 0)], [.16, .06], "orange", 5, .04)
        for k in () if far else range(5): m.cyl("y", 0, y + 1.0 + k * .7, 0, .5 - k * .05, .07, "gold", 7, .03)
        tree(m, "TREE", -7.4, 1.4, 6.6, 7.8, one=1)
    rich.both(new, "SK_PAGODA", pagoda)

    def toro(m, far):  # stone lanterns on the way to the temple, a stone jizo with its red bib
        for x, z in ((-1.6, -3.4), (1.6, -3.4), (-1.6, 3.4), (1.6, 3.4)):
            m.box(x - .5, x + .5, 0, .35, z - .5, z + .5, "concrete", .03); m.cyl("y", x, 1.1, z, .2, .8, "concrete", 6, .03)
            m.box(x - .42, x + .42, 1.9, 2.6, z - .42, z + .42, lambda n, c: "lamp" if abs(n.y) < .5 else "concrete", .03); hip_roof(m, .8, .8, 2.6, .55, .2, ink=.04, x=x, z=z)
        if not far:
            m.cyl("y", 0, .9, 0, .42, .8, "grey", 7, .04, r2=.3); m.ball(0, 2.0, 0, .38, 1, "grey", 1, .04); m.box(-.36, .36, 1.1, 1.6, -.5, -.3, "flap", .02)
    rich.both(new, "SK_TORO", toro)
    m = new("SK_WHIRL"); m.panel([(-7, 0, -7), (7, 0, -7), (7, 0, 7), (-7, 0, 7)], T("WHIRL", "y", -7, 7, -7, 7, cap=UNLIT), (0, 1, 0))


# ---- Fukuoka -----------------------------------------------------------------------------------------------------
def fukuoka(new):
    homes(new, "FK_HOME", "FK_HOME2", wall=False, plant="WILLOW")
    street(new, "FK_SHOPS", (15, 9.5, 19, 12.5), ("flat",) * 4, "V_MOTSU", True, blocks="BLOCK")
    street(new, "FK_SHOPS2", (6.4, 7.0, 6.4, 6.6), ("ROOF", "ROOF", "ROOF", "ROOF"), None, True)
    grove(new, "FK_WILLOW", (("WILLOW", 0, 0, 6.4, 7.4),))

    def shrine(m, far):  # shrine of the festival, a rope of straw, two gingkos of lanterns
        m.box(-6.4, 6.4, 0, .9, -4, 4, "concrete", .06); body(m, -5, 5, .9, 4.6, -2.6, 3, "HOME", "HOME", .06, glow=False); m.box(-3.6, 3.6, 1.2, 4.0, -2.8, -2.6, "lamp", 0)
        for x in (-5.4, -1.9, 1.9, 5.4): m.box(x - .18, x + .18, .9, 4.6, -4.0, -3.7, "flap", .04)
        gable_roof(m, -5, 5, -3.6, 3, 4.6, 3.4, "ROOF", "GABLE", over=1.5, thick=.4, far=far); gable_roof(m, -2.4, 2.4, -5.6, -2, 4.9, 2.0, "ROOF", "GABLE", "z", .8, far=far)
        m.tube([(-2.6, 4.6, -4.5), (0, 4.0, -4.6), (2.6, 4.6, -4.5)], [.12, .26, .12], "cream", 6, .04)
        for x in () if far else (-7.6, 7.6):
            for y in (1.4, 2.6, 3.8): m.box(x - 1.2, x + 1.2, y, y + .9, -4.4, -4.0, lambda n, c: "lamp" if abs(n.z) > .5 else "dark", .04)
        for x in (-7.6, 7.6): m.box(x - .1, x + .1, 0, 5.2, -4.0, -3.8, "trunk", 0)
        _g["torii"](m, 2.4, 5.4, .24, x=0, z=-9)
    rich.both(new, "FK_SHRINE", shrine)

    def mall(m, far):  # terraces that step back round an open-air stage
        for k, (w, d) in enumerate(((11, 6), (10, 5), (8.6, 4), (6.8, 3))):
            y = k * 4.4
            m.box(-w, w, y, y + 4.4, -d, 6, lambda n, c: face("MALL", n, -11, 11, y - (k % 2) * 4.4, y + 17.6 - (k % 2) * 4.4, -8, 8, cap=UNLIT) if abs(n.y) < .5 else "green", .08)
        m.cyl("y", 9.4, 11, -3, 2.2, 11, lambda n, c: "blue" if abs(n.y) < .5 else "cream", 10, .09); m.ball(9.4, 22.6, -3, 2.0, .7, "gold", 1, .06)
        if not far:
            for x in (-8, -4, 0, 4): m.ball(x, 4.9, -5.5, .8, .8, "green", 1, .04)
            m.box(-9, 5, 1.2, 3.2, -6.2, -6.0, "lamp", 0)
    rich.both(new, "FK_MALL", mall)

    def dome(m, far):  # stadium with its steel roof and a ring of light
        n = 9 if far else 14
        r = [(13.5, 0), (14.4, 5.4), (13.4, 7.4), (10, 10.4), (5.4, 12.6), (1.2, 13.4)]
        p = [(q * math.cos(2 * math.pi * k / n), y, q * math.sin(2 * math.pi * k / n)) for q, y in r for k in range(n)]
        f = [(a * n + k, a * n + (k + 1) % n, a * n + n + (k + 1) % n, a * n + n + k) for a in range(len(r) - 1) for k in range(n)] + [tuple(range(n)), tuple(len(p) - n + k for k in range(n))]
        m.part(p, f, lambda q, c: T("MALL", "z", -14, 14, 0, 16, cap=UNLIT) if c.y < 4 and abs(q.z) > .4 else "orange" if c.y < 4 else "cyan" if c.y < 6.6 else "grey" if c.x * c.z > 0 else "white", .11)
        m.box(-4.6, 4.6, 5.0, 7.6, -14.8, -14.2, lambda q, c: T("RAMEN", "z", -4.6, 4.6, 5.0, 7.6, cap=UNLIT) if q.z < -.5 else "dark", .06)
    rich.both(new, "FK_DOME", dome)
    m = new("FK_BOAT"); flat(m, "BOAT", -7.5, 7.5, -.5, 4.6)
    m = new("FK_RUN")  # festival team carrying its float along the road; the float is FK_YAMA
    for z, x in ((-6.4, -.6), (5.6, .6)): flat(m, "RUNNERS", x - 4.6, x + 4.6, -.1, 3.8, z)


# ---- Nagasaki ----------------------------------------------------------------------------------------------------
def nagasaki(new):
    homes(new, "NG_HOME", "NG_HOME2", "ROOF2", wall=False, plant="TREE")
    street(new, "NG_SHOPS", (6.4, 8.4, 6.4, 7.2), ("ROOF2", "flat", "ROOF2", "ROOF2"), None, True)
    grove(new, "NG_TREES", (("TREE", -2.4, 1, 6.2, 7.4), ("TREE", 2.8, -1, 5.2, 6)))

    def steps(m, far):  # three terraces of houses and the stairs between them
        for k, (x, w) in enumerate(((-3.6, 4.0), (3.4, 4.2), (-2.4, 4.4))):
            y, z = k * 4.2, k * 5.4
            m.box(-9, 9, y - 4.2 if k else 0, y + .4, z - 3.2, z + 5, lambda n, c: T("STONES", "z", -9, 9, y - 9, y + 9) if abs(n.z) > .5 else T("STONES", "x", -9, 9, y - 9, y + 9) if abs(n.x) > .5 else "green", .07)
            body(m, x - w, x + w, y + .4, y + 5.2, z - 1.8, z + 3.4, "HOME", "HOME", .055, far=far); gable_roof(m, x - w, x + w, z - 1.8, z + 3.4, y + 5.2, 1.9, ("ROOF", "ROOF2", "ROOF")[k], "GABLE", ("x", "z", "x")[k], .6, far=far)
        for k in () if far else range(7): m.box(6.6 - 13.2 * (k > 3), 8.6 - 13.2 * (k > 3), .4 + k * 1.15, .8 + k * 1.15, -4.2 + k * 1.5, -2.8 + k * 1.5, "concrete", .03)
        tree(m, "TREE", 8.8, 3.4, 6.0, 7.2, y=4.4, one=1)
    rich.both(new, "NG_STEPS", steps)
    m = new("NG_CRANE"); flat(m, "CRANE", -15, 15, -.5, 25)

    def slip(m, far):  # shipyard hall, red doors, a hull on its slip
        m.box(-8, 8, 0, 8, -5, 6, lambda n, c: "flap" if abs(n.z) > .5 else "grey", .08); gable_roof(m, -8, 8, -5, 6, 8, 2.4, "ROOF2", "GABLE", "z", .5, far=far)
        m.box(-5, 5, 0, 6.6, -5.2, -5, "lamp", 0)
        m.loft([(-9.4, [(.3, .6), (2.0, 5.4)]), (-6.8, [(1.7, .5), (3.0, 4.8)]), (2, [(2.0, .5), (3.2, 4.8)])], "blue", .08)
        for x in () if far else (-4.6, -2.3, 0, 2.3, 4.6): m.box(x - .12, x + .12, 0, 6.6, -5.3, -5.2, "dark", 0)
        for x in (-3.4, 3.4): m.tube([(x, 0, -7), (x * .75, 3.6, -7)], .16, "yellow", 4, .03)
    rich.both(new, "NG_SLIP", slip)
    m = new("NG_FLOAT")  # five paper lanterns drifting together
    for x, z, h in ((-2.2, .6, 1.5), (-.6, -.8, 1.7), (1.0, .5, 1.5), (2.4, -.5, 1.6), (.2, 1.8, 1.4)): flat(m, "FLOAT", x - h * .38, x + h * .38, 0, h, z, False)


# ---- Kagoshima ---------------------------------------------------------------------------------------------------
def kagoshima(new):
    homes(new, "KG_HOME", "KG_HOME2", plant="TREE")
    street(new, "KG_SHOPS", (6.4, 6.8, 6.4, 7.4), ("ROOF", "ROOF", "flat", "ROOF"), "IMO")
    grove(new, "KG_TREES", (("TREE", -2.6, 1, 7.2, 8.4), ("TREE", 2.8, -1, 5.6, 6.6))); roadwall(new, "KG_WALL", 2.5)

    def gate(m, far):  # gate of a warrior's house, its garden pine behind
        for x in (-2.2, 2.2): m.box(x - .3, x + .3, 0, 3.8, -.3, .3, "trunk", .05)
        m.box(-3.0, 3.0, 3.2, 3.8, -.4, .4, "trunk", .05); gable_roof(m, -3.0, 3.0, -1.0, 1.0, 3.8, 1.3, "ROOF", "GABLE", over=.6, far=far)
        for a, b in ((-9.4, -2.4), (2.4, 9.4)): hedge_across(m, a, b, 0, 2.5, .5)
        m.box(-1.9, 1.9, 0, 2.9, .2, .3, "trunk", 0)
        body(m, -5, 5, 0, 3.4, 7, 13, "HOUSE", "HOUSE", .06, glow=False); hip_roof(m, 6.6, 4.6, 3.3, 3.2, .4, ink=.08, z=10); tree(m, "TREE", 7.2, 3.4, 6.0, 7.0, one=1)
    rich.both(new, "KG_GATE", gate)

    def spa(m, far):  # hall of the hot sand baths, open on the bathers
        m.box(-7, 7, 0, .5, -5, 4, "concrete", .05); m.box(-6.6, 6.6, .5, 4.6, -1, 3.6, lambda n, c: face("SAND", n, -6.6, 6.6, .5, 4.6, -5, 5, cap=UNLIT) if abs(n.y) < .5 else "trunk", .06)
        for x in (-6.6, -2.2, 2.2, 6.6): m.box(x - .16, x + .16, .5, 4.4, -4.6, -4.3, "trunk", .04)
        hip_roof(m, 8.2, 6.0, 4.4, 2.6, .5, ink=.08); m.box(-3, 3, 6.9, 8.6, -1.2, 1.2, "cream", .05); hip_roof(m, 3.8, 2.0, 8.5, 1.1, .5, ink=.06)
        for x in () if far else (-4.4, 0, 4.4): lantern(m, x, 3.5, -4.9, .4)
    rich.both(new, "KG_SPA", spa)

    def ash(m, far):  # buried up to its lintel by the ash of a past eruption: only the top of a torii shows
        m.ball(0, -.6, 0, 6.4, .22, "grey", 2, .06, .05); _g["torii"](m, 3.0, 2.2, .34, "concrete", .07)
        for x, z, r in ((-4.2, -1.8, .9), (3.8, 1.2, 1.2), (4.6, -1.6, .6)): m.ball(x, r * .5, z, r, .8, "police", 1, .05, .2)
    rich.both(new, "KG_BURIED", ash)
    m = new("KG_BOMB")  # burning stone thrown by the volcano
    m.ball(0, 0, 0, .8, 1, "orange", 1, .1, .25)


# ---- Okinawa -----------------------------------------------------------------------------------------------------
def okinawa(new):
    street(new, "OK_SHOPS", (6.4, 8.6, 7.0, 9.6), ("flat",) * 4, None, False, "CUBE")

    def cube(m, far):  # concrete house of the island: flat roof, water tank, outside stairs, a lion on the wall
        body(m, -4.8, 4.8, 0, 6.2, -4, 4, "CUBE", "CUBE", .065, far=far); m.box(-5.2, 5.2, 6.2, 6.6, -4.6, 4.4, "cream", .05); m.box(-5.2, 5.2, 3.0, 3.3, -5.4, -4, "cream", .05)
        m.box(4.8, 7.4, 0, 3.1, -4.4, 2, "concrete", .05, top=(0, 3.6, 0)); m.cyl("y", 2.2, 8.4, 1, 1.2, 1.1, "white", 9, .06)
        if not far:
            for a in (-1, 1):
                for b in (-1, 1): m.box(2.2 + a * .8 - .08, 2.2 + a * .8 + .08, 6.6, 7.4, 1 + b * .8 - .08, 1 + b * .8 + .08, "grey", .02)
            aerial(m, -2.6, 6.6, 1.6); cooler(m, -3.4, 3.6, -4.3)
        m.box(-8, -1.8, 0, 1.7, -7.2, -6.6, lambda n, c: face("GUSUKU", n, -8, 0, 0, 3.6, -7, 0) if abs(n.y) < .5 else "cream", .05); flat(m, "SHISA", -3.2, -1.9, 1.7, 3.3, -6.9)
    rich.both(new, "OK_CUBE", cube)

    def gusuku(m, far):  # curved rampart of an old castle, with its arched gate
        P = [(-13, 3.4), (-9, .4), (-4.4, -.6), (-1.9, -.6)]
        for s in (-1, 1):
            for (xa, za), (xb, zb) in zip(P, P[1:]):
                q = [(s * xa, 0, za), (s * xb, 0, zb), (s * xb, 0, zb + 2), (s * xa, 0, za + 2)]
                m.part(q + [(x * .985, 6.6, z + .3 if i < 2 else z - .3) for i, (x, y, z) in enumerate(q)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], lambda n, c: T("GUSUKU", "z", s * xa, s * xa + s * 9, 0, 6.6) if abs(n.y) < .5 else "cream", .08)
        m.box(-2.4, 2.4, 4.6, 7.4, -.9, 1.5, lambda n, c: face("GUSUKU", n, -4.5, 4.5, 4, 10.6, -4, 4) if abs(n.y) < .5 else "cream", .07); m.box(-1.9, 1.9, 0, 4.6, .9, 1.0, "night", 0)
        tree(m, "BANYAN", 8.2, 4.6, 9, 7.6, y=2.4, one=1)
    rich.both(new, "OK_GUSUKU", gusuku)
    grove(new, "OK_BANYAN", (("BANYAN", 0, 0, 10.5, 8.6),))

    def wheel(m, far):  # sign and terrace of the harbour village: neon, umbrellas
        body(m, -6, 6, 0, 4.4, -3, 3, "SHOPS", "SOBA", .06, glow=False); m.box(-6.4, 6.4, 4.4, 4.9, -3.6, 3.2, "blue", .05)
        m.tube([(-4.4, 4.9, -2), (-4.4, 11, -2)], .16, "white", 5, .04); m.ball(-4.4, 10.2, -2, 1.7, 1, "red", 1, .07); m.box(-7.4, -1.4, 7.4, 8.2, -2.3, -2.0, "cyan", .05)
        for x in (-3.6, .6, 4.6):
            m.tube([(x, 0, -6), (x, 2.6, -6)], .06, "white", 4, 0); m.cyl("y", x, 2.9, -6, 1.5, .35, ("flap", "yellow", "blue")[int(x) % 3], 7, .05, r2=.1)
    rich.both(new, "OK_DINER", wheel)
    m = new("OK_REEF")  # rock of raised coral, eaten away by the waves at its foot
    m.ball(0, 1.6, 0, 3.6, .55, "green", 1, .08, .16); m.cyl("y", 0, .2, 0, 2.0, 1.0, "concrete", 7, .06, r2=3.0); m.ball(5.2, .8, 2, 1.7, .6, "green", 1, .06, .2); m.cyl("y", 5.2, -.2, 2, .9, .7, "concrete", 6, .05, r2=1.4)
    m = new("OK_WHALE")  # humpback, nose towards +y when it leaps; origin in its middle
    R = [(-9, .5, .4), (-6.6, 1.1, 1.0), (-3, 2.3, 2.2), (1.4, 2.9, 2.7), (5, 2.4, 2.1), (7.6, 1.3, 1.1), (8.8, .3, .4)]
    n = 8; p = [(w * math.cos(2 * math.pi * k / n), y, d * math.sin(2 * math.pi * k / n)) for y, w, d in R for k in range(n)]
    m.part(p, [(a * n + k, a * n + (k + 1) % n, a * n + n + (k + 1) % n, a * n + n + k) for a in range(len(R) - 1) for k in range(n)] + [tuple(range(n)), tuple(len(p) - n + k for k in range(n))], lambda q, c: "white" if c.x < -.9 and c.y > -4 else "police", .14)
    for z in (-1, 1): m.part([(0, 2.6, z * 2), (0, .8, z * 2), (.5, -2.6, z * 6.4), (.3, -1.6, z * 6.8), (.5, 2.6, z * 2), (.5, .8, z * 2)], [(0, 1, 2, 3), (4, 5, 2, 3), (0, 3, 4), (1, 2, 5), (0, 1, 5, 4)], "white", .08)
    m.box(-.2, .3, -10.6, -8.4, -3.2, 3.2, "police", .1, top=(0, 2.4, 2.4))


# ---- Yokohama ----------------------------------------------------------------------------------------------------
def yokohama(new):
    street(new, "YK_SHOPS", (6.4, 10.5, 7.0, 13), ("ROOF2", "flat", "ROOF2", "flat"), None, True, blocks="BLOCK")

    def villa(m, far):  # western house on the bluff: bay window, porch, chimney
        body(m, -5, 5, 0, 6.2, -3.6, 4, "HOME", "HOME", .065, far=far); gable_roof(m, -5, 5, -3.6, 4, 6.2, 3.2, "ROOF2", "GABLE", over=.6, far=far)
        body(m, 1.2, 4.6, 0, 6.2, -5.4, -3.4, "HOME", "HOME", .055, glow=False); m.cyl("y", 2.9, 7.6, -4.2, 2.4, 1.4, "green", 6, .07, r2=.1)
        m.box(-4.4, .4, 2.9, 3.2, -5.8, -3.6, "white", .05); m.box(2.6, 3.8, 8.2, 11, 1, 2, "flap", .06)
        for x in (-4.2, -2.0, .2): m.box(x - .1, x + .1, 0, 2.9, -5.7, -5.5, "white", .03)
        tree(m, "GINKGO", -8, -1.4, 5.2, 7.0, one=1); m.box(-9, 6, 0, .9, -7.6, -7.2, "white", .04)
    rich.both(new, "YK_VILLA", villa)

    def sail(m, far):  # hotel shaped like a sail, lit floors
        n = 5
        for k in range(n):
            y, h = k * 7.0, 7.0; a, b = 8.6 - k * k * .30, 8.6 - (k + 1) ** 2 * .30
            p = [(-8, y, -3), (a, y, -3), (a, y, 3), (-8, y, 3), (-8, y + h, -3), (b, y + h, -3), (b, y + h, 3), (-8, y + h, 3)]
            m.part(p, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], lambda q, c: face("BLOCK", q, -8, 8, y - 7, y + h, -8, 8, cap=UNLIT) if abs(q.z) > .5 else "white", .1)
    rich.both(new, "YK_SAIL", sail)
    m = new("YK_CABIN"); flat(m, "CABIN", -1.9, 1.9, -4.1, 0)
    m = new("YK_MAST"); m.tube([(0, 0, 0), (0, 15.5, 0)], [.42, .26], "white", 6, .06); m.box(-2.6, 2.6, 15.2, 15.7, -.3, .3, "white", .05)


# ---- the Wangan --------------------------------------------------------------------------------------------------
def wangan(new):
    def depot(m, far):  # warehouse of a haulier, a truck at the dock
        m.box(-11, 11, 0, 8.2, -5, 6, lambda n, c: face("DEPOT", n, -11, 11, 0, 8.2, -11, 11, cap=UNLIT) if abs(n.y) < .5 else "grey", .09); m.box(-11.3, 11.3, 8.2, 8.7, -5.3, 6.3, "yellow", .06); m.box(-11, 11, 3.4, 3.7, -7.0, -5, "grey", .05)
        for x, c in ((-5.4, "blue"), (7.8, "white")): m.box(x - 1.25, x + 1.25, .9, 3.3, -10.4, -5.2, c, .06); m.box(x - 1.2, x + 1.2, .5, 2.6, -12.4, -10.6, "flap", .06, top=(.1, .5, 0)); m.box(x - 1.1, x + 1.1, .1, .9, -11.8, -5.6, "tyre", 0)
        for x in () if far else (-8, -2, 4): m.box(x - .7, x + .7, 8.7, 9.6, -1, .6, "cream", .04)
    rich.both(new, "WG_DEPOT", depot)

    def hangar(m, far):
        m.box(-12, 12, 0, 9.6, -5, 6, lambda n, c: face("HANGAR", n, -12, 12, 0, 10.4, -12, 12, cap=UNLIT) if abs(n.y) < .5 else "grey", .1)
        ring = [(12.4 * math.cos(math.pi * k / 6), 9.6 + 3.4 * math.sin(math.pi * k / 6)) for k in range(7)]
        m.part([(x, y, z) for z in (-5.4, 6.4) for x, y in ring], [tuple(range(7)), tuple(range(7, 14)), (0, 6, 13, 7)] + [(k, k + 1, k + 8, k + 7) for k in range(6)], lambda n, c: "grey" if abs(n.z) < .5 else "blue", .09)
    rich.both(new, "WG_HANGAR", hangar)

    def airport(m, far):  # control tower
        m.cyl("y", 0, 11, 0, 1.7, 11, "white", 8, .09, r2=1.3); m.cyl("y", 0, 23.4, 0, 2.2, 1.4, "cream", 8, .08, r2=3.6); m.cyl("y", 0, 25.7, 0, 3.5, .9, "cyan", 8, .08, r2=3.9); m.cyl("y", 0, 27.0, 0, 4.0, .35, "blue", 8, .07); m.tube([(0, 27, 0), (0, 32, 0)], .1, "red", 4, .03)
        m.box(-5, 5, 0, 4, -3, 4, lambda n, c: "lamp" if n.z < -.5 else "concrete", .07)
    rich.both(new, "WG_CONTROL", airport)

    def castle(m, far):  # neon castle hotel
        m.box(-6, 6, 0, 12, -5, 5, lambda n, c: face("CASTLE", n, -6, 6, 0, 13, -6, 6, cap=UNLIT) if abs(n.y) < .5 else "grey", .08)
        for x, z, h in ((-6, -5, 14.5), (6, -5, 14.5), (0, 1, 17.5)):
            m.cyl("y", x, h / 2, z, 1.7, h / 2, "cream", 8, .07); m.cyl("y", x, h + 2, z, 2.2, 2.0, ("blue", "blue", "flap")[z > 0 and 2 or 0], 8, .07, r2=.08)
            if not far: m.cyl("y", x, h - .5, z, 1.8, .2, "red", 8, 0)
    rich.both(new, "WG_CASTLE", castle)

    def rack(m, far):  # pipes of the refinery on their steel frame, two columns
        m.box(-6, 6, 2.4, 9.4, -7, 7, lambda n, c: face("PIPES", n, -6, 6, 1, 9.4, -7, 7, cap=UNLIT) if abs(n.y) < .5 else "dark", .08)
        for x in (-5.6, 5.6):
            for z in (-6.6, 6.6): m.box(x - .25, x + .25, 0, 2.6, z - .25, z + .25, "grey", .04)
        for x, z, h, r in ((-2.6, 0, 21, 1.4), (2.4, 2, 16, 1.8)):
            m.cyl("y", x, h / 2 + 3, z, r, h / 2 - 3, "grey", 8, .08)
            for y in (1.0,) if far else (.45, .62, .8, 1.0): m.cyl("y", x, h * y, z, r + .45, .12, "sodium" if y == 1.0 else "dark", 8, .03)
    rich.both(new, "WG_RACK", rack)

    def stack(m, far):  # striped chimney
        n = 3 if far else 6; h = 21 / n
        for k in range(n): m.cyl("y", 0, h + k * h * 2, 0, 1.9 - k * .96 / n, h, "flap" if k % 2 else "white", 8, .09, r2=1.75 - k * .96 / n)
        for y in (21, 41.6): m.box(-1.9, 1.9, y, y + .4, -1.9, 1.9, "red", 0)
    rich.both(new, "WG_STACK", stack)
    m = new("WG_PLANE")  # airliner, gear down, coming in over the road; nose towards +z
    S = [(-19, .3, 2.4), (-14, 1.3, 1.0), (-8, 2.0, .3), (9, 2.0, .3), (14, 1.5, .1), (16.6, .4, -.1)]
    n = 8; p = [(r * math.cos(2 * math.pi * (k + .5) / n), y + r * math.sin(2 * math.pi * (k + .5) / n), z) for z, r, y in S for k in range(n)]
    m.part(p, [(a * n + k, a * n + (k + 1) % n, a * n + n + (k + 1) % n, a * n + n + k) for a in range(len(S) - 1) for k in range(n)] + [tuple(range(n)), tuple(len(p) - n + k for k in range(n))], lambda q, c: "blue" if c.y > 1.5 and c.z < -8 else "white", .12)
    for s in (-1, 1):
        m.part([(s * 1.6, -.6, 5), (s * 17, .9, -4), (s * 17, .9, -6), (s * 1.6, -.6, -3), (s * 1.6, .1, 5), (s * 17, 1.2, -4), (s * 17, 1.2, -6), (s * 1.6, .1, -3)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], "grey", .08)
        m.part([(s * .6, 2.2, -14), (s * 6.4, 2.8, -17.4), (s * 6.4, 2.8, -18.8), (s * .6, 2.2, -17.6), (s * .6, 2.6, -14), (s * 6.4, 3.0, -17.4), (s * 6.4, 3.0, -18.8), (s * .6, 2.6, -17.6)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], "grey", .06)
        m.cyl("z", s * 6.2, -1.5, 1.4, 1.15, 1.9, "white", 8, .07); m.cyl("z", s * 6.2, -1.5, -.6, .8, .12, "orange", 8, 0); m.box(s * 2.4 - .15, s * 2.4 + .15, -3.4, -.4, -1, -.7, "grey", 0); m.cyl("x", s * 2.4, -3.5, -.85, .7, .4, "tyre", 7, .03)
        m.box(s * 17 - .3, s * 17 + .3, .8, 1.4, -5.4, -4.8, "red" if s < 0 else "cyan", 0)
        m.panel([(s * 1.98, .6, -9), (s * 1.98, .6, 11), (s * 1.98, 1.1, 11), (s * 1.98, 1.1, -9)], "lamp", (s, 0, 0))
    m.part([(-.2, 2.4, -12.6), (.2, 2.4, -12.6), (.2, 2.4, -18.4), (-.2, 2.4, -18.4), (-.15, 9.4, -17.4), (.15, 9.4, -17.4), (.15, 9.4, -20), (-.15, 9.4, -20)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], "flap", .08)


# ---- Hamamatsu ---------------------------------------------------------------------------------------------------
def hamamatsu(new):
    homes(new, "HM_HOME", "HM_HOME2", wall=False, plant="PINE")
    street(new, "HM_SHOPS", (6.4, 8.6, 6.4, 7.0), ("ROOF", "flat", "ROOF", "flat"), "NOBORI2", True)
    grove(new, "HM_PINES", (("PINE", -3.0, 1.2, 8.0, 7.0), ("PINE", 3.2, -1, 6.6, 5.8)))

    def hotel(m, far):  # hotel of the lake: long, balconies of light, bath on the roof
        tower(m, 9, 15.6, 4.6, "HALL", 1); m.box(-9.4, 9.4, 15.6, 16.2, -5, 5, "white", .08); m.box(-10, 10, 0, 3.6, -6.4, 4.6, lambda n, c: "lamp" if n.z < -.5 else "concrete", .07); m.box(-10.6, 10.6, 3.6, 4.1, -7.2, 4.8, "white", .06)
        hip_roof(m, 4.4, 3.4, 16.2, 1.9, .4, ink=.07)
        for x in () if far else (-8, -4.8, -1.6, 1.6, 4.8, 8): m.box(x - .12, x + .12, 0, 3.6, -7, -6.8, "dark", 0)
        tree(m, "PINE", -12.4, -5, 6.2, 5.6)
    rich.both(new, "HM_HOTEL", hotel)

    def dune(m, far):  # sand combed by the wind, fences of straw
        m.ball(-2, -.9, 1, 8.6, .32, "cream", 2, 0, .04); m.ball(6.4, -.8, -1.4, 5.2, .36, "cream", 1, 0, .05)
        for k in range(7): x = -7 + k * 1.7; m.box(x - .7, x + .7, .4 + .9 * math.sin((k + 1) * .42), 1.9 + .9 * math.sin((k + 1) * .42), -4.6 + abs(k - 3) * .3, -4.45 + abs(k - 3) * .3, "trunk", .04)
    rich.both(new, "HM_DUNE", dune)

    def mill(m, far):  # wind turbine; its blades are HM_BLADES
        m.tube([(0, 0, 0), (0, 27, 0)], [1.0, .55], "white", 7, .1); m.box(-.8, .8, 26.4, 28.2, -1.6, 2.6, "white", .08); m.box(-.2, .2, 28.2, 28.6, 1, 1.4, "red", 0)
    rich.both(new, "HM_MILL", mill)
    m = new("HM_BLADES"); m.cyl("z", 0, 0, 0, .8, .5, "white", 7, .06)
    for k in range(3):
        a = k * 2.0944; c, s = math.cos(a), math.sin(a); q = lambda x, y, z: (x * c - y * s, x * s + y * c, z)
        m.part([q(-.5, .5, -.1), q(.7, .5, -.1), q(.9, 4, -.1), q(.1, 12.4, -.1), q(-.3, 12.4, -.1), q(-.4, 4, -.1), q(-.5, .5, .15), q(.7, .5, .15), q(.9, 4, .15), q(.1, 12.4, .15), q(-.3, 12.4, .15), q(-.4, 4, .15)], [(0, 1, 2, 3, 4, 5), (6, 7, 8, 9, 10, 11)] + [(i, (i + 1) % 6, 6 + (i + 1) % 6, 6 + i) for i in range(6)], "white", .08)
    m = new("HM_HUMP")  # the giant eel of the lake: one arch of its back
    P = [(-4.6, -1.4), (-3.4, 1.4), (-1.6, 3.0), (1.6, 3.0), (3.4, 1.4), (4.6, -1.4)]; m.tube([(x, y, 0) for x, y in P], [1.1, 1.3, 1.35, 1.35, 1.3, 1.1], lambda n, c: "cream" if n.y < -.4 else "police", 7, .1)
    for (x0, y0), (x1, y1) in zip(P[1:], P[2:-1]): m.part([(x0, y0 + 1.1, -.1), (x1, y1 + 1.1, -.1), (x1, y1 + 2.0, 0), (x0, y0 + 2.0, 0), (x0, y0 + 1.1, .1), (x1, y1 + 1.1, .1)], [(0, 1, 2, 3), (4, 5, 2, 3), (0, 3, 4), (1, 2, 5), (0, 1, 5, 4)], "blue", .04)
    m = new("HM_HEAD")
    m.tube([(1.8, -2, 0), (1.2, 1.6, 0), (-.4, 4.2, 0), (-3.0, 4.6, 0)], [1.2, 1.25, 1.3, .8], lambda n, c: "cream" if n.y < -.35 or n.x < -.8 and c.y < 3 else "police", 7, .1); m.ball(-2.8, 4.5, 0, 1.25, .72, "police", 1, .08)
    for z in (-1, 1): m.ball(-2.6, 5.1, z * .95, .42, 1, "yellow", 1, .05); m.ball(-2.8, 5.15, z * 1.25, .2, 1, "black", 1, 0); m.tube([(-3.6, 4.2, z * .7), (-5.2, 4.8, z * 1.6), (-6.0, 4.0, z * 1.9)], [.1, .07, .04], "police", 4, .03)


PLACE = dict(SHIKOKU=shikoku, FUKUOKA=fukuoka, NAGASAKI=nagasaki, KAGOSHIMA=kagoshima, OKINAWA=okinawa, YOKOHAMA=yokohama, WANGAN=wangan, HAMAMATSU=hamamatsu)


def add(tools, places):
    """the same places, with these models after their own"""
    _g.update({k: tools[k] for k in ("hip_roof", "tower", "torii")})

    def one(p, f):
        def build(new):
            f(new); PLACE[p](new)
        return build
    return {p: one(p, f) for p, f in places.items()}
