"""Richer models for Himeji, Nagoya, Morioka, Hakodate, Aomori, Shirakawa-go and Mount Haruna, added to those of
place_models_north.py and place_models_peaks.py, with the tools of place_models_rich.py: rich.both() makes the plain version
that the game draws beyond 34 m. Pictures: paint_places_north_rich.py. Seen from -z; both sides of a model may face the road."""
import math
import place_models_rich as rich
from place_models_rich import both, tree, body, gable_roof, pent, aerial, cooler


def setup(names):
    """borrows the shapes of place_models.py"""
    globals().update({k: names[k] for k in ("LIT", "SHADE", "T", "house", "torii", "hip_roof")})
    M, K, H = [(.03, .66, .30, .87), (.70, .66, .97, .87), (.33, .69, .67, 1)], [(.33, .69, .67, 1), (.15, .19, .24, .36), (.76, .19, .85, .36)], [(.09, .62, .92, .93)]
    rich.GLOW.update(SHOP=M + [(.06, .13, .42, .33)], SHOP2=M + [(.06, .13, .42, .33)], SHOP3=K, HOUSE1=[(.09, .16, .21, .39), (.55, .16, .67, .39), (.77, .16, .90, .39), (.06, .62, .36, .84), (.65, .63, .91, .82)], HOUSE2=H, HOUSE3=H, KURAW=[(.10, .20, .26, .45), (.39, .32, .61, .54), (.74, .20, .90, .45)], TOFU=[(.05, .61, .95, .98)], BOATS=[(.06, .40, .47, .84)])


def unlit():
    return rich.n_.UNLIT


def lit(cell, x0, x1, y0, y1, z0, z1, other="dark"):
    """four walls that shine by themselves"""
    return lambda n, c: other if abs(n.y) > .5 else rich.face(cell, n, x0, x1, y0, y1, z0, z1, cap=unlit())


def card(m, cell, x0, x1, y0, y1, z=0.0):
    m.panel([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], T(cell, "z", x0, x1, y0, y1, cap=unlit()), (0, 0, -1))


def sign(m, cell, x0, x1, y0, y1, z, back="night", ink=.06):
    m.box(x0, x1, y0, y1, z - .3, z, lambda n, c: T(cell, "z", x0, x1, y0, y1, cap=unlit()) if n.z < -.5 else back, ink)


def row(new, name, cell, H, heads, signs=None, L=5.0, w=4.2, base=6.2, end="HOUSE", along=4):
    """shops side by side along the road, their windows on both sides; heads: a tile, "flat" or "snow" for each"""
    def shape(m, far):
        a = along * L / 2
        for k in range(along):
            z0, z1, h = -a + k * L, -a + (k + 1) * L, H[k]
            m.box(-w, w, 0, h, z0, z1, lambda n, c, h=h: "dark" if n.y > .5 else T(cell, "x", *((-a, a) if n.x > 0 else (a, -a)), 0, base, (232, 230, 246)) if abs(n.x) > .5 else T(end, "z", -w, w, 0, h), .06)
            for s in () if far else (-1, 1):
                kk = k if s > 0 else along - 1 - k
                for lo, hi in ((.05, .36), (.66, .92)):
                    x = s * (w + .03)
                    m.panel([(x, base * lo, z0 + .25), (x, base * lo, z1 - .25), (x, base * hi, z1 - .25), (x, base * hi, z0 + .25)], T(cell, "x", *((-a, a) if s > 0 else (a, -a)), 0, base, cap=unlit()), (s, 0, 0))
                x0, x1 = sorted((s * w, s * (w + 1.2)))
                m.box(x0, x1, base * .40, base * .43, z0 + .15, z1 - .15, ("flap", "blue", "yellow", "green")[kk % 4], .035)
            if heads[k] == "flat":
                if not far:
                    m.box(-w - .1, w + .1, h, h + .4, z0, z1, "grey", .05); m.box(-1.4, 1.0, h + .4, h + 1.7, z0 + 1.2, z0 + 3.2, "cream", .05)
            else:
                gable_roof(m, -w, w, z0 + .2, z1 - .2, h, 1.7, heads[k], "GABLE", over=.35, far=far, ink=.06)
        if signs and not far:
            for s in (-1, 1):
                x0, x1 = sorted((s * (w + .1), s * (w + 1.3)))
                m.box(x0, x1, 3.2, 6.8, -a + L, -a + L + .25, lambda n, c: T(signs, "z", x0, x1, 3.2, 6.8, cap=unlit()) if n.z < -.5 else "night2", .05)
    both(new, name, shape)


def rocks(m, spots, mat="grey"):
    for x, y, z, r in spots:
        m.ball(x, y, z, r, .75, mat, 1, .06, .16)


def bench(m, x, z):
    m.box(x - 1.1, x + 1.1, .42, .56, z - .28, z + .28, "flap", .03); m.box(x - .95, x - .8, 0, .42, z - .2, z + .2, "trunk", 0); m.box(x + .8, x + .95, 0, .42, z - .2, z + .2, "trunk", 0)


def barrels(m, x, z, n=3):
    """straw casks of sake"""
    for k in range(n):
        for q in range(n - k):
            m.cyl("z", x + (q - (n - k - 1) / 2) * .92, .45 + k * .8, z, .45, .42, "cream", 8, .035); m.cyl("z", x + (q - (n - k - 1) / 2) * .92, .45 + k * .8, z - .43, .24, .02, "flap", 8, 0)


