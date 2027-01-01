"""Richer roadsides of Fuji, Hokkaido, Osaka, the inland sea, Ito, Kyoto and Tokyo, and the one thing to see in each place.
Tools: place_models_rich.py. Pictures: paint_places_rich2.py."""
import math


def setup(g, r):
    globals().update({k: g[k] for k in ("torii", "hip_roof", "capybara", "cards")})
    globals().update({k: getattr(r, k) for k in ("both", "tree", "face", "body", "gable_roof", "pent", "aerial", "cooler", "hedge", "hedge_across", "lantern")})
    r.GLOW.update({
        "HOTO": [(.04, .46, .96, .96), (.13, .06, .87, .34)], "PENSION": r.GLOW["HOME_C"],
        "RYOKAN": [(.03, .08, .97, .24), (.03, .41, .97, .58), (.03, .74, .97, .91)], "BARN": [(.34, .48, .66, .98), (.4, .14, .6, .31)], "HOUSE_B": r.GLOW["HOME_C"],
        "MACHIYA": [(.05, .13, .55, .35), (.03, .55, .97, .95)], "MACHIYA2": [(.05, .13, .55, .35), (.03, .55, .97, .95)],
        "SHED": [(.32, .3, .69, 1)], "LOBBY": [(0, 0, 1, 1)], "GOLD": [(0, 0, 1, 1)], "TEMPLE": [(.26, .2, .73, .86)]})


def begin(ns):
    global n_, T
    n_, T = ns, ns.T


def shining(cell, x0, x1, y0, y1, z0, z1, top="dark"):
    """a wall that is its own light: neon, hotels, office floors"""
    return lambda n, c: top if abs(n.y) > .5 else face(cell, n, x0, x1, y0, y1, z0, z1, cap=n_.UNLIT)


def sign(m, cell, x0, x1, y0, y1, z, t=.3, back="dark", ink=.06):
    m.box(x0, x1, y0, y1, z, z + t, lambda n, c: T(cell, "z", x0, x1, y0, y1, cap=n_.UNLIT) if n.z < -.5 else back, ink)


def home(new, name, cell, gable, roof, along, w, d, h, rise, deco=None, over=.75, wing=None):
    def shape(m, far):
        body(m, -w, w, 0, h, -d, d, cell, cell, .065, far=far)
        gable_roof(m, -w, w, -d, d, h, rise, roof, gable, along, over, far=far)
        if deco:
            deco(m, far)
    both(new, name, shape)


def row(new, name, cell, n, L, w, H, roofs, high, gable="GABLE", end="HOUSE", trims=("flap", "blue", "orange", "green")):
    """shops or town houses side by side along the road; the picture `cell` covers them all"""
    def shape(m, far):
        a, b = -n * L / 2, n * L / 2
        for k in range(n):
            z0, z1, h = a + k * L, a + k * L + L, H[k]
            m.box(-w, w, 0, h, z0, z1, lambda q, c: "dark" if abs(q.y) > .5 else T(cell, "x", *((a, b) if q.x > 0 else (b, a)), 0, high) if abs(q.x) > .5 else T(end, "z", -w, w, 0, h), .06)
            if roofs[k]:
                gable_roof(m, -w, w, z0 + .15, z1 - .15, h, 1.7, roofs[k], gable, over=.4, far=far)
            else:
                m.box(-w - .1, w + .1, h, h + .45, z0, z1, "grey", .05)
            if far:
                continue
            for s in (-1, 1):
                for lo, hi in ((.05, .34), (.68, .9)):
                    x = s * (w + .03)
                    m.panel([(x, high * lo, z0 + .2), (x, high * lo, z1 - .2), (x, high * hi, z1 - .2), (x, high * hi, z0 + .2)], T(cell, "x", *((a, b) if s > 0 else (b, a)), 0, high, cap=n_.UNLIT), (s, 0, 0))
                x0, x1 = sorted((s * w, s * (w + 1.2)))
                m.box(x0, x1, high * .385, high * .42, z0 + .15, z1 - .15, trims[k % len(trims)], .04)
    both(new, name, shape)


