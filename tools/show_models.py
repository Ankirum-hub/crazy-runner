"""The giant dekotora and the biker gang (see src/core/shows.h, which counts on their sizes). build_models.py calls
build(tools, far) twice, for the near and the far versions, while its page is "cars"."""
import math


def build(B, far):
    T, C, PAINT, MATTE, GLOSS, METAL, UNLIT = B.T, B.C, B.PAINT, B.MATTE, B.GLOSS, B.METAL, B.UNLIT
    C.update(plum=((92, 26, 112), GLOSS), pink=((255, 92, 176), UNLIT), aqua=((92, 232, 244), UNLIT), skin=((244, 190, 156), MATTE), coat=((240, 236, 246), MATTE), seat=((120, 44, 160), GLOSS),
             rubber=((40, 38, 54), MATTE))
    H, HW = 3.2, 2.9

    def readable(cell, z0, z1, y0, y1, cap=UNLIT):
        return lambda n: T(cell, "x", *((z1, z0) if n.x < 0 else (z0, z1)), y0, y1, cap=cap)

    def wheels(m, x, zs, r, w, cell="WHEEL_TRUCK"):
        n = 6 if far else 10
        for z in zs:
            for s in (-1, 1):
                a = s * (x + w)
                m.panel([(a, r + r * math.sin(2 * math.pi * (k + .5) / n), z + r * math.cos(2 * math.pi * (k + .5) / n)) for k in range(n)], T(cell, "x", z - r, z + r, 0, 2 * r), (s, 0, 0))
                b = s * (x - w)
                m.panel([(a, 0, z - r), (b, 0, z - r), (b, r * 1.4, z - r), (a, r * 1.4, z - r)], "tyre", (0, 0, -1))

    def arch(m, z, posts=True):
        """a gate of lamps over the roof, high enough for a jump"""
        for s in (-1, 1):
            x0, x1 = sorted((s * 2.72, s * 3.20))
            t = T("BOSS_POST", "z", x0, x1, 3.3, 7.3, cap=UNLIT)
            m.box(x0, x1, 2.6, 8.0, z - .22, z + .22, lambda n, c: t if n.z < -.7 else "chrome", .06)
        t = T("BOSS_SIGN", "z", -3.5, 3.5, 7.3, 9.0, cap=UNLIT)
        m.box(-3.5, 3.5, 7.3, 9.0, z - .30, z + .30, lambda n, c: t if n.z < -.7 else "plum", .07)
        if not far:
            m.sym(3.5, 3.95, 7.6, 8.7, z - .1, z + .1, "chrome", .04, top=(.2, 0, 0))
            m.box(-1.5, 1.5, 9.0, 9.5, z - .1, z + .1, "chrome", .05, top=(.9, 0, 0))

    def hull(m, z0, z1, cell):
        """one box of the train; its ends touch the next ones, so they get no line"""
        m.flush = (z0, z1)
        side, roof = readable(cell, z0, z1, .72, H), T("BOSS_ROOF", "y", -HW, HW, z0, z1, cap=UNLIT, col=(226, 220, 236))
        m.box(-HW, HW, .72, H, z0, z1, lambda n, c: side(n) if abs(n.x) > .7 else roof if n.y > .7 else "plum", .06)
        m.box(-HW + .25, HW - .25, .42, .72, z0, z1, "dark", 0)
        m.sym(HW - .32, HW - .04, .26, .72, z0 + 2.2, z1 - 5.4, "chrome", .035, top=(.04, 0, 0))
        m.flush = ()

    def ramp(m, x, z0, z1, z2, y0, y1, cell, ink):
        """slope from z0 to z1, then flat to z2"""
        pts = [(s * x, y, z) for s in (-1, 1) for y, z in ((y0, z0), (y0, z2), (y1, z2), (y1, z1), (y0 + .14, z0))]
        t = T(cell, "y", -x, x, z0, z1, cap=UNLIT)
        m.part(pts, [(0, 1, 2, 3, 4), (5, 6, 7, 8, 9), (0, 1, 6, 5), (1, 2, 7, 6), (2, 3, 8, 7), (3, 4, 9, 8), (4, 0, 5, 9)], lambda n, c: t if n.y > .5 else "plum", ink)
        for s in (-1, 1):  # a tube of light along each edge
            m.tube([(s * x, y0 + .20, z0 + .1), (s * x, y1 + .06, z1), (s * x, y1 + .06, z2)], .09, "aqua" if ink > .05 else "pink", 4, .02)

    def boss_ramp(name):
        m = B.model(name)
        ramp(m, HW, -7, 1, 7, .03, 3.0, "BOSS_RAMP", .07)
        t = T("TAIL_TRUCK", "z", -1.14, 1.14, .20, .52, cap=UNLIT)
        for s in (-1, 1):  # lamps as wide as a lorry beside the ramp, low enough to read from far behind
            x0, x1 = sorted((s * 2.0, s * 3.15))
            m.box(*sorted((s * 2.92, s * 3.2)), .35, 1.5, -1.4, -1.1, "chrome", .04)
            m.panel([(s * 3.0 - .13, .5, -1.42), (s * 3.0 + .13, .5, -1.42), (s * 3.0 + .13, 1.4, -1.42), (s * 3.0 - .13, 1.4, -1.42)], "red", (0, 0, -1))
        arch(m, 5.6)
        wheels(m, 2.62, (2.6, 3.9), .50, .22)

    def box_(name, cell):
        m = B.model(name)
        hull(m, -8, 8, cell)
        wheels(m, 2.62, (-6.2, -5.0) if far else (-6.8, -5.6, -4.4), .50, .22)

    def cab(name):
        m = B.model(name)
        hull(m, -8, 3.2, "BOSS_SIDE_A")
        arch(m, 1.6)
        roof = T("BOSS_ROOF", "y", -HW, HW, -8, 8, cap=UNLIT, col=(226, 220, 236))
        glass = T("GLASS_SIDE", "z", 2.6, -2.6, 1.75, 2.75, cap=GLOSS)
        m.box(-HW + .1, HW - .1, .5, H, 3.4, 7.6, lambda n, c: roof if n.y > .7 else "plum", .06, top=(0, 0, .25))
        m.panel([(-2.55, 1.75, 7.52), (2.55, 1.75, 7.52), (2.55, 2.75, 7.42), (-2.55, 2.75, 7.42)], glass, (0, 0, 1))
        m.box(-3.0, 3.0, .24, .95, 7.2, 8.0, "chrome", .05, top=(.1, 0, .1))
        for s in (-1, 1):
            m.panel([(s * 2.82, 1.75, 4.7), (s * 2.82, 1.75, 7.0), (s * 2.82, 2.75, 6.8), (s * 2.82, 2.75, 4.7)], T("GLASS_SIDE", "x", 4.7, 7.0, 1.75, 2.75, cap=GLOSS), (s, 0, 0))
            m.box(*sorted((s * 1.5, s * 2.5)), 1.05, 1.5, 7.55, 7.64, "lamp", .03)
            if not far:
                m.tube([(s * 3.05, .8, 3.5), (s * 3.05, 4.6, 3.3), (s * 3.05, 5.1, 2.9)], .15, "chrome", 6, .03)          # stacks
        wheels(m, 2.62, (-6.2, -5.0, 6.0), .50, .22)

    def step(name):  # stands on the roof: y = 0 is the roof
        m = B.model(name)
        ramp(m, 1.3, -5, 1, 5, .02, 2.0, "BOSS_RAMP", .05)

    def deck(name):
        m = B.model(name)
        m.flush = (-8, 8)
        t, roof = readable("BOSS_DECK", -8, 8, 0, 2.2), T("BOSS_ROOF", "y", -1.3, 4.5, -8, 8, cap=UNLIT, col=(255, 226, 214))
        m.box(-1.3, 1.3, 0, 2.2, -8, 8, lambda n, c: t(n) if abs(n.x) > .7 else roof if n.y > .7 else "plum", .05)

    def lantern(name):
        m = B.model(name)
        m.panel([(-1.35, .02, 0), (1.35, .02, 0), (1.35, 1.02, 0), (-1.35, 1.02, 0)], T("LANTERNS", "z", -1.35, 1.35, .02, 1.02, cap=UNLIT), (0, 0, -1))
        m.box(-1.40, 1.40, .98, 1.06, -.05, .05, "chrome", .02)
        m.sym(1.32, 1.42, 0, 1.06, -.06, .06, "chrome", .02)

    def bike(name, flag):
        m = B.model(name)
        n = 6 if far else 10
        for z, r, w in ((-.72, .33, .09), (.78, .33, .06)):
            m.cyl("x", 0, r, z, r, w, "tyre", n, ink=.02)
            if not far:
                m.sym(w, w + .012, r - .15, r + .15, z - .15, z + .15, "chrome", 0)
        m.box(-.14, .14, .30, .66, -.42, .42, "dark", .02)                                               # engine
        m.box(-.17, .17, .64, .92, -.10, .52, PAINT, .025, top=(.03, .02, .10), bevel=.04)              # tank
        m.box(-.19, .19, .62, .76, -.92, -.08, "seat", .02)
        m.box(-.17, .17, .74, 1.62, -1.06, -.92, "seat", .025, top=(.04, -.16, .16))                     # the seat back, taller than sense
        m.box(-.30, .30, .80, 1.36, .62, .98, PAINT, .025, top=(.10, .10, .22), bevel=.05)              # rocket cowl
        m.panel([(-.13, .96, .985), (.13, .96, .985), (.13, 1.14, .93), (-.13, 1.14, .93)], "lamp", (0, 0, 1))
        m.box(-.12, .12, .62, .74, -1.12, -1.0, "red", .015)
        for x in (-.26, .26):  # pipes standing up like organ pipes
            m.tube([(x * .7, .30, .20), (x, .26, -.70), (x, .42, -.98), (x * 1.1, 1.30, -1.28)], .045, "chrome", 5, .012)
        for s in (-1, 1):
            m.tube([(s * .10, .98, .52), (s * .26, 1.20, .40), (s * .36, 1.16, .20)], .025, "chrome", 3, 0)  # high handlebar
            m.tube([(s * .13, .82, -.34), (s * .27, .80, .10), (s * .22, .32, -.06)], [.10, .09, .07], "coat", 5, .014)  # legs
            m.tube([(s * .19, 1.34, -.34), (s * .34, 1.20, -.06), (s * .34, 1.17, .20)], [.085, .07, .055], "coat", 5, .014)
        back = T("GANG_COAT", "z", -.23, .23, .76, 1.44, cap=GLOSS)
        m.box(-.23, .23, .76, 1.44, -.52, -.22, lambda n, c: back if n.z < -.6 else "coat", .025, top=(.05, -.03, .03), bevel=.04)
        m.ball(0, 1.62, -.30, .185, 1.0, PAINT, 1, .022)                                                 # helmet
        m.box(-.12, .12, 1.52, 1.66, -.20, -.10, "skin", 0)
        if flag:
            m.tube([(.10, .70, -1.10), (.10, 3.30, -1.24)], .025, "chrome", 4, .010)
            for tw in (-1, 1):  # reads the right way round from both sides
                a = [(.10, 2.42, -1.20), (.75, 2.46, -1.40), (1.50, 2.38, -1.24), (1.50, 3.20, -1.28), (.75, 3.28, -1.44), (.10, 3.24, -1.24)]
                t = T("GANG_FLAG", "z", *((.10, 1.50) if tw < 0 else (1.50, .10)), 2.42, 3.26, cap=UNLIT)
                m.panel([a[0], a[1], a[4], a[5]], t, (0, 0, tw)); m.panel([a[1], a[2], a[3], a[4]], t, (0, 0, tw))

    boss_ramp("BOSS_RAMP")
    box_("BOSS_A", "BOSS_SIDE_A")
    box_("BOSS_B", "BOSS_SIDE_B")
    cab("BOSS_CAB")
    step("BOSS_STEP")
    deck("BOSS_DECK")
    lantern("LANTERN")
    bike("BIKE", False)
    bike("BIKE_FLAG", True)