# ---- Himeji ----------------------------------------------------------------------------------------------
def himeji(new):
    def shop(cell, extra):
        def shape(m, far):
            body(m, -6.2, 6.2, 0, 5.8, -4, 4.4, cell, cell, .07, far=far); gable_roof(m, -6.2, 6.2, -4, 4.4, 5.8, 2.4, "ROOF", "GABLE", over=.8, far=far)
            pent(m, -6.6, 6.6, -5.5, -4, 2.95, .75, "ROOF2")
            if not far:
                extra(m)
        return shape
    def one(m):
        for x in (-6.0, 6.0):
            m.box(x - .09, x + .09, 0, 2.95, -5.3, -5.12, "trunk", .03)
        bench(m, 4.6, -5.0); rich.lantern(m, -2.6, 2.2, -5.2, .38); rich.lantern(m, 2.6, 2.2, -5.2, .38); m.box(-5.4, -4.0, 0, .9, -5.0, -4.4, "trunk", .04)
    def two(m):
        sign(m, "LANTERN", -7.7, -6.6, 1.0, 3.4, -4.6, "trunk"); barrels(m, 4.6, -4.9, 2); m.box(-.9, .9, 7.2, 8.2, -3.2, -3.0, "trunk", .04); aerial(m, 3, 8.0, 0)
    both(new, "HX_SHOP", shop("SHOP", one)); both(new, "HX_SHOP2", shop("SHOP2", two))

    def sake(m, far):  # brewery: gable to the road, casks, a ball of cedar twigs at the door
        body(m, -5.6, 5.6, 0, 6.2, -5, 5, "SHOP3", "SHOP3", .07, far=far); gable_roof(m, -5.6, 5.6, -5, 5, 6.2, 3.2, "ROOF", "GABLE", "z", .7, far=far)
        if not far:
            pent(m, -4.0, 4.0, -6.2, -5, 3.0, .6, "ROOF2"); m.ball(0, 2.5, -5.9, .5, 1, "green", 1, .04); barrels(m, 4.6, -6.0, 3)
        m.cyl("y", 7.4, 6.2, 2, .8, 6.2, "flap", 8, .07, r2=.62)
    both(new, "HX_SAKE", sake)

    def pagoda(m, far):
        y, w = 1.0, 3.3
        m.box(-4.6, 4.6, 0, 1, -4.6, 4.6, "concrete", .08)
        for k in range(3):
            h = 3.0 - k * .25
            m.box(-w, w, y, y + h, -w, w, lit("PAGODA", -w, w, y, y + h, -w, w), .07); hip_roof(m, w + 2.1, w + 2.1, y + h - .15, 1.7, .36, ink=.09)
            if not far:
                m.box(-w - .7, w + .7, y + .02, y + .3, -w - .7, w + .7, "flap", .04)
                for a in (-1, 1):  # bells under the corners
                    m.box(a * (w + 1.9) - .12, a * (w + 1.9) + .12, y + h - .3, y + h + .05, -w - 2.0, -w - 1.76, "gold", .02)
            y += h + 1.25; w *= .86
        m.tube([(0, y, 0), (0, y + 5, 0)], [.22, .07], "gold", 5, .05)
        for k in range(0 if far else 5):
            m.cyl("y", 0, y + 1.2 + k * .6, 0, .55 - k * .06, .07, "gold", 8, .03)
    both(new, "HX_PAGODA", pagoda)

    def tea(m, far):  # tea house, its pond and the red bridge
        for x in (-4.4, 0, 4.4):
            m.box(x - .15, x + .15, -.6, .8, -2.8, -2.5, "trunk", 0)
        m.box(-5.4, 5.4, .7, 1.0, -3.4, 3.4, "trunk", .05); m.box(-4.4, 4.4, 1.0, 3.7, -2.4, 2.6, lit("PAPER", -4.4, 4.4, 1.0, 3.7, -2.4, 2.6), .06)
        hip_roof(m, 6.1, 4.2, 3.6, 2.6, .42, "ROOF2", .08)
        if not far:
            m.box(-5.4, 5.4, 1.4, 1.5, -3.4, -3.3, "trunk", .02)
            for k in range(7):
                m.box(-5.3 + k * 1.76, -5.2 + k * 1.76, 1.0, 1.5, -3.4, -3.3, "trunk", 0)
        n = 4 if far else 7  # arched bridge
        P = [(-10.4 + k * 5.0 / n * 1.0, .5 + 1.3 * math.sin(math.pi * k / n)) for k in range(n + 1)]
        for (a, h), (b, q) in zip(P, P[1:]):
            m.part([(a, h - .2, -4.2), (b, q - .2, -4.2), (b, q - .2, -2.4), (a, h - .2, -2.4), (a, h, -4.2), (b, q, -4.2), (b, q, -2.4), (a, h, -2.4)], rich.n_.BOX, "flap", .04)
            for z in () if far else (-4.2, -2.4):
                m.box(a - .07, a + .07, h, h + .85, z - .06, z + .06, "flap", .02)
        for z in () if far else (-4.2, -2.4):
            m.tube([(a, h + .85, z) for a, h in P], .07, "flap", 4, .025)
        tree(m, "PINE", 7.4, -1.6, 5.8, 5.4)
        if not far:
            rocks(m, ((5.6, 0, -3.6, .8), (-4.8, 0, -4.6, .6), (6.6, 0, -3.8, .5)))
    both(new, "HX_TEA", tea)

    def gwall(m, far):  # wall of a samurai garden, pines looking over it
        m.box(-.35, .35, -.3, 2.1, -6, 6, lambda n, c: "dark" if abs(n.y) > .5 else T("GWALL", "x", *((-6, 6) if n.x > 0 else (6, -6)), -.3, 2.6) if abs(n.x) > .5 else "cream", .05)
        m.part([(-.8, 2.0, -6), (.8, 2.0, -6), (0, 2.75, -6), (-.8, 2.0, 6), (.8, 2.0, 6), (0, 2.75, 6)], [(0, 1, 2), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (0, 2, 5, 3)], lambda n, c: T("ROOF2", "x", -6, 6, 1.9, 2.8) if n.y > .2 else "dark", .05)
    both(new, "HX_GWALL", gwall)

    def stone(m, far):  # tall stone lantern
        m.cyl("y", 0, .2, 0, .75, .2, "concrete", 6, .04); m.cyl("y", 0, 1.2, 0, .24, .9, "concrete", 6, .04); m.cyl("y", 0, 2.2, 0, .6, .12, "concrete", 6, .04); m.box(-.36, .36, 2.3, 2.95, -.36, .36, "lamp", .04)
        m.cyl("y", 0, 3.15, 0, .9, .2, "concrete", 6, .05, r2=.25); m.ball(0, 3.5, 0, .16, 1.2, "concrete", 1, .02)
    both(new, "HX_STONE", stone)
    m = new("HX_PINE"); tree(m, "PINE", 0, 0, 6.4, 6)
    m = new("HX_WEEP"); tree(m, "WEEP", 0, 0, 7.4, 9.4)
    m = new("HX_GROVE"); tree(m, "SAKURA", -4.4, 1.4, 9.2, 9.6, one=1); tree(m, "WEEP", 3.6, -1.2, 6.4, 8.2, one=-1); tree(m, "SAKURA", 8.2, 1.8, 7.8, 8.2, one=1, col=(246, 232, 240))

    def picnic(m, far):  # an evening under the trees in bloom
        tree(m, "SAKURA", 1.4, 2.2, 10, 10.4)
        for x, z, c in ((-2.2, -1.6, "blue"), (2.2, -2.2, "flap")):
            m.box(x - 1.7, x + 1.7, 0, .08, z - 1.2, z + 1.2, c, .03)
            for a, b, k in () if far else ((-1.1, .3, "yellow"), (1.0, .4, "white"), (.2, -.8, "green")):  # friends sitting
                m.cyl("y", x + a, .5, z + b, .34, .42, k, 6, .035, r2=.2); m.ball(x + a, 1.14, z + b, .25, 1.05, "cream", 1, .03); m.ball(x + a, 1.24, z + b + .06, .25, .9, "black", 1, 0)
            if not far:
                m.box(x - .3, x + .3, .1, .4, z - .3, z + .1, "trunk", .02)
        for x in (-5.2, 5.6):
            m.tube([(x, 0, -.6), (x, 3.9, -.6)], .07, "trunk", 3, .02)
        for k in range(3 if far else 6):
            x = -4.4 + k * (4.0 if far else 1.8); rich.lantern(m, x, 3.2 - .5 * math.sin(math.pi * (x + 5.2) / 10.8), -.6, .32)
    both(new, "HX_PICNIC", picnic)
    m = new("HX_FLY"); card(m, "FLY", -1.7, 1.7, -1.2, 1.2)
    m = new("HX_FLY2"); card(m, "FLY2", -1.7, 1.7, -1.2, 1.2)