def fuji(new):
    def ryokan(m, far):  # great inn: two wings, a porch, pines
        body(m, -8, 5, 0, 8.6, -3, 5, "RYOKAN", "RYOKAN", .08, far=far); hip_roof(m, 9.4, 5.6, 8.4, 3.0, .5, ink=.08, x=-1.5, z=1)
        body(m, 3.6, 10, 0, 5.6, -6, 1, "RYOKAN", "RYOKAN", .07, far=far, sides=(1, 1, 1)); gable_roof(m, 3.6, 10, -6, 1, 5.6, 2.2, "ROOF", "GABLE", "z", .8, far=far)
        m.box(-4.4, -.4, 0, 2.7, -5.6, -3, "trunk", .05); gable_roof(m, -4.4, -.4, -5.6, -3, 2.7, 1.2, "ROOF", "GABLE", "z", .7, far=True)
        m.panel([(-3.8, 1.1, -5.66), (-1.0, 1.1, -5.66), (-1.0, 2.5, -5.66), (-3.8, 2.5, -5.66)], T("NOREN", "z", -3.8, -1.0, 1.1, 2.5, cap=n_.UNLIT), (0, 0, -1))
        if not far:
            for x in (-4.9, .1):
                lantern(m, x, 2.0, -5.9, .42)
        tree(m, "PINE", -8.4, -5.4, 6.4, 6.4, one=1); hedge_across(m, 1.2, 9.6, -8.2)
    both(new, "FX_RYOKAN", ryokan)

    def hoto(m, far):
        body(m, -5.6, 5.6, 0, 3.8, -3.4, 3.4, "HOTO", "HOTO", .07, far=far); gable_roof(m, -5.6, 5.6, -3.4, 3.4, 3.8, 3.4, "ROOF", "GABLE", over=1.0, far=far)
        m.box(-1.0, 1.0, 5.8, 8.0, -1, 1, "trunk", .05); hip_roof(m, 1.7, 1.7, 7.9, .9, .3, ink=.05)
        m.cyl("y", 7.4, 1.5, -3.6, .16, 1.5, "trunk", 5, .03); sign(m, "HOTO", 6.2, 8.8, 2.9, 4.3, -3.8)
        if not far:
            m.cyl("z", -7.6, 1.5, -1.5, 1.45, .3, "trunk", 10, .06); m.cyl("z", -7.6, 1.5, -1.5, .4, .45, "dark", 6, .03)  # water wheel
            for x in (-4.4, 4.4):
                lantern(m, x, 2.5, -4.0, .36)
    both(new, "FX_HOTO", hoto)

    def pension(m, far):
        m.box(-4.4, 4.4, 3.0, 3.25, -5.8, -4, "cream", .04)
        if not far:
            for x in (-4.2, 0, 4.2):
                m.box(x - .08, x + .08, 0, 4.2, -5.7, -5.54, "white", .03)
            m.box(-4.4, 4.4, 4.0, 4.15, -5.7, -5.55, "white", .03); m.box(2.4, 3.2, 6, 9.4, 1, 1.8, "flap", .05)
        tree(m, "MAPLE", 6.8, -1.6, 6.2, 7.2, one=1); hedge_across(m, -6, -.4, -7.2)
    home(new, "FX_PENSION", "PENSION", "GABLE", "ROOF", "z", 4.6, 4.0, 5.2, 4.4, pension)

    def tea(m, far):
        body(m, 5.0, 9.2, 0, 2.8, -4.4, 1, "HOUSE", "HOUSE", .05, glow=False); gable_roof(m, 5.0, 9.2, -4.4, 1, 2.8, 1.4, "ROOF", "GABLE", "z", .5, far=far)
        hedge_across(m, -6, 2, -6.4); tree(m, "PINE", -7.2, -3, 5.6, 5.4, one=1)
        if not far:
            aerial(m, -2, 7.4, 0)
    home(new, "FX_TEAHOUSE", "HOUSE", "GABLE", "ROOF", "x", 5.2, 4.0, 5.2, 2.3, tea)
    m = new("FX_PINES")
    for x, z, h, s, cell in ((-4.6, 1.6, 9.5, 1, "PINE"), (4.4, 1.2, 8.4, -1, "MAPLE"), (.2, -1.6, 11.5, 1, "PINE")):
        tree(m, cell, x, z, h * (1 if cell == "PINE" else .87), h, one=s, turn=.2)
    m = new("FX_MAPLE"); tree(m, "MAPLE", 0, 0, 7.4, 8.4)

    def camp(m, far):  # tents lit from inside, round a fire
        for x, z, w in ((-3.6, 0, 2.2), (2.8, 1.8, 2.5)):
            p = [(x - w, 0, z - 2), (x + w, 0, z - 2), (x + w, 0, z + 2), (x - w, 0, z + 2), (x, w * 1.15, z - 1.6), (x, w * 1.15, z + 1.6)]
            m.part(p, [(0, 1, 4), (2, 3, 5), (0, 3, 5, 4), (1, 2, 5, 4), (0, 1, 2, 3)], lambda n, c: T("TENT", "z", x - w, x + w, 0, w * 1.15, cap=n_.UNLIT) if abs(n.z) > .5 else T("TENT", "x", z - 9, z - 1.9, 0, w * 1.4, cap=n_.UNLIT) if n.y > -.5 else "dark", .06)
        if not far:
            for k in range(4):
                a = k * .8
                m.tube([(-.4 - math.cos(a) * .9, 0, -2.6 - math.sin(a) * .5), (-.4 + math.cos(a) * .9, .5, -2.6 + math.sin(a) * .5)], .12, "trunk", 4, .02)
            m.cyl("y", -.4, .9, -2.6, .5, .6, "orange", 5, 0, r2=.05); m.cyl("y", -.4, .7, -2.7, .28, .4, "yellow", 5, 0, r2=.05)
    both(new, "FX_CAMP", camp)

    def pier(m, far):  # swan boats asleep along their jetty
        m.box(-1, 1, 0, .4, -6, 6, "trunk", .05)
        for z in (-5.6, -1.8, 1.8, 5.6):
            m.box(-1.2, -.9, -.6, 1.3, z - .15, z + .15, "trunk", .03); m.box(.9, 1.2, -.6, 1.3, z - .15, z + .15, "trunk", .03)
        for x, z in ((3.4, -4.4), (3.2, 0), (3.5, 4.2), (-3.2, 2.2)):
            tree(m, "SWAN", x, z, 3.4, 3.4, y=-.2, one=1, turn=.1)
        m.box(-.12, .12, .4, 3.4, -5.9, -5.7, "grey", .03); m.box(-.3, .3, 3.4, 3.9, -6.1, -5.5, "lamp", .04)
    both(new, "FX_PIER", pier)


