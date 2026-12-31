"""Models of the places of the Pacific coast: Yokohama, the Wangan with Daikoku, Hamamatsu. Part of place_models.py, which lends its
shapes (use). Same rules: origin on the ground of the place, the road runs along z and is seen from -z."""
import math
import place_models_shore as shore
from place_models_south import pic, walls

UNLIT = 3


def use(tools):
    globals()["PLACE"] = shore.add(tools, PLACE)
    for k in ("T", "LIT", "SHADE", "cards", "house", "board", "tower", "hang", "front", "hip_roof", "torii"):
        globals()[k] = tools[k]


def both(m, cell, x0, x1, y0, y1):
    """flat picture with a back"""
    pic(m, cell, x0, x1, y0, y1, 0)
    m.panel([(x0, y0, .1), (x1, y0, .1), (x1, y1, .1), (x0, y1, .1)], T(cell, "z", x0, x1, y0, y1, SHADE, UNLIT), (0, 0, 1))


# ---- Yokohama --------------------------------------------------------------------------------------------------
def yokohama(new):
    m = new("YK_WHEEL"); both(m, "WHEEL", -16.5, 16.5, 0, 36)  # the big wheel
    m.box(-9.4, 9.4, 0, 2.7, .4, 4, "dark", .07)
    m = new("YK_WARE")  # red brick warehouse, long side to the road, iron galleries and a stepped gable
    m.box(-9, 9, 0, 8.4, -5, 5, walls("WARE", 9, 5, 0, 8.4), .08)
    P = [(-9.5, 8.3, -5.5), (9.5, 8.3, -5.5), (9.5, 8.3, 5.5), (-9.5, 8.3, 5.5), (-9.5, 11.2, 0), (9.5, 11.2, 0)]
    m.part(P, [(0, 1, 5, 4), (2, 3, 4, 5), (0, 4, 3), (1, 2, 5), (0, 3, 2, 1)], lambda n, c: "dark" if n.y < -.5 else T("ROOF", "z", -9.5, 9.5, 8.3, 11.2) if n.y > .1 else "flap", .08)
    m.box(-9, 9, 3.9, 4.15, -6.4, -5, "dark", .04)
    for x in (-8.6, -4.3, 0, 4.3, 8.6): m.box(x - .1, x + .1, 0, 3.9, -6.3, -6.1, "dark", 0)
    for x in (-5, 5): m.box(x - .5, x + .5, 10, 12.4, .6, 1.6, "flap", .05)
    m = new("YK_SHIP"); both(m, "SHIP", -15, 15, -.8, 20)
    m = new("YK_GATE")  # gate of the Chinese quarter: four pillars, three roofs
    for x in (-5.6, -3.0, 3.0, 5.6):
        m.cyl("y", x, 3.4, 0, .34, 3.4, "red", 7, .05); m.box(x - .55, x + .55, 0, .7, -.55, .55, "concrete", .04)
    m.box(-3.8, 3.8, 6.2, 8.6, -.4, .4, lambda n, c: T("GATE", "z", -3.8, 3.8, 6.2, 8.6, cap=UNLIT) if abs(n.z) > .5 else "blue", .06); m.box(-6.4, 6.4, 5.0, 6.0, -.4, .4, "gold", .05)
    hip_roof(m, 5.2, 1.9, 8.5, 1.9, .5, "ROOF2", ink=.08)
    for x in (-5.6, 5.6): hip_roof(m, 1.9, 1.6, 5.9, 1.3, .3, "ROOF2", ink=.06, x=x)
    m.ball(0, 10.7, 0, .4, 1, "gold", 1, .04)
    m = new("YK_BUN")  # steamed buns, taller than the shop that sells them
    m.box(-3, 3, 0, 3.8, -1.6, 2, walls("BUN", 3, 2, 0, 3.8, "red", cap=UNLIT), .06); m.box(-3.4, 3.4, 3.8, 4.2, -2.2, 2.2, "flap", .05)
    m.cyl("y", 0, 4.7, 0, 1.9, .5, "trunk", 10, .06); m.ball(0, 5.8, 0, 1.6, .72, "white", 2, .07); m.ball(0, 7.0, 0, .3, .7, "cream", 1, .03)
    m = new("YK_BLOCK"); tower(m, 6, 26, 6, "BLOCK", 1)
    m = new("YK_BLOCK2"); tower(m, 4.8, 18, 6, "BLOCK", 1)
    m = new("YK_GINKGO"); cards(m, "GINKGO", 0, 0, 6, 8.4)
    m = new("YK_GAS")  # gas lamp of the quay
    m.tube([(0, 0, 0), (0, 3.9, 0)], .09, "dark", 5, .03); m.box(-.3, .3, 3.9, 4.7, -.3, .3, "lamp", .05); m.box(-.42, .42, 4.7, 4.9, -.42, .42, "dark", .03, top=(.2, .2, .2)); m.box(-.55, .55, 3.3, 3.4, -.05, .05, "dark", 0)
    board(new("YK_SIGN"))


