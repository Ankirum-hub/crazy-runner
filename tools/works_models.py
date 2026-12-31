"""Road works: the closed lanes, the trench, the concrete pipe, the sign and the dummy guard.

build_models.py calls build(tools, far) twice, for the near and the far versions, like traffic_models.py. The pictures are in
paint_works.py, on the "cars" page: the atlas is full. Sizes the game counts on: obstacle_shape and PICKUP_CLEAR in src/core."""
import math


def build(B, far):
    T, C, MATTE, GLOSS, UNLIT = B.T, B.C, B.MATTE, B.GLOSS, B.UNLIT
    C.update(sign_yellow=((255, 204, 40), UNLIT), black_flat=((22, 20, 34), UNLIT), board=((20, 18, 30), UNLIT), pit=((10, 9, 20), UNLIT),
             soil=((92, 70, 72), MATTE), soil_lit=((134, 100, 88), MATTE), cone=((236, 74, 44), GLOSS), digger=((240, 166, 36), GLOSS), genset=((70, 118, 150), GLOSS),
             balloon=((255, 246, 214), UNLIT), hume=((176, 174, 188), MATTE), hume_in=((104, 102, 124), MATTE), hume_rim=((198, 196, 206), MATTE),
             guard=((44, 60, 116), MATTE), skin=((240, 200, 170), MATTE))
    C.update(rubber=((40, 38, 54), MATTE), pipe=((40, 40, 52), GLOSS), lens_yellow=((255, 208, 56), UNLIT))

    def new(name):
        m = B.model(name)
        m.art = None  # not a car to paint: no livery
        return m

    # --- road works: they stand still, see spawn_works in game.c. Night signs of a Japanese site: yellow and black, amber lamps ---
    def stripes(m, x, y0, y1, z, ink=.02):
        """striped board across the lane, seen from behind"""
        m.box(-x, x, y0, y1, z - .03, z + .03, lambda n, c: T("HAZARD", "z", -x, x, y0, y1, cap=UNLIT) if n.z < -.5 else "yellow", ink)

    def diamond(m, x, y, z, r, up):
        """yellow warning sign: an arrow over a bar (jump) or under it (stay low)"""
        for q, d, col in ((r, 0, "black"), (r * .90, .012, "sign_yellow")):
            m.panel([(x - q, y, z - d), (x, y - q, z - d), (x + q, y, z - d), (x, y + q, z - d)], col, (0, 0, -1))
        s, z = 1 if up else -1, z - .024
        pic = lambda pts: m.panel([(x + a * r, y + s * b * r, z) for a, b in pts], "black_flat", (0, 0, -1))
        pic([(-.34, .10), (.34, .10), (0, .56)])
        pic([(-.12, -.22), (.12, -.22), (.12, .10), (-.12, .10)])
        pic([(-.42, -.44), (.42, -.44), (.42, -.30), (-.42, -.30)])

    def cone(m, x, z):
        m.box(x - .19, x + .19, 0, .05, z - .19, z + .19, "black", 0)
        m.cyl("y", x, .36, z, .14, .32, lambda n, c: "cone", 6, .018, r2=.04)
        m.cyl("y", x, .40, z, .112, .07, "white", 6, 0, r2=.092)

    def works_front(m, z):
        """what tells "closed" from afar: a barrier and, above it, the black board where view.c lights an arrow"""
        for y0, y1 in ((.34, .56), (.72, .94)):
            stripes(m, 1.55, y0, y1, z)
        for x in (-1.25, 1.25):
            m.tube([(x, 0, z - .28), (x, 1.0, z + .04), (x, 0, z + .36)], .035, "pipe", 4, 0)
        m.box(-1.12, 1.12, 1.10, 1.94, z + .06, z + .16, lambda n, c: "board" if n.z < -.5 else "dark", .035)
        for x in (-.8, .8):
            m.tube([(x, 0, z + .20), (x, 1.8, z + .20)], .045, "pipe", 4, 0)

    def works_dig(name):
        """closed lane, a small digger at work behind the board"""
        m = new(name)
        works_front(m, -2.9)
        for s in (-1, 1):  # tracks
            m.box(*sorted((s * .62, s * 1.06)), .02, .56, -.95, 1.75, "rubber", .03, top=(0, .16, .16))
        m.box(-.60, .60, .30, .60, -.6, 1.4, "dark", 0)
        m.box(-1.15, 1.15, .62, 1.75, -.95, 1.10, "digger", .035, top=(.04, .06, .04), bevel=.06)
        stripes(m, 1.10, 1.45, 1.66, -.94, 0)
        m.box(-1.10, -.12, 1.70, 2.85, -.55, .95, lambda n, c: T("GLASS_REAR", "z", -1.10, -.12, 1.70, 2.85, cap=GLOSS) if n.z < -.5 else "digger", .035, top=(.08, .08, .12), bevel=.05)
        m.box(-1.16, -.06, 2.82, 2.94, -.62, .98, "digger", .03)
        m.tube([(.52, 1.60, .8), (.52, 3.30, 1.15), (.52, 4.05, .30)], [.22, .26, .19], "digger", 5, .035)    # boom, folded back over the machine
        m.tube([(.52, 4.10, .25), (.52, 3.05, -.75)], [.18, .15], "digger", 4, .03)
        m.box(.10, .94, 2.42, 3.05, -1.15, -.55, "grey", .03, top=(.04, .20, 0))                               # bucket
        if not far:
            m.tube([(.52, 2.1, .95), (.52, 3.5, .65)], .06, "chrome", 4, 0)
            cone(m, -1.30, -3.35); cone(m, 1.30, -3.35)

    def works_lamp(name):
        """closed lane: generator, stacked kerbs and a balloon lamp"""
        m = new(name)
        works_front(m, -2.9)
        m.box(-.95, .25, .22, 1.34, -1.6, .5, "genset", .035, top=(.03, .03, .03), bevel=.04)
        m.box(-.80, .10, .02, .24, -1.4, .3, "dark", 0)
        for k in range(3):
            m.box(-1.05, 1.05, .04 + k * .30, .32 + k * .30, 1.0 + k * .12, 2.7 - k * .12, "concrete", .025)
        m.tube([(.72, 0, -.9), (.72, 3.35, -.9)], .05, "pipe", 4, .02)
        for a in ((-.45, -.45), (.45, -.45), (0, .55)):
            m.tube([(.72, .9, -.9), (.72 + a[0], 0, -.9 + a[1])], .03, "pipe", 3, 0)
        m.ball(.72, 3.62, -.9, .46, .78, "balloon", 1 if far else 2, .035)
        if not far:
            cone(m, -1.30, -3.35); cone(m, 1.30, -3.35)

    def works_ditch(name):
        """a trench behind low barriers: jump over it"""
        m = new(name)
        m.panel([(-1.50, .015, -2.0), (1.50, .015, -2.0), (1.50, .015, 2.0), (-1.50, .015, 2.0)], "soil", (0, 1, 0))
        m.panel([(-1.22, .03, -1.65), (1.22, .03, -1.65), (1.22, .03, 1.7), (-1.22, .03, 1.7)], "pit", (0, 1, 0))
        m.panel([(-1.22, .035, 1.25), (1.22, .035, 1.25), (1.22, .035, 1.7), (-1.22, .035, 1.7)], "soil_lit", (0, 1, 0))
        for z in (-2.25, 2.2):
            stripes(m, 1.55, .40, .66, z)
            for x in (-1.2, 1.2):
                m.tube([(x, 0, z - .26), (x, .78, z), (x, 0, z + .26)], .035, "pipe", 4, 0)
        for x in (-1.2, 0, 1.2):
            m.box(x - .06, x + .06, .66, .80, -2.31, -2.19, "lens_yellow", .015)
        if not far:
            m.ball(-1.32, .05, .9, .42, .55, "soil_lit", 1, .025, .2); m.ball(1.30, .05, -.2, .38, .55, "soil_lit", 1, .025, .2)
        for s in (-1, 1):
            m.tube([(s * 1.62, 0, -2.2), (s * 1.62, 1.20, -2.2)], .03, "pipe", 3, 0)
            diamond(m, s * 1.62, 1.62, -2.24, .50, True)

    def works_pipe(name):
        """a concrete pipe on trestles: its strip hangs at 1.13 m, as PICKUP_CLEAR in game.h"""
        m, r, y, n = new(name), .70, 1.98, 10 if far else 16
        m.cyl("x", 0, y, 0, r, 1.42, "hume_in", n, .045, side="hume")
        for x, w in ((-1.46, .14), (1.50, .10)):  # collars
            m.cyl("x", x, y, 0, r + .07, w, "hume_in", n, .03, side="hume_rim")
        for s in (-1, 1):  # hollow ends
            ring = [(math.cos(2 * math.pi * k / n), math.sin(2 * math.pi * k / n)) for k in range(n)]
            m.panel([(s * 1.605, y + .56 * b, .56 * a) for a, b in ring], "pit", (s, 0, 0))
        for s in (-1, 1):
            for z in (-.72, .72):
                m.tube([(s * 1.42, 0, z * 1.25), (s * 1.42, 1.36, z * .78)], .07, "yellow", 4, .025)
            m.box(*sorted((s * 1.34, s * 1.50)), 1.22, 1.36, -.72, .72, "yellow", .02)
        stripes(m, 1.58, 1.13, 1.33, -.80, .025)
        m.panel([(-.34, 1.50, -.86), (.34, 1.50, -.86), (.34, 2.18, -.86), (-.34, 2.18, -.86)], T("WORKS_LOW", "z", -.34, .34, 1.50, 2.18, cap=UNLIT), (0, 0, -1))
        for s in (-1, 1):
            diamond(m, s * .92, 1.84, -.86, .38, False)

    def works_sign(name):
        """on the shoulder, well before the site"""
        m = new(name)
        for x in (-.42, .42):
            m.tube([(x, 0, .05), (x, 2.3, .05)], .035, "pipe", 4, 0)
        m.box(-.62, .62, 1.0, 2.24, -.04, .04, lambda n, c: T("WORKS_SIGN", "z", -.62, .62, 1.0, 2.24, cap=UNLIT) if n.z < -.5 else "dark", .035)

    def works_man(name, arm=False):
        """a dummy in a guard's uniform that waves a red lamp day and night; the arm turns round its shoulder"""
        m = new(name)
        if arm:
            m.box(-.07, .07, -.42, .05, -.07, .07, "guard", .02)
            m.box(-.05, .05, -.95, -.42, -.05, .05, "red", .02)
            return
        m.box(-.30, .30, 0, .12, -.24, .24, "yellow", .02)
        m.box(-.19, .19, .12, .82, -.12, .12, "guard", .025)
        m.box(-.25, .25, .80, 1.42, -.15, .15, "guard", .03, top=(.03, .02, .02))
        for s in (-1, 1):  # reflecting straps
            m.panel([(s * .06, .84, -.157), (s * .16, .84, -.157), (s * .19, 1.40, -.137), (s * .09, 1.40, -.137)], "lens_yellow", (0, 0, -1))
        m.box(-.32, -.22, .85, 1.38, -.07, .07, "guard", .02)
        m.box(-.12, .12, 1.45, 1.70, -.12, .12, "skin", .02, bevel=.03)
        m.cyl("y", 0, 1.76, 0, .175, .08, "white", 8, .02, r2=.12)

    works_dig("WORKS_DIG")
    works_lamp("WORKS_LAMP")
    works_ditch("WORKS_DITCH")
    works_pipe("WORKS_PIPE")
    if not far:
        works_sign("WORKS_SIGN")
        works_man("WORKS_MAN")
        works_man("WORKS_ARM", True)