def hokkaido(new):
    def farm(m, far):
        w, h, d = 5.4, 4.4, 7
        prof = [(-w, 0), (w, 0), (w, h), (w * .62, h + 3.1), (0, h + 4.7), (-w * .62, h + 3.1), (-w, h)]
        k = len(prof)
        m.part([(x, y, z) for z in (-d, d) for x, y in prof], [tuple(range(k)), tuple(range(k, 2 * k))] + [(a, (a + 1) % k, k + (a + 1) % k, k + a) for a in range(k)],
               lambda n, c: T("BARN", "z", -w, w, 0, h + 4.7) if abs(n.z) > .5 else T("BARNSIDE", "x", -d, d, 0, h) if abs(n.x) > .95 else T("SNOWROOF", "x", -d, d, h, h + 4.7), .08)
        m.panel([(-1.7, .1, -d - .03), (1.7, .1, -d - .03), (1.7, 4.7, -d - .03), (-1.7, 4.7, -d - .03)], T("BARN", "z", -w, w, 0, h + 4.7, cap=n_.UNLIT), (0, 0, -1))
        body(m, 5.4, 9.6, 0, 2.8, -3, 5, "BARNSIDE", "BARNSIDE", .05, glow=False); pent(m, 5.2, 10.2, -3.4, 5.4, 2.7, 1.5, "SNOWROOF", (1, 0))
        for x, r, t in ((-8.0, 1.7, 9.6), (-11.0, 1.4, 7.6)):
            m.cyl("y", x, t / 2, 3, r, t / 2, "grey", 9, .06); m.ball(x, t, 3, r * 1.03, .6, "white", 1, .05)
        if not far:
            for y in (2.4, 4.8, 7.2):
                m.cyl("y", -8.0, y, 3, 1.75, .09, "dark", 9, 0)
            m.box(-.3, .3, 9.0, 10.2, -.3, .3, "white", .04); m.box(-.7, .7, 10.2, 10.5, -.06, .06, "dark", .02)
    both(new, "HX_FARM", farm)

    def cabin(m, far):
        m.box(1.8, 2.7, 6.4, 9.6, .4, 1.3, "concrete", .05); m.box(1.7, 2.8, 9.6, 9.95, .3, 1.4, "white", .03)
        body(m, -2.2, 1.4, 0, 2.6, -5.4, -3.6, "BARNSIDE", "BARNSIDE", .04, glow=False); gable_roof(m, -2.2, 1.4, -5.4, -3.6, 2.5, 1.7, "SNOWROOF", "GABLE_B", "z", .5, .3, far=True)
        if not far:
            for x in (3.2, 4.0):
                tree(m, "SNOWMAN", 4.8, -4.6, 1.8, 2.4, one=1, turn=.1); break
            for k in range(4):
                m.box(-4.4, -2.6, .1 + k * .35, .38 + k * .35, -4.3, -3.8, "trunk", .02)
    home(new, "HX_HOME1", "HOUSE", "GABLE_B", "SNOWROOF", "x", 4.8, 3.8, 5.2, 4.2, cabin)

    def cabin2(m, far):
        m.box(-3.0, -2.2, 6.6, 9.4, .4, 1.2, "flap", .05); tree(m, "FIR2", 7.0, -.6, 4.2, 9.4, one=1)
        if not far:
            m.box(-4.4, 4.4, 2.7, 3.0, -5.4, -4.2, "white", .04); cooler(m, 3.4, .2, -4.4)
    home(new, "HX_HOME2", "HOUSE_B", "GABLE_B", "SNOWROOF", "z", 4.4, 4.2, 5.2, 4.6, cabin2)

    def ramen(m, far):
        body(m, -5, 5, 0, 3.7, -3, 3, "RAMEN", "RAMEN", .06, far=far); gable_roof(m, -5, 5, -3, 3, 3.7, 2.8, "SNOWROOF", "GABLE_B", over=.8, thick=.45, far=far)
        m.box(3.0, 3.8, 5.2, 8.0, .6, 1.4, "grey", .05)
        for x in () if far else (-5.4, 5.4):
            lantern(m, x, 2.3, -3.6, .5)
        if not far:
            tree(m, "SNOWMAN", 7.4, -2.4, 2.1, 2.8, one=1, turn=.1)
    both(new, "HX_RAMEN", ramen)

    def firs(m, far):
        for cell, x, z, h, s in (("FIR", 5.2, 1.8, 11.5, 1), ("FIR2", -5.0, 1.5, 13.0, 1), ("FIR", -.6, -.4, 15, -1), ("FIR2", 2.8, -2.2, 10, -1)):
            tree(m, cell, x, z, h * (.53 if cell == "FIR" else .43), h, one=s, turn=.2)
        if not far:
            tree(m, "SHRUB", -1.4, -2.8, 7, 2.2, one=1, turn=.1)
    both(new, "HX_FIRS", firs)

    def feast(m, far):  # the fir tree of the village, with its lights
        tree(m, "FIR", 0, 0, 7.4, 13.6)
        cols = ("red", "lamp", "cyan", "orange")
        for k in range(8 if far else 20):
            t = (k + .5) / (8 if far else 20)
            a, r = k * 2.4, 3.1 * (1 - t) + .2
            r2 = .34 if far else .2
            m.box(math.sin(a) * r - r2, math.sin(a) * r + r2, 1.8 + t * 11 - r2, 1.8 + t * 11 + r2, -.9 * (1 - t) - .5 - r2, -.9 * (1 - t) - .5 + r2, cols[k % 4], 0)
        m.box(-.5, .5, 13.2, 14.2, -.2, .2, "yellow", .05)
    both(new, "HX_FEAST", feast)

    def igloos(m, far):  # snow huts with a candle inside
        for x, z, r in ((-2.8, .5, 2.2), (2.6, -.6, 1.8)):
            m.ball(x, 0, z, r, 1.05, "white", 1 if far else 2, .06); m.box(x - r * .34, x + r * .34, 0, r * .62, z - r * 1.03, z - r * .7, "orange", .05); m.box(x - r * .2, x + r * .2, 0, r * .4, z - r * 1.06, z - r * .9, "lamp", 0)
        if not far:
            tree(m, "SNOWMAN", .2, -2.4, 1.8, 2.4, one=1, turn=.1)
    both(new, "HX_IGLOOS", igloos)
    m = new("HX_FENCE")
    for k in range(2):
        z = -5.5 + k * 5.5
        m.panel([(0, -.1, z), (0, -.1, z + 5.5), (0, 1.8, z + 5.5), (0, 1.8, z)], T("FENCE", "x", z, z + 5.5, -.1, 1.8), (-1, 0, 0)); m.panel([(0, -.1, z), (0, -.1, z + 5.5), (0, 1.8, z + 5.5), (0, 1.8, z)], T("FENCE", "x", z + 5.5, z, -.1, 1.8), (1, 0, 0))

    def hay(m, far):  # rolls of hay under snow
        for x, y, z in ((-2.4, 1.1, 0), (.1, 1.1, .5), (2.6, 1.1, .1), (-1.1, 3.0, .2)):
            m.cyl("z", x, y, z, 1.15, 1.0, "yellow", 9, .05, side="cream"); m.box(x - .8, x + .8, y + .95, y + 1.35, z - 1.0, z + 1.0, "white", .03)
    both(new, "HX_HAY", hay)

    def chapel(m, far):
        body(m, -3.4, 3.4, 0, 4.2, -3, 7, "HOUSE_B", "HOUSE_B", .06, glow=False); gable_roof(m, -3.4, 3.4, -3, 7, 4.2, 4.6, "SNOWROOF", "GABLE_B", "z", .6, far=far)
        m.box(-1.5, 1.5, 0, 8.6, -5, -2.4, "white", .06); m.cyl("y", 0, 10.8, -3.7, 1.9, 2.3, "white", 4, .06, r2=.08)
        m.box(-.75, .75, .1, 2.7, -5.1, -5, "orange", .05); m.box(-.5, .5, 5.4, 7.2, -5.08, -5, "lamp", .04)
        for x in () if far else (-3.45, 3.45):
            for z in (-1, 1.8, 4.6):
                m.box(x - .05, x + .05, 1.4, 3.4, z - .45, z + .45, "lamp", .03)
    both(new, "HX_CHAPEL", chapel)


