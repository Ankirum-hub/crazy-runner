"""Models of the places of the south: Shikoku, Fukuoka, Nagasaki, Kagoshima, Okinawa. Part of place_models.py, which lends its
shapes (use). Same rules: origin on the ground of the place, the road runs along z and is seen from -z."""
import math
import place_models_shore as shore

MATTE, GLOSS, METAL, UNLIT = range(4)


def use(tools):
    globals()["PLACE"] = shore.add(tools, PLACE)
    globals()["_g"] = tools
    for k in ("T", "LIT", "SHADE", "cards", "house", "board", "tower", "hang", "front", "hip_roof", "pole"):
        globals()[k] = tools[k]


def pic(m, cell, x0, x1, y0, y1, z, col=(255, 255, 255)):
    """a flat picture seen from the road"""
    m.panel([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], T(cell, "z", x0, x1, y0, y1, col, UNLIT), (0, 0, -1))


def walls(cell, w, d, y0, y1, top="dark", x=0.0, z=0.0, cap=MATTE):
    return lambda n, c: T(cell, "z", x - w, x + w, y0, y1, cap=cap) if abs(n.z) > .5 else T(cell, "x", z - d, z + d, y0, y1, SHADE, cap) if abs(n.x) > .5 else top


# ---- Shikoku ---------------------------------------------------------------------------------------------------
def shikoku(new):
    m = new("SK_BATH")  # the old bath house: three floors, a drum tower with red glass and a white heron
    m.box(-9, 9, 0, 6.2, -5, 5, walls("BATH", 9, 5, 0, 6.2), .08); hip_roof(m, 10.2, 6.2, 6.0, 2.0, .62, ink=.09)
    m.box(-5.6, 5.6, 7.4, 11.0, -3.2, 3.2, walls("BATH", 5.6, 3.2, 7.4, 11.0), .07); hip_roof(m, 6.8, 4.4, 10.8, 1.9, .45, ink=.08)
    m.box(-1.3, 1.3, 12.4, 14.8, -1.3, 1.3, lambda n, c: "red" if abs(n.y) < .5 else "dark", .06)
    for x in (-1.3, 1.3):
        m.box(x - .14, x + .14, 12.4, 14.9, -1.44, -1.2, "cream", 0)
    m.box(-1.4, 1.4, 13.5, 13.7, -1.42, -1.25, "cream", 0)
    hip_roof(m, 2.0, 2.0, 14.7, 1.2, .1, ink=.06)
    m.ball(0, 16.6, 0, .42, .8, "white", 1, .04); m.tube([(0, 16.7, -.2), (0, 17.4, -.45), (0, 17.5, -.9)], [.13, .09, .03], "white", 5, .03)
    for s in (-1, 1):
        m.panel([(0, 16.6, 0), (s * 1.7, 17.5, .2), (s * 1.0, 16.6, .5)], "white", (0, 0, -1))
    hip_roof(m, 3.0, 2.2, 3.0, 1.5, .35, ink=.07, z=-6.0)  # porch
    for x in (-2.3, 2.3):
        m.box(x - .18, x + .18, 0, 3.1, -7.4, -7.0, "trunk", .04)
    m.box(-2.4, 2.4, 2.2, 2.9, -7.3, -7.1, "cream", .03)
    m = new("SK_HENRO")  # three pilgrims walking to the next temple
    for x, z, h in ((-1.5, .6, 2.9), (.3, -.5, 3.1), (2.0, .8, 2.8)):
        pic(m, "HENRO", x - h / 3, x + h / 3, 0, h, z)
    m = new("SK_FLAGS")
    for x, z in ((-2.2, 1.6), (0, 0), (2.2, -1.6)):
        m.tube([(x - .75, 0, z), (x - .75, 6.6, z)], .07, "trunk", 4, .02); m.tube([(x - .75, 6.4, z), (x + .8, 6.4, z)], .04, "trunk", 3, 0)
        pic(m, "NOBORI", x - .7, x + .8, 1.7, 6.3, z - .02)
    m = new("SK_GATE")  # gate of a temple, two roofs, a rope of straw
    m.box(-7.4, 7.4, 0, .7, -3.4, 3.4, "concrete", .06); m.box(-6, 6, .7, 5.4, -2.4, 2.4, walls("GATE", 6, 2.4, .7, 5.4), .08)
    hip_roof(m, 7.6, 4.0, 5.2, 1.3, .7, ink=.07); m.box(-5, 5, 6.3, 9.0, -1.9, 1.9, walls("GATE", 5, 1.9, 4.4, 9.0), .07); hip_roof(m, 7.8, 4.4, 8.8, 3.0, .5, ink=.1)
    m.box(-4.1, 4.1, 11.7, 12.2, -.4, .4, "dark", .06); m.tube([(-2.6, 5.0, -2.8), (0, 4.4, -2.9), (2.6, 5.0, -2.8)], [.16, .3, .16], "cream", 6, .05)
    for x in (-10, 10):
        cards(m, "CEDAR", x, 2, 7.5, 15 if x < 0 else 13, .25, one=1)
    m = new("SK_UDON")  # noodle shop under a giant bowl
    m.box(-6, 6, 0, 4.8, -3.6, 3.6, walls("SHOP", 6, 3.6, 0, 4.8, "grey", cap=UNLIT), .07)
    m.cyl("y", 0, 6.7, -.4, 1.9, 1.7, "white", 14, .1, r2=3.7); m.cyl("y", 0, 7.4, -.4, 3.28, .26, "blue", 14, 0, r2=3.6); m.cyl("y", 0, 5.0, -.4, 1.8, .3, "white", 10, .06)
    m.cyl("y", 0, 8.2, -.4, 3.2, .16, "cream", 14, 0)
    for k in range(5):  # noodles piled above the rim
        a = -1.6 + k * .8
        m.tube([(a - 1.0, 8.2, -2.6), (a - .5, 9.1 + (k % 2) * .4, -1.7), (a + .5, 9.2 + (k % 3) * .3, -.6), (a + 1.1, 8.3, .8)], .27, "white", 5, .05)
    m.cyl("z", 1.9, 8.9, -2.2, .8, .12, lambda n, c: T("NARUTO", "z", 1.1, 2.7, 8.1, 9.7, cap=UNLIT) if n.z < -.5 else "cream", 10, .05)
    for d in (0, .55):  # chopsticks
        m.tube([(-1.4 + d, 8.7, -1.8), (-4.6 + d, 13.4, -2.2)], [.09, .16], "flap", 5, .04)
    m = new("SK_CEDARS")
    for x, z, h in ((-4.6, 2, 15), (-1.4, -2.5, 18), (2.0, 1.5, 16.5), (5.2, -1.4, 13)):
        cards(m, "CEDAR", x, z, h * .5, h, .25, one=1 if z > 0 else -1)
    m = new("SK_FARM"); house(m, 5.6, 3.6, 3.4, 3.0, "BATH", "BATH", "ROOF", over=1.0)
    m = new("SK_VINE")  # bridge of woven vines high over the road, hung from great cedars; x = 0 is the middle of the lanes
    X0, X1, N = -25.0, 35.0, 10
    y = lambda x: 11.6 + 5.6 * ((x - (X0 + X1) / 2) / ((X1 - X0) / 2)) ** 2
    for k in range(N):
        a, b = X0 + (X1 - X0) * k / N, X0 + (X1 - X0) * (k + 1) / N
        for z in (-1.1, 1.1):  # woven sides
            pts = [(a, y(a), z), (b, y(b), z), (b, y(b) + 2.9, z), (a, y(a) + 2.9, z)]
            m.panel(pts, sag("VINE", a, b, y), (0, 0, -1)); m.panel(pts, sag("VINE", a, b, y), (0, 0, 1))
        m.part([(a, y(a) - .16, -1.1), (b, y(b) - .16, -1.1), (b, y(b) - .16, 1.1), (a, y(a) - .16, 1.1), (a, y(a) + .1, -1.1), (b, y(b) + .1, -1.1), (b, y(b) + .1, 1.1), (a, y(a) + .1, 1.1)],
               [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (2, 3, 7, 6)] + ([(3, 0, 4, 7)] if k == 0 else []) + ([(1, 2, 6, 5)] if k == N - 1 else []), "trunk", 0)
    for s, x in ((-1, X0), (1, X1)):
        for z in (-1.7, 1.7):
            m.tube([(x + s * .4, -10, z), (x + s * .4, 24, z)], [.75, .5], "trunk", 7, .09)
            cards(m, "CEDAR", x + s * .4, z - .5, 9, 17, .3, y=12.5, one=1 if z > 0 else -1)
        for z in (-1.4, 1.4):  # vines holding the deck
            for q in (6, 11, 16):
                e = x - s * q
                m.tube([(x + s * .2, 21, z), (e, y(e) + 2.8, z)], .09, "trunk", 3, 0)
    board(new("SK_SIGN"))


