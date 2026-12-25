"""The traffic: every vehicle except the player's cars and the plain box trucks.

build_models.py calls build(tools, far) twice, for the near and the far versions. `tools` gives its helpers
(model, T, C, PAINT, shadings). Saloons are 2.0 m long each way, 0.8 m wide, about 1.25 m high: the game's rules count on it."""
import math


def build(B, far):
    T, C, PAINT, MATTE, GLOSS, METAL, UNLIT = B.T, B.C, B.PAINT, B.MATTE, B.GLOSS, B.METAL, B.UNLIT
    C.update(rubber=((40, 38, 54), MATTE), silver_low=((158, 152, 150), GLOSS), gun_low=((104, 106, 120), GLOSS), navy_low=((34, 34, 54), GLOSS),
             pipe=((40, 40, 52), GLOSS), lens_yellow=((255, 208, 56), UNLIT))

    def colour(mat):
        return mat if mat == PAINT else C[mat][0]

    def body(m, st, cell, mat, low, bonnet=None):
        """saloon body from stations (z, half width, sill y, shoulder y, deck y); two tones split at 0.56 m"""
        z0, z1 = st[0][0], st[-1][0]
        up, lo = (T(cell, "x", z0, z1, .18, .94, colour(k), GLOSS) for k in (mat, low))

        def pick(n, c):
            if abs(n.x) > .55:
                return up if c.y > .5 else lo
            if bonnet and n.y > .8 and bonnet[0] < c.z < bonnet[1]:
                return T("BONNET", "y", -.8, .8, bonnet[0], bonnet[1], colour(mat), GLOSS)
            return "black" if n.y < -.5 else mat if c.y > .5 else low
        m.loft([(z, [(w - .07, yb), (w - .005, yb + .09), (w + .012, .56), (w - .03, ys), (w - .11, yd)]) for z, w, yb, ys, yd in st], pick, .035, .022)

    def face(m, cell, x, y0, y1, z, lean=0.0, col=(255, 255, 255), cap=UNLIT):
        """picture across the rear (z < 0) or the front of a vehicle"""
        s = 1 if z > 0 else -1
        m.panel([(-x, y0, z), (x, y0, z), (x, y1, z - s * lean), (-x, y1, z - s * lean)], T(cell, "z", -s * x * -1 if s < 0 else x, x if s < 0 else -x, y0, y1, col, cap), (0, 0, s))

    def wheels(m, x, zs, r, w, cell, n=12):
        """outer face and tread only: the rest is never seen"""
        n = 8 if far else n
        ring = [(math.cos(2 * math.pi * (k + .5) / n), math.sin(2 * math.pi * (k + .5) / n)) for k in range(n)]
        for z in zs:
            for s in (-1, 1):
                a, b = s * (x + w), s * (x - w)
                m.panel([(a, r + r * v, z + r * u) for u, v in ring], T(cell, "x", z - r, z + r, 0, 2 * r), (s, 0, 0))
                for k in range(n):
                    (u0, v0), (u1, v1) = ring[k], ring[(k + 1) % n]
                    m.panel([(a, r + r * v0, z + r * u0), (a, r + r * v1, z + r * u1), (b, r + r * v1, z + r * u1), (b, r + r * v0, z + r * u0)],
                            "tyre", (0, v0 + v1, u0 + u1))

    def arches(m, zs, y, r0, r1, x0, x1, mat, n=7):
        """flat flare with a lip, and the dark hole behind the wheel"""
        if far:
            return
        for z in zs:
            P = [(math.cos(a), math.sin(a)) for a in (math.pi * (k / n * 1.10 - .05) for k in range(n + 1))]
            for s in (-1, 1):
                ring = lambda x, r, q: (s * x, y + r * q[1], z + r * q[0])
                m.panel([ring(x0 + .068, r0, q) for q in P], "black", (s, 0, 0))
                for a, b in zip(P, P[1:]):
                    m.panel([ring(x1, r0, a), ring(x1, r0, b), ring(x1, r1, b), ring(x1, r1, a)], mat, (s, 0, 0))
                    m.panel([ring(x1, r1, a), ring(x1, r1, b), ring(x0, r1 + .02, b), ring(x0, r1 + .02, a)], mat, (s * .4, a[1] + b[1], a[0] + b[0]))

    def mirrors(m, y, z, mat, x=.72):
        for s in (-1, 1):
            m.box(*sorted((s * x, s * (x + .20))), y, y + .12, z, z + .13, mat, .016)

    def bumper(m, z, hw, y0, y1, d, mat, strip):
        """wraps round the corners; strip: dark rubber band along the top"""
        s = 1 if z > 0 else -1
        a, b = sorted((z, z - s * d))
        m.box(-hw, hw, y0, y1, a, b, mat, .025, top=(.01, 0, 0), bevel=.03)
        if strip:
            m.box(-hw - .012, hw + .012, y1 - .075, y1 - .02, a - .012 if s < 0 else a, b if s < 0 else b + .012, strip, 0)

    # --- TOTOCAT ROYAL: long, formal, thick rear pillar, chrome ---------------------------------------
    def royal(name, taxi=False):
        m = B.model(name)
        body(m, [(-2.04, .75, .34, .80, .865), (-1.94, .80, .25, .855, .915), (-1.2, .81, .22, .865, .92), (.84, .81, .22, .835, .89),
                 (1.86, .795, .24, .765, .82), (2.03, .76, .30, .72, .765)], "SIDE_ROYAL", PAINT, PAINT if taxi else "silver_low", (.84, 1.9))
        m.cabin(-1.54, .88, -.92, .14, .715, .59, .885, 1.29, PAINT, [(.53, .92), (.17, .50)], rear=(.05, .95, .09, .90))
        bumper(m, -2.12, .785, .24, .47, .20, "silver_low", "rubber")
        bumper(m, 2.11, .785, .23, .45, .20, "silver_low", "rubber")
        face(m, "REAR_ROYAL", .735, .53, .765, -2.052)
        face(m, "FRONT_ROYAL", .735, .47, .72, 2.045)
        arches(m, (-1.24, 1.26), .29, .325, .372, .755, .834, PAINT)
        wheels(m, .732, (-1.24, 1.26), .29, .10, "WHEEL_ROYAL")
        mirrors(m, .90, .52, PAINT if taxi else "white")
        if not far:
            for s in (-1, 1):  # chrome along the windows
                m.tube([(s * .726, .895, -1.40), (s * .726, .895, .80)], .013, "chrome", 3, 0)
            m.box(-.07, .07, .825, .90, 1.93, 1.96, "chrome", 0)
        if taxi:
            m.box(-.21, .21, 1.28, 1.45, -.46, -.26, T("TAXI", "z", -.21, .21, 1.28, 1.45, cap=UNLIT), .02, top=(.03, .02, .02))
        return m

    # --- TOTOCAT ARROW: low and sleek, wide lamps, small spoiler, grey skirts -------------------------
    def arrow(name, mat, low, cell, police=False):
        m = B.model(name)
        body(m, [(-2.06, .74, .33, .765, .825), (-1.94, .80, .24, .82, .88), (-1.2, .812, .21, .825, .88), (.90, .812, .21, .775, .83),
                 (1.84, .785, .22, .665, .715), (2.04, .72, .29, .60, .64)], cell, mat, low, (.90, 1.9))
        m.cabin(-1.66, 1.02, -.92, .12, .715, .565, .85, 1.225, mat, [(.52, .93), (.15, .49)], rear=(.04, .96, .07, .91), bevel=.035)
        bumper(m, -2.14, .785, .21, .45, .20, low, "chrome")
        bumper(m, 2.11, .765, .19, .42, .22, low, "chrome")
        m.sym(.75, .832, .13, .25, -.86, .86, low, .018)                                          # skirts
        m.box(-.72, .72, .885, .935, -2.10, -1.90, mat, .02, top=(.03, .0, .06))                  # boot spoiler
        face(m, "REAR_ARROW", .735, .455, .785, -2.076)
        face(m, "FRONT_ARROW", .70, .43, .60, 2.05)
        arches(m, (-1.24, 1.26), .29, .325, .368, .755, .836, mat)
        wheels(m, .733, (-1.24, 1.26), .29, .10, "WHEEL_ARROW")
        mirrors(m, .855, .62, mat)
        if not far:
            m.cyl("z", .52, .19, -2.16, .055, .08, "black", 8, ink=0, side="chrome")
        if police:  # red lamps on a grey foot, as on Japanese patrol cars
            m.box(-.50, .50, 1.225, 1.28, -.50, -.20, "dark", .015)
            m.sym(.05, .50, 1.28, 1.42, -.48, -.22, "red", .02, top=(.03, .03, .03))
            m.box(-.05, .05, 1.28, 1.40, -.46, -.24, "chrome", 0)
        return m

    # --- ANKI SENTINEL: a small box on wheels, thick black bumpers ------------------------------------
    def sentinel(name):
        m = B.model(name)
        body(m, [(-1.93, .75, .34, .82, .87), (-1.86, .785, .25, .845, .895), (-1.1, .79, .22, .845, .895), (.88, .79, .22, .81, .86),
                 (1.80, .775, .24, .735, .785), (1.92, .75, .30, .70, .74)], "SIDE_SENTINEL", PAINT, PAINT, (.88, 1.8))
        m.cabin(-1.36, .98, -1.02, .26, .705, .60, .865, 1.285, PAINT, [(.55, .92), (.12, .51)], rear=(.07, .93, .09, .88), bevel=.03)
        bumper(m, -2.03, .79, .26, .46, .20, "rubber", None)
        bumper(m, 2.02, .79, .25, .45, .20, "rubber", None)
        if not far:
            m.sym(.52, .70, .315, .375, 2.01, 2.032, "orange", 0)
        face(m, "REAR_SENTINEL", .735, .475, .815, -1.946, 0, PAINT, GLOSS)
        for s in (-1, 1):
            a, b = s * .50, s * .735
            m.panel([(a, .50, -1.956), (b, .50, -1.956), (b, .80, -1.956), (a, .80, -1.956)], T("LAMP_SENTINEL", "z", a, b, .50, .80, cap=UNLIT), (0, 0, -1))
        m.panel([(-.17, .50, -1.956), (.17, .50, -1.956), (.17, .67, -1.956), (-.17, .67, -1.956)], T("PLATE", "z", -.17, .17, .50, .67, cap=UNLIT), (0, 0, -1))
        face(m, "FRONT_SENTINEL", .73, .465, .70, 1.935)
        arches(m, (-1.16, 1.20), .28, .315, .356, .74, .814, PAINT)
        wheels(m, .714, (-1.16, 1.20), .28, .10, "WHEEL_SENTINEL")
        mirrors(m, .875, .58, "rubber", .70)
        return m

    # --- TOTOCAT pickup: black, absurdly raised; flatten and pass under (0.88 m clearance) ------------
    def pickup(name):
        m = B.model(name)
        m.box(-1.02, 1.02, .96, 1.16, -2.30, 2.30, "dark", .02)
        side = lambda n, c: "pipe" if n.y < -.5 else PAINT
        m.box(-1.18, 1.18, 1.12, 1.72, -2.42, 1.02, side, .04, bevel=.05)                         # bed and doors
        m.box(-1.18, 1.18, 1.12, 1.66, 1.00, 2.42, side, .04, top=(.04, 0, .10), bevel=.06)       # nose
        m.panel([(-.98, 1.725, -2.30), (.98, 1.725, -2.30), (.98, 1.725, -.50), (-.98, 1.725, -.50)], "black", (0, 1, 0))
        m.sym(1.0, 1.18, 1.70, 1.88, -2.42, -.46, PAINT, .025, bevel=.03)
        m.box(-1.18, 1.18, 1.70, 1.88, -2.42, -2.30, PAINT, .025)
        m.cabin(-.48, 1.16, -.34, .60, 1.06, .90, 1.70, 2.34, PAINT, [(.50, .90), (.10, .42)])
        face(m, "REAR_TOTOCAT", 1.165, 1.14, 1.86, -2.435)
        face(m, "FRONT_TOTOCAT", 1.08, 1.20, 1.56, 2.435, .03)
        # roll bar: two hoops, stays down to the bed, four round lamps with yellow covers
        m.tube([(-1.02, 1.80, -.62), (-.86, 2.50, -.62), (.86, 2.50, -.62), (1.02, 1.80, -.62)], .06, "pipe", 6, .02)
        if not far:
            m.tube([(-1.02, 1.80, -.86), (-.88, 2.42, -.78), (.88, 2.42, -.78), (1.02, 1.80, -.86)], .045, "pipe", 4, 0)
        for s in (-1, 1):
            m.tube([(s * .87, 2.46, -.66), (s * 1.02, 1.86, -1.70)], .045, "pipe", 4, .015)
        for x in (-.63, -.21, .21, .63):
            m.cyl("z", x, 2.68, -.62, .155, .07, "lens_yellow", 9, ink=.022, side="black")
        # tubular bumper with an orange plate, warning strip on the frame: this is the height to pass
        for y in (1.10, .97):
            m.tube([(-1.16, y, -2.36), (-1.10, y, -2.58), (1.10, y, -2.58), (1.16, y, -2.36)], .05, "pipe", 5, .016 if y > 1 else 0)
        m.panel([(-.19, .96, -2.64), (.19, .96, -2.64), (.19, 1.12, -2.64), (-.19, 1.12, -2.64)], T("PLATE_ORANGE", "z", -.19, .19, .96, 1.12, cap=UNLIT), (0, 0, -1))
        m.panel([(-1.02, .885, -2.33), (1.02, .885, -2.33), (1.02, .965, -2.33), (-1.02, .965, -2.33)], T("HAZARD", "z", -1.2, 1.2, .89, 1.07, cap=UNLIT), (0, 0, -1))
        for y in (1.07, 1.40):  # bull bar
            m.tube([(-1.06, y, 2.40), (-1.0, y, 2.62), (1.0, y, 2.62), (1.06, y, 2.40)], .045, "pipe", 4, 0)
        wheels(m, 1.24, (-1.50, 1.50), .62, .20, "WHEEL_TOTOCAT", 14)
        for z in (-1.5, 1.5):  # square arch flares, mud flaps
            m.sym(1.0, 1.42, 1.27, 1.36, z - .56, z + .56, "pipe", .018, top=(0, .10, .10))
            m.sym(1.08, 1.40, .52, 1.27, z - .74, z - .70, "black", .012)
        mirrors(m, 1.76, .72, "pipe", 1.05)
        return m

    royal("ROYAL")
    royal("ROYAL_TAXI", True)
    arrow("ARROW", PAINT, "gun_low", "SIDE_ARROW")
    arrow("PATROL", "white", "navy_low", "SIDE_PATROL", True)
    sentinel("SENTINEL")
    pickup("PICKUP")