def osaka(new):  # the ground is 7 m below the road
    B = -7

    def mansion(m, far):
        m.box(-6, 6, B, 27, -5.5, 5.5, shining("MANSION", -6, 6, B, 27, -5.5, 5.5), .08); m.box(-6.2, 6.2, 27, 27.6, -5.7, 5.7, "night2", 0)
        m.cyl("y", 2.6, 30, 1, 1.7, 1.5, "night2", 8, .06); m.box(-4, -.6, 27.6, 30.4, -1, 3, "night", .05)
        if not far:
            for r in range(7):  # balconies stand out
                y = B + 34 * (r * 1.0 + 3) / 10
                m.box(-6.15, 6.15, y, y + 1.1, -6.3, -5.9, lambda n, c, y=y: T("MANSION", "z", -6, 6, B, 27, cap=n_.UNLIT) if abs(n.z) > .5 else "night2", .04)
        m.box(6.1, 7.9, 9, 18, -5.6, -5.2, lambda n, c: T("V_KUSHI", "z", 6.1, 7.9, 9, 18, cap=n_.UNLIT) if n.z < -.5 else "night2", .06)
    both(new, "OX_MANSION", mansion)

    def office(m, far):
        m.box(-5, 5, B, 36, -5, 5, shining("GLASS", -5, 5, B, 36, -5, 5), .09); m.box(-5.3, 5.3, 36, 37, -5.3, 5.3, "night2", .05); m.box(-3, 3, 37, 41, -3, 3, shining("GLASS", -3, 3, 20, 41, -3, 3), .06)
        m.tube([(0, 41, 0), (0, 50, 0)], .16, "night2", 4, 0); m.box(-.3, .3, 50, 50.6, -.3, .3, "red", 0); m.box(5, 9, B, 21, -3, 5, shining("GLASS", 5, 9, B, 36, -3, 5), .07)
    both(new, "OX_OFFICE", office)

    def games(m, far):
        m.box(-6, 6, B, 14, -5.5, 5.5, shining("GAMES", -6, 6, B + 2, 14, -5.5, 5.5), .09)
        for s in (-1, 1):  # neon tubes down the corners
            m.box(s * 6.1 - .18, s * 6.1 + .18, B, 14.8, -5.85, -5.5, "cyan", 0)
        m.box(-6.3, 6.3, 14, 14.5, -5.8, 5.8, "red", .05); sign(m, "SAUNA", -5.0, 5.0, 15.4, 19.7, -4.6, .4, "night2", .08)
        if not far:
            for x in (-3.6, 3.6):
                m.tube([(x, 14.4, -4), (x, 18, -4), (x, 14.4, 0)], .1, "night", 4, 0)
    both(new, "OX_GAMES", games)

    def crab(m, far):  # the giant crab of a restaurant, claws raised
        m.box(-6, 6, B, 12, -5.5, 5.5, shining("DINERS", -6, 6, B, 24, -5.5, 5.5), .09); m.box(-6.3, 6.3, 12, 12.6, -5.8, 5.8, "night2", .05)
        m.ball(0, 15.6, -5.2, 3.3, .72, "flap", 1 if far else 2, .11); m.ball(0, 15.0, -5.7, 2.5, .6, "orange", 1, .05)
        for s in (-1, 1):
            m.tube([(s * 1.2, 17.4, -6), (s * 1.3, 18.8, -6.3)], .18, "flap", 4, .05); m.ball(s * 1.3, 19.2, -6.4, .55, 1, "white", 1, .05); m.ball(s * 1.25, 19.2, -6.9, .25, 1, "black", 1, 0)
            m.tube([(s * 2.6, 16.2, -5.6), (s * 5.2, 17.6, -5.9), (s * 5.6, 20.0, -6.1)], [.6, .5, .6], "flap", 5, .09)
            m.ball(s * 5.3, 21.6, -6.2, 1.35, 1.2, "flap", 1, .1); m.box(s * 5.3 - .35, s * 5.3 + .35, 22.4, 24, -6.6, -5.8, "orange", .06, top=(.2, .2, .2))
            for k in range(3):
                m.tube([(s * 2.6, 14.8 - k * .5, -5.6), (s * (5.0 + k * .3), 15.6 - k * 1.3, -6), (s * (5.8 + k * .2), 13.2 - k * 1.1, -6.2)], [.35, .3, .1], "flap", 4, .07)
        sign(m, "CLAW", -4.4, 4.4, 8.2, 12.2, -6.2, .5, "night2", .08)
    both(new, "OX_CRAB", crab)

    def stack(m, far):  # thin buildings squeezed together
        for x0, x1, h, cell, z in ((-7, -2.6, 24, "DINERS", 0), (-2.4, 2.2, 31, "MANSION", .6), (2.4, 7, 19, "BLOCK", -.4)):
            m.box(x0, x1, B, h, -5 + z, 5, shining(cell, x0 - 1.5, x1 + 1.5, B, h, -5 + z, 5), .07); m.box(x0 - .1, x1 + .1, h, h + .5, -5.2 + z, 5, "night2", 0)
        sign(m, "V_KARA", 7.0, 8.8, 5, 14, -5.4, .35, "night2"); sign(m, "V_TAKO", -9.0, -7.2, 8, 17, -5.0, .35, "night2"); sign(m, "SIGNS", 2.2, 7.2, 20, 23.4, -5.3, .4, "night2")
        if not far:
            m.cyl("y", -4.8, 26, 1, 1.2, 1.4, "night2", 7, .05); m.box(-1.2, 1, 31.4, 33.4, -1, 1.5, "night", .05)
    both(new, "OX_STACK", stack)

    def boat(m, far):  # festival boat, a wall of paper lanterns
        m.loft([(-6.5, [(.4, .8), (.9, 1.9)]), (-4, [(1.5, 0), (2.0, 1.4)]), (4, [(1.5, 0), (2.0, 1.4)]), (6.5, [(.4, .8), (.9, 1.9)])], "trunk", .08)
        for z in (-2.2, 2.2):
            m.box(-1.6, 1.6, 1.3, 1.6, z - .1, z + .1, "flap", .03)
            for r in range(4):
                n = 5 - r
                for k in range(n):
                    x = (k - (n - 1) / 2) * 1.05
                    m.box(x - .36, x + .36, 9.2 + r * 1.25, 10.2 + r * 1.25, z - .3, z + .3, lambda q, c, x=x, r=r, z=z: T("LANTERN", "z", x - .36, x + .36, 9.2 + r * 1.25, 10.2 + r * 1.25, cap=n_.UNLIT) if abs(q.z) > .5 else "lamp", .04)
            m.box(-.1, .1, 1.6, 9.2, z - .1, z + .1, "trunk", .03)
    both(new, "OX_BOAT", boat)