# ---- Nagoya ----------------------------------------------------------------------------------------------
def nagoya(new):
    def arcade(m, far):  # mouth of the covered street
        card(m, "ARCADE", -6.6, 6.6, 0, 9.9, -7)
        n, r, base = 5 if far else 8, 5.6, 4.2
        ring = [(r * math.cos(math.pi * k / n), base + 4.2 * math.sin(math.pi * k / n)) for k in range(n + 1)]
        ring = [(r, 0)] + ring + [(-r, 0)]
        p = [(a, b, z) for z in (-6.6, 9) for a, b in ring]
        k = len(ring)
        m.part(p, [(a, a + 1, k + a + 1, k + a) for a in range(k - 1)] + [tuple(range(k, 2 * k))], lambda q, c: T("ROW", "x", *((-6.6, 9) if q.x > 0 else (9, -6.6)), 0, 4.2, cap=unlit()) if abs(q.x) > .95 else "cyan" if abs(q.z) < .5 else "night2", .08)
        for z in () if far else (-3, 1, 5):  # hoops of the roof
            m.tube([(a * 1.02, b * 1.01, z) for a, b in ring[1:-1]], .12, "white", 4, .03)
    both(new, "NX_ARCADE", arcade)
    row(new, "NX_ROW", "ROW", (6.2, 8.4, 6.2, 7.2), ("ROOF", "flat", "ROOF", "flat"), "V_MISO", end="FOOD2")

    def cat(m, far):  # lucky cat as tall as a house
        m.box(-3.4, 3.4, 0, 1.1, -2.6, 2.6, "flap", .08); m.box(-2.8, 2.8, 1.1, 1.6, -2.1, 2.1, "gold", .06)
        card(m, "CAT", -3.6, 3.6, 1.5, 10.3, -.6)
        for x in () if far else (-4.4, 4.4):
            m.tube([(x, 0, -1.6), (x, 5.2, -1.6)], .09, "flap", 4, .03); rich.lantern(m, x, 4.2, -1.6, .5); rich.lantern(m, x, 2.8, -1.6, .42)
    both(new, "NX_CAT", cat)

    def glass(m, far):
        m.box(-6.4, 6.4, 0, 34, -5, 5, lit("GLASS", -6.4, 6.4, 0, 34, -5, 5, "night2"), .1)
        m.box(-7.4, 7.4, 0, 4.4, -6, 5, lit("DECK", -7.4, 7.4, -1.4, 5.8, -6, 5, "white"), .08)
        if not far:
            m.box(-4.4, 2.4, 34, 36.2, -3, 3, "night2", .08); m.tube([(3.8, 34, 0), (3.8, 41, 0)], [.2, .06], "red", 4, .04)
    both(new, "NX_GLASS", glass)

    def bars(m, far):  # narrow house of bars, stairs outside
        m.box(-4.2, 4.2, 0, 15.6, -4.6, 4.6, lit("FOOD2", -4.2, 4.2, 0, 15.6, -4.6, 4.6, "night2"), .09)
        sign(m, "V_EBI", 4.3, 6.1, 5.4, 13, -4.2, "red"); sign(m, "V_MISO", -6.1, -4.3, 3.6, 11.2, -4.2, "red")
        if not far:
            for k in range(3):
                cooler(m, -2.6 + k * 2.4, 15.6, -3.6)
            aerial(m, 2.6, 15.6, 1.4); m.cyl("y", -1.4, 16.9, 1.6, 1.2, 1.2, "cream", 8, .06)
    both(new, "NX_BARS", bars)

    def prawn(m, far):  # the fried prawn on the roof is the pride of the town
        m.box(-5.6, 5.6, 0, 9.4, -4.4, 4.4, lit("FOOD", -5.6, 5.6, 0, 9.4, -4.4, 4.4, "night2"), .09); m.box(-5.9, 5.9, 9.4, 9.9, -4.7, 4.7, "red", .06)
        for x in (-2.6, 2.8):
            m.tube([(x, 9.8, -2.2), (x, 11.2, -2.2)], .2, "dark", 4, .03)
        m.tube([(-5.4, 12.0, -2.4), (-3.4, 12.9, -2.4), (-.6, 13.2, -2.4), (2.2, 12.7, -2.4), (4.2, 11.7, -2.4)], [.55, 1.35, 1.5, 1.25, .75], "sodium", 8, .11)
        for a, b in ((7.0, 13.0), (7.4, 11.4), (6.6, 10.2)):  # tail
            m.part([(4.0, 12.0, -2.9), (4.0, 11.2, -2.9), (a, b, -2.4), (4.0, 12.0, -1.9), (4.0, 11.2, -1.9)], [(0, 1, 2), (3, 4, 2), (0, 1, 4, 3), (0, 3, 2), (1, 4, 2)], "red", .07)
    both(new, "NX_PRAWN", prawn)

    def bed(m, far):  # flower bed with a bench and a lamp
        m.box(-.9, .9, 0, .5, -4, 4, "concrete", .05); m.panel([(0, .45, -4), (0, .45, 4), (0, 1.9, 4), (0, 1.9, -4)], T("SHRUB", "x", -4, 4, .45, 1.9), (1, 0, 0)); m.panel([(0, .45, -4), (0, .45, 4), (0, 1.9, 4), (0, 1.9, -4)], T("SHRUB", "x", -4, 4, .45, 1.9), (-1, 0, 0))
        m.tube([(0, 0, 0), (0, 4.6, 0)], .1, "dark", 5, .03); m.ball(0, 4.9, 0, .5, 1, "lamp", 1, .04)
    both(new, "NX_BED", bed)
    m = new("NX_BLIMP"); card(m, "BLIMP", -11, 11, -3.9, 4.4)
    m.box(-2.6, 2.0, -5.0, -3.6, -.8, .8, "white", .1); m.box(-2.2, 1.6, -4.6, -4.0, -.9, -.8, "lamp", 0)

    def crane(m, far):  # arm that lifts the bodies of new cars
        for x in (-7, 7):
            m.box(x - .5, x + .5, 0, 11, -1, 1, "yellow", .08)
        m.box(-8.4, 8.4, 11, 12.4, -1.2, 1.2, "yellow", .09); m.box(-2, 0, 10, 11, -.9, .9, "dark", .05)
        for x in () if far else (-1.7, -.3):
            m.tube([(x, 10, 0), (x, 5.4, 0)], .05, "dark", 3, 0)
        m.box(-3.2, 1.2, 4.2, 5.0, -.9, .9, "red", .06, top=(.2, .2, .2)); m.box(-2.2, .3, 5.0, 5.7, -.8, .8, "night", .05, top=(.5, .1, .1))
        for k in range(0 if far else 6):
            m.box(-8 + k * 2.7, -6.8 + k * 2.7, 11.5, 11.9, -1.26, -1.2, "black", 0)
    both(new, "NX_CRANE", crane)