def sag(cell, a, b, y):
    """texture on a strip that follows a curve: its lower edge is at y(x)"""
    base = _g["_n"].T

    class Strip(base):
        def uv(self, p):
            return base.uv(self, (p[0], 0 if abs(p[1] - y(p[0])) < .1 else 1, p[2]))
    return Strip(cell, "z", a, b, 0, 1, cap=UNLIT)


# ---- Fukuoka -----------------------------------------------------------------------------------------------------
def fukuoka(new):
    def stall(m, far):  # food stall on wheels: roof, red cloth, lanterns, customers on their stools
        m.box(-3.2, 3.2, 0, .5, -1.2, 1.8, "dark", .04)
        m.box(-3.2, 3.2, .5, 4.4, -1.0, 1.8, lambda n, c: T("STALL", "z", -3.2, 3.2, 0, 4.4, cap=UNLIT) if n.z < -.5 else T("STALLSIDE", "x", -1.0, 1.8, 0, 4.4, cap=UNLIT) if abs(n.x) > .5 else "dark", .06)
        m.box(-3.8, 3.8, 4.4, 5.0, -2.0, 2.3, lambda n, c: "flap" if n.y > .3 else "dark", .07, top=(.7, .9, .9))
        for x in (-3.5, 3.5):
            m.cyl("y", x, 3.4, -1.6, .48, .62, lambda n, c: T("LANTERN", "z", x - .48, x + .48, 2.78, 4.02, cap=UNLIT) if abs(n.y) < .5 else "black", 8, .05)
        if far: return
        m.cyl("x", -2.2, .5, 1.9, .5, .08, "tyre", 8, .03); m.cyl("x", 2.2, .5, 1.9, .5, .08, "tyre", 8, .03)
    shore.rich.both(new, "FK_STALL", stall)
    m = new("FK_BLOCK"); tower(m, 6, 24, 6, "BLOCK", 1); hang(m, "V_MOTSU", 6, 6, 8, 16.5); front(m, "RAMEN", -5.6, 5.6, 25, 30.6, -5.6)
    m.box(-6, 6, 0, 4.2, -6.9, -6.0, lambda n, c: T("STALL", "z", -6, 6, 0, 4.4, cap=UNLIT) if n.z < -.5 else "red", .06)
    m = new("FK_BLOCK2"); tower(m, 4.6, 17, 6, "BLOCK", 1); front(m, "RAMEN", -4.2, 4.2, 5.2, 9.2, -6.0)
    for x in (-3, -1, 1, 3):
        m.cyl("y", x, 3.6, -6.5, .5, .7, lambda n, c: T("LANTERN", "z", x - .5, x + .5, 2.9, 4.3, cap=UNLIT) if abs(n.y) < .5 else "black", 6, .04)
    m = new("FK_BLOCK3"); tower(m, 7, 34, 5, "BLOCK", 2); hang(m, "V_MOTSU", 7, 5, 14, 24)
    m = new("FK_YAMA")  # festival float, as tall as a house, on its carrying beams
    m.box(-3.4, 3.4, 1.0, 3.0, -2.8, 2.8, lambda n, c: "flap" if abs(n.y) < .5 else "trunk", .07)
    for x in (-2.6, -.9, .9, 2.6):
        m.box(x - .2, x + .2, .7, 1.1, -6.2, 6.2, "trunk", .05)
    for x in (-2.8, 2.8):
        for z in (-2.2, 2.2):
            m.cyl("x", x, .7, z, .7, .2, "trunk", 10, .05)
    m.box(-2.6, 2.6, 3.0, 12.2, -.9, 1.4, "flap", 0, top=(.9, .3, .3)); pic(m, "YAMA", -4.4, 4.4, 2.6, 14.3, -1.3)
    m.panel([(-4.4, 2.6, 1.6), (4.4, 2.6, 1.6), (4.4, 14.3, 1.6), (-4.4, 14.3, 1.6)], T("YAMA", "z", -4.4, 4.4, 2.6, 14.3, SHADE, UNLIT), (0, 0, 1))
    m = new("FK_TOWER")  # the glass tower by the sea: a triangle, cut on the slant at the top
    H, w = 62.0, 5.2
    P = [(-w, 0, -3), (w, 0, -3), (0, 0, 6), (-w, H, -3), (w, H, -3), (0, H + 5, 6)]
    m.part(P, [(0, 1, 2), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], lambda n, c: T("MIRROR", "z", -w, w, 0, H, cap=UNLIT) if n.z < -.9 else "night2" if abs(n.y) > .5 else T("MIRROR", "x", -3, 6, 0, H, (150, 156, 200), UNLIT), .16)
    m.box(-w - .3, w + .3, 46, 49, -3.4, -2.6, "lamp", .08); m.tube([(0, H + 2, 2), (0, H + 26, 2)], [.5, .12], "white", 5, .07); m.box(-.3, .3, H + 26, H + 26.6, 1.7, 2.3, "red", 0)
    m = new("FK_QUAY")  # round lamp of the quay
    m.tube([(0, 0, 0), (0, 4.0, 0)], .1, "dark", 5, .03); m.ball(0, 4.3, 0, .42, 1, "lamp", 1, .05)
    board(new("FK_SIGN"))