def sea(new):
    def terraces(m, far):  # houses climbing the hill on their stone walls
        for x, y, z, cell, roof, al in ((0, 0, -1, "HOUSE", "ROOF", "x"), (8.6, 2.6, 2.6, "HOUSE_B", "ROOF2", "z")):
            if y:
                m.box(x - 5, x + 5, -.4, y, z - 5, z + 5, lambda n, c: "dark" if abs(n.y) > .5 else T("WALL", "z", x - 5, x + 5, -3.0, y) if abs(n.z) > .5 else T("WALL", "x", z - 5, z + 5, -3.0, y), .06)
            body(m, x - 4.2, x + 4.2, y, y + 5.2, z - 3.6, z + 3.6, cell, cell, .06, far=far); gable_roof(m, x - 4.2, x + 4.2, z - 3.6, z + 3.6, y + 5.2, 2.1, roof, "GABLE", al, .7, far=far)
        tree(m, "ORANGE", -6.2, -3.4, 4.8, 4.4, one=1); hedge_across(m, -5, 3.4, -6.4)
        if not far:
            aerial(m, -2, 7.2, -1)
    both(new, "SX_TERRACES", terraces)

    def annex(m, far):
        pent(m, -4.8, 4.8, -5.2, -3.6, 2.6, .8, "ROOF"); hedge_across(m, -5.4, 1.6, -6.4); tree(m, "PINE", 6.0, -3.0, 6.0, 6.0, one=1)
        if not far:
            cooler(m, 3.0, 3.6, -3.8)
    home(new, "SX_HOME", "HOUSE_B", "GABLE", "ROOF", "x", 4.4, 3.6, 5.2, 2.1, annex)

    def store(m, far):
        body(m, -5, 5, 0, 3.6, -3, 3, "STORE", "STORE", .06, far=far); m.box(-5.3, 5.3, 3.6, 4.0, -3.3, 3.3, "grey", .05)
        body(m, -4, 1, 4, 6.4, -1.6, 3, "HOUSE", "HOUSE", .05, glow=False); gable_roof(m, -4, 1, -1.6, 3, 6.4, 1.5, "ROOF2", "GABLE", over=.5, far=far)
        m.box(-5.4, 5.4, 2.7, 2.95, -4.6, -3, "blue", .04)
        if not far:
            for x in (-3.8, -2.2, 2.6):
                m.box(x, x + 1.3, 0, .7, -4.4, -3.5, "cream", .04); m.box(x + .1, x + 1.2, .7, .78, -4.3, -3.6, "cyan", 0)
    both(new, "SX_STORE", store)

    def harbour(m, far):  # warehouses and a crane
        for z, h in ((-4, 4.6), (4.4, 5.2)):
            body(m, -5, 5, 0, h, z - 3.8, z + 3.8, "SHED", "SHED", .07, far=far); gable_roof(m, -5, 5, z - 3.8, z + 3.8, h, 2.2, "ROOF2", "SHED", "z", .3, .2, far=far)
        for x, z in ((7, -5), (9, -5), (7, -3), (9, -3)):
            m.box(x - .14, x + .14, 0, 9, z - .14, z + .14, "orange", .04)
        m.box(6.6, 9.4, 9, 10.6, -5.4, -2.6, "yellow", .06); m.tube([(8, 10.4, -4), (3, 16.5, -5.5)], [.3, .14], "orange", 4, .05); m.tube([(3, 16.5, -5.5), (3, 9.6, -5.5)], .05, "dark", 3, 0)
    both(new, "SX_HARBOUR", harbour)
    m = new("SX_GROVE")
    for x, z, h, s in ((-3.6, 1.6, 5.4, 1), (3.4, 1.0, 5.0, -1), (.2, -1.8, 4.6, 1)):
        tree(m, "ORANGE", x, z, h * 1.08, h, one=s, turn=.2)
    m = new("SX_PINES")
    for x, z, h, s in ((-2.8, 1.4, 9.4, 1), (3.2, -1.2, 7.6, -1)):
        tree(m, "PINE", x, z, h, h, one=s, turn=.2)

    def isle(m, far):  # rock with its pines and a small gate
        m.ball(0, -.6, 0, 6.4, .36, "concrete", 1, .1, .14); m.ball(1.6, .6, .6, 3.6, .4, "hill", 1, .06, .1)
        tree(m, "PINE", 1.6, .6, 7.2, 7.2, y=1.4); tree(m, "PINE", -2.6, 1.6, 4.6, 4.6, y=.8, one=1); torii(m, 1.0, 2.8, .14, x=-2.2, z=-3.0)
    both(new, "SX_ISLE", isle)

    def ferry(m, far):  # night ferry, all lights on
        m.loft([(-15, [(3.0, 0), (3.6, 3.4)]), (9, [(3.0, 0), (3.6, 3.4)]), (15, [(.3, .6), (1.2, 4.4)])], lambda n, c: T("FERRY", "x", *((-15, 15) if n.x > 0 else (15, -15)), 0, 9.4) if abs(n.x) > .5 else "white", .09)
        for y0, y1, z0, z1, w in ((3.4, 6.0, -14, 8, 3.3), (6.0, 8.4, -12, 5, 2.8)):
            m.box(-w, w, y0, y1, z0, z1, lambda n, c: "white" if abs(n.y) > .5 else T("FERRY", "x", *((-15, 15) if n.x > 0 else (15, -15)), y0 - 6 * (y1 - y0) / 2.6 * .66, y1, cap=n_.UNLIT) if abs(n.x) > .5 else "lamp", .06)
        m.box(-2.2, 2.2, 8.4, 10.4, 1, 4, "white", .06); m.box(-2.0, 2.0, 9.0, 9.9, 4, 4.1, "lamp", 0); m.cyl("y", 0, 10.2, -5, 1.2, 1.8, "flap", 8, .07); m.cyl("y", 0, 11.6, -5, 1.25, .4, "black", 8, .03)
        m.tube([(0, 10.4, 2), (0, 14.6, 2)], .1, "grey", 4, .03)
        for k in range(8):
            m.box(-.18, .18, 14.4 - abs(k - 4) * 1.0, 14.8 - abs(k - 4) * 1.0, -12 + k * 3.5 - .18, -12 + k * 3.5 + .18, "lamp", 0)
    both(new, "SX_FERRY", ferry)


def ito(new):
    def hotel(m, far):
        m.box(-9, 9, 0, 28, -4.5, 4.5, shining("HOTEL", -9, 9, 0, 28, -4.5, 4.5, "grey"), .1); m.box(-5, 5, 28, 31, -3, 3, "cream", .07); sign(m, "NEON", -7.4, 7.4, 29.4, 33.6, -4.6, .4, "night", .09)
        m.box(-10.4, 10.4, 0, 3.8, -8.4, 4.8, lambda n, c: "concrete" if abs(n.y) > .5 else face("LOBBY", n, -10.4, 10.4, 0, 3.8, -8.4, 4.8, cap=n_.UNLIT), .08); m.box(-3.6, 3.6, 3.8, 4.4, -12, -8.4, "cream", .06)
        for x in (-3.2, 3.2):
            m.box(x - .2, x + .2, 0, 3.8, -11.8, -11.4, "cream", .04)
        if not far:
            for r in range(7):
                y = 28 * (r + 1) / 8
                m.box(-9.1, 9.1, y, y + 1.0, -5.4, -4.9, lambda n, c, y=y: T("HOTEL", "z", -9, 9, 0, 28, cap=n_.UNLIT) if abs(n.z) > .5 else "cream", .04)
        for x in (-7, -2.4, 2.4, 7):  # roof garden over the lobby
            tree(m, "SHRUB", x, -7.2, 3.6, 1.5, y=3.8, one=1, turn=.1)
        for x in (-7.8, 7.6):
            tree(m, "PALM", x, -10.6, 6.0, 8.2, one=1)
    both(new, "IX_HOTEL", hotel)

    def steps(m, far):  # stepped down the slope, one terrace per floor
        for k in range(4):
            x0, y1 = -8 + k * 4.4, 9 + k * 5
            m.box(x0, 10, 0 if k == 0 else y1 - 5.4, y1, -5 + k * .5, 5, shining("HOTEL", -8, 14, 0, 24, -5, 7, "grey"), .08)
            m.box(x0 - .1, x0 + 4.4, y1, y1 + .5, -5.1 + k * .5, 5.1, "cream", .05)
            if not far:
                m.box(x0 + .6, x0 + 1.8, y1 + .5, y1 + 1.5, -4.4 + k * .5, -3.4 + k * .5, "green", .04)
        sign(m, "ONSEN", -9.8, -8.3, 3, 10.5, -5.2, .4, "red")
    both(new, "IX_STEPS", steps)

    def ryokan(m, far):  # wooden inn on the river front, with its lookout
        body(m, -7.4, 7.4, 0, 8.4, -4, 4.4, "RYOKAN", "RYOKAN", .08, far=far); hip_roof(m, 8.8, 5.8, 8.2, 2.8, .55, ink=.08)
        m.box(2.8, 6.4, 9.4, 13.8, -1.6, 2, shining("RYOKAN", 2.8, 6.4, 9.4, 22, -1.6, 2), .06); hip_roof(m, 3.0, 3.0, 13.6, 1.8, .15, x=4.6, z=.2)
        m.box(-4.4, -.8, 0, 2.8, -6.4, -4, "trunk", .05); gable_roof(m, -4.4, -.8, -6.4, -4, 2.8, 1.2, "ROOF", "GABLE", "z", .7, far=True)
        m.panel([(-3.9, 1.0, -6.46), (-1.3, 1.0, -6.46), (-1.3, 2.7, -6.46), (-3.9, 2.7, -6.46)], T("YU", "z", -3.9, -1.3, 1.0, 2.7, cap=n_.UNLIT), (0, 0, -1))
        for x in () if far else (-5.0, -.2, 2.6, 5.2):
            lantern(m, x, 2.2, -5.0, .4)
        tree(m, "TREE", 9.0, -4.0, 5.0, 6.0, one=1)
    both(new, "IX_RYOKAN", ryokan)
    row(new, "IX_SHOPS", "SHOPS", 3, 5.6, 4.2, (6.4, 7.4, 6.4), ("ROOF", None, "ROOF"), 6.4, end="RYOKAN")
    m = new("IX_PALMS")
    for x, z, h, s in ((-3.0, 1, 9.4, 1), (2.6, -1, 11.8, -1)):
        tree(m, "PALM", x, z, h * .75, h, one=s, turn=.2)
    for x in (-1, 1.4):
        tree(m, "SHRUB", x, -1.8, 4.4, 1.6, one=1, turn=.1)
    m = new("IX_PARASOLS")  # beach café closed for the night, strings of bulbs
    for x, z, c in ((-2.6, -1, "flap"), (.6, 1, "cream"), (3.6, -.6, "blue")):
        m.tube([(x, 0, z), (x, 2.6, z)], .07, "grey", 4, .02); m.cyl("y", x, 2.7, z, 1.6, .35, c, 8, .05, r2=.1); m.cyl("y", x, .75, z, .6, .06, "cream", 7, .03)

    def family(m, far):  # mother capybara and her little ones out for a walk by lantern light
        m.box(-3.4, 3.4, -9, 0, -10.5, 9, "concrete", .07)
        capybara(m, 0, 0, -5.6, 2.3, -.35)
        for k in range(4):
            capybara(m, (-.7, .6, -.4, .8)[k], 0, .2 + k * 2.3, 1.0 - k * .08, -.3 + k * .06, k != 1)
        for z in (-9.8, 8.4):
            m.box(-3.0, -2.7, 0, 3.4, z - .15, z + .15, "trunk", .03); lantern(m, -2.85, 3.7, z, .5)
        m.box(2.2, 2.9, .2, 5.4, -9.9, -9.6, lambda n, c: T("YUZUYU", "z", 2.2, 2.9, 2.2, 5.4, cap=n_.UNLIT) if n.z < -.5 else "orange", .05)
    both(new, "IX_FAMILY", family)