# ---- Wangan ----------------------------------------------------------------------------------------------------
def car(m, x, z, tail, mat, wing, low=0.0):
    """tuned car parked with its back to the road"""
    m.box(x - .9, x + .9, .24, .92, z - 2.1, z + 2.1, lambda n, c: T(tail, "z", x - .9, x + .9, .24, .92, cap=UNLIT) if n.z < -.5 else mat, .04)
    m.box(x - .8, x + .8, .92, 1.38 - low, z - 1.3, z + .9, lambda n, c: mat if n.y > .5 else "night", .03, top=(.18, .4, .6))
    for s in (-.82, .82):
        for q in (-1.3, 1.35): m.cyl("x", x + s, .32, z + q, .33, .13, "tyre", 6, 0)
    if wing:
        m.box(x - .86, x + .86, 1.3, 1.37, z - 2.15, z - 1.75, mat, .025)
        for s in (-.6, .6): m.box(x + s - .04, x + s + .04, .9, 1.3, z - 2.0, z - 1.85, "black", 0)


def wangan(new):
    m = new("WG_CRANE"); both(m, "CRANE", -19, 19, 0, 34.5)
    m = new("WG_CARGO"); both(m, "CARGO", -24, 24, -.8, 15.2)
    for s, n in ((0, "WG_BOXES"), (1, "WG_BOXES2")):
        m = new(n)
        for x0, x1, y1, z0, z1 in ((-6.2, 6.2, 10.4, 0, 2.5), (-6.2, 0, 5.2, -3, -.5)) if not s else ((-6.2, 6.2, 5.2, 0, 2.5), (0, 6.2, 7.8, 3, 5.5)):
            m.box(x0, x1, 0, y1, z0, z1, lambda n, c: T("BOXES", "z", -6.2, 6.2, 0, 10.4) if abs(n.z) > .5 else T("BOXES", "x", z0, z0 + 6, 0, 10.4, SHADE) if abs(n.x) > .5 else "grey", .07)
    m = new("WG_TANK")  # gas holder: a white ball on legs
    m.ball(0, 6.4, 0, 5, 1, "white", 2, .1)
    for k in range(6):
        a = k * math.pi / 3 + .3
        m.tube([(4.4 * math.cos(a), 0, 4.4 * math.sin(a)), (4.6 * math.cos(a), 6, 4.6 * math.sin(a))], .22, "grey", 4, .04)
    m = new("WG_PA")  # rest area of Daikoku
    m.box(-12, 12, 0, 6.6, -4, 4, walls("PA", 12, 4, 0, 6.6, "grey", cap=UNLIT), .08); m.box(-12.6, 12.6, 6.6, 7.1, -5.6, 4.4, "white", .06)
    for x in (-12, -4, 4, 12): m.box(x - .16, x + .16, 0, 6.6, -5.4, -5.1, "white", .03)
    m.box(9, 14.4, 0, 2.5, -6.4, -5.4, lambda n, c: T("VEND", "z", 9, 14.4, 0, 2.5, cap=UNLIT) if n.z < -.5 else "dark", .05)
    m = new("WG_CARS"); car(m, -2.9, 0, "TAIL1", "blue", True); car(m, 0, .2, "TAIL2", "white", False); car(m, 2.9, -.1, "TAIL3", "gold", True, .1)
    m = new("WG_CARS_FAR")  # the same row from a distance
    for x, tail, mat in ((-2.9, "TAIL1", "blue"), (0, "TAIL2", "white"), (2.9, "TAIL3", "gold")):
        m.box(x - .9, x + .9, .2, .92, -2.1, 2.1, lambda n, c: T(tail, "z", x - .9, x + .9, .2, .92, cap=UNLIT) if n.z < -.5 else mat, 0); m.box(x - .8, x + .8, .92, 1.38, -1.3, .9, lambda n, c: mat if n.y > .5 else "night", 0, top=(.18, .4, .6))
    m = new("WG_CARS2"); car(m, -1.5, 0, "TAIL2", "white", True); car(m, 1.5, .3, "TAIL1", "blue", False)
    m = new("WG_MAST")  # tall light of the car park
    m.tube([(0, 0, 0), (0, 15, 0)], [.2, .11], "grey", 5, .04); m.box(-1.7, 1.7, 15, 15.3, -.3, .3, "dark", .03)
    for x in (-1.3, 0, 1.3): m.box(x - .35, x + .35, 14.5, 15, -.45, .1, "lamp", .03)
    m = new("WG_LOOP")  # the ramps that wind round the car park, one turn and a half on their pillars
    n, r0, r1 = 24, 13.0, 17.4
    for k in range(n):
        a, b = -.6 + k * 1.5 * 2 * math.pi / n, -.6 + (k + 1) * 1.5 * 2 * math.pi / n
        ya, yb = 6 + k * 13 / n, 6 + (k + 1) * 13 / n
        q = lambda r, t, y: (r * math.cos(t), y, r * math.sin(t))
        m.panel([q(r1, a, ya - .9), q(r1, b, yb - .9), q(r1, b, yb + .9), q(r1, a, ya + .9)], "concrete", (math.cos(a), 0, math.sin(a)))  # outer wall
        m.panel([q(r0, a, ya - .9), q(r0, b, yb - .9), q(r0, b, yb + .9), q(r0, a, ya + .9)], "grey", (-math.cos(a), 0, -math.sin(a)))
        m.panel([q(r0, a, ya - .9), q(r1, a, ya - .9), q(r1, b, yb - .9), q(r0, b, yb - .9)], "dark", (0, -1, 0))
        m.panel([q(r1 + .05, a, ya + .5), q(r1 + .05, b, yb + .5), q(r1 + .05, b, yb + .72), q(r1 + .05, a, ya + .72)], "lamp" if k % 2 else "orange", (math.cos(a), 0, math.sin(a)))
        if k % 4 == 1: m.box(15.2 * math.cos(a) - .6, 15.2 * math.cos(a) + .6, 0, ya - .8, 15.2 * math.sin(a) - .6, 15.2 * math.sin(a) + .6, "concrete", .07)
    m = new("WG_PYLON")  # tower of the bay bridge, like a tall H. Both carriageways of four lanes pass between its legs; foot at the road's height
    X = (-12.6, 23.6)
    for x, s in ((X[0], 1), (X[1], -1)):
        m.box(x - 1.2, x + 1.2, -14, 58, -1.6, 1.6, lambda n, c: T("STEEL", "z", x - 1.2, x + 1.2, -14, 58) if abs(n.z) > .5 else T("STEEL", "x", -1.6, 1.6, -14, 58, SHADE), .11)
        m.box(x - .3, x + .3, 58, 58.7, -.3, .3, "red", 0)
    for y, h in ((19, 2.6), (45, 2.2)): m.box(X[0] + 1.2, X[1] - 1.2, y, y + h, -1.1, 1.1, "white", .1)
    m.box(X[0] + 1.2, X[1] - 1.2, 19.5, 20.0, -1.16, -1.1, "blue", 0)
    board(new("WG_SIGN"))