# ---- Nagasaki ----------------------------------------------------------------------------------------------------
def nagasaki(new):
    m = new("NG_VILLA")  # merchant's house on the hill: veranda, red roof, brick chimneys
    m.box(-7.4, 7.4, 0, .8, -5.4, 5, "concrete", .06); m.box(-6.6, 6.6, .8, 5.6, -4.4, 4.4, walls("VILLA", 6.6, 4.4, .8, 5.6), .08); hip_roof(m, 7.8, 5.8, 5.5, 2.8, .42, "ROOF", ink=.09)
    for x in (-3, 3):
        m.box(x - .5, x + .5, 7, 9.6, .4, 1.4, "flap", .06)
    m = new("NG_VILLA2"); m.box(-5, 5, 0, 9.0, -4, 4, lambda n, c: T("VILLA", "z", -5, 5, 0 if c.y < 4.5 else 4.5, 4.5 if c.y < 4.5 else 9.0) if abs(n.z) > .5 else T("VILLA", "x", -4, 4, 0, 9, SHADE) if abs(n.x) > .5 else "grey", .07); hip_roof(m, 6.0, 5.0, 8.9, 2.6, .4, "ROOF2", ink=.08)
    m = new("NG_CHURCH")  # white church, one tall spire and two small ones
    m.box(-4.6, 4.6, 0, 12, -4, 9, lambda n, c: T("CHURCH", "z", -4.6, 4.6, 0, 12.6) if abs(n.z) > .5 else T("CHURCH", "x", -4, 9, 0, 13, SHADE) if abs(n.x) > .5 else "blue", .08)
    house(m, 4.6, 6.4, .5, 4.2, "CHURCH", "CHURCH", "ROOF", x=0, z=2.6, y=11.9, along="z", over=.4)
    m.box(-1.9, 1.9, 11.5, 17.5, -4.4, -.6, lambda n, c: T("CHURCH", "z", -4.4, 4.4, 9.4, 18.8) if abs(n.z) > .5 else T("CHURCH", "x", -6.8, 1.8, 9.4, 18.8, SHADE) if abs(n.x) > .5 else "white", .07)
    m.cyl("y", 0, 21.5, -2.5, 2.3, 4.0, "blue", 8, .08, r2=.08)
    for x in (-4, 4):
        m.box(x - .8, x + .8, 12, 14.4, -4.3, -2.7, "white", .05); m.cyl("y", x, 16.0, -3.5, 1.0, 1.6, "blue", 6, .05, r2=.05)
    m.box(-.12, .12, 25.2, 27.6, -2.6, -2.4, "cream", .03); m.box(-.7, .7, 26.5, 26.8, -2.6, -2.4, "cream", .03)
    m = new("NG_BRIDGE")  # stone bridge with two arches
    for z, f in ((-1.6, -1), (1.6, 1)):
        m.panel([(-11, 0, z), (11, 0, z), (11, 8.2, z), (-11, 8.2, z)], T("ARCHES", "z", -11, 11, 0, 8.2, LIT if f < 0 else SHADE, UNLIT), (0, 0, f))
    m.box(-11.6, 11.6, 6.3, 6.7, -1.9, 1.9, "concrete", .06)
    for x in (-11.2, 0, 11.2):
        m.box(x - .5, x + .5, -.4, 8.8 if x else 3.0, -2.0, 2.0, "concrete", .06)
    m = new("NG_LAMPS")  # garland over the whole road, between two red posts; x = 0 is the middle of the lanes
    X0, X1, N = -14.0, 26.0, 5
    for x in (X0, X1):
        m.tube([(x, -5, 0), (x, 16.6, 0)], .2, "flap", 6, .06); m.box(x - .5, x + .5, 16.4, 16.9, -.5, .5, "orange", .04)
    y = lambda x: 12.6 + 3.6 * ((x - (X0 + X1) / 2) / ((X1 - X0) / 2)) ** 2
    for k in range(N):
        a, b = X0 + (X1 - X0) * k / N, X0 + (X1 - X0) * (k + 1) / N
        pts = [(a, y(a), 0), (b, y(b), 0), (b, y(b) + 1.9, 0), (a, y(a) + 1.9, 0)]
        m.panel(pts, sag("LAMPS", a, b, y), (0, 0, -1))
    m = new("NG_GATE")  # gate of the Chinese quarter, beside the road
    for x in (-4.6, 4.6):
        m.cyl("y", x, 3.8, 0, .42, 3.8, "red", 8, .06); m.box(x - .7, x + .7, 0, .8, -.7, .7, "concrete", .05)
    m.box(-5.6, 5.6, 5.6, 8.0, -.45, .45, lambda n, c: T("CHINA", "z", -5.6, 5.6, 5.6, 8.0, cap=UNLIT) if abs(n.z) > .5 else "red", .07)
    hip_roof(m, 6.9, 2.0, 7.9, 1.7, .55, "ROOF2", ink=.08); hip_roof(m, 3.4, 1.6, 9.8, 1.4, .5, "ROOF2", ink=.07); m.box(-2.4, 2.4, 9.2, 10.0, -.4, .4, "red", .05)
    m = new("NG_TRAM")  # tram on its own track beside the road
    m.box(-1.25, 1.25, .7, 3.9, -5.6, 5.6, lambda n, c: T("TRAM", "x", -5.6, 5.6, .7, 3.9, cap=UNLIT) if abs(n.x) > .5 else T("TRAMFRONT", "z", -1.25, 1.25, .7, 3.9, cap=UNLIT) if abs(n.z) > .5 else "grey", .05)
    m.box(-1.0, 1.0, 3.9, 4.3, -5.0, 5.0, "grey", .04, top=(.2, .3, .3)); m.box(-1.1, 1.1, .15, .7, -4.4, 4.4, "black", 0)
    m.tube([(0, 4.3, 0), (0, 5.0, .7), (0, 5.8, 0)], .05, "dark", 3, 0); m.box(-.7, .7, 5.76, 5.84, -.06, .06, "dark", 0)
    m = new("NG_SHIP"); pic(m, "SHIP", -17, 17, -.6, 9.6, 0); m.panel([(-17, -.6, .1), (17, -.6, .1), (17, 9.6, .1), (-17, 9.6, .1)], T("SHIP", "z", -17, 17, -.6, 9.6, SHADE, UNLIT), (0, 0, 1))
    board(new("NG_SIGN"))