def kyoto(new):
    def machiyas(m, far):  # a street of town houses, gable to gable
        for k in range(4):
            z0, h, cell = -12 + k * 6, (5.4, 5.9, 5.2, 5.6)[k], ("MACHIYA", "MACHIYA2")[k % 2]
            body(m, -4.2, 4.2, 0, h, z0, z0 + 5.8, "MACHIYA" if k else "MACHIYA2", cell, .06, far=far, sides=(k == 0, 1, 1)); gable_roof(m, -4.2, 4.2, z0, z0 + 5.8, h, 1.9, ("ROOF", "ROOF2")[k % 2], "GABLE", "z", .5, far=far)
            if far:
                continue
            for s in (-1, 1):
                x0, x1 = sorted((s * 4.2, s * 5.5)); pent(m, x0, x1, z0 + .1, z0 + 5.7, 2.75, .6, "ROOF", (s, 0)); lantern(m, s * 5.0, 2.0, z0 + 1.2, .3)
    both(new, "KX_MACHIYAS", machiyas)

    def gate(m, far):  # two-storey gate between temple walls
        for x in (-4.4, -1.6, 1.6, 4.4):
            m.box(x - .35, x + .35, 0, 4.6, -1.8, 1.8, "flap", .05)
        m.box(-5, 5, 4.4, 8.2, -2.2, 2.2, lambda n, c: "dark" if abs(n.y) > .5 else T("GATE", "z", -5, 5, 0.4, 8.2) if abs(n.z) > .5 else T("GATE", "x", -4, 4, .4, 8.2), .07)
        hip_roof(m, 6.4, 3.6, 3.9, 1.2, .82); hip_roof(m, 7.2, 4.6, 8.0, 3.2, .45, ink=.08); m.box(-3.6, 3.6, 11.0, 11.5, -.35, .35, "dark", .05)
        for s in (-1, 1):
            x0, x1 = sorted((s * 5.2, s * 11)); m.box(x0, x1, 0, 2.3, -.35, .35, lambda n, c: T("WALL", "z", x0, x1, 0, 2.6) if abs(n.z) > .5 else "dark", .05); gable_roof(m, x0, x1, -.35, .35, 2.3, .4, "ROOF", "ROOF", over=.35, thick=.16, far=True, ink=.04)
        if not far:
            lantern(m, 0, 3.2, -1.2, .7)
            for x in (-7.2, 7.2):
                m.box(x - .42, x + .42, 0, .3, -3.4, -2.6, "concrete", .03); m.box(x - .16, x + .16, .3, 1.4, -3.16, -2.84, "concrete", .03); m.box(x - .34, x + .34, 1.4, 2.0, -3.34, -2.66, "lamp", .03); hip_roof(m, .66, .66, 2.0, .5, .2, ink=.03, x=x, z=-3)
    both(new, "KX_GATE", gate)

    def wall(m, far):
        m.box(-.35, .35, -.3, 2.1, -6, 6, lambda n, c: T("WALL", "x", *((-6, 6) if n.x > 0 else (6, -6)), -.3, 2.4) if abs(n.x) > .5 else "dark", .05); gable_roof(m, -.35, .35, -6, 6, 2.1, .4, "ROOF", "ROOF", "z", .4, .16, .04, far=True)
    both(new, "KX_WALL", wall)
    m = new("KX_BAMBOO")
    for x, z, h, s in ((-4.6, 1.8, 11, 1), (4.4, 1.2, 12, 1), (0, -1.4, 13, -1)):
        tree(m, "BAMBOO", x, z, 9.4, h, one=s, turn=.16)

    def tea(m, far):  # tea house, red parasols
        body(m, -4.4, 4.4, 0, 3.0, -1.4, 4, "MACHIYA", "MACHIYA2", .06, far=far); gable_roof(m, -4.4, 4.4, -1.4, 4, 3.0, 2.0, "ROOF2", "GABLE", over=.9, far=far)
        for x in (-2.8, 2.6):
            tree(m, "PARASOL", x, -3.8, 4.0, 3.0, one=1, turn=.05)
        tree(m, "MAPLE", 6.8, -.6, 7.4, 7.4, one=1)
        if not far:
            for x in (-4.6, 4.6):
                lantern(m, x, 2.0, -2.0, .36)
    both(new, "KX_TEA", tea)
    m = new("KX_GROVE")
    for cell, x, z, h, s in (("MAPLE", -3.8, 1.5, 9.0, 1), ("GINKGO", 3.6, .8, 10.4, -1), ("MAPLE", .4, -2, 7.4, 1)):
        tree(m, cell, x, z, h, h, one=s, turn=.2)
    m = new("KX_PINE"); tree(m, "PINE", 0, 0, 6.6, 6.6)

    def bridge(m, far):  # red bridge over a stream of the gardens
        P = lambda t: 1.9 * (1 - (2 * t - 1) ** 2)
        n = 4 if far else 7
        for k in range(n):
            a, b = k / n, (k + 1) / n
            x0, x1 = -5.5 + 11 * a, -5.5 + 11 * b
            m.part([(x, P(t) + h, z) for h in (0, .3) for x, t, z in ((x0, a, -1.4), (x1, b, -1.4), (x1, b, 1.4), (x0, a, 1.4))], n_.BOX, "flap", .05)
            for z in (-1.4, 1.4):
                m.box(x0 - .1, x0 + .1, P(a) + .2, P(a) + 1.5, z - .1, z + .1, "flap", .03); m.tube([(x0, P(a) + 1.4, z), (x1, P(b) + 1.4, z)], .1, "flap", 4, .03)
        tree(m, "MAPLE", -7.0, 1.6, 6.4, 6.4, one=1); tree(m, "PINE", 6.8, 1.0, 5.2, 5.2, one=1)
    both(new, "KX_BRIDGE", bridge)

    def gold(m, far):  # the golden pavilion on its pond
        m.box(-13, 13, -.5, -.3, -11, 9, "blue", 0); m.box(-8, 8, -.4, .3, -5, 6, "concrete", .07)
        for w, d, y0, y1 in ((6.0, 4.6, .3, 3.6), (6.0, 4.6, 4.3, 7.4), (3.8, 3.2, 9.4, 12.2)):
            m.box(-w, w, y0, y1, -d, d, shining("GOLD", -w, w, y0, y1, -d, d), .07)
        hip_roof(m, 7.4, 6.0, 3.4, 1.0, .86); hip_roof(m, 7.8, 6.4, 7.2, 2.4, .5, ink=.08); hip_roof(m, 5.2, 4.6, 12.0, 2.4, .06, ink=.08)
        m.box(-.15, .15, 14.2, 15.2, -.15, .15, "gold", .03); m.panel([(-.9, 15.0, 0), (.9, 15.0, 0), (.3, 16.6, 0)], "gold", (0, 0, -1))
        m.panel([(-6, -.28, -10), (6, -.28, -10), (6, -.28, -5.2), (-6, -.28, -5.2)], T("GOLD", "y", -6, 6, -10, -5.2, (200, 150, 110), n_.UNLIT), (0, 1, 0))  # its reflection
        tree(m, "PINE", -10.2, 1.6, 8, 8, one=1); tree(m, "MAPLE", 10.4, 2.4, 9, 9, one=-1); tree(m, "PINE", 9.0, -7, 4.6, 4.6, one=1)
    both(new, "KX_GOLD", gold)