# ---- Morioka ---------------------------------------------------------------------------------------------
def morioka(new):
    row(new, "MX_ROW", "CRAFTS", (6.2, 7.0, 6.2, 6.6), ("ROOF", "ROOF", "flat", "ROOF"), "SOBA", end="FARM")

    def barn(m, far):
        w, h, d = 5.2, 4.6, 7
        prof = [(-w, 0), (w, 0), (w, h), (w * .62, h + 3.0), (0, h + 4.4), (-w * .62, h + 3.0), (-w, h)]
        pts, k = [(x, y, z) for z in (-d, d) for x, y in prof], len(prof)
        m.part(pts, [tuple(range(k)), tuple(range(k, 2 * k))] + [(a, (a + 1) % k, k + (a + 1) % k, k + a) for a in range(k)], lambda n, c: T("BARN", "z", -w, w, 0, h + 4.4) if abs(n.z) > .5 else T("BARN", "x", -d * 3, d * 3, 0, h * 1.9, SHADE) if abs(n.x) > .95 else T("ROOF", "x", -d, d, h, h + 4.4), .09)
        m.cyl("y", 7.6, 5, 1, 1.8, 5, "cream", 9, .07); m.ball(7.6, 10, 1, 1.85, .7, "flap", 1, .06)
        if not far:
            for y in (2.4, 5, 7.6):
                m.cyl("y", 7.6, y, 1, 1.86, .1, "grey", 9, 0)
            m.box(-.5, .5, h + 4.2, h + 5.2, -1, 0, "white", .05); m.part([(-.8, h + 5.2, -1.3), (.8, h + 5.2, -1.3), (0, h + 6, -1.3), (-.8, h + 5.2, .3), (.8, h + 5.2, .3), (0, h + 6, .3)], [(0, 1, 2), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (0, 2, 5, 3)], "dark", .04)
    both(new, "MX_BARN", barn)

    def hay(m, far):
        for x, y, z, a in ((-2.2, 1.1, 0, "z"), (.4, 1.1, .4, "z"), (-.9, 3.0, .2, "z"), (3.8, 1.1, -1.4, "x")):
            m.cyl(a, x, y, z, 1.1, 1.0, "yellow", 9, .06)
            if a == "z" and not far:
                m.cyl("z", x, y, z - 1.02, .7, .03, "cream", 9, 0); m.cyl("z", x, y, z - 1.06, .32, .02, "trunk", 7, 0)
    both(new, "MX_HAY", hay)

    def pick(m, far):  # harvest: ladder against the tree, crates of apples
        tree(m, "APPLE", .6, 1.0, 7.4, 6.9)
        for x in (-2.9, -2.1):
            m.tube([(x, 0, -1.6), (x + .8, 4.2, .4)], .06, "cream", 4, .025)
        for k in range(0 if far else 6):
            m.box(-2.8 + k * .11, -2.0 + k * .11, .5 + k * .62, .58 + k * .62, -1.4 + k * .3, -1.3 + k * .3, "cream", 0)
        for x, y, z in ((2.4, 0, -2.2), (3.6, 0, -2.0), (3.0, .7, -2.1)):
            m.box(x - .55, x + .55, y, y + .6, z - .42, z + .42, "trunk", .035); m.box(x - .48, x + .48, y + .6, y + .74, z - .36, z + .36, "red", .02)
    both(new, "MX_PICK", pick)

    def castle(m, far):  # stones of the old castle, golden trees above
        m.box(-5, 5, 0, 5.4, -7, 7, lambda n, c: "green" if n.y > .7 else T("STONES", "z", -5, 5, 0, 6.6) if abs(n.z) > .5 else T("STONES", "x", -5, 5, 0, 6.6, SHADE), .09, top=(1.1, 1.1, 1.1))
        tree(m, "LARCH", -1.6, -1.8, 4.4, 9.4, y=5.2, one=1); tree(m, "LARCH2", 1.8, .8, 4.0, 10.4, y=5.2, one=-1)
        if not far:
            m.box(-3.6, 3.6, 5.4, 5.5, -5.6, -5.5, "trunk", 0); m.box(-3.6, 3.6, 6.0, 6.1, -5.6, -5.5, "trunk", 0)
    both(new, "MX_CASTLE", castle)

    def cabin(m, far):  # hut in the larches, smoke at its chimney
        house(m, 3.6, 3.0, 2.8, 2.6, "FARM", "FARM", "THATCH", over=.8); m.box(1.8, 2.7, 3.8, 6.4, .4, 1.3, "flap", .05)
        if not far:
            for x, y in ((-5.6, .4), (-4.8, .4), (-5.2, 1.1)):
                m.cyl("z", x, y, -1.8, .4, 1.2, "trunk", 7, .04); m.cyl("z", x, y, -3.02, .3, .02, "cream", 7, 0)
    both(new, "MX_CABIN", cabin)
    m = new("MX_LARCHES")
    for cell, x, z, h, s in (("LARCH", 5.0, 1.8, 12.5, 1), ("LARCH2", -4.8, 1.5, 14.5, 1), ("LARCH", -.8, -.4, 16, -1), ("LARCH2", 2.6, -2.2, 11.5, -1)):
        tree(m, cell, x, z, h * (.44 if cell == "LARCH" else .37), h, one=s, turn=.2)
    m = new("MX_LOCO"); card(m, "LOCO", -5.2, 5.2, -1.6, 4.0)
    m = new("MX_CARRIAGE"); card(m, "CARRIAGE", -5.2, 5.2, -1.6, 2.4)


