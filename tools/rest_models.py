"""The rest areas (see exits.h): the blue sign, the machines, the restaurant and what the gates give.

build_models.py calls build(tools, far) twice, for the near and the far versions, like works_models.py. The pictures are in
paint_rest.py, on the "cars2" page: the atlas and "cars" are full. What floats in a gate is about 1.5 m tall, its middle at the origin."""
import math


def build(B, far):
    T, C, MATTE, GLOSS, UNLIT = B.T, B.C, B.MATTE, B.GLOSS, B.UNLIT
    C.update(rest_dark=((40, 38, 70), MATTE), rest_roof=((70, 64, 104), MATTE), rest_red=((214, 48, 48), GLOSS), rest_white=((250, 248, 244), GLOSS),
             rest_broth=((255, 178, 74), UNLIT), rest_noodle=((255, 226, 140), GLOSS), rest_pink=((255, 120, 150), UNLIT), rest_yolk=((255, 170, 40), GLOSS),
             rest_nori=((30, 60, 52), MATTE), rest_leek=((130, 220, 110), GLOSS), rest_wood=((190, 120, 70), GLOSS), rest_pork=((226, 140, 116), MATTE),
             rest_fuel=((232, 52, 44), GLOSS), rest_flame=((255, 206, 64), UNLIT), rest_gold=((255, 200, 50), GLOSS), rest_ear=((255, 160, 170), UNLIT))

    def new(name):
        m = B.model(name)
        m.art = None  # not a car to paint: no livery
        return m

    def picture(name, x0, x1, y0, y1, side):
        return lambda n, c: T(name, "z", x0, x1, y0, y1, cap=UNLIT) if n.z < -.5 else side

    x = new("REST_SIGN")  # same post as EXIT_SIGN, blue
    x.tube([(0, -7, 0), (0, 8.9, 0)], .15, "grey", 6, .04)
    for y in (6.9, 8.7):
        x.tube([(0, y, 0), (5.2, y, 0)], .08, "grey", 4, .03)
    x.box(.75, 5.45, 6.2, 9.2, -.36, -.16, picture("REST_SIGN", .75, 5.45, 6.2, 9.2, "dark"), .05)
    x = new("REST_GORE")
    for q in (-.62, .62):
        x.tube([(q, -.2, 0), (q, 1.5, 0)], .06, "grey", 4, .025)
    x.box(-1.05, 1.05, 1.3, 2.88, -.12, 0, picture("REST_GORE", -1.05, 1.05, 1.3, 2.88, "dark"), .04)
    for q in (-.75, 0, .75):
        x.cyl("y", q, .42, -1.3 - .5 * (q == 0), .34, .42, lambda n, c: "yellow", 8, ink=.03)

    v = new("REST_VEND")  # three machines under a small roof
    v.box(-1.8, 1.8, .04, 2.24, -.42, .42, picture("REST_VEND", -1.8, 1.8, .04, 2.24, "rest_dark"), .04)
    if not far:
        v.box(-2.0, 2.0, 2.34, 2.50, -.95, .5, lambda n, c: "lamp" if n.y < -.5 else "rest_roof", .03)
        for s in (-1, 1):
            v.box(*sorted((s * 1.84, s * 1.96)), 0, 2.36, -.10, .10, "rest_dark", 0)
        v.box(1.98, 2.42, .02, .92, -.38, .10, "blue", .025, bevel=.03)  # for the empty cans
        v.panel([(2.06, .56, -.39), (2.34, .56, -.39), (2.34, .78, -.39), (2.06, .78, -.39)], "white", (0, 0, -1))

    h = new("REST_SHOP")  # front towards -z, side towards +x: both are seen from the road
    X, D = 7.0, 3.4
    h.panel([(-X, 0, -D), (X, 0, -D), (X, 4.4, -D), (-X, 4.4, -D)], T("REST_SHOP", "z", -X, X, 0, 4.4, cap=UNLIT), (0, 0, -1))
    h.panel([(X, 0, -D), (X, 0, D), (X, 4.4, D), (X, 4.4, -D)], T("REST_SHOP", "x", -D, 3 * D, 0, 4.4, cap=UNLIT), (1, 0, 0))
    h.panel([(-X, 0, -D), (-X, 0, D), (-X, 4.4, D), (-X, 4.4, -D)], T("REST_SHOP", "x", 3 * D, -D, 0, 4.4, cap=UNLIT), (-1, 0, 0))
    h.box(-X - .5, X + .5, 4.4, 4.75, -D - .9, D + .5, "rest_roof", .05, top=(.4, .4, .4))
    if not far:
        h.box(-3.0, -1.4, 4.75, 5.7, -.6, .9, "grey", .04)
        for k in (-3.2, 3.2):  # paper lanterns beside the door
            h.ball(k * .42, 2.75, -D - .5, .30, 1.25, "red", 1, .025)

    # --- what the gates give ---
    c = new("REST_COFFEE")
    c.cyl("y", 0, 0, 0, .46, .62, "chrome", 14, .05, side=lambda n, p: T("REST_CAN", "z", -.46, .46, -.62, .62) if n.z < 0 else T("REST_CAN", "z", .46, -.46, -.62, .62))
    c.cyl("y", 0, .66, 0, .40, .05, "chrome", 12, .03)
    if not far:
        c.box(-.10, .10, .70, .74, -.24, .06, "dark", 0)

    r = new("REST_RAMEN")
    r.cyl("y", 0, -.22, 0, .44, .30, "rest_red", 14, .05, r2=.86)
    r.cyl("y", 0, .10, 0, .88, .035, "rest_white", 14, .03)
    r.cyl("y", 0, -.55, 0, .36, .06, "rest_red", 12, .03)
    r.cyl("y", 0, .13, 0, .78, .03, "rest_broth", 14, 0)
    if not far:
        for k in range(4):
            a = k * .8 + .3
            r.tube([(-.62 * math.cos(a), .17, -.62 * math.sin(a)), (0, .27, .05 * k - .1), (.62 * math.cos(a), .17, .62 * math.sin(a))], .06, "rest_noodle", 4, 0)
        r.cyl("y", -.34, .24, -.36, .20, .035, "rest_white", 8, .02); r.cyl("y", -.34, .28, -.36, .10, .015, "rest_pink", 6, 0)
        r.ball(.10, .22, -.46, .19, .62, "rest_white", 1, .02); r.ball(.10, .27, -.46, .11, .70, "rest_yolk", 1, 0)
        r.cyl("y", .44, .23, -.16, .22, .035, "rest_pork", 8, .02)
        for q in ((-.12, -.10), (.18, -.14), (-.3, .1), (.05, .12)):
            r.box(q[0] - .05, q[0] + .05, .27, .33, q[1] - .05, q[1] + .05, "rest_leek", 0)
    r.box(.10, .52, .10, .62, .40, .46, "rest_nori", .02)
    for q in (0, .16):  # chopsticks
        r.tube([(-.05 + q, .24, .05), (.95 + q * .6, .80, -.05)], .035, "rest_wood", 4, .02)

    f = new("REST_FUEL")
    f.box(-.52, .52, -.68, .52, -.26, .26, "rest_fuel", .05, top=(.10, .03, .03), bevel=.07)
    f.tube([(-.30, .50, 0), (-.30, .74, 0), (.12, .74, 0), (.12, .50, 0)], .055, "rest_fuel", 5, .03)
    f.tube([(.30, .48, 0), (.62, .80, 0)], .10, "dark", 6, .03)
    for s in (-1, 1):  # a flame on both faces
        f.panel([(a, b, s * .275) for a, b in ((0, .36), (.16, .10), (.27, -.14), (.22, -.38), (0, -.50), (-.22, -.38), (-.27, -.14), (-.12, .02))], "rest_flame", (0, 0, s))
        f.panel([(a, b, s * .285) for a, b in ((.02, .02), (.12, -.18), (.10, -.36), (0, -.42), (-.10, -.36), (-.12, -.18))], "red", (0, 0, s))

    k = new("REST_CAT")  # maneki-neko; it looks towards -z, its paw is a model of its own that the game waves
    k.ball(0, -.34, .02, .48, .90, "rest_white", 1 if far else 2, .05)
    k.ball(0, .30, 0, .44, .84, lambda n, p: T("REST_CAT", "z", -.42, .42, -.05, .65) if n.z < -.25 else "rest_white", 1 if far else 2, .05)
    for s in (-1, 1):
        k.cyl("y", s * .26, .68, .0, .17, .13, "rest_white", 4, .03, r2=.02)
        k.panel([(s * .18, .62, -.13), (s * .34, .62, -.13), (s * .26, .78, -.05)], "rest_ear", (0, 0, -1))
        k.ball(s * .24, -.70, -.26, .17, .70, "rest_white", 1, .03)
    k.cyl("y", 0, -.05, 0, .345, .045, "red", 12, .02)
    k.ball(0, -.10, -.37, .095, 1, "rest_gold", 1, .02)
    k.panel([(-.17, -.62, -.49), (.17, -.62, -.49), (.17, -.18, -.455), (-.17, -.18, -.455)], T("REST_KOBAN", "z", -.17, .17, -.62, -.18, cap=UNLIT), (0, 0, -1))
    k.tube([(-.36, -.20, -.10), (-.26, -.40, -.42)], .10, "rest_white", 5, .03)
    p = new("REST_PAW")  # hinged at the shoulder
    p.tube([(-.06, -.06, 0), (.14, .22, -.03), (.14, .50, -.10)], [.13, .12, .12], "rest_white", 6, .035)
    p.ball(.14, .56, -.13, .15, .90, "rest_white", 1, .035)
