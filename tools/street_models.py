"""The toll gate, the riot bus of the road blocks, and what flies about in the accidents.

build_models.py calls build(tools, far) twice, like works_models.py. Pictures: paint_street.py, on the "cars" page. Sizes the
game counts on: obstacle_shape in src/core/game.c; the lanes are 3.6 m wide."""


def build(B, far):
    T, C, MATTE, GLOSS, UNLIT = B.T, B.C, B.MATTE, B.GLOSS, B.UNLIT
    C.update(cone=((236, 74, 44), GLOSS), pipe=((40, 40, 52), GLOSS), canopy=((206, 204, 220), MATTE), canopy_low=((255, 240, 206), UNLIT),
             booth=((222, 226, 236), GLOSS), booth_lit=((255, 236, 176), UNLIT), clerk=((44, 60, 116), MATTE), skin=((240, 200, 170), MATTE),
             riot=((92, 112, 140), GLOSS), riot_low=((44, 48, 70), GLOSS), potato=((150, 58, 92), MATTE), potato_in=((255, 206, 92), UNLIT),
             toll_green=((0, 112, 78), MATTE), hot=((255, 60, 52), UNLIT), rubber=((40, 38, 54), MATTE))

    def new(name):
        m = B.model(name)
        m.art = None
        return m

    def toll_gate(name):
        """the roof over the four lanes, on three islands and two outer posts. Its boards are models of their own"""
        m = new(name)
        m.box(-8.9, 8.9, 5.55, 6.35, -3.6, 3.6, lambda n, c: "canopy_low" if n.y < -.5 else "toll_green" if abs(n.z) > .5 else "canopy", .06, top=(.1, .2, .2))
        m.panel([(-3.2, 6.42, -3.42), (3.2, 6.42, -3.42), (3.2, 7.62, -3.42), (-3.2, 7.62, -3.42)], T("TOLL_NAME", "z", -3.2, 3.2, 6.42, 7.62, cap=UNLIT), (0, 0, -1))
        m.box(-3.3, 3.3, 6.34, 7.70, -3.40, -3.24, "dark", .05)
        for x in (-8.55, 8.55):
            m.box(x - .22, x + .22, 0, 5.6, -.3, .3, "concrete", .04)
        for x in (-3.6, 0, 3.6):
            m.box(x - .34, x + .34, 0, .24, -6.2, 5.0, "concrete", .035, top=(.04, .5, .3))
            m.box(x - .30, x + .30, .22, .86, -5.9, -5.2, lambda n, c, x=x: T("HAZARD", "z", x - .30, x + .30, .22, .86, cap=UNLIT) if n.z < -.5 else "yellow", .03)
            m.box(x - .33, x + .33, .22, 1.05, -1.5, 1.5, "booth", .035)
            m.box(x - .31, x + .31, 1.05, 2.05, -1.45, 1.45, "booth_lit", .02)
            m.box(x - .36, x + .36, 2.03, 2.32, -1.6, 1.6, "toll_green", .035)
            for z in (-1.42, 1.42):
                m.box(x - .33, x + .33, 1.03, 2.05, z - .05, z + .05, lambda n, c: "booth" if abs(n.z) < .5 else "booth_lit", 0)
            m.box(x - .14, x + .14, 2.3, 5.6, 2.2, 2.6, "concrete", .03)
            if not far:  # the clerk
                m.box(x - .20, x + .20, 1.0, 1.50, -.35, -.05, "clerk", 0)
                m.box(x - .12, x + .12, 1.50, 1.76, -.32, -.08, "skin", 0)
                m.box(x - .15, x + .15, 1.76, 1.86, -.40, -.05, "clerk", 0)

    def board(name, pic):
        m = new(name)  # under the roof, over its lane
        m.box(-1.22, 1.22, 4.05, 5.45, -3.78, -3.62, lambda n, c: T(pic, "z", -1.22, 1.22, 4.05, 5.45, cap=UNLIT) if n.z < -.5 else "dark", .045)

    def toll_bar(name):
        """origin at its hinge, on the left of the lane; reaches 2.9 m to the right"""
        m = new(name)
        for k in range(6):
            m.box(k * .48, k * .48 + .48, -.07, .07, -.04, .04, "white" if k & 1 else "hot", .022)
        m.box(-.14, .10, -.16, .16, -.10, .10, "pipe", .02)

    def riot_bus(name):
        m, a, b, t = new(name), -3.2, 3.2, 3.0

        def skin(n, c):
            if n.z < -.6:
                return T("BUS_REAR", "z", -1.15, 1.15, .42, t, cap=GLOSS)
            if abs(n.x) > .6:
                return T("BUS_SIDE", "x", *((b, a) if n.x < 0 else (a, b)), .42, t, cap=GLOSS)
            return "riot"
        m.box(-1.15, 1.15, .42, t, a, b, skin, .045, top=(.06, .04, .30), bevel=0 if far else .05)
        m.box(-1.08, 1.08, .22, .46, a + .1, b - .1, "riot_low", .02)
        m.wheels(1.02, (-2.0, 2.1), .46, .13, "WHEEL_RIOT", 8 if far else 12)
        for x in (-.62, .62):
            m.box(x - .28, x + .28, t - .02, t + .20, -2.6, -2.2, "hot", .025)
        if not far:
            m.box(-.8, .8, t - .02, t + .10, -1.2, 1.6, "riot_low", .02)

    def cone(name):
        m = new(name)
        m.box(-.21, .21, 0, .06, -.21, .21, "black", .02)
        m.cyl("y", 0, .40, 0, .16, .36, "cone", 8, .025, r2=.04)
        m.cyl("y", 0, .44, 0, .126, .08, "white", 8, 0, r2=.104)

    def potato(name):
        m = new(name)  # baked, broken in two: yellow and steaming inside
        m.cyl("z", 0, 0, -.13, .07, .13, lambda n, c: "potato_in" if n.z > .8 else "potato", 7, .03, r2=.15)
        m.cyl("z", 0, 0, .10, .15, .10, "potato", 7, .03, r2=.05)

    toll_gate("TOLL_GATE")
    riot_bus("RIOT_BUS")
    if not far:
        board("TOLL_OPEN", "TOLL_OPEN")
        board("TOLL_FAST", "TOLL_FAST")
        board("TOLL_SHUT", "TOLL_SHUT")
        toll_bar("TOLL_BAR")
        cone("CONE")
        potato("POTATO")