# ---- Hamamatsu -------------------------------------------------------------------------------------------------
def hamamatsu(new):
    m = new("HM_EEL")  # eel restaurant, its sign swimming on the roof
    house(m, 8, 4.4, 5.0, 2.2, "EELSHOP", "EELSHOP", "ROOF", over=.9); pic(m, "EEL", -8, 8, 6.2, 11.8, -4.2)
    for x in (-6.6, 6.6): m.tube([(x * .8, 5, -4), (x * .8, 8.2, -4)], .1, "dark", 4, .02)
    m.box(-1.2, 1.2, 0, 1.0, -7.2, -6.0, "dark", .05); m.box(-1.1, 1.1, 1.0, 1.12, -7.1, -6.1, "orange", 0)
    for n, cell in (("HM_FLAGS", "NOBORI"), ("HM_FLAGS2", "NOBORI2")):
        m = new(n)
        for x, z in ((-2, 1.4), (0, 0), (2, -1.4)):
            m.tube([(x - .7, 0, z), (x - .7, 6, z)], .07, "trunk", 4, .02); pic(m, cell, x - .66, x + .74, 1.6, 5.8, z - .02)
    m = new("HM_PIANO")  # piano works: a shop in the shape of a grand piano with its lid open
    P = [(-7, -4.6), (7, -4.6), (7, 1), (5.4, 3.6), (2.6, 4.2), (.4, 6.4), (-2.8, 8.6), (-6, 8.2), (-7, 6)]
    def slab(y0, y1, mat, ink, P=P):
        n = len(P)
        m.part([(x, y0, z) for x, z in P] + [(x, y1, z) for x, z in P], [tuple(range(n)), tuple(range(n, 2 * n))] + [(k, (k + 1) % n, n + (k + 1) % n, n + k) for k in range(n)], mat, ink)
    slab(3.4, 7.0, lambda n, c: T("BRAND", "z", -7, 7, 4.4, 7.0, cap=UNLIT) if n.z < -.9 else "police" if n.y < .5 else "gold", .1)
    m.box(-7, 7, 2.2, 2.8, -7.0, -4.4, "police", .07); m.panel([(-6.6, 2.85, -6.9), (6.6, 2.85, -6.9), (6.6, 4.5, -5.3), (-6.6, 4.5, -5.3)], T("KEYS", "z", -6.6, 6.6, 2.85, 4.5, cap=UNLIT), (0, 1, -1))
    for x, z in ((-6, -4), (6, -4), (-3.6, 6)): m.cyl("y", x, 1.5, z, .5, 1.5, "police", 7, .06, r2=.34)
    L = [(-7, 7.1, -4.4), (5.6, 13.8, -4.4), (3, 12, 4.2), (-1.6, 9.8, 8.2), (-7, 7.1, 8.2)]
    m.part(L + [(x - .15, y + .3, z) for x, y, z in L], [(0, 1, 2, 3, 4), (5, 6, 7, 8, 9)] + [(k, (k + 1) % 5, 5 + (k + 1) % 5, 5 + k) for k in range(5)], "police", .1); m.tube([(5.6, 6.2, -3), (4.4, 12.6, -3)], .12, "gold", 4, .03)
    m.box(-5.4, 5.4, 0, 2.7, -3, 3, lambda n, c: "lamp" if n.z < -.5 else "dark", .05)
    for x in (-3.6, -1.8, 0, 1.8, 3.6): m.box(x - .07, x + .07, 0, 2.7, -3.08, -3, "dark", 0)
    m = new("HM_HALL")  # the tower like a harmonica on its end
    m.box(-8, 8, 0, 44, -4, 4, lambda n, c: T("HALL", "z", -8, 8, 0, 44) if abs(n.z) > .5 else T("HALL", "x", -4, 9, 0, 44, SHADE) if abs(n.x) > .5 else "grey", .14)
    m.box(-8, 8, 44, 47, -4, 4, "blue", .1, top=(2, 2, 1)); m.box(-10, 10, 0, 5, -6, 4, lambda n, c: "lamp" if n.z < -.5 else "concrete", .09); m.box(-10.4, 10.4, 5, 5.6, -6.6, 4, "white", .06)
    m = new("HM_HOUSE"); house(m, 5.2, 3.8, 3.4, 2.5, "HOUSE", "HOUSE", "ROOF", over=.9)
    m = new("HM_TORII"); torii(m, 4.4, 11, .5, ink=.12)
    m = new("HM_BOAT"); both(m, "BOAT", -4.6, 4.6, -1.0, 6.0)
    for k in (1, 2, 3):  # kites; origin in their middle, the line runs down to the ground
        m = new("HM_KITE%d" % k); both(m, "KITE%d" % k, -3.2, 3.2, -4.6, 3.2)
    board(new("HM_SIGN"))


PLACE = dict(YOKOHAMA=yokohama, WANGAN=wangan, HAMAMATSU=hamamatsu)