# ---- Kagoshima ---------------------------------------------------------------------------------------------------
def kagoshima(new):
    m = new("KG_PALM"); cards(m, "PALM", 0, 0, 7.4, 9.8)
    m = new("KG_PALMS")
    for x, z, h in ((-2.8, 1, 8.6), (2.8, -1, 10.6)):
        cards(m, "PALM", x, z, h * .75, h, .2, one=1 if z > 0 else -1)
    def jars(m, far):  # black vinegar jars, taller than life, in two rows
        for z in (-1.3, 1.3):
            for x in (-2.8, 0, 2.8):
                q = x + (z > 0) * 1.2
                if far: m.cyl("y", q, 1.25, z, .8, 1.25, lambda n, c: "cream" if n.y > .9 else "police", 5, .05, r2=.95); continue
                m.cyl("y", q, .85, z, .72, .85, "police", 7, .06, r2=1.12); m.cyl("y", q, 2.1, z, 1.12, .4, lambda n, c: "cream" if n.y > .9 else "police", 7, .05, r2=.7)
    shore.rich.both(new, "KG_JARS", jars)
    m = new("KG_HOUSE"); house(m, 5.4, 3.8, 3.4, 2.6, "HOUSE", "HOUSE", "ROOF", over=1.0)
    m = new("KG_HOUSE2"); house(m, 4.2, 4.4, 3.6, 2.6, "HOUSE", "HOUSE", "ROOF", along="z", over=.8)
    m = new("KG_BREW")  # shochu distillery and its brick chimney
    house(m, 8, 4.6, 6.4, 2.8, "BREW", "BREW", "ROOF", over=.8)
    m.cyl("y", 10.4, 7.5, 2, 1.0, 7.5, "flap", 8, .07, r2=.72); m.cyl("y", 10.4, 15.1, 2, .9, .25, "dark", 8, .04)
    for k, (x, y) in enumerate(((-6.2, 0), (-4.4, 0), (-5.3, 1.7))):
        m.cyl("z", x, y + .9, -6.2, .88, .9, lambda n, c: T("CASK", "z", x - .88, x + .88, y, y + 1.8) if abs(n.z) > .5 else "cream", 10, .05)
    m = new("KG_IMO")  # stall of roasted sweet potatoes
    m.box(-2.2, 2.2, 0, 3.0, -1.4, 1.6, lambda n, c: "lamp" if n.z < -.5 else "trunk", .06); m.box(-2.3, 2.3, 0, 1.2, -1.9, -1.4, "trunk", .05); m.box(-2.8, 2.8, 3.0, 3.5, -2.3, 2.0, "flap", .06, top=(.3, .5, .3))
    for x in (-3.4, 3.4):
        m.tube([(x - .7, 0, -1), (x - .7, 5.6, -1)], .06, "trunk", 4, .02); pic(m, "IMO", x - .66, x + .7, 1.4, 5.5, -1.02)
    for x in (-1.4, -.5, .4, 1.3):
        m.ball(x, 1.42, -1.65, .34, .6, "flap", 1, .03)
    m = new("KG_SHELTER")  # concrete shelter against falling stones
    m.box(-4, 4, 0, 4.0, -2.6, 2.6, lambda n, c: "concrete" if n.z > -.5 else "night", .08); m.box(-4.6, 4.6, 4.0, 5.0, -3.2, 3.0, "concrete", .08)
    for x in (-3.7, 3.7):
        m.box(x - .5, x + .5, 0, 4.0, -3.0, -2.5, "concrete", .06)
    m.box(-2.6, 2.6, .5, 1.0, -1, .4, "cream", 0); m.tube([(5.6, 0, -2.6), (5.6, 3.0, -2.6)], .08, "grey", 5, .025); pic(m, "WARN", 4.2, 7.0, 2.6, 5.4, -2.7)
    m = new("KG_WARN"); m.tube([(0, -2, .05), (0, 3.2, .05)], .07, "grey", 5, .025); pic(m, "WARN", -1.15, 1.15, 1.9, 4.2, 0)
    m = new("KG_LAVA"); pic(m, "LAVA", -4.4, 4.4, -.4, 4.0, 0); m.panel([(-4.4, -.4, .1), (4.4, -.4, .1), (4.4, 4.0, .1), (-4.4, 4.0, .1)], T("LAVA", "z", -4.4, 4.4, -.4, 4.0, SHADE, UNLIT), (0, 0, 1))
    m = new("KG_FERRY"); pic(m, "FERRY", -13, 13, -.5, 8.6, 0); m.panel([(-13, -.5, .1), (13, -.5, .1), (13, 8.6, .1), (-13, 8.6, .1)], T("FERRY", "z", -13, 13, -.5, 8.6, SHADE, UNLIT), (0, 0, 1))
    board(new("KG_SIGN"))