def town(new):
    def festival(m, far):  # summer dance round its tower
        for x in (-2, 2):
            for z in (-2, 2):
                m.box(x - .16, x + .16, 0, 7.4, z - .16, z + .16, "trunk", .04)
        for y in (2.6, 5.0):
            m.box(-2.5, 2.5, y, y + .9, -2.5, 2.5, "cream", .05)
            for k in range(0 if far else 5):
                m.box(-2.4 + k, -1.9 + k, y, y + .9, -2.54, -2.5, "red", 0); m.box(-2.54, -2.5, y, y + .9, -2.4 + k, -1.9 + k, "red", 0); m.box(2.5, 2.54, y, y + .9, -2.4 + k, -1.9 + k, "red", 0)
        gable_roof(m, -2.6, 2.6, -2.6, 2.6, 7.4, 1.8, "ROOF2", "GABLE", "z", .6, .2, far=True); m.cyl("z", 0, 6.6, -.6, .75, .6, "flap", 9, .05, side="trunk")
        for x, z, c in ((-8, -3, "flap"), (-8, 2.6, "blue"), (8, -2.4, "yellow"), (8, 3, "flap")):  # stalls
            m.box(x - 1.7, x + 1.7, 0, 1.2, z - 1.2, z + 1.2, "cream", .05); m.box(x - 1.6, x + 1.6, 1.2, 2.5, z - .3, z + 1.2, "lamp", 0); m.box(x - 2, x + 2, 2.5, 3.3, z - 1.6, z + 1.6, c, .06, top=(.5, .9, .5))
        cols = ("red", "lamp", "orange", "lamp")
        for a, b in (((-2.4, -2.4), (-9.6, -6.4)), ((2.4, -2.4), (9.6, -6.2)), ((-2.4, 2.4), (-9.6, 6.4)), ((2.4, 2.4), (9.6, 6.4))):  # strings of lanterns
            n = 5 if far else 8
            for k in range(n + 1):
                t = k / n
                x, z, y = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, 7.2 - 2.4 * t - 1.6 * 4 * t * (1 - t) * .5
                m.box(x - .24, x + .24, y - .3, y + .3, z - .24, z + .24, cols[k % 4], .03)
            m.box(b[0] - .08, b[0] + .08, 0, 5, b[1] - .08, b[1] + .08, "trunk", .03)
    both(new, "TX_FESTIVAL", festival)


def trains(new):  # on the main texture
    for name, low, band in (("TRAIN", "grey", "green"), ("RAILCAR", "cream", "flap")):
        def shape(m, far):
            m.box(-1.5, 1.5, .9, 4.4, -9.6, 9.6, lambda n, c: "grey" if n.y > .5 else "dark" if n.y < -.5 else low, .08, bevel=.0); m.box(-1.3, 1.3, .1, .9, -8.4, 8.4, "black", 0)
            for s in (-1, 1):
                x = s * 1.53
                m.panel([(x, 1.1, -9.6), (x, 1.1, 9.6), (x, 1.9, 9.6), (x, 1.9, -9.6)], band, (s, 0, 0))
                for k in range(6):
                    z = -8.6 + k * 3.0
                    m.panel([(x, 2.35, z), (x, 2.35, z + 2.2), (x, 3.7, z + 2.2), (x, 3.7, z)], "lamp" if (k * 5) % 7 != 4 else "sodium", (s, 0, 0))
                    if not far and k < 5:
                        m.panel([(x, 1.1, z + 2.4), (x, 1.1, z + 2.8), (x, 3.9, z + 2.8), (x, 3.9, z + 2.4)], "dark", (s, 0, 0))
            for s in (-1, 1):
                z = s * 9.63
                m.panel([(-1.2, 2.3, z), (1.2, 2.3, z), (1.2, 3.8, z), (-1.2, 3.8, z)], "night", (0, 0, s)); m.panel([(-1.5, 1.1, z), (1.5, 1.1, z), (1.5, 1.9, z), (-1.5, 1.9, z)], band, (0, 0, s))
                for x in (-1, 1):
                    m.box(x - .18, x + .18, 1.35, 1.65, z - .05, z + .05, "red" if s < 0 else "lamp", 0)
        both(new, name, shape)