# ---- Hakodate --------------------------------------------------------------------------------------------
def hakodate(new):
    def western(cell, roof, extra, along="x", d=4.0):
        def shape(m, far):
            body(m, -5.4, 5.4, 0, 6.4, -d, d, cell, cell, .07, far=far); gable_roof(m, -5.4, 5.4, -d, d, 6.4, 2.6, roof, "GABLE", along, .6, far=far)
            extra(m, far)
        return shape
    def home(m, far):  # porch on white posts
        pent(m, -2.2, 2.2, -5.8, -4, 3.1, .7, "ROOF2")
        for x in () if far else (-2.0, 2.0):
            m.box(x - .12, x + .12, 0, 3.1, -5.7, -5.46, "white", .03)
        m.box(2.8, 3.7, 7.4, 10.0, .6, 1.5, "flap", .05)
    def cafe(m, far):  # bay window over the door, lamps
        m.box(-2.4, 2.4, 3.6, 6.0, -4.9, -4, lit("HOUSE2", -4.2, 4.2, .2, 6.4, -9, 0, "white"), .05); hip_roof(m, 2.8, .9, 5.9, .9, .5, "ROOF2", .05, z=-4.4)
        for x in () if far else (-5.0, 5.0):
            m.box(x - .22, x + .22, 2.7, 3.4, -4.6, -4.2, "lamp", .04)
        if not far:
            for x in (-3.6, 3.4):  # tables on the pavement
                m.cyl("y", x, .8, -6.0, .6, .05, "white", 8, .03); m.tube([(x, 0, -6), (x, .8, -6)], .06, "dark", 4, 0); m.cyl("y", x + .9, .45, -6.1, .28, .05, "flap", 6, .02)
    def candy(m, far):
        pent(m, -5.4, 5.4, -5.3, -4, 2.7, .6, "ROOF")
        if not far:
            m.tube([(-6.4, 0, -4.6), (-6.4, 2.6, -4.6)], .08, "white", 4, .03); m.cyl("z", -6.4, 3.2, -4.6, .85, .12, "red", 10, .05); m.cyl("z", -6.4, 3.2, -4.74, .5, .02, "white", 10, 0); aerial(m, 2, 8.6, 0)
    both(new, "KX_HOME", western("HOUSE1", "ROOF2", home)); both(new, "KX_CAFE", western("HOUSE2", "ROOF", cafe, "z")); both(new, "KX_CANDY", western("HOUSE3", "ROOF2", candy, "x", 3.6))

    def drying(m, far):  # squid on their lines, along the quay
        for x in (-1.0, 1.0):
            t = T("DRYING", "x", -5, 5, 0, 3.4)
            for s in (-1, 1):
                m.panel([(x, 0, -5), (x, 0, 5), (x, 3.4, 5), (x, 3.4, -5)], t, (s, 0, 0))
        m.panel([(-3.2, 0, -5.2), (3.2, 0, -5.2), (3.2, 3.4, -5.2), (-3.2, 3.4, -5.2)], T("DRYING", "z", -3.2, 5.2, 0, 3.4), (0, 0, -1))
    m = new("KX_DRY"); drying(m, False)

    def light(m, far):  # lighthouse on its mole
        m.box(-3.4, 3.4, -5, .6, -3.4, 3.4, "concrete", .1, top=(.7, .7, .7))
        for k in range(4):
            m.cyl("y", 0, 1.9 + k * 2.5, 0, 1.75 - k * .16, 1.25, "white" if k % 2 else "red", 10, .08, r2=1.59 - k * .16)
        m.cyl("y", 0, 10.8, 0, 1.75, .16, "dark", 10, .05); m.cyl("y", 0, 11.8, 0, .9, .9, "lamp", 8, .04); m.cyl("y", 0, 13.1, 0, 1.25, .45, "red", 8, .06, r2=.12)
    both(new, "KX_LIGHT", light)

    def pier(m, far):  # wooden pier, a small boat tied to it
        m.box(-9, 3.4, -.35, 0, -1.3, 1.3, lambda n, c: T("PIER", "y", -9, 3.4, -1.3, 1.3) if abs(n.y) > .5 else "trunk", .06)
        for x in (-8.6, -5.2, -1.8):
            for z in (-1.3, 1.3):
                m.tube([(x, -5, z), (x, .8, z)], .16, "trunk", 4, .04)
        m.loft([(-7.6, [(.9, -4.3), (1.2, -3.0)]), (-3.6, [(1.0, -4.3), (1.4, -3.0)]), (-1.8, [(.1, -3.9), (.3, -2.5)])], "cream", .06)
        if not far:
            m.box(-.5, .5, -3.1, -1.8, -6.8, -5.6, "white", .05); m.box(-8.8, -7.9, 0, .7, -.6, .3, "blue", .04); m.box(-7.7, -6.9, 0, .5, -.5, .3, "flap", .04); m.box(-9.0, -8.7, 1.4, 1.9, -1.45, -1.15, "lamp", .03)
    both(new, "KX_PIER", pier)

    def crab(m, far):  # market hall under a great red crab
        m.box(-7, 7, 0, 4.8, -3.4, 3.4, lit("MARKET", -7, 7, 0, 4.8, -3.4, 3.4, "blue"), .08); m.box(-7.3, 7.3, 4.8, 5.2, -4.4, 3.7, "grey", .06)
        m.ball(0, 7.0, -3.4, 2.3, .62, "red", 1 if far else 2, .1)
        for s in (-1, 1):
            m.ball(s * .7, 8.7, -4.2, .34, 1, "white", 1, .04); m.box(s * .7 - .12, s * .7 + .12, 8.6, 8.9, -4.62, -4.5, "black", 0)
            for a, b, c, d in ((4.0, 8.2, 5.6, 6.0), (4.0, 7.2, 5.4, 5.4)) if not far else ((4.0, 8.0, 5.6, 5.8),):
                m.tube([(s * 1.8, 6.8, -3.6), (s * a, b, -3.8), (s * c, d, -4.0)], [.34, .28, .08], "red", 5, .06)
            m.tube([(s * 1.7, 7.6, -4.2), (s * 3.2, 9.6, -4.6)], [.36, .4], "red", 5, .06); m.ball(s * 3.5, 10.3, -4.6, .85, .9, "red", 1, .07); m.box(s * 3.5 - .1, s * 3.5 + .1, 10.4, 11.3, -5.4, -4.0, "night", 0)
        for x in () if far else (-5.6, -4.2, 5.0):
            m.box(x - .6, x + .6, 0, .7, -5.2, -4.4, "white", .035); m.box(x - .5, x + .5, .7, .8, -5.1, -4.5, "orange", 0)
    both(new, "KX_CRAB", crab)

    def cabin(m, far):
        m.box(-1.9, 1.9, -1.7, 1.1, -1.5, 1.5, lambda n, c: rich.face("CABIN", n, -2.04, 2.04, -1.8, 1.72, -1.5, 1.5, cap=unlit()) if abs(n.y) < .5 else "flap", .07, top=(.15, .15, .15)); m.box(-.12, .12, 1.1, 3.0, -.12, .12, "dark", .03); m.box(-1.0, 1.0, 2.9, 3.15, -.16, .16, "dark", .03)
    both(new, "KX_CABIN", cabin)

    def pylon(m, far):  # mast of the ropeway
        for a, b in ((-1.5, -1.5), (1.5, -1.5), (-1.5, 1.5), (1.5, 1.5)):
            m.tube([(a * 1.3, 0, b * 1.3), (a * .35, 21, b * .35)], .2, "red", 4, .05)
        for y in (4, 8, 12, 16):
            w = 1.95 - 1.42 * y / 21
            m.box(-w, w, y, y + .24, -w, w, "white", .03)
        m.box(-2.8, 2.8, 20.8, 21.4, -.5, .5, "red", .06)
    both(new, "KX_PYLON", pylon)
    m = new("KX_ROWANS"); tree(m, "ROWAN", -3.0, 1, 7.2, 7.9, one=1); tree(m, "SPRUCE", 1.6, 2.2, 4.6, 10.6, one=1); tree(m, "ROWAN", 4.6, -1, 6.2, 6.8, one=-1)
    m = new("KX_ROWAN"); tree(m, "ROWAN", 0, 0, 6.2, 6.8)


