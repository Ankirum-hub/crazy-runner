"""The traffic: every vehicle except the player's cars.

build_models.py calls build(tools, far) twice, for the near and the far versions. `tools` gives its helpers
(model, T, C, PAINT, shadings). Saloons are 2.0 m long each way, 0.8 m wide, about 1.25 m high: the game's rules count on it."""
import math


def build(B, far, country=False):
    """country: only the vehicles whose pictures are in cars2.png, because the atlas is full"""
    T, C, PAINT, MATTE, GLOSS, METAL, UNLIT = B.T, B.C, B.PAINT, B.MATTE, B.GLOSS, B.METAL, B.UNLIT
    C.update(rubber=((40, 38, 54), MATTE), silver_low=((158, 152, 150), GLOSS), gun_low=((104, 106, 120), GLOSS), navy_low=((34, 34, 54), GLOSS),
             pipe=((40, 40, 52), GLOSS), lens_yellow=((255, 208, 56), UNLIT), straw=((236, 200, 120), MATTE), tan=((226, 168, 128), MATTE))

    def colour(mat):
        return mat if mat == PAINT else C[mat][0]

    def body(m, st, cell, mat, low, bonnet=None, top="BONNET"):
        """saloon body from stations (z, half width, sill y, shoulder y, deck y); two tones split at 0.56 m"""
        z0, z1 = st[0][0], st[-1][0]
        up, lo = (T(cell, "x", z0, z1, .18, .94, colour(k), GLOSS) for k in (mat, low))

        def pick(n, c):
            if abs(n.x) > .55:
                return up if c.y > .5 else lo
            if bonnet and n.y > .8 and bonnet[0] < c.z < bonnet[1]:
                return T(top, "y", -.8, .8, bonnet[0], bonnet[1], colour(mat), GLOSS)
            return "black" if n.y < -.5 else mat if c.y > .5 else low
        m.loft([(z, [(w - .07, yb), (w - .005, yb + .09), (w + .012, .56), (w - .03, ys), (w - .11, yd)]) for z, w, yb, ys, yd in st], pick, .035, .022)

    def face(m, cell, x, y0, y1, z, lean=0.0, col=(255, 255, 255), cap=UNLIT):
        """picture across the rear (z < 0) or the front of a vehicle"""
        s = 1 if z > 0 else -1
        m.panel([(-x, y0, z), (x, y0, z), (x, y1, z - s * lean), (-x, y1, z - s * lean)], T(cell, "z", -s * x * -1 if s < 0 else x, x if s < 0 else -x, y0, y1, col, cap), (0, 0, s))

    def wheels(m, x, zs, r, w, cell, n=12):
        """outer face and tread only: the rest is never seen"""
        n = 6 if far else n
        ring = [(math.cos(2 * math.pi * (k + .5) / n), math.sin(2 * math.pi * (k + .5) / n)) for k in range(n)]
        for z in zs:
            for s in (-1, 1):
                a, b = s * (x + w), s * (x - w)
                m.panel([(a, r + r * v, z + r * u) for u, v in ring], T(cell, "x", z - r, z + r, 0, 2 * r), (s, 0, 0))
                if far:  # one dark patch instead of the tread
                    m.panel([(a, 0, z - r), (b, 0, z - r), (b, r * 1.2, z - r), (a, r * 1.2, z - r)], "tyre", (0, 0, -1))
                    continue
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
    def royal(name, taxi=False, itasha="", green=False):
        m = B.model(name)
        body(m, [(-2.04, .75, .34, .80, .865), (-1.94, .80, .25, .855, .915), (-1.2, .81, .22, .865, .92), (.84, .81, .22, .835, .89),
                 (1.86, .795, .24, .765, .82), (2.03, .76, .30, .72, .765)], "ITASHA_SIDE_" + itasha if itasha else "SIDE_ROYAL", "white" if itasha else PAINT, "white" if itasha else PAINT if taxi else "silver_low", (.84, 1.9),
             "ITASHA_BONNET_" + itasha if itasha else "BONNET")
        m.cabin(-1.54, .88, -.92, .14, .715, .59, .885, 1.29, "white" if itasha else PAINT, [(.53, .92), (.17, .50)], rear=(.05, .95, .09, .90))
        if itasha:  # on the boot lid, for those who drive behind; the windows stay clear
            m.panel([(-.60, .932, -1.92), (.60, .932, -1.92), (.60, .930, -1.56), (-.60, .930, -1.56)], T("ITASHA_REAR_" + itasha, "y", -.60, .60, -1.92, -1.56, cap=GLOSS), (0, 1, 0))
        bumper(m, -2.12, .785, .24, .47, .20, "silver_low", "rubber")
        bumper(m, 2.11, .785, .23, .45, .20, "silver_low", "rubber")
        face(m, "REAR_ROYAL", .735, .53, .765, -2.052)
        face(m, "FRONT_ROYAL", .735, .47, .72, 2.045)
        arches(m, (-1.24, 1.26), .29, .325, .372, .755, .834, PAINT)
        wheels(m, .732, (-1.24, 1.26), .29, .10, "WHEEL_ROYAL")
        if green:  # city taxi: mirrors out on the wings, a cream band with its name, a larger lantern
            for s in (-1, 1):
                if not far:
                    m.tube([(s * .70, .84, 1.30), (s * .84, 1.00, 1.34)], .022, "chrome", 3, 0)
                m.box(*sorted((s * .74, s * .93)), .97, 1.09, 1.30, 1.40, "chrome", .014)
                m.panel([(s * .834, .585, -.80), (s * .834, .585, .86), (s * .818, .76, .86), (s * .818, .76, -.80)], T("TAXI_BAND", "x", *((.86, -.80) if s < 0 else (-.80, .86)), .585, .76, cap=GLOSS), (s, 0, 0))
            m.panel([(-.34, .955, -1.575), (.34, .955, -1.575), (.34, 1.045, -1.44), (-.34, 1.045, -1.44)], T("TAXI_REAR", "z", -.34, .34, .955, 1.045, cap=UNLIT), (0, .5, -1))
        else:
            mirrors(m, .90, .52, PAINT if taxi else "white")
        if not far:
            for s in (-1, 1):  # chrome along the windows
                m.tube([(s * .726, .895, -1.40), (s * .726, .895, .80)], .013, "chrome", 3, 0)
            m.box(-.07, .07, .825, .90, 1.93, 1.96, "chrome", 0)
        if taxi:
            w, h = (.30, 1.52) if green else (.21, 1.45)
            m.box(-w, w, 1.28, h, -.46, -.26, lambda n, c: T("TAXI", "z", *((w, -w) if n.z > 0 else (-w, w)), 1.28, h, cap=UNLIT), .02, top=(.03, .02, .02))
        return m

    # --- TOTOCAT ARROW: low and sleek, wide lamps, small spoiler, grey skirts -------------------------
    def arrow(name, mat, low, cell, police=False, boso=False):
        m = B.model(name)
        body(m, [(-2.06, .74, .33, .765, .825), (-1.94, .80, .24, .82, .88), (-1.2, .812, .21, .825, .88), (.90, .812, .21, .775, .83),
                 (1.84, .785, .22, .665, .715), (2.04, .72, .29, .60, .64)], cell, mat, low, (.90, 1.9))
        m.cabin(-1.66, 1.02, -.92, .12, .715, .565, .85, 1.225, mat, [(.52, .93), (.15, .49)], rear=(.04, .96, .07, .91), bevel=.035)
        bumper(m, -2.14, .785, .21, .45, .20, low, "chrome")
        bumper(m, 2.11, .765, .19, .42, .22, low, "chrome")
        m.sym(.75, .832, .13, .25, -.86, .86, low, .018)                                          # skirts
        if boso:  # biker style: long lip, huge wing, pipes standing up like organ pipes
            m.box(-.80, .80, .13, .20, 2.00, 2.62, mat, .025, top=(.10, 0, .05))
            m.sym(.50, .56, .86, 1.36, -2.12, -1.92, mat, .015)
            tag = T("BOSO_TAG", "z", -.84, .84, 1.30, 1.46, cap=UNLIT)
            m.box(-.86, .86, 1.30, 1.46, -2.42, -1.84, lambda n, c: tag if n.z < -.7 else mat, .03, top=(0, 0, .30))
            for x in (-.64, -.52, .52, .64):
                m.tube([(x, .24, -2.12), (x, .32, -2.36), (x, 1.44 + abs(x) * .4, -2.66)], .032, "chrome", 5, .010)
        else:
            m.box(-.72, .72, .885, .935, -2.10, -1.90, mat, .02, top=(.03, .0, .06))              # boot spoiler
        face(m, "REAR_ARROW", .735, .455, .785, -2.076)
        face(m, "FRONT_ARROW", .70, .43, .60, 2.05)
        arches(m, (-1.24, 1.26), .29, .325, .368, .755, .836, mat)
        wheels(m, .733, (-1.24, 1.26), .29, .10, "WHEEL_ARROW")
        mirrors(m, .855, .62, mat)
        if not far and not boso:
            m.cyl("z", .52, .19, -2.16, .055, .08, "black", 8, ink=0, side="chrome")
        if police:  # red lamps on a grey foot, as on Japanese patrol cars
            m.box(-.50, .50, 1.225, 1.28, -.50, -.20, "dark", .015)
            m.sym(.05, .50, 1.28, 1.42, -.48, -.22, "red", .02, top=(.03, .03, .03))
            m.box(-.05, .05, 1.28, 1.40, -.46, -.24, "chrome", 0)
        return m

    # --- ANKI SENTINEL: a small box on wheels, thick black bumpers ------------------------------------
    def sentinel(name, estate=False):
        m = B.model(name)
        body(m, [(-1.93, .75, .34, .82, .87), (-1.86, .785, .25, .845, .895), (-1.1, .79, .22, .845, .895), (.88, .79, .22, .81, .86),
                 (1.80, .775, .24, .735, .785), (1.92, .75, .30, .70, .74)], "SIDE_SENTINEL", PAINT, PAINT, (.88, 1.8))
        if estate:  # long roof and the whole house on it: 1.65 m to jump
            m.cabin(-1.88, .98, -1.70, .26, .705, .60, .865, 1.285, PAINT, [(.64, .94), (.35, .62), (.05, .33)], rear=(.07, .93, .09, .88), bevel=.03)
            m.sym(.50, .54, 1.285, 1.34, -1.62, .12, "chrome", 0)
            box = lambda n, c: T("CRATE", "z", -.48, .10, 1.33, 1.63) if abs(n.z) > .6 else T("CRATE", "x", -1.55, -.80, 1.33, 1.63) if abs(n.x) > .6 else T("CRATE", "y", -.48, .10, -1.55, -.80)
            m.box(-.48, .10, 1.33, 1.63, -1.55, -.80, box, .022)
            m.box(.14, .50, 1.33, 1.56, -1.50, -.70, "blue", .02, bevel=.03)
            m.box(-.46, .44, 1.33, 1.52, -.66, .02, "flap", .02, bevel=.03)
            m.cyl("x", 0, 1.60, -.36, .10, .46, "cream", 7, ink=.018, side="cyan")                 # rolled mattress
        else:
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

    def raised(m, zs):
        """everything so far goes up on taller wheels: 1.13 m to pass under, as PICKUP_CLEAR in game.h"""
        m.v = [(k[0], round(k[1] + .25, 4)) + tuple(k[2:]) for k in m.v]
        m.lut = {}  # what comes next shares nothing with it
        if not far:
            for z in zs:
                for s in (-1, 1):
                    m.tube([(s * 1.10, .70, z), (s * .92, 1.24, z)], .06, "pipe", 4, 0)
        wheels(m, 1.24, zs, .70, .20, "WHEEL_TOTOCAT", 14)

    # --- TOTOCAT pickup: black, absurdly raised; flatten and pass under -------------------------------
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
        m.panel([(-1.10, .88, -2.65), (1.10, .88, -2.65), (1.10, .97, -2.65), (-1.10, .97, -2.65)], T("HAZARD", "z", -1.2, 1.2, .89, 1.07, cap=UNLIT), (0, 0, -1))
        for y in (1.07, 1.40):  # bull bar
            m.tube([(-1.06, y, 2.40), (-1.0, y, 2.62), (1.0, y, 2.62), (1.06, y, 2.40)], .045, "pipe", 4, 0)
        for z in (-1.5, 1.5):  # square arch flares, mud flaps
            m.sym(1.0, 1.42, 1.27, 1.36, z - .56, z + .56, "pipe", .018, top=(0, .10, .10))
            m.sym(1.08, 1.40, .52, 1.27, z - .74, z - .70, "black", .012)
        mirrors(m, 1.76, .72, "pipe", 1.05)
        raised(m, (-1.50, 1.50))
        return m

    # --- TOTOCAT LAND: a tall square 4x4 on the same stilts, four lamps on its roof -----------------------
    def land(name):
        m = B.model(name)
        m.box(-1.02, 1.02, .96, 1.16, -2.20, 2.20, "dark", .02)
        side = lambda n, c: "pipe" if n.y < -.5 else PAINT
        m.box(-1.12, 1.12, 1.12, 1.80, -2.28, .98, side, .04, bevel=.04)                         # body
        m.box(-.84, .84, 1.14, 1.80, .96, 2.26, side, .035, top=(.05, 0, .05), bevel=.05)        # narrow bonnet
        m.sym(.82, 1.18, 1.36, 1.66, .94, 2.24, PAINT, .03, top=(.02, 0, .05), bevel=.04)        # flat wings
        m.cabin(-2.26, .96, -2.20, .66, 1.09, 1.00, 1.78, 2.46, PAINT, [(.04, .40), (.45, .68), (.72, .93)])
        m.box(-1.03, 1.03, 2.45, 2.53, -2.24, .72, "white", .022, top=(.06, .06, .08))           # white roof with a gutter
        for x0, x1, col, cap in ((-1.09, -.87, (255, 255, 255), UNLIT), (-.87, .87, PAINT, GLOSS), (.87, 1.09, (255, 255, 255), UNLIT)):  # lamps shine, doors are painted
            m.panel([(x0, 1.18, -2.295), (x1, 1.18, -2.295), (x1, 1.78, -2.295), (x0, 1.78, -2.295)], T("REAR_LAND", "z", -1.09, 1.09, 1.18, 1.78, col, cap), (0, 0, -1))
        face(m, "FRONT_LAND", .80, 1.24, 1.66, 2.275, .03)
        # spare wheel on the right-hand door
        m.cyl("z", .34, 1.62, -2.42, .40, .10, "tyre", 12, ink=.025)
        m.panel([(.34 + .40 * math.cos(math.pi * k / 6), 1.62 + .40 * math.sin(math.pi * k / 6), -2.525) for k in range(12)], T("WHEEL_TOTOCAT", "z", -.06, .74, 1.22, 2.02, cap=UNLIT), (0, 0, -1))
        # roof bar: four round lamps with yellow covers, as on the pickup
        m.box(-.86, .86, 2.56, 2.62, .30, .38, "pipe", .015)
        for x in (-.63, -.21, .21, .63):
            m.cyl("z", x, 2.76, .34, .155, .07, "lens_yellow", 9, ink=.022, side="black")
        if not far:
            m.tube([(1.14, 1.62, 1.30), (1.16, 1.78, 1.02), (1.06, 2.56, .74), (1.06, 2.66, .84)], .05, "pipe", 5, .012)  # snorkel
            m.sym(1.115, 1.15, 1.30, 1.36, -2.20, .92, "pipe", .008)
        for y in (1.10, .97):
            m.tube([(-1.14, y, -2.24), (-1.08, y, -2.46), (1.08, y, -2.46), (1.14, y, -2.24)], .05, "pipe", 5, .016 if y > 1 else 0)
        m.panel([(-.79, .96, -2.52), (-.41, .96, -2.52), (-.41, 1.12, -2.52), (-.79, 1.12, -2.52)], T("PLATE_ORANGE", "z", -.79, -.41, .96, 1.12, cap=UNLIT), (0, 0, -1))
        m.panel([(-1.10, .88, -2.53), (1.10, .88, -2.53), (1.10, .97, -2.53), (-1.10, .97, -2.53)], T("HAZARD", "z", -1.2, 1.2, .89, 1.07, cap=UNLIT), (0, 0, -1))
        m.tube([(-1.10, 1.12, 2.22), (-1.04, 1.12, 2.46), (1.04, 1.12, 2.46), (1.10, 1.12, 2.22)], .07, "pipe", 5, .014)
        for z in (-1.42, 1.46):
            m.sym(1.0, 1.42, 1.27, 1.36, z - .56, z + .56, "pipe", .018, top=(0, .10, .10))
            m.sym(1.08, 1.40, .52, 1.27, z - .74, z - .70, "black", .012)
        mirrors(m, 1.86, .66, "pipe", 1.08)
        raised(m, (-1.42, 1.46))
        return m

    if not country:
        royal("ROYAL")
        royal("ROYAL_TAXI", True)
        royal("TAXI", True, green=True)
        royal("ITASHA_1", itasha="1")
        royal("ITASHA_2", itasha="2")
        arrow("ARROW", PAINT, "gun_low", "SIDE_ARROW")
        arrow("PATROL", "white", "navy_low", "SIDE_PATROL", True)
        sentinel("SENTINEL")
        pickup("PICKUP")
        land("LAND")

    # ======== trucks, coaches and the special ones =====================================================
    TL = 6.0  # half length of the trucks

    def readable(cell, z0, z1, y0, y1):
        """side picture whose text reads correctly from both sides"""
        return lambda n: T(cell, "x", *((z1, z0) if n.x < 0 else (z0, z1)), y0, y1)

    def sides(m, cell, x, y0, y1, z0, z1, cap=UNLIT):
        for s in (-1, 1):
            m.panel([(s * x, y0, z0), (s * x, y0, z1), (s * x, y1, z1), (s * x, y1, z0)], T(cell, "x", *((z1, z0) if s < 0 else (z0, z1)), y0, y1, cap=cap), (s, 0, 0))

    def cab(m, z0, z1, top, mat, w=1.15, front="FRONT", y0=.50):
        h = top - y0
        m.box(-w, w, y0, top, z0, z1, mat, .045, top=(.08, 0, .24), bevel=.07)
        a, b = y0 + h * .46, y0 + h * .85
        m.panel([(-w + .15, a, z1 - .10), (w - .15, a, z1 - .10), (w - .17, b, z1 - .19), (-w + .17, b, z1 - .19)], T("GLASS_SIDE", "z", 1, -1, a, b, cap=GLOSS), (0, 0, 1))
        m.panel([(-w + .10, y0 + .12, z1 + .01), (w - .10, y0 + .12, z1 + .01), (w - .10, y0 + .48, z1 - .02), (-w + .10, y0 + .48, z1 - .02)],
                T(front, "z", w - .10, -w + .10, y0 + .12, y0 + .48, cap=UNLIT), (0, 0, 1))
        if not far:
            m.box(-w - .02, w + .02, y0 - .12, y0 + .10, z1 - .3, z1 + .08, "grey", .03, bevel=.04)
        for s in (-1, 1):
            p, q = z0 + (z1 - z0) * .15, z1 - .35
            m.panel([(s * (w - .022), a, p), (s * (w - .022), a, q), (s * (w - .055), b, q - .14), (s * (w - .055), b, p)], T("GLASS_SIDE", "x", p, q, a, b, cap=GLOSS), (s, 0, 0))
            m.box(*sorted((s * (w + .03), s * (w + .19))), a, b, z1 - .30, z1 - .22, "black", .015)

    def tail(m, z, x=1.14, y0=.54, y1=.78):
        m.panel([(-x, y0, z), (x, y0, z), (x, y1, z), (-x, y1, z)], T("TAIL_TRUCK", "z", -x, x, y0, y1, cap=UNLIT), (0, 0, -1))

    # --- box trucks: avoid, or ride on the roof (3.2 m) -------------------------------------------------
    def truck(name, k, deko=False):
        m = B.model(name)
        zf = TL - 2.2
        m.box(-.95, .95, .52, .80, -TL + .05, TL - .6, "dark", .02)
        sd, dr, rf = readable("BOX_" + k, -TL, zf, .80, 3.20), T("DOOR_" + k, "z", -1.22, 1.22, .80, 3.20), T("BOXROOF", "y", -1.22, 1.22, -TL, zf)
        m.box(-1.22, 1.22, .80, 3.20, -TL, zf, lambda n, c: sd(n) if abs(n.x) > .7 else dr if n.z < -.7 else rf if n.y > .7 else "grey", .05, bevel=.04)
        m.box(-1.20, 1.20, .52, .80, -TL - .06, -TL + .1, "chrome" if deko else "dark", .025)
        tail(m, -TL - .07)
        if deko:  # neon along the floor, chrome skirts, a lit crown over the cab
            sides(m, "NEON", 1.235, .82, 1.00, -TL + .1, zf - .1)
            m.panel([(-1.18, .34, -TL - .02), (1.18, .34, -TL - .02), (1.18, .50, -TL - .02), (-1.18, .50, -TL - .02)], T("NEON", "z", -1.18, 1.18, .34, .50, cap=UNLIT), (0, 0, -1))
            m.sym(1.04, 1.20, .30, .74, -2.7, 3.0, "chrome", .025, top=(.02, 0, 0), bevel=.05)
            crown = T("NEON", "z", -1.0, 1.0, 2.80, 3.14, cap=UNLIT)
            m.box(-1.0, 1.0, 2.76, 3.16, TL - 1.55, TL - 1.15, lambda n, c: crown if abs(n.z) > .7 else "chrome", .03, top=(.12, 0, 0))
            m.box(-1.22, 1.22, .24, .60, TL - .2, TL + .22, "chrome", .03, top=(.03, 0, .06), bevel=.05)
            m.box(-1.12, 1.12, 2.30, 2.42, TL - .42, TL + .10, "chrome", .02, top=(.02, 0, .10))           # visor
        else:
            if not far:
                m.sym(.92, 1.16, .38, .74, -1.7, .9, "chrome", .02, bevel=.05)                              # tank
            for q in range(0 if far else 5):  # side marker lights
                z = -TL + .7 + q * 1.75
                for s in (-1, 1):
                    m.panel([(s * 1.232, .84, z), (s * 1.232, .84, z + .18), (s * 1.232, .94, z + .18), (s * 1.232, .94, z)], "orange", (s, 0, 0))
        if not far:
            m.sym(.72, 1.18, .12, .50, -TL + .55, -TL + .60, "flap", .015)
        m.panel([(-1.10, 3.02, -TL - .012), (-.94, 3.02, -TL - .012), (-.94, 3.12, -TL - .012), (-1.10, 3.12, -TL - .012)], "red", (0, 0, -1))
        m.panel([(1.10, 3.02, -TL - .012), (.94, 3.02, -TL - .012), (.94, 3.12, -TL - .012), (1.10, 3.12, -TL - .012)], "red", (0, 0, -1))
        cab(m, TL - 2.1, TL, 2.75, PAINT)
        wheels(m, 1.02, (-4.6, -3.5, 4.6), .48, .17, "WHEEL_TRUCK")

    # --- NATSUMI TOUR: 15 m of flat roof ------------------------------------------------------------------
    def coach(name):
        m, L = B.model(name), 7.5
        sd, rf = readable("SIDE_COACH", -L, L, .42, 3.20), T("BOXROOF", "y", -1.22, 1.22, -L, L)
        m.box(-1.22, 1.22, .42, 3.20, -L, L, lambda n, c: sd(n) if abs(n.x) > .7 else rf if n.y > .7 else "black" if n.y < -.5 else "white", .05, top=(.03, .06, .22), bevel=.07)
        face(m, "REAR_COACH", 1.12, .56, 3.08, -L - .012, .055)
        face(m, "FRONT_COACH", 1.12, .52, 3.00, L + .012, .20)
        for z, s in ((-L, -1), (L, 1)):
            m.box(-1.23, 1.23, .34, .56, *sorted((z - s * .2, z + s * .10)), "grey", .03, bevel=.04)
        for s in (-1, 1):  # mirrors hanging in front, like antennae
            m.tube([(s * 1.05, 2.95, L - .25), (s * 1.24, 2.90, L + .28), (s * 1.24, 2.45, L + .30)], .035, "black", 3, 0)
            m.box(*sorted((s * 1.14, s * 1.34)), 2.02, 2.46, L + .22, L + .32, "black", .015)
            m.panel([(s * 1.232, .58, -5.9), (s * 1.232, .58, 5.0), (s * 1.232, .62, 5.0), (s * 1.232, .62, -5.9)], "chrome", (s, 0, 0))
        wheels(m, 1.075, (-4.9, -3.8, 5.1), .47, .17, "WHEEL_TRUCK")

    # --- ANKI tanker: the round roof pushes the car off -------------------------------------------------
    def tanker(name):
        m, n = B.model(name), 10 if far else 14
        z0, z1, r = -5.75, 3.45, 1.20
        ring = [(r * math.sin(2 * math.pi * k / n), 2.0 + r * math.cos(2 * math.pi * k / n)) for k in range(n)]
        ends = [(x * .72, 2.0 + (y - 2.0) * .72) for x, y in ring]
        pts = [(x, y, z) for z, q in ((z0 - .22, ends), (z0, ring), (z1, ring), (z1 + .2, ends)) for x, y in q]
        f = [(a * n + k, a * n + (k + 1) % n, a * n + n + (k + 1) % n, a * n + n + k) for a in range(3) for k in range(n)] + [tuple(range(n)), tuple(range(3 * n, 4 * n))]
        sd = readable("TANK", z0, z1, .80, 3.20)
        m.part(pts, f, lambda q, c: "white" if c.z < z0 or c.z > z1 else sd(q), .05, 0, 34)
        m.box(-.95, .95, .52, .92, -TL + .05, TL - .6, "dark", .02)
        m.box(-1.20, 1.20, .52, .80, -TL - .06, -TL + .12, "dark", .025)
        tail(m, -TL - .07)
        m.panel([(-.34, 1.66, z0 - .235), (.34, 1.66, z0 - .235), (.34, 2.34, z0 - .235), (-.34, 2.34, z0 - .235)], T("KIKEN", "z", -.34, .34, 1.66, 2.34, cap=UNLIT), (0, 0, -1))
        if not far:
            for s in (-1, 1):  # ladder
                m.tube([(.74 + s * .15, .80, z0 - .20), (.74 + s * .15, 2.60, z0 - .20), (.74 + s * .15, 2.95, z0 + .06)], .028, "chrome", 3, 0)
            for k in range(5):
                m.panel([(.60, 1.0 + k * .34, z0 - .235), (.88, 1.0 + k * .34, z0 - .235), (.88, 1.05 + k * .34, z0 - .235), (.60, 1.05 + k * .34, z0 - .235)], "chrome", (0, 0, -1))
            for z in (-3.9, -1.0, 1.9):  # hatches, flush with the top
                m.cyl("y", 0, 3.18, z, .26, .05, "grey", 8, ink=.015)
        m.sym(1.02, 1.18, .40, .84, -2.6, 2.9, "grey", .02, bevel=.04)
        cab(m, TL - 2.1, TL, 2.70, PAINT)
        wheels(m, 1.02, (-4.6, -3.5, 4.6), .48, .17, "WHEEL_TRUCK")

    def small_car(m, y, z, mat):
        """a car carried on a truck: only its silhouette matters"""
        st = [(-1.9, .70, .28, .66, .78), (-1.75, .76, .20, .74, .86), (.8, .76, .20, .72, .82), (1.75, .72, .24, .58, .66)]
        m.loft([(z + a, [(w - .06, y + b), (w, y + (b + c) / 2), (w - .10, y + d)]) for a, w, b, c, d in st], mat, .03)
        m.box(-.64, .64, y + .80, y + 1.22, z - 1.2, z + .75, lambda n, c: mat if n.y > .7 else "night", .02, top=(.12, .30, .55))

    # --- TOTOCAT CARRIER: 7 m of ramp up to a 3 m deck, over the cars it carries --------------------------
    def carrier(name):
        ra, L = B.model(name), 7.0
        z0, z1, H = -TL, -TL + L, 3.0
        pts = [(s * 1.2, y, z) for s in (-1, 1) for y, z in ((0.02, z0), (H - 0.16, z1), (H, z1), (0.14, z0))]
        rt = T("RAMP", "y", -1.2, 1.2, z0, TL - 2.0, cap=UNLIT, col=(236, 228, 236))
        ra.part(pts, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], lambda n, c: rt if n.y > .5 else "grey", .05)
        ra.box(-1.2, 1.2, H - .16, H, z1, TL - 2.0, lambda n, c: rt if n.y > .5 else "grey", .05)
        for s in (-1, 1):  # side rails with lamps: the way up is visible from afar
            ra.tube([(s * 1.24, .22, z0 + .1), (s * 1.24, H + .06, z1), (s * 1.24, H + .06, TL - 2.0)], .055, "yellow", 4, .02)
            for q in range(6):
                f = .06 + q * .175
                y, z = .24 + (H - .14) * f, z0 + L * f
                ra.panel([(s * 1.24 - .055, y, z - .075), (s * 1.24 + .055, y, z - .075), (s * 1.24 + .055, y + .11, z - .075), (s * 1.24 - .055, y + .11, z - .075)], "sodium", (0, 0, -1))
            ra.panel([(s * 1.21, 2.55, 1.0), (s * 1.21, 2.55, 3.95), (s * 1.21, 2.98, 3.95), (s * 1.21, 2.98, 1.0)], T("CARRIER_TAG", "x", *((3.95, 1.0) if s < 0 else (1.0, 3.95)), 2.55, 2.98, cap=UNLIT), (s, 0, 0))
        ra.box(-1.0, 1.0, .52, .82, -2.2, TL - .5, "dark", .02)
        small_car(ra, .66, 1.95, "flap")
        for z in (-.6, 3.85):
            ra.sym(.98, 1.12, .8, H - .15 if z > 1 else .14 + (H - .14) * (z - z0) / L - .2, z - .08, z + .08, "grey", .02)
        cab(ra, TL - 1.9, TL, 2.70, "blue")
        ra.sym(1.02, 1.22, .30, .52, z0 + .30, z0 + .62, "red", .015)
        wheels(ra, 1.02, (-1.6, -.5, 4.7), .48, .17, "WHEEL_TRUCK")

    # --- TANAKA RESCUE: a small flatbed, its bed down as a springboard (1.6 m) ------------------------------
    def rescue(name):
        m = B.model(name)
        z0, z1, H = -3.2, 1.0, 1.60
        pts = [(s * 1.0, y, z) for s in (-1, 1) for y, z in ((0.02, z0), (H - .14, z1), (H, z1), (0.14, z0))]
        rt = T("RAMP", "y", -1.0, 1.0, z0 - 1.5, z1 + 1.5, cap=UNLIT, col=(255, 236, 190))
        m.part(pts, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], lambda n, c: rt if n.y > .5 else "grey", .045)
        for s in (-1, 1):
            m.tube([(s * 1.03, .20, z0 + .1), (s * 1.03, H + .05, z1)], .05, "orange", 4, .02)
            y = lambda z: .14 + (H - .14) * (z - z0) / (z1 - z0) - .10
            m.panel([(s * 1.035, y(-.5) - .34, -.5), (s * 1.035, y(.95) - .34, .95), (s * 1.035, y(.95), .95), (s * 1.035, y(-.5), -.5)], "yellow", (s, 0, 0))
        m.box(-.80, .80, .36, .58, -1.2, 3.0, "dark", .02)
        sides(m, "RESCUE_TAG", .99, .62, .98, 1.15, 2.62)
        cab(m, 1.06, 3.2, 1.56, "yellow", .97, y0=.40)
        m.sym(.30, .62, 1.55, 1.66, 1.75, 1.95, "orange", .015)
        m.sym(.84, 1.02, .30, .46, z0 + .22, z0 + .46, "red", .012)
        wheels(m, .84, (-.55, 2.35), .34, .13, "WHEEL_TRUCK")

    # --- sweet potato van: a wooden stall with red lanterns ------------------------------------------------
    def sweet(name):
        m = B.model(name)
        sd, rr = readable("SIDE_SWEET", -1.72, .62, .42, 1.72), T("REAR_SWEET", "z", -.73, .73, .42, 1.72)
        m.box(-.73, .73, .42, 1.72, -1.72, .62, lambda n, c: sd(n) if abs(n.x) > .7 else rr if n.z < -.7 else "grey", .04, bevel=.02)
        roof = [(-.88, 1.70, -1.86), (.88, 1.70, -1.86), (.88, 1.70, .70), (-.88, 1.70, .70), (0, 2.02, -1.80), (0, 2.02, .64)]
        m.part(roof, [(0, 1, 2, 3), (0, 1, 4), (3, 2, 5), (1, 2, 5, 4), (0, 3, 5, 4)], "flap", .035)
        for x in (-.80, .80):  # paper lanterns
            m.cyl("y", x, 1.50, -1.84, .11, .14, "red", 7, ink=.02, side="red")
        if not far:
            m.tube([(.42, 1.80, .30), (.42, 2.16, .30), (.42, 2.20, .16)], .05, "grey", 5, .012)               # stove pipe
        cab(m, .60, 1.75, 1.62, "white", .72, y0=.36)
        m.box(-.74, .74, .28, .44, -1.80, -1.62, "grey", .02)
        wheels(m, .62, (-1.05, 1.15), .27, .10, "WHEEL_STEEL")

    def crate(name):
        m = B.model(name)
        t = lambda n, c: T("CRATE", "x", -.45, .45, 0, .85) if abs(n.x) > .6 else T("CRATE", "z", -.45, .45, 0, .85) if abs(n.z) > .6 else T("CRATE", "y", -.45, .45, -.45, .45)
        m.box(-.45, .45, 0, .85, -.45, .45, t, .035)

    # --- TANAKA POUET: a pastel egg from the sixties -------------------------------------------------------
    def pouet(name):
        m = B.model(name)
        body(m, [(-1.62, .64, .34, .72, .78), (-1.48, .70, .26, .80, .86), (-.90, .72, .22, .82, .88), (.75, .72, .22, .80, .86),
                 (1.42, .70, .25, .72, .78), (1.60, .62, .32, .64, .69)], "SIDE_POUET", PAINT, PAINT)
        m.cabin(-1.32, .92, -1.00, .32, .63, .53, .85, 1.33, "cream", [(.55, .93), (.10, .50)], rear=(.10, .90, .12, .84), bevel=.06)
        for z, s in ((-1.60, -1), (1.58, 1)):
            m.tube([(-.68, .37, z - s * .1), (-.60, .37, z + s * .12), (.60, .37, z + s * .12), (.68, .37, z - s * .1)], .05, "chrome", 4, .015)
        face(m, "REAR_POUET", .60, .42, .78, -1.655, .0)
        face(m, "FRONT_POUET", .60, .40, .70, 1.625, .0)
        arches(m, (-1.02, 1.02), .27, .30, .34, .668, .756, PAINT)
        wheels(m, .655, (-1.02, 1.02), .27, .09, "WHEEL_STEEL")
        mirrors(m, .90, .78, "chrome", .60)

    if not country:
        for k in "ABC":
            truck("TRUCK_" + k, k)
        truck("DEKO", "D", True)
        truck("CARGO", "E")
        coach("COACH")
        tanker("TANKER")
        carrier("RAMP")
        rescue("RESCUE")
        sweet("SWEET")
        crate("CRATE")
        pouet("POUET")
        sentinel("ESTATE", True)
        arrow("BOSO", PAINT, "gun_low", "SIDE_ARROW", boso=True)
        return

    # --- TANAKA AGRI: a crop sprayer that walks over the rice on tall thin wheels: flatten and pass under --------
    def farm(name):
        m = B.model(name)
        m.box(-1.06, 1.06, 1.22, 1.38, -2.02, 1.50, "dark", .02)                                  # frame: 1.13 m free below, as PICKUP_CLEAR
        m.panel([(-1.10, 1.13, -2.05), (1.10, 1.13, -2.05), (1.10, 1.24, -2.05), (-1.10, 1.24, -2.05)], T("HAZARD", "z", -1.2, 1.2, 1.13, 1.24, cap=UNLIT), (0, 0, -1))
        tank = T("FARM_TAG", "z", -.80, .80, 1.42, 1.98, cap=UNLIT)                               # the tank carries the name
        m.box(-.86, .86, 1.38, 2.04, -1.98, -.80, lambda n, c: tank if n.z < -.7 else "cream", .035, top=(.06, .02, .06), bevel=.08)
        m.cyl("y", .42, 2.08, -1.40, .17, .06, "dark", 8, ink=.012)
        m.panel([(-.78, 2.02, -1.90), (-.36, 2.02, -1.90), (-.36, 2.40, -1.90), (-.78, 2.40, -1.90)], T("SLOW", "z", -.78, -.36, 2.02, 2.40, cap=UNLIT), (0, 0, -1))
        m.sym(.88, 1.05, 1.42, 1.60, -2.04, -1.92, "red", .015)
        m.box(-.46, .46, 1.38, 2.10, .52, 2.12, PAINT, .035, top=(.05, 0, .16), bevel=.07)        # bonnet
        m.panel([(-.36, 1.46, 2.13), (.36, 1.46, 2.13), (.36, 1.94, 2.01), (-.36, 1.94, 2.01)], "black", (0, 0, 1))
        for x in (-.24, .24):
            m.cyl("z", x, 1.80, 2.09, .10, .05, "lamp", 7, ink=.014)
        m.sym(.60, 1.06, 1.38, 1.52, -.72, .62, PAINT, .02, bevel=.03)                            # steps beside the seat
        # the driver: blue overall, towel, straw hat
        m.box(-.25, .25, 1.40, 2.16, -.56, -.20, "blue", .025, top=(.05, .04, .04), bevel=.05)
        m.ball(0, 2.32, -.38, .17, 1.0, "tan", 1, .02)
        m.cyl("y", 0, 2.42, -.38, .34, .025, "straw", 9, ink=.016)
        m.cyl("y", 0, 2.51, -.38, .19, .07, "straw", 8, ink=.012, r2=.14)
        for s in (-1, 1):  # canopy on four posts
            m.tube([(s * .72, 1.50, -.74), (s * .72, 2.78, -.74)], .035, "pipe", 4, .010)
            m.tube([(s * .72, 1.50, .52), (s * .72, 2.78, .44)], .035, "pipe", 4, .010)
        m.box(-.88, .88, 2.76, 2.90, -1.02, .66, lambda n, c: "white" if n.y > .7 else PAINT, .035, top=(.06, .06, .06), bevel=.03)
        m.cyl("y", .62, 2.98, -.80, .09, .08, "orange", 7, ink=.014)                              # beacon
        # booms folded along both sides, rising to the front
        for s in (-1, 1):
            lo, hi = lambda t: (s * 1.14, 1.50 + 1.02 * t, -2.06 + 4.1 * t), lambda t: (s * 1.14, 1.74 + .96 * t, -2.06 + 4.1 * t)
            m.tube([lo(0), lo(1)], .035, "yellow", 4, .014)
            m.tube([hi(0), hi(1)], .035, "yellow", 4, .014)
            if not far:
                for k in range(8):
                    m.tube([lo(k / 8), hi((k + .5) / 8), lo((k + 1) / 8)], .018, "yellow", 3, 0)
        if not far:
            m.tube([(.30, 2.02, 1.20), (.30, 2.50, 1.20), (.30, 2.58, 1.10)], .045, "pipe", 5, .010)
        for z in (-1.32, 1.36):  # one leg above each wheel
            m.sym(1.06, 1.16, .74, 1.46, z - .13, z + .13, PAINT, .018, top=(0, .03, .03))
            m.sym(1.02, 1.36, 1.68, 1.74, z - .44, z + .44, PAINT, .018, top=(0, .10, .10))       # mudguards
        wheels(m, 1.27, (-1.32, 1.36), .80, .11, "WHEEL_FARM", 14)
        n = 6 if far else 14
        for z in (-1.32, 1.36):  # seen from under the frame as well
            for s in (-1, 1):
                ring = [(s * 1.16, .80 + .80 * math.sin(2 * math.pi * (k + .5) / n), z + .80 * math.cos(2 * math.pi * (k + .5) / n)) for k in range(n)]
                m.panel(ring, T("WHEEL_FARM", "x", z - .80, z + .80, 0, 1.60), (-s, 0, 0))

    # --- NATSUMI timber truck: nine cedar trunks, flat enough on top to drive on (3.2 m) -------------------------
    bark = lambda n, z0, z1, y, r: T("BARK", "x", z0, z1, y - r, y + r) if abs(n.x) > .6 else T("BARK", "y", -1.25, 1.25, z0, z1)

    def timber(name):
        m, dice = B.model(name), B.random.Random(5)
        z1 = TL - 2.45
        m.box(-.95, .95, .52, .92, -TL + .05, TL - .6, "dark", .02)
        m.box(-1.20, 1.20, .52, .80, -TL - .06, -TL + .12, "dark", .025)
        tail(m, -TL - .07)
        for row in range(3):
            for col in (-1, 0, 1):
                r, back = .40 - .02 * ((row + col) % 2), dice.uniform(0, .5)
                x, y, z0 = col * .80, 1.32 + row * .74, -TL + .06 + back
                y = 3.20 - r if row == 2 else y
                m.cyl("z", x, y, (z0 + z1) / 2, r, (z1 - z0) / 2, T("LOG_END", "z", x - r, x + r, y - r, y + r, (226, 212, 206), UNLIT), 6 if far else 8, ink=.02 if far else .03,
                      side=lambda n, c, y=y, r=r, z0=z0: bark(n, z0, z1, y, r))
        for z in (-4.7, -1.2, 2.3):  # stakes, and a strap over the load
            m.sym(1.20, 1.28, .80, 2.98, z - .06, z + .06, "yellow", .018)
        for z in (-2.9, .6):
            m.box(-1.0, 1.0, 3.18, 3.215, z - .07, z + .07, "orange", 0)
        m.panel([(-.62, .60, -TL - .075), (.62, .60, -TL - .075), (.62, .76, -TL - .075), (-.62, .76, -TL - .075)], T("LOGS_TAG", "z", -.62, .62, .60, .76, cap=UNLIT), (0, 0, -1))
        m.box(-1.16, 1.16, .92, 3.12, z1 + .06, z1 + .16, "grey", .025)                            # headboard
        m.sym(1.02, 1.18, .40, .84, -2.6, 2.9, "grey", .02, bevel=.04)
        cab(m, TL - 2.1, TL, 2.75, PAINT)
        wheels(m, 1.02, (-4.6, -3.5, 4.6), .48, .17, "WHEEL_TRUCK")

    # a trunk across the whole road, its middle at the origin: view.c lays it on the two walls and stretches it to their distance
    def log(name):
        m, L, r = B.model(name), 7.5, .32
        n, parts = (6, 1) if far else (9, 6)
        ring = [(r * math.cos(2 * math.pi * (k + .5) / n), r * math.sin(2 * math.pi * (k + .5) / n)) for k in range(n)]
        zs = [-L + 2 * L * k / parts for k in range(parts + 1)]
        pts = [(x, y, z) for x in zs for z, y in ring]
        f = [(a * n + k, a * n + (k + 1) % n, a * n + n + (k + 1) % n, a * n + n + k) for a in range(parts) for k in range(n)] + [tuple(range(n)), tuple(range(parts * n, parts * n + n))]
        step = 2 * L / parts

        def skin(q, c):
            if abs(q.x) > .8:
                return T("LOG_END", "x", -r, r, -r, r)
            x0 = -L + step * math.floor((c.x + L) / step)
            return T("BARK", "z", x0, x0 + step, -r, r) if abs(q.z) > .6 else T("BARK", "y", x0, x0 + step, -r, r)
        m.part(pts, f, skin, .035, 0, 60)
        if not far:
            for x, a in ((-5.2, .7), (-1.9, 2.4), (2.6, 1.2), (5.6, 3.9)):  # stumps of branches
                m.tube([(x, 0, 0), (x + .10, .46 * math.sin(a), .46 * math.cos(a))], [.09, .06], "tan", 5, .014)

    farm("FARM")
    timber("LOGS")
    log("LOG")