def tokyo(new, tower, blade, advert):  # built like the other towers of Tokyo, on the main texture
    from types import SimpleNamespace as N
    pic = lambda cell, x0, x1, y0, y1, z0, z1, a=0, b=0: (lambda n, c: "night2" if abs(n.y) > .5 else T(cell, "z", x0 - a, x1 + a, y0, y1 + b, (206, 200, 232), n_.UNLIT) if abs(n.z) > .5 else T(cell, "x", z0 - a, z1 + a, y0, y1 + b, (255, 250, 255), n_.UNLIT))

    def steps(m, far):  # tower in three steps, lit crown
        for w, y0, y1 in ((7, -7, 14), (5.4, 14, 30), (3.6, 30, 42)):
            m.box(-w, w, y0, y1, -w, w, pic("FAC_C", -w, w, y0, y0 + 40, -w, w), .08); m.box(-w - .2, w + .2, y1 - .3, y1 + .3, -w - .2, w + .2, "night2" if y1 < 40 else "sodium", 0)
        m.tube([(0, 42, 0), (0, 54, 0)], [.3, .08], "night2", 4, 0); m.box(-.3, .3, 54, 54.6, -.3, .3, "red", 0)
    both(new, "TK_STEPS", steps)

    def twins(m, far):  # twin towers joined by a bridge
        for s, h in ((-1, 34), (1, 30)):
            x0, x1 = sorted((s * 1.6, s * 7.4)); m.box(x0, x1, -7, h, -4.5, 4.5, pic("FAC_A", x0, x1, -7, h, -4.5, 4.5), .08); m.box(x0 + .8, x1 - .8, h, h + 2, -3, 3, "night", .04)
            m.box(s * 4.5 - .3, s * 4.5 + .3, h + 2, h + 2.6, -3, -2.4, "red", 0)
        for y in (12, 22):
            m.box(-1.6, 1.6, y, y + 2.6, -2, 2, "sodium", .05)
    both(new, "TK_TWINS", twins)

    def flats(m, far):  # flats with their balconies and outside stairs
        m.box(-7, 7, -7, 22, -5, 5, pic("FAC_B", -7, 7, -7, 22, -5, 5), .08)
        for r in range(0 if far else 7):
            y = -1 + r * 3.2
            m.box(-7.1, 4.6, y, y + 1.1, -6.2, -5.8, "night2", .04)
        m.box(5.0, 7.2, -7, 24, -6.6, -5, "night2", .05); m.cyl("y", -3, 24.4, 0, 1.6, 1.6, "night2", 8, .06); advert(m, "AD_C", 3.6, 24, 3.4, 4.2)
        blade(m, "SGN_D", 7, 5, 6, 13)
    both(new, "TK_FLATS", flats)

    def alley(m, far):  # narrow buildings side by side, a sign on each
        for x0, x1, h, cell, sg, z in ((-7.4, -3.4, 17, "FAC_D", "SGN_A", 0), (-3.2, 1.0, 25, "FAC_E", "SGN_B", .7), (1.2, 7.4, 13, "FAC_F", "SGN_F", -.3)):
            m.box(x0, x1, -7, h, -5 + z, 5, pic(cell, x0, x1, -7, h, -5 + z, 5, 1), .07); m.box(x0 + .5, x1 - .5, h, h + 1.2, -2, 2, "night", .04)
            m.box(x1 - 1.4, x1 - .1, h * .35, h * .35 + 6, -5.5 + z, -5.1 + z, lambda n, c: T(sg, "z", x1 - 1.4, x1 - .1, h * .35, h * .35 + 6, cap=n_.UNLIT) if n.z < -.5 else "night2", .05)
        m.box(1.6, 7.0, 14.4, 18.6, -4.8, -4.4, lambda n, c: T("AD_B", "z", 1.6, 7.0, 14.4, 18.6, cap=n_.UNLIT) if n.z < -.5 else "night2", .07)
    both(new, "TK_ALLEY", alley)

    def garage(m, far):  # hall with a curved roof and a big screen
        m.box(-7.6, 7.6, -7, 9, -6, 6, pic("FAC_F", -7.6, 7.6, -7, 9, -6, 6), .08)
        n = 5 if far else 8
        ring = [(7.9 * math.cos(math.pi * k / n), 9 + 3.6 * math.sin(math.pi * k / n)) for k in range(n + 1)]
        m.part([(x, y, z) for z in (-6.3, 6.3) for x, y in ring], [tuple(range(n + 1)), tuple(range(n + 1, 2 * n + 2)), (0, n, 2 * n + 1, n + 1)] + [(k, k + 1, n + 2 + k, n + 1 + k) for k in range(n)], lambda q, c: "night2" if abs(q.z) < .5 else "night", .07)
        for z in (-6.35, 6.35):  # a lit rim round the end of the roof
            for a, b in zip(ring, ring[1:]):
                m.tube([(a[0] * .97, a[1] - .2, z), (b[0] * .97, b[1] - .2, z)], .14, "sodium", 3, 0)
        advert(m, "AD_A", 5.4, 1.6, 6.8, 5.6); blade(m, "SGN_F", 7.6, 6, -1, 7)
    both(new, "TK_HALL", garage)

    def red(m, far):  # the great red tower, seen between the buildings
        lv = [(0, 11), (14, 7.0), (28, 4.4), (44, 2.8), (60, 1.6), (78, .8)]
        lamp = "orange"
        for (y0, w0), (y1, w1) in zip(lv, lv[1:]):
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                m.tube([(a * w0, y0 - 7, b * w0), (a * w1, y1 - 7, b * w1)], [.55 * (w0 / 11) ** .3, .5 * (w1 / 11) ** .3], lamp, 4, 0)
            for s in (-1, 1):
                m.tube([(-w0, y0 - 7, s * w0), (w1, y1 - 7, s * w1)], .2, "flap", 3, 0); m.tube([(w0, y0 - 7, s * w0), (-w1, y1 - 7, s * w1)], .2, "flap", 3, 0); m.tube([(s * w0, y0 - 7, -w0), (s * w1, y1 - 7, w1)], .2, "flap", 3, 0)
            m.box(-w1 - .2, w1 + .2, y1 - 7.4, y1 - 6.8, -w1 - .2, w1 + .2, lamp, 0)
        m.box(-5, 5, 23, 28, -5, 5, lambda n, c: "white" if abs(n.y) > .5 else "lamp", .1); m.box(-5.3, 5.3, 25, 25.8, -5.3, 5.3, "white", 0); m.box(-2.1, 2.1, 51, 54, -2.1, 2.1, "lamp", .06)
        m.tube([(0, 71, 0), (0, 88, 0)], [.4, .1], "white", 4, 0); m.box(-.5, .5, 88, 89, -.5, .5, "red", 0)
    m = new("TK_RED"); red(m, False)


PLACE = dict(FUJI=fuji, HOKKAIDO=hokkaido, OSAKA=osaka, SEA=sea, ITO=ito, KYOTO=kyoto, TOWN=town)