# ---- Aomori ----------------------------------------------------------------------------------------------
def aomori(new):
    def booths(m, far):  # stalls of the night market, back to back
        for s in (-1, 1):
            x0, x1 = sorted((s * .1, s * 2.0))
            m.box(x0, x1, 0, 2.7, -8, 8, lambda n, c: T("BOOTHS", "x", *((-8, 8) if n.x > 0 else (8, -8)), 0, 3.4, cap=unlit()) if n.x * s > .5 else T("BOOTHS", "z", x0 - 1, x0 + 3, 0, 3.4, SHADE, unlit()) if abs(n.z) > .5 else "dark", .05)
            a, b = s * 2.0, s * 3.1
            m.part([(a, 3.6, -8.2), (b, 2.6, -8.2), (b, 2.75, -8.2), (a, 3.8, -8.2), (a, 3.6, 8.2), (b, 2.6, 8.2), (b, 2.75, 8.2), (a, 3.8, 8.2)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], lambda n, c: T("BOOTHS", "x", *((-8, 8) if s > 0 else (8, -8)), .9, 3.9, cap=unlit()) if n.y > .3 else "flap", .04)
        m.box(-2.0, 2.0, 2.7, 3.8, -8, 8, "dark", .04)
        for z in () if far else (-6, -2, 2, 6):
            for x in (-3.0, 3.0):
                m.ball(x, 2.2, z, .26, 1, "lamp", 1, .025)
    both(new, "AX_BOOTHS", booths)

    def block(m, far):  # shops under small flats
        m.box(-6, 6, 0, 7.4, -4.4, 4.4, lit("SHOP3", -6, 6, 0, 7.4, -6, 6, "night2"), .08); m.box(-5.4, 5.4, 7.4, 11.0, -3.8, 4.4, lit("SHOP3", -5.4, 5.4, 3.6, 11.4, -5.4, 5.4, "night2"), .07) if not far else m.box(-5.4, 5.4, 7.4, 11.0, -3.8, 4.4, "night2", .07)
        if not far:
            m.box(-5.7, 5.7, 11, 11.4, -4.1, 4.7, "dark", .05); m.cyl("y", 2.6, 12.6, 1, 1.2, 1.2, "cream", 8, .06); aerial(m, -3, 11.4, 0); m.box(-5.8, 5.8, 3.0, 3.2, -5.4, -4.4, "flap", .04)
    both(new, "AX_BLOCK", block)

    def tower(m, far):  # great timber tower of the ancient village: six chestnut trunks
        for x in (-3.4, 3.4):
            for z in (-3.8, 0, 3.8):
                m.tube([(x, 0, z), (x, 14.8, z)], .48, "trunk", 5 if far else 7, .08)
        for y in (4.6, 8.8, 13.0):
            m.box(-4.4, 4.4, y, y + .4, -4.8, 4.8, "cream", .06)
            for z in () if far else (-4.6, 4.6):
                m.box(-4.4, 4.4, y + .9, y + 1.1, z - .1, z + .1, "trunk", .03)
        if not far:
            m.tube([(-2.0, 0, -5.4), (-1.2, 4.8, -4.6)], .1, "cream", 4, .03); m.tube([(-1.0, 0, -5.4), (-.2, 4.8, -4.6)], .1, "cream", 4, .03)
            for k in range(7):
                m.box(-1.9 + k * .12, -.9 + k * .12, .5 + k * .62, .6 + k * .62, -5.3 + k * .1, -5.2 + k * .1, "cream", 0)
    both(new, "AX_TOWER", tower)

    def pit(m, far):  # earth house, only its roof stands out
        for x, z, w in ((-3.6, 0, 3.6), (4.4, 1.6, 3.0)):
            hip_roof(m, w, w, 0, w * 1.15, .30, "REED", .08, x, z)
            m.box(x - 1.0, x + 1.0, 0, 2.0, z - w - .2, z - w + 1.4, lambda n, c: T("DOOR", "z", x - 1.0, x + 1.0, 0, 2.0, cap=unlit()) if n.z < -.5 else "trunk", .05)
            if not far:
                gable_roof(m, x - 1.1, x + 1.1, z - w - .3, z - w + 1.6, 1.9, .7, "REED", "REED", "z", .25, .18, .04, True)
    both(new, "AX_PIT", pit)

    def store(m, far):  # granary on stilts
        for x in (-2.4, 2.4):
            for z in (-1.8, 1.8):
                m.tube([(x, 0, z), (x, 2.6, z)], .24, "trunk", 5, .05)
        m.box(-3, 3, 2.4, 2.7, -2.4, 2.4, "cream", .05); m.box(-2.6, 2.6, 2.7, 4.4, -2, 2, "trunk", .05); gable_roof(m, -2.6, 2.6, -2, 2, 4.3, 2.4, "REED", "REED", over=.8, thick=.5, far=True)
        m.tube([(0, 0, -4.0), (0, 2.7, -2.4)], .16, "cream", 4, .04)
    both(new, "AX_STORE", store)

    def fire(m, far):  # great fire, stones around it
        for k in range(5):
            a = k * 1.257
            m.tube([(1.2 * math.cos(a), 0, 1.2 * math.sin(a)), (0, 1.8, 0)], .17, "trunk", 5, .04)
        for r, h, c in ((.95, 2.5, "orange"), (.55, 1.8, "sodium")):
            m.cyl("y", 0, .3 + h / 2, -.1 if c == "sodium" else 0, r, h / 2, c, 6, .03, r2=.06)
        rocks(m, [(1.9 * math.cos(k * .9), .1, 1.9 * math.sin(k * .9), .36) for k in range(7)] if not far else [])
    both(new, "AX_FIRE", fire)

    def apple(m, far):  # apple of the welcome gate, lit from below
        m.cyl("y", 0, .5, 0, 2.2, .5, "concrete", 8, .07); m.cyl("y", 0, 1.2, 0, 1.5, .25, "green", 8, .05); m.ball(0, 3.7, 0, 2.7, .9, "red", 1 if far else 2, .1); m.tube([(0, 5.8, 0), (.5, 7.2, 0)], [.16, .12], "trunk", 5, .04)
        m.part([(.3, 6.4, -.1), (1.4, 7.4, -.5), (2.5, 7.1, -.1), (1.5, 6.4, .4)], [(0, 1, 2, 3)], "green", .0)
        m.ball(-1.1, 4.7, -1.9, .55, 1.2, "white", 1, 0)
    both(new, "AX_APPLE", apple)

    def gate(m, far):  # lanterns stacked over the pavement
        for x in (-3.6, 3.6):
            m.tube([(x, 0, 0), (x, 7.4, 0)], .16, "flap", 5, .05)
        m.box(-4.4, 4.4, 7.2, 7.6, -.2, .2, "flap", .05); m.box(-4.0, 4.0, 5.2, 5.4, -.12, .12, "flap", .03)
        card(m, "LAMPS", -3.6, 3.6, 5.4, 7.2, -.25); card(m, "LAMPS", -3.6, 3.6, 3.5, 5.3, -.2)
    both(new, "AX_GATE", gate)
    m = new("AX_HIBA")
    for x, z, h, s in ((5.0, 1.8, 13, 1), (-4.8, 1.5, 15, 1), (-.4, -.6, 17, -1)):
        tree(m, "HIBA", x, z, h * .46, h, one=s, turn=.2)
    m = new("AX_OAKS"); tree(m, "OAKS", -3.0, 1, 7.6, 8.3, one=1); tree(m, "OAKS", 3.4, -1, 6.4, 7.0, one=-1, col=(232, 240, 216))
    m = new("AX_DANCER"); card(m, "DANCER", -1.35, 1.35, 0, 3.1)