# ---- Okinawa -----------------------------------------------------------------------------------------------------
def okinawa(new):
    def lion(m, x, z, h, open_mouth, y):
        w = h * .4
        pic(m, "SHISA" if open_mouth else "SHISA2", x - w, x + w, y, y + h, z)
    m = new("OK_HOUSE")  # red roof, lion on the ridge, coral wall in front
    m.box(-5.2, 5.2, 0, 3.2, -3.6, 3.6, walls("HOUSE", 5.2, 3.6, 0, 3.2), .07); hip_roof(m, 6.6, 5.0, 3.0, 3.0, .34, ink=.09); lion(m, 0, -1.5, 1.9, True, 5.7)
    for x0, x1 in ((-7.6, -2.0), (2.0, 7.6)):
        m.box(x0, x1, 0, 1.9, -7.2, -6.4, lambda n, c: T("CORAL", "z", x0, x1, 0, 1.9) if abs(n.z) > .5 else T("CORAL", "x", -7.2, -4, 0, 1.9, SHADE), .06)
    m = new("OK_HOUSE2"); m.box(-4.2, 4.2, 0, 3.0, -3.2, 3.2, walls("HOUSE", 4.2, 3.2, 0, 3.0), .07); hip_roof(m, 5.5, 4.5, 2.8, 2.7, .3, ink=.08); lion(m, 1.2, -2.6, 1.6, False, 4.6); cards(m, "COCO", 7.0, -1.5, 6.4, 9.6)
    m = new("OK_LIONS")  # the pair that keeps evil away, on pillars of coral
    for x, o in ((-2.5, True), (2.5, False)):
        m.box(x - 1.3, x + 1.3, 0, 2.2, -1.2, 1.2, lambda n, c: T("CORAL", "z", x - 1.3, x + 4, 0, 2.2) if abs(n.z) > .5 else T("CORAL", "x", -1.2, 4, 0, 2.2, SHADE) if abs(n.x) > .5 else "cream", .06)
        m.box(x - 1.5, x + 1.5, 2.2, 2.5, -1.4, 1.4, "concrete", .05); lion(m, x, -.1, 4.0, o, 2.5)
    m = new("OK_CASTLE")  # vermilion hall of the old kingdom on its white terrace
    m.box(-13, 13, 0, 1.8, -8, 7, "cream", .09); m.box(-2.6, 2.6, 0, .9, -10, -8, "cream", .06)
    m.box(-10.5, 10.5, 1.8, 6.6, -5, 5, walls("CASTLE", 10.5, 5, 1.8, 6.6), .09); hip_roof(m, 12.4, 6.8, 6.4, 1.7, .74, ink=.09)
    m.box(-9, 9, 7.6, 10.8, -3.8, 3.8, walls("CASTLE", 9, 3.8, 7.6, 10.8), .08); hip_roof(m, 11.4, 6.0, 10.6, 3.6, .5, ink=.11)
    m.box(-5.8, 5.8, 14.0, 14.5, -.5, .5, "flap", .07)
    for s in (-1, 1):
        m.tube([(s * 5.4, 14.4, 0), (s * 6.0, 15.6, 0), (s * 5.2, 16.2, 0)], [.4, .3, .1], "gold", 5, .05); m.box(s * 3.2 - .3, s * 3.2 + .3, 1.8, 6.6, -7.2, -6.6, "flap", .05)
    m.box(-3.6, 3.6, 6.2, 6.8, -7.4, -5, "flap", .06); pic(m, "GABLE", -5.2, 5.2, 6.6, 11.0, -7.3); m.panel([(-5.2, 6.8, -7.2), (0, 10.7, -7.2), (0, 10.7, -3), (-5.2, 6.8, -5)], "flap", (-1, 1, 0)); m.panel([(5.2, 6.8, -7.2), (0, 10.7, -7.2), (0, 10.7, -3), (5.2, 6.8, -5)], "flap", (1, 1, 0))
    m = new("OK_GATE")  # gate with two red roofs and its plaque
    for x in (-4.4, -1.8, 1.8, 4.4):
        m.box(x - .28, x + .28, 0, 5.4, -.3, .3, "flap", .06); m.box(x - .5, x + .5, 0, .6, -.5, .5, "concrete", .04)
    m.box(-5.2, 5.2, 4.7, 5.4, -.5, .5, "flap", .06); hip_roof(m, 6.6, 2.6, 5.3, 1.3, .72, ink=.07); m.box(-3.6, 3.6, 6.4, 8.0, -.5, .5, "flap", .05); hip_roof(m, 5.8, 2.5, 7.9, 2.0, .5, ink=.08)
    m.box(-2.1, 2.1, 5.9, 7.5, -2.3, -2.1, lambda n, c: T("PLAQUE", "z", -2.1, 2.1, 5.9, 7.5, cap=UNLIT) if n.z < -.5 else "red", .05)
    m = new("OK_COCO"); cards(m, "COCO", 0, 0, 7.6, 11.4)
    m = new("OK_COCOS")
    for x, z, h in ((-2.4, 1, 10.4), (2.8, -1, 12.6)):
        cards(m, "COCO", x, z, h * .667, h, .2, one=1 if z > 0 else -1)
    m = new("OK_SOBA")  # noodle and fruit stand on the beach road
    m.box(-3.6, 3.6, -2.0, .05, -1.8, 2.4, "concrete", .05); m.box(-3.4, 3.4, 0, 3.9, -1.6, 2.2, walls("SOBA", 3.4, 2.2, 0, 3.9, "trunk", cap=UNLIT), .06); m.box(-4.0, 4.0, 3.9, 4.4, -2.4, 2.6, "cream", .06, top=(.5, .8, .8)); lion(m, 0, -1.2, 1.8, True, 4.4)
    m = new("OK_BOAT")  # small sailing boat
    m.loft([(-4.6, [(.5, -.1), (.9, 1.2)]), (0, [(1.0, -.4), (1.4, .9)]), (4.8, [(.1, 0), (.4, 1.7)])], "trunk", .06); m.tube([(0, .6, .6), (0, 9, .4)], .1, "trunk", 5, .03)
    for s in (-1, 1):
        m.panel([(-.4, 1.8, .2), (3.9, 2.4, -.8), (3.3, 7.6, -.6), (0, 9, .3)], T("SAIL", "z", -.4, 3.9, 1.8, 9, LIT if s < 0 else SHADE, UNLIT), (0, 0, s))
    m.box(-.2, .2, 1.3, 1.7, -3.2, -2.8, "lamp", 0)
    board(new("OK_SIGN"))


PLACE = dict(SHIKOKU=shikoku, FUKUOKA=fukuoka, NAGASAKI=nagasaki, KAGOSHIMA=kagoshima, OKINAWA=okinawa)