# ---- Shirakawa-go ----------------------------------------------------------------------------------------
def shirakawa(new):
    def kura(m, far):
        body(m, -4.2, 4.2, 0, 5.0, -3.4, 3.4, "KURAW", "KURAW", .07, far=far); gable_roof(m, -4.2, 4.2, -3.4, 3.4, 5.0, 2.8, "THATCH", "GABLE", "z", .9, .7, .08, True); tree(m, "KAKI", -7.2, -1.4, 5.8, 6.4)
        if not far:
            m.box(-1.6, 1.6, 0, .4, -4.4, -3.4, "white", .04); m.tube([(4.9, 0, -3.8), (4.5, 2.6, -3.5)], .06, "trunk", 3, 0)
    both(new, "SX_KURA", kura)

    def shrine(m, far):  # shrine at the end of a row of cedars
        torii(m, 2.2, 5.2, .24, "trunk", z=-7.4); m.box(-3.4, 3.4, 5.72, 6.05, -7.9, -6.9, "white", .04)
        m.box(-3.4, 3.4, 0, .8, -1.2, 5, "concrete", .06); m.box(-2.6, 2.6, .8, 3.8, -.4, 4, lit("SHRINE", -2.6, 2.6, .8, 3.8, -.4, 4), .06); gable_roof(m, -2.6, 2.6, -.4, 4, 3.7, 3.0, "THATCH", "GABLE", "z", 1.2, .6, .08, True)
        tree(m, "CEDAR", -6.0, 1.4, 6.6, 14); tree(m, "CEDAR2", 6.0, 2.4, 5.2, 13.6)
        if not far:
            for x in (-3.4, 3.4):
                m.box(x - .28, x + .28, 0, 1.2, -4.6, -4.0, "concrete", .04); m.box(x - .34, x + .34, 1.2, 1.8, -4.66, -3.94, "lamp", .04); m.box(x - .55, x + .55, 1.8, 2.15, -4.85, -3.75, "white", .04, top=(.25, .25, .25))
            for k in range(3):
                m.box(-1.6, 1.6, 0, .6 - k * .2, -1.6 - k * .4, -1.2 - k * .4, "white", .03)
    both(new, "SX_SHRINE", shrine)

    def bath(m, far):  # hot spring among the rocks, with its regulars
        m.cyl("y", 0, .28, 0, 4.4, .12, "cyan", 8 if far else 12, 0); card(m, "ROCKS", -5.6, 5.6, -.1, 3.1, 3.4); card(m, "MONKEYS", -3.4, 3.4, .3, 3.1, .4); card(m, "ROCKS", -5.2, 5.2, -.5, 1.4, -3.8)
        for s in (-1, 1):
            m.panel([(s * 4.8, -.2, -3.6), (s * 4.8, -.2, 3.4), (s * 4.8, 1.9, 3.4), (s * 4.8, 1.9, -3.6)], T("ROCKS", "x", -3.6, 3.4, -.2, 1.9), (s, 0, 0))
        if not far:
            m.box(6.0, 6.2, 0, 3.4, .6, .8, "trunk", .03); m.box(7.8, 8.0, 0, 3.4, .6, .8, "trunk", .03); sign(m, "TEA", 5.4, 8.6, 1.9, 3.3, .6, "trunk", .04)
    both(new, "SX_BATH", bath)

    def man(m, far):  # snowman and his small brother
        for x, z, k in ((-.8, 0, 1.0), (1.3, .4, .62)):
            m.ball(x, 1.0 * k, z, 1.15 * k, .95, "white", 1 if far else 2, .07); m.ball(x, 2.55 * k, z, .82 * k, .95, "white", 1 if far else 2, .06); m.cyl("y", x, 3.35 * k, z, .5 * k, .34 * k, "flap", 7, .04, r2=.36 * k)
            if not far:
                m.cyl("y", x, 1.86 * k, z, .74 * k, .14 * k, "blue", 8, .03); m.tube([(x, 2.5 * k, z - .75 * k), (x, 2.45 * k, z - 1.35 * k)], [.13 * k, .03], "orange", 5, .02)
                for s in (-1, 1):
                    m.box(x + s * .3 * k - .08 * k, x + s * .3 * k + .08 * k, 2.72 * k, 2.92 * k, z - .82 * k, z - .72 * k, "black", 0); m.tube([(x + s * .9 * k, 1.4 * k, z), (x + s * 1.9 * k, 2.2 * k, z)], .06 * k, "trunk", 3, .02)
    both(new, "SX_MAN", man)

    def wall(m, far):  # low stone wall under its load of snow
        m.box(-.6, .6, -.2, 1.0, -5.6, 5.6, "grey", .05); m.box(-.8, .8, 1.0, 1.55, -5.7, 5.7, "white", .05, top=(.25, .2, .2))
    both(new, "SX_WALL", wall)

    def hydrant(m, far):  # little thatched box that hides a water cannon
        house(m, .9, .8, 1.0, .9, "SIDE", "SIDE", "THATCH", over=.4)
    both(new, "SX_CANNON", hydrant)
    m = new("SX_KAKI"); tree(m, "KAKI", 0, 0, 6.6, 7.2)
    m = new("SX_CEDARS")
    for cell, x, z, h, s in (("CEDAR", 5.2, 1.8, 13, 1), ("CEDAR2", -5.0, 1.5, 15, 1), ("CEDAR", -.6, -.4, 16.5, -1), ("CEDAR2", 2.8, -2.2, 12, -1)):
        tree(m, cell, x, z, h * (.47 if cell == "CEDAR" else .38), h, one=s, turn=.2)


# ---- Mount Haruna ----------------------------------------------------------------------------------------
def haruna(new):
    def inn(cell, h, roof, side):
        def shape(m, far):
            m.box(-5.8, 5.8, 0, h, -4.2, 4.2, lit(cell, -5.8, 5.8, 0, h, -4.2, 4.2), .08); hip_roof(m, 6.9, 5.3, h - .2, 2.6, .5, roof, .08)
            if far:
                return
            for k in (1, 2):  # balconies
                m.box(-6.1, 6.1, h * k / 3 - .1, h * k / 3 + .12, -5.2, -4.2, "trunk", .04); m.box(-6.1, 6.1, h * k / 3 + .75, h * k / 3 + .85, -5.2, -5.1, "trunk", .02)
                for q in range(6):
                    m.box(-6.1 + q * 2.42, -6.0 + q * 2.42, h * k / 3, h * k / 3 + .8, -5.2, -5.1, "trunk", 0)
            pent(m, -2.4, 2.4, -6.4, -4.2, 2.9, .8, roof); rich.lantern(m, -2.0, 2.2, -5.9, .42); rich.lantern(m, 2.0, 2.2, -5.9, .42); m.box(side * 6.4 - .4, side * 6.4 + .4, 0, 1.4, -5.4, -4.6, "trunk", .04)
        return shape
    both(new, "RX_INN", inn("INN", 9.4, "ROOF", 1)); both(new, "RX_INN2", inn("INN2", 9.0, "ROOF2", -1))

    def shrine(m, far):  # carved hall against the leaning rock
        m.box(-7.6, 7.6, 0, 12.5, 4.4, 9, lambda n, c: T("ROCK", "z", -7.6, 7.6, 0, 13) if abs(n.z) > .4 else T("ROCK", "x", 0, 13, 0, 13, SHADE) if abs(n.x) > .4 else "green", .12, top=(2.2, .4, 1))
        m.box(-5.4, 5.4, 0, 1.1, -2.6, 4.4, "concrete", .07); m.box(-4.2, 4.2, 1.1, 4.6, -1.6, 4, lit("SHRINE", -4.2, 4.2, 1.1, 4.6, -1.6, 4), .07); hip_roof(m, 6.2, 4.8, 4.5, 3.4, .32, "ROOF", .1, z=1)
        m.part([(-2.6, 4.7, -4.0), (2.6, 4.7, -4.0), (0, 6.7, -4.0), (-2.6, 4.7, 0), (2.6, 4.7, 0), (0, 6.7, 0)], [(0, 1, 2), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (0, 2, 5, 3)], lambda n, c: "gold" if n.z < -.5 else "dark", .07)
        for x in () if far else (-2.3, 2.3):
            m.box(x - .17, x + .17, 1.0, 4.7, -3.8, -3.46, "red", .04)
        for k in range(0 if far else 3):
            m.box(-2.4, 2.4, 0, .85 - k * .28, -3.1 - k * .5, -2.6 - k * .5, "concrete", .04)
    both(new, "RX_SHRINE", shrine)

    def fall(m, far):  # waterfall in the cliff
        m.box(-6, 6, 0, 11, 0, 5, lambda n, c: T("ROCK", "z", -6, 6, 0, 11) if abs(n.z) > .4 else T("ROCK", "x", 0, 11, 0, 11, SHADE) if abs(n.x) > .4 else "green", .12, top=(1.2, 1.2, .4))
        m.panel([(-1.7, 0, -.35), (1.7, 0, -.35), (1.3, 10.9, .95), (-1.3, 10.9, .95)], T("FALL", "z", -1.7, 1.7, 0, 10.9, cap=unlit()), (0, 0, -1)); m.cyl("y", 0, .12, -1.6, 2.8, .08, "cyan", 9, 0)
        tree(m, "MAPLE", -5.2, -1.0, 6.8, 7.2, one=1); tree(m, "MAPLE2", 5.6, 1.0, 5.6, 6.4, y=6.0, one=-1)
        if not far:
            rocks(m, ((-3.1, .1, -2.2, .8), (2.9, .1, -2.4, .7), (1.6, 0, -3.6, .5)))
    both(new, "RX_FALL", fall)

    def bridge(m, far):  # red bridge over the hot stream
        n = 5 if far else 9
        P = [(-6 + k * 12 / n, .7 + 2.3 * math.sin(math.pi * k / n)) for k in range(n + 1)]
        for (a, h), (b, q) in zip(P, P[1:]):
            m.part([(a, h - .35, -1.5), (b, q - .35, -1.5), (b, q - .35, 1.5), (a, h - .35, 1.5), (a, h, -1.5), (b, q, -1.5), (b, q, 1.5), (a, h, 1.5)], rich.n_.BOX, "flap", .05)
            for z in (-1.5, 1.5) if not far else ():
                m.box(a - .1, a + .1, h, h + 1.25, z - .09, z + .09, "flap", .03)
        for z in (-1.5, 1.5):
            m.tube([(a, h + 1.25, z) for a, h in P], .1, "flap", 4, .035)
        for x in (-6, 6):
            m.box(x - .22, x + .22, .4, 2.6, -1.75, -1.3, "flap", .04); m.ball(x, 2.8, -1.52, .28, 1.1, "gold", 1, .03)
        tree(m, "MAPLE", 6.6, 2.6, 7.4, 7.8, one=1); tree(m, "MAPLE2", -6.8, 2.2, 6.4, 7.2, one=-1)
    both(new, "RX_BRIDGE", bridge)

    def boats(m, far):  # boat house on its piles, swans tied up
        m.box(-6, 6, .4, .8, -4.6, 3, "trunk", .05)
        for x in (-5.6, 0, 5.6):
            m.tube([(x, -1.5, -4.3), (x, .6, -4.3)], .2, "trunk", 4, .04)
        body(m, -5.2, 5.2, .8, 4.0, -2.4, 3, "BOATS", "BOATS", .06, far=far); gable_roof(m, -5.2, 5.2, -2.4, 3, 4.0, 1.8, "ROOF2", "GABLE", over=.6, far=far)
        for x, z in ((-4.4, -6.4), (.4, -6.8), (4.8, -6.2)):
            card(m, "SWAN", x - 1.5, x + 1.5, -.2, 2.8, z)
        if not far:
            for x in (-5.7, 5.7):
                m.tube([(x, .8, -4.4), (x, 3.0, -4.4)], .06, "trunk", 3, .02); rich.lantern(m, x, 2.6, -4.4, .32)
    both(new, "RX_BOATS", boats)

    def mirror(m, far):  # round mirrors of a blind bend
        m.tube([(0, -1, 0), (0, 4.0, 0)], .1, "orange", 5, .03)
        for x in (-.75, .75):
            m.cyl("z", x, 3.6, -.12, .72, .09, "orange", 10, .04); m.cyl("z", x, 3.6, -.24, .58, .02, "cyan", 10, 0)
    both(new, "RX_MIRROR", mirror)

    def vend(m, far):  # drinks and a bench at the viewpoint
        m.box(-1.3, 1.3, 0, 2.1, -.5, .5, lambda n, c: "lamp" if n.z < -.5 or abs(n.x) > .5 else "white", .05); m.box(-1.2, -.06, .1, 2.0, -.56, -.5, "flap", 0); m.box(.06, 1.2, .1, 2.0, -.56, -.5, "blue", 0)
        for x in (-.63, .63):
            m.box(x - .46, x + .46, 1.05, 1.85, -.6, -.56, "lamp", 0)
            for k in range(0 if far else 3):
                m.box(x - .36 + k * .27, x - .18 + k * .27, 1.2, 1.6, -.63, -.6, ("red", "yellow", "green")[k], 0)
        if not far:
            bench(m, 3.4, .2)
    both(new, "RX_VEND", vend)
    m = new("RX_MAPLES"); tree(m, "MAPLE", -4.0, 1.5, 9.4, 9.8, one=1); tree(m, "MAPLE2", 3.8, -1.2, 7.8, 8.8, one=-1)
    m = new("RX_CEDARS")
    for x, z, h, s in ((5.0, 1.8, 13, 1), (-4.8, 1.5, 15, 1), (-.4, -.6, 17, -1)):
        tree(m, "CEDAR", x, z, h * .47, h, one=s, turn=.2)
    m = new("RX_GOLD"); tree(m, "MAPLE2", 0, 0, 7.6, 8.6)


PLACE = dict(HIMEJI=himeji, NAGOYA=nagoya, MORIOKA=morioka, HAKODATE=hakodate, AOMORI=aomori, SHIRAKAWA=shirakawa, HARUNA=haruna)


def wrap(old):
    """the models of a place: first the old ones, then these"""
    def both_(p, o):
        def run(new):
            o(new); PLACE[p](new)
        return run
    return {p: both_(p, o) for p, o in old.items()}
