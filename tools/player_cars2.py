# The second set of cars the player can buy (texture "cars2", pictures in paint_cars2.py). Run by build_models.py after
# player_cars.py, whose helpers it uses. Same rules: y = 0 is the road, wheels are placed by CAR_LOOK (view.c).
import paint_cars2  # adds its sizes to SIDE, REAR, NOSE and CHIN

C.update(mesh=((22, 22, 34), UNLIT), glow=((255, 246, 214), UNLIT), leather=((112, 66, 48), MATTE), brass=((226, 178, 84), METAL), lens=((222, 232, 246), UNLIT),
         rubber=((40, 38, 52), MATTE), tail=((236, 36, 46), UNLIT), seam=((70, 66, 96), UNLIT), alloy=((176, 180, 196), METAL))


class Hull:
    """The body between the bumpers. st: (z, half width, sill y, shoulder y, wing y[, x, y of the edge of the bonnet]).
    Without the last two the top is flat; with them the wings stand higher (or lower) than the middle."""
    def __init__(self, m, key, st, bonnet, bevel=.03, mat=PAINT):
        self.m, self.st = m, [s if len(s) == 7 else s + (s[1] * .5, s[4] + .012) for s in st]
        self.side = side_t(key)

        def pick(n, c):
            if abs(n.x) > .55:
                return self.side
            if n.y > .75 and bonnet and bonnet[0] < c.z < bonnet[1]:
                return T("BONNET", "y", -.8, .8, *bonnet, PAINT, GLOSS)
            return "black" if n.y < -.5 else mat
        m.loft([(z, [(w - .09, yb), (w - .008, yb + .09), (w + .010, yb + (ys - yb) * .58), (w - .028, ys), (w - .115, yd), (xi, yi)]) for z, w, yb, ys, yd, xi, yi in self.st], pick, .035, bevel)

    def y(self, x, z):
        """height of the top of the body"""
        st, x = self.st, abs(x)
        z = min(max(z, st[0][0]), st[-1][0])
        for a, b in zip(st, st[1:]):
            if a[0] <= z <= b[0]:
                t = (z - a[0]) / (b[0] - a[0])
                w, ys, yd, xi, yi = (a[k] + (b[k] - a[k]) * t for k in (1, 3, 4, 5, 6))
                if x <= xi:
                    return yi
                if x <= w - .115:
                    return yi + (yd - yi) * (x - xi) / (w - .115 - xi)
                return yd + (ys - yd) * min(1, (x - w + .115) / .087)

    def decal(self, pts, mat, lift=.014, both=True):
        """a flat piece laid on the top; pts: (x, z)"""
        for s in (-1, 1) if both else (1,):
            self.m.panel([(s * x, self.y(x, z) + lift, z) for x, z in pts], mat, (0, 1, 0))


def cab(m, line, xb, k, yb, mat=PAINT, rear=(0,), wins=(), frame="trim", bevel=.045, glass="GLASS_REAR", inset=(.10, .08), front=(.07, .08), roof=True):
    """Greenhouse from its side view. line: (z, y) from the boot to the foot of the windscreen; the sides lean in by k for
    each metre above yb, so that every window (list of (z, y)) lies flat on them. rear: segments of line that are glass"""
    X = lambda y: xb - k * (y - yb)
    top = max(y for _, y in line)
    zs = [z for z, y in line if y > top - .05]
    rt = T("ROOF", "y", -X(top), X(top), min(zs), max(zs), mat if mat == PAINT else C[mat][0], GLOSS)
    m.loft([(z, [(X(min(yb, y) - .05), min(yb, y) - .05), (X(y), y)]) for z, y in line], lambda n, c: rt if roof and n.y > .93 and c.y > top - .08 else mat, .03, bevel)

    def pane(j, box, t):
        (z0, y0), (z1, y1) = line[j], line[j + 1]
        n = Vector((0, z1 - z0, -(y1 - y0))).normalized()
        f = lambda u, v: tuple(Vector(((2 * u - 1) * X(y0 + (y1 - y0) * v), y0 + (y1 - y0) * v, z0 + (z1 - z0) * v)) + n * .013)
        u, v = box
        m.panel([f(u, v), f(1 - u, v), f(1 - u, 1 - v), f(u, 1 - v)], t, n)
    for j in rear:
        ys = sorted((line[j][1], line[j + 1][1]))
        pane(j, inset, T(glass, "z", -xb, xb, *ys, cap=GLOSS))
    j = len(line) - 2
    pane(j, front, T("GLASS_SIDE", "z", xb, -xb, line[-1][1], line[j][1], cap=GLOSS))
    for w in wins:
        cz, cy = sum(z for z, _ in w) / len(w), sum(y for _, y in w) / len(w)
        big = [(z + (z - cz) / math.hypot(z - cz, y - cy) * .034, y + (y - cy) / math.hypot(z - cz, y - cy) * .024) for z, y in w]
        z0, z1, y0, y1 = min(z for z, _ in w), max(z for z, _ in w), min(y for _, y in w), max(y for _, y in w)
        for s in (-1, 1):
            m.panel([(s * (X(y) + .007), y, z) for z, y in big], frame, (s, k, 0))
            m.panel([(s * (X(y) + .013), y, z) for z, y in w], T("GLASS_SIDE", "x", z0 - .2, z1 + .2, y0, y1, cap=GLOSS), (s, k, 0))
    return X


def slab(m, pts, xo, xi, mat, ink=.022, bevel=.012, both=True):
    """a plate standing along the car; pts: (z, y); xo, xi: outer and inner x, or functions of y"""
    o, i = (q if callable(q) else (lambda y, q=q: q) for q in (xo, xi))
    n = len(pts)
    f = [tuple(range(n)), tuple(range(n, 2 * n))] + [(k, (k + 1) % n, n + (k + 1) % n, n + k) for k in range(n)]
    for s in (-1, 1) if both else (1,):
        m.part([(s * o(y), y, z) for z, y in pts] + [(s * i(y), y, z) for z, y in pts], f, mat, ink, bevel)


def bumper(m, secs, mat=PAINT, ink=.03, bevel=.025):
    """secs: (z, half width, bottom y, top y)"""
    m.loft([(z, [(w - .05, a), (w, a + (b - a) * .25), (w, a + (b - a) * .72), (w - .05, b)]) for z, w, a, b in secs], mat, ink, bevel)


def lamp(m, x, y, z, r, half, rim="chrome", cell="LAMP_ROUND"):
    """round headlamp looking forward"""
    for s in (-1, 1):
        t = T(cell, "z", s * x + r, s * x - r, y - r, y + r, cap=UNLIT)
        m.cyl("z", s * x, y, z, r * 1.14, half, rim, 12, ink=.016)
        m.panel([(s * x + r * math.cos(q * math.pi / 6), y + r * math.sin(q * math.pi / 6), z + half + .006) for q in range(12)], t, (0, 0, 1))


def raised(m, x0, x1, z0, z1, y0, y1, trim="trim"):
    """pop-up lamps, up"""
    a = T("LAMP_BOX", "z", x1 - .02, x0 + .02, y1 - (y1 - y0) * .62, y1 - .02, cap=UNLIT)
    for s in (-1, 1):
        m.box(*sorted((s * x0, s * x1)), y0, y1, z0, z1, lambda n, c: PAINT if n.y > .4 or abs(n.x) > .6 else trim, .022, top=(.012, .16, 0), bevel=.015)
        b = T("LAMP_BOX", "z", *((s * (x1 - .02), s * (x0 + .02)) if s > 0 else (s * (x0 + .02), s * (x1 - .02))), y1 - (y1 - y0) * .62, y1 - .02, cap=UNLIT)
        m.panel([(s * x, y, z1 + .008) for x, y in ((x0 + .025, y1 - (y1 - y0) * .60), (x1 - .025, y1 - (y1 - y0) * .60), (x1 - .03, y1 - .025), (x0 + .03, y1 - .025))], b, (0, 0, 1))


def popped(m, hull, x0, x1, z0, z1, up=.225, kind="box"):
    """pop-up lamps, up, on this body. kind: "box" one lamp, "pair" two side by side"""
    y = hull.y((x0 + x1) / 2, z1)
    a, b = y - .06, y + up
    f0, f1, xm = b - (b - a) * .66, b - .025, (x0 + x1) / 2
    for s in (-1, 1):
        m.box(*sorted((s * x0, s * x1)), a, b, z0, z1, lambda n, c: PAINT if n.y > .4 or abs(n.x) > .6 else "trim", .022, top=(.012, .14, 0), bevel=.015)
        for p, q in {"box": [(x0 + .025, x1 - .025)], "pair": [(x0 + .022, xm - .007), (xm + .007, x1 - .022)]}[kind]:
            u, v = sorted((s * p, s * q))
            pts, t = [(u, f0), (v, f0), (v, f1), (u, f1)], T("LAMP_BOX", "z", u, v, f0, f1, cap=UNLIT)
            m.panel([(x, y, z1 + .010) for x, y in pts], t, (0, 0, 1))


def pipes(m, xs, y, z, r=.045, half=.08, side="chrome"):
    for x in xs:
        m.cyl("z", x, y, z, r, half, "black", 10, ink=.012, side=side)


def wing_mirrors(m, hull, x, z, mat="chrome"):
    """Japanese mirrors far out on the front wings"""
    for s in (-1, 1):
        y = hull.y(x, z)
        m.tube([(s * x, y - .02, z), (s * (x + .03), y + .09, z - .02)], .014, "chrome", 5, .008)
        m.cyl("z", s * (x + .035), y + .12, z, .058, .035, mat, 10, ink=.014)
        m.panel([(s * (x + .035) + .046 * math.cos(q * math.pi / 4), y + .12 + .046 * math.sin(q * math.pi / 4), z - .041) for q in range(8)], "cyan", (0, 0, -1))


# --- ANKI Horizon 34: square shoulders, wing on two feet with its ends curled up -------------------
m = model("CAR_H34")
s34 = body(m, "H34", [(-2.26, .79, .38, .86, .925), (-2.12, .86, .28, .93, .985), (-1.33, .885, .23, .945, 1.0), (-.30, .855, .22, .905, .955), (.95, .865, .22, .86, .915),
                      (1.60, .87, .24, .795, .855), (2.05, .83, .28, .71, .77), (2.20, .77, .34, .67, .72)], (1.0, 2.1), bevel=.025)
m.cabin(-1.76, 1.02, -.90, .06, .755, .57, .94, 1.36, PAINT, [(.44, .93), (.235, .415)], rear=(.06, .94, .08, .90), bevel=.045)
bumper(m, [(-2.42, .81, .24, .57), (-2.24, .885, .22, .60), (-1.80, .89, .22, .56)])
m.box(-.70, .70, .15, .27, -2.36, -2.0, "trim", .015, bevel=.02)
bumper(m, [(1.76, .885, .22, .58), (2.18, .85, .20, .58), (2.40, .76, .20, .56)])
m.box(-.76, .76, .12, .20, 2.0, 2.42, "trim", .02, top=(.01, 0, .03), bevel=.015)
m.sym(.78, .895, .15, .30, -.88, .90, PAINT, .02, top=(.03, 0, 0), bevel=.03)
for z in (-1.33, 1.33):
    m.arch(z, .335, .37, .465, .81, .925, s34)
face(m, "REAR", "H34", -2.278); face(m, "NOSE", "H34", 2.215, -.02); face(m, "CHIN", "H34", 2.418, w=(.755, .20, .56))
plate(m, "H34", 0, .43, -2.434); mirrors(m, .755, .93, .66, PAINT)
m.wing = True
m.box(-.76, .76, 1.265, 1.30, -2.36, -2.06, "trim", .026, top=(0, .03, .02), bevel=.012)
for s in (-1, 1):
    m.box(*sorted((s * .76, s * .81)), 1.21, 1.40, -2.38, -2.02, PAINT, .022, top=(.01, .05, .08), bevel=.015)
slab(m, [(-2.20, .96), (-1.92, .97), (-2.08, 1.27), (-2.30, 1.27)], .46, .40, PAINT)
m.wing = False
pipes(m, (-.50,), .22, -2.44, .085, .09)
wheel_model("H34", .335, .13)


# --- BORSCHT: the rear-engined shape, twice ------------------------------------------------------
def rear_engined(m, key, hips, arch):
    h = Hull(m, key, [(-2.02, .72, .40, .68, .75), (-1.82, .82, .30, .78, .85), (-1.42, hips - .02, .26, .82, .91), (-1.10, hips, .24, .84, .93), (-.62, hips - .035, .22, .85, .925), (-.30, .81, .21, .84, .90),
                      (.62, .80, .21, .81, .875, .50, .86), (1.13, .835, .22, .78, .865, .50, .79), (1.62, .80, .27, .69, .81, .46, .68), (1.84, .755, .32, .58, .70, .44, .60), (1.94, .69, .38, .47, .51, .42, .49)], (.80, 1.85), .035)
    X = cab(m, [(-1.92, .84), (-1.45, 1.05), (-.72, 1.275), (-.22, 1.325), (.10, 1.315), (.80, .87)], .69, .36, .86, rear=(1,), inset=(.13, .06), frame=paint_cars2.FRAME[key],
            wins=[[(-.42, .905), (.60, .895), (.09, 1.25), (-.05, 1.27), (-.42, 1.262)], [(-.50, .91), (-1.20, .935), (-1.10, 1.02), (-.80, 1.17), (-.50, 1.245)]])
    for z, w in ((-1.13, hips), (1.13, .835)):
        m.arch(z, .32, .345, arch, w - .07, w + .022, h.side)
    lamp(m, .615, .70, 1.80, .108, .09, PAINT)
    return h, X


m = model("CAR_RAVEN")
h, X = rear_engined(m, "RAVEN", .925, .42)
bumper(m, [(-2.16, .72, .30, .56), (-2.0, .84, .27, .57), (-1.62, .885, .25, .55)])
bumper(m, [(1.58, .83, .22, .53), (1.92, .76, .19, .53), (2.10, .60, .18, .51)])
face(m, "REAR", "RAVEN", -2.045); face(m, "CHIN", "RAVEN", 2.115)
for s in (-1, 1):
    m.panel([(s * .555, .455, 2.115), (s * .565, .50, 2.112), (s * .72, .50, 1.965), (s * .72, .455, 1.965)], "orange", (s, 0, 1))
m.box(-.62, .62, .40, .46, -2.185, -2.10, "trim", .012); plate(m, "RAVEN", 0, .43, -2.192)
m.wing = True
m.loft([(-2.26, [(.66, 1.045), (.68, 1.10)]), (-2.0, [(.68, .985), (.68, 1.06)]), (-1.62, [(.62, .93), (.62, 1.045)]), (-1.36, [(.52, .93), (.52, 1.07)])], "rubber", .028, .02)        # whale tail
m.panel([(-.44, 1.062, -1.98), (.44, 1.062, -1.98), (.44, 1.052, -1.60), (-.44, 1.052, -1.60)], T("SLATS", "y", -.44, .44, -1.98, -1.60, cap=UNLIT), (0, 1, 0))
m.wing = False
mirrors(m, .73, .92, .52, PAINT, .15, .11)
pipes(m, (-.50, -.38), .25, -2.16, .045)
wheel_model("RAVEN", .32, .125)

m = model("CAR_B119")
h, X = rear_engined(m, "B119", .885, .41)
bumper(m, [(-2.16, .72, .26, .60), (-1.98, .83, .24, .62), (-1.60, .86, .24, .58)], bevel=.04)
bumper(m, [(1.58, .83, .22, .55), (1.94, .75, .19, .55), (2.12, .58, .18, .53)], bevel=.04)
face(m, "REAR", "B119", -2.045); face(m, "CHIN", "B119", 2.135)
for s in (-1, 1):
    m.panel([(s * .575, .40, 2.13), (s * .578, .485, 2.128), (s * .74, .485, 1.965), (s * .74, .40, 1.965)], "orange", (s, 0, 1))
plate(m, "B119", 0, .43, -2.178)
m.wing = True
slab(m, [(-1.42, 1.02), (-1.95, .86), (-2.02, .95), (-2.12, 1.16), (-1.88, 1.16), (-1.66, 1.02)], .66, .60, PAINT)                                    # wing with its two end plates
m.box(-.62, .62, 1.10, 1.135, -2.12, -1.84, PAINT, .022, top=(0, .02, .03), bevel=.01)
m.wing = False
for s in (-1, 1):
    m.box(*sorted((s * .72, s * .90)), .93, 1.05, .50, .64, PAINT, .018, top=(.03, .02, .03), bevel=.035)
    m.box(*sorted((s * .75, s * .885)), .945, 1.035, .487, .50, "cyan", 0)
pipes(m, (.52,), .24, -2.14, .055)
wheel_model("B119", .32, .12)

# --- ANKI Prettylady 30: endless bonnet, lamps sunk in the wings ------------------------------------
m = model("CAR_LADY")
h = Hull(m, "LADY", [(-2.00, .70, .44, .74, .80), (-1.86, .775, .32, .81, .87), (-1.17, .805, .24, .84, .91), (-.40, .79, .21, .83, .885), (.58, .79, .21, .81, .855, .40, .895), (1.15, .80, .22, .785, .835, .36, .875),
                     (1.62, .775, .27, .73, .785, .30, .815), (1.90, .73, .34, .67, .73, .26, .75), (2.02, .67, .42, .60, .66, .24, .68)], (.62, 1.92))
cab(m, [(-1.90, .86), (-1.55, .985), (-.76, 1.235), (-.36, 1.285), (-.10, 1.275), (.56, .885)], .675, .36, .86, rear=(1,), inset=(.13, .05), frame="chrome",
    wins=[[(-.46, .905), (.38, .905), (-.07, 1.215), (-.46, 1.232)], [(-.54, .91), (-1.22, .95), (-.94, 1.09), (-.54, 1.21)]])
for z in (-1.17, 1.15):
    m.arch(z, .315, .34, .43, .73, .855, h.side)
for s in (-1, 1):  # sugar-scoop lamps
    m.cyl("z", s * .555, .665, 1.955, .125, .06, "trim", 14, ink=.018, side=PAINT)
    m.panel([(s * .555 + .092 * math.cos(q * math.pi / 6), .665 + .092 * math.sin(q * math.pi / 6), 2.022) for q in range(12)], T("LAMP_ROUND", "z", s * .555 + .092, s * .555 - .092, .573, .757, cap=UNLIT), (0, 0, 1))
bumper(m, [(1.72, .77, .24, .50), (1.98, .71, .22, .47), (2.10, .56, .22, .44)])
m.box(-.52, .52, .17, .235, 1.86, 2.10, PAINT, .018, bevel=.015)
bumper(m, [(-2.04, .68, .34, .56), (-1.70, .77, .28, .56)])
face(m, "REAR", "LADY", -2.018, .02); face(m, "NOSE", "LADY", 2.112)
for z0, z1, zz, w in ((-2.14, -2.06, -1.72, .76), (2.10, 2.17, 1.86, .73)):  # thin chrome bumpers with black ends
    m.box(-w + .06, w - .06, .50, .565, z0, z1, "chrome", .016, bevel=.012)
    for s in (-1, 1):
        a, b = sorted((s * (w - .08), s * (w + .02))); lo, hi = sorted((z0 if z0 < 0 else zz, zz if z0 < 0 else z1))
        m.box(a, b, .495, .57, lo, hi, "rubber", .014, bevel=.015)
m.wing = True
m.box(-.66, .66, .885, .945, -2.05, -1.84, PAINT, .02, top=(.02, .01, .12), bevel=.015)
m.wing = False
for s in (-1, 1):
    m.panel([(s * .68, .93, -1.40), (s * .68, .93, -1.32), (s * .652, 1.00, -1.32), (s * .652, 1.00, -1.40)], T("TAG_LADY", "x", *((-1.41, -1.31) if s > 0 else (-1.31, -1.41)), .925, 1.005, cap=UNLIT), (s, .3, 0))
mirrors(m, .70, .885, .40, "chrome", .13, .10)
pipes(m, (-.40, -.30), .27, -2.06, .035)
wheel_model("LADY", .315, .115)

# --- FIORINNA Pestorosso: as wide as the road, fins along the doors, a grille over the tail lamps ----
m = model("CAR_PESTO")
h = Hull(m, "PESTO", [(-2.16, .90, .42, .84, .89), (-2.02, .955, .32, .88, .935), (-1.27, .975, .24, .885, .94), (-.55, .955, .22, .85, .90), (.10, .915, .21, .81, .86), (.85, .895, .21, .765, .82, .50, .80),
                      (1.29, .90, .22, .725, .80, .50, .755), (1.85, .86, .27, .60, .655, .48, .63), (2.16, .80, .34, .52, .56, .45, .55)], (.95, 2.1))
X = cab(m, [(-1.02, .90), (-.74, 1.12), (-.30, 1.165), (.02, 1.16), (.98, .80)], .755, .46, .84, rear=(0,), inset=(.10, .06),
        wins=[[(-.44, .885), (.62, .865), (.02, 1.115), (-.44, 1.125)], [(-.52, .89), (-.98, .915), (-.74, 1.075), (-.52, 1.12)]])
slab(m, [(-1.86, .92), (-1.0, .90), (-.72, 1.12), (-.90, 1.115)], lambda y: X(y) + .004, lambda y: X(y) - .10, PAINT)                       # the buttresses beside the engine
h.decal([(-.56, -1.95), (.56, -1.95), (.56, -1.08), (-.56, -1.08)], T("SLATS", "y", -.58, .58, -1.97, -1.06, cap=UNLIT), .016, False)
for z, w in ((-1.27, .975), (1.29, .90)):
    m.arch(z, .325, .35, .41, w - .07, w + .018, h.side)
bumper(m, [(-2.28, .90, .30, .52), (-2.05, .965, .27, .54), (-1.68, .975, .25, .50)])
m.box(-.78, .78, .19, .30, -2.22, -1.8, "trim", .015, bevel=.02)
bumper(m, [(1.66, .90, .24, .56), (2.10, .85, .22, .55), (2.26, .78, .22, .53)])
m.box(-.80, .80, .14, .24, 1.80, 2.27, "trim", .02, top=(.01, 0, .02), bevel=.015)
m.sym(.86, .945, .16, .27, -.90, .90, "trim", .016, bevel=.015)
popped(m, h, .42, .74, 1.72, 1.98, .20, "pair")
face(m, "REAR", "PESTO", -2.18); face(m, "CHIN", "PESTO", 2.275)
for s in (-1, 1):
    m.panel([(s * .79, .33, 2.262), (s * .79, .455, 2.262), (s * .864, .455, 2.09), (s * .864, .33, 2.09)], "orange", (s, 0, 1))
plate(m, "PESTO", 0, .42, -2.292); mirrors(m, .77, .90, .62, PAINT, .19, .11)
pipes(m, (-.56, -.44, .44, .56), .25, -2.26, .045)
wheel_model("PESTO", .325, .13)

# --- BURITTO 112: smooth and heavy, round holes behind the windows, wing on two feet ---------------
m = model("CAR_E112")
h = Hull(m, "E112", [(-2.12, .84, .44, .80, .87), (-1.94, .92, .32, .87, .935), (-1.27, .955, .24, .88, .95), (-.55, .935, .22, .85, .91), (.40, .91, .21, .82, .885), (.90, .905, .21, .79, .87, .52, .83),
                     (1.28, .92, .22, .76, .845, .52, .78), (1.78, .87, .27, .65, .72, .48, .655), (2.08, .78, .34, .53, .575, .44, .55)], (.98, 2.0), .04)
X = cab(m, [(-1.72, .92), (-.86, 1.10), (-.34, 1.18), (.04, 1.175), (1.0, .82)], .76, .44, .86, rear=(0,), inset=(.20, .10), mat=PAINT,
        wins=[[(-.40, .905), (.64, .885), (.05, 1.125), (-.40, 1.135)]], front=(.03, .05))
for s in (-1, 1):  # three rows of holes behind the window
    q = [(-1.06, .945), (-.50, .915), (-.50, 1.125), (-.80, 1.075)]
    m.panel([(s * (X(y) + .013), y, z) for z, y in q], T("HOLES", "x", *((-1.06, -.50) if s > 0 else (-1.06, -.50)), .915, 1.125, cap=UNLIT), (s, .4, 0))
for z, w in ((-1.27, .955), (1.28, .92)):
    m.arch(z, .335, .36, .425, w - .07, w + .02, h.side)
bumper(m, [(-2.26, .84, .24, .54), (-2.02, .94, .24, .56), (-1.70, .96, .24, .50)], bevel=.04)
m.box(-.72, .72, .17, .36, -2.275, -1.9, "trim", .015, bevel=.02)
bumper(m, [(1.64, .92, .22, .60), (2.04, .86, .18, .56), (2.26, .70, .17, .50)], bevel=.045)
m.sym(.86, .955, .15, .28, -.88, .86, PAINT, .018, top=(.02, 0, 0), bevel=.03)
face(m, "REAR", "E112", -2.145, .02); face(m, "CHIN", "E112", 2.275)
h.decal([(.36, 2.03), (.68, 1.93), (.66, 1.74), (.26, 1.80)], "trim", .022); h.decal([(.375, 2.005), (.58, 1.94), (.57, 1.775), (.295, 1.82)], "lens", .032); h.decal([(.60, 1.935), (.665, 1.915), (.65, 1.76), (.59, 1.77)], "orange", .032)
m.wing = True
m.box(-.80, .80, 1.075, 1.11, -2.28, -1.94, PAINT, .025, top=(.03, .04, .03), bevel=.012)
slab(m, [(-1.98, .92), (-1.70, .92), (-1.96, 1.08), (-2.12, 1.08)], .56, .48, PAINT)
m.wing = False
m.box(-.34, .34, .935, .99, -2.10, -1.98, "mesh", .012)
plate(m, "E112", 0, .64, -2.16, .19, .07)
for s in (-1, 1):
    m.box(*sorted((s * .80, s * 1.0)), .94, 1.06, .74, .88, PAINT, .018, top=(.02, .02, .03), bevel=.025)
    m.box(*sorted((s * .83, s * .98)), .955, 1.045, .727, .74, "cyan", 0)
pipes(m, (-.40, -.28), .29, -2.28, .05)
wheel_model("E112", .335, .13)

# --- NATSUMI Dorito: one rounded body from nose to tail, glass bubble behind, lamps up -------------------
m = model("CAR_DORITO")
FD = [(-2.23, .66, .36, .52, .67, .735, .40, .75), (-2.13, .80, .31, .52, .74, .825, .46, .85), (-1.92, .868, .27, .53, .79, .885, .48, .915), (-1.58, .895, .25, .54, .82, .915, .50, .935),
      (-1.21, .905, .24, .55, .83, .915, .50, .93), (-.72, .872, .22, .54, .785, .865, .50, .875), (-.10, .842, .21, .52, .755, .835, .50, .85), (.45, .842, .21, .51, .75, .83, .50, .85),
      (.86, .868, .21, .51, .765, .845, .46, .83), (1.22, .888, .22, .51, .765, .84, .43, .785), (1.52, .87, .23, .50, .715, .79, .41, .725), (1.79, .81, .24, .48, .625, .69, .39, .655),
      (2.00, .70, .25, .45, .535, .585, .36, .57), (2.13, .55, .27, .41, .465, .50, .30, .495)]  # z, half width, sill, widest, shoulder, top of the wing, x and y of the bonnet


def fd_at(z, x):
    """height of the body between the wings"""
    for a, b in zip(FD, FD[1:]):
        if a[0] <= z <= b[0]:
            w, yd, xi, yi = (a[k] + (b[k] - a[k]) * (z - a[0]) / (b[0] - a[0]) for k in (1, 5, 6, 7))
            return yi if x <= xi else yi + (yd - yi) * min(1, (x - xi) / (w - .17 - xi))


sfd = side_t("DORITO")
(hr, *yr), (hc, *yc) = REAR["DORITO"], CHIN["DORITO"]
rear, chin = T("REAR_DORITO", "z", -hr, hr, *yr, cap=UNLIT), T("CHIN_DORITO", "z", hc, -hc, *yc, cap=UNLIT)
m.over = ((lambda n, c: c.z < -1.95 and n.z < -.30 and n.y < .75, rear), (lambda n, c: c.z > 1.85 and n.z > .30 and n.y < .75, chin))
m.loft([(z, [(w - .12, yb), (w - .025, yb + .07), (w, ym), (w - .022, ym + (ys - ym) * .62), (w - .075, ys), (w - .17, yd), (xi, yi)]) for z, w, yb, ym, ys, yd, xi, yi in FD],
       lambda n, c: sfd if abs(n.x) > .55 else T("BONNET", "y", -.8, .8, .84, 1.98, PAINT, GLOSS) if n.y > .75 and .84 < c.z < 1.98 else "black" if n.y < -.6 else PAINT, .035, .018)
m.over = ()
# the glasshouse: z, foot, height of the side glass, of the roof, half width at the foot
GH = [(-1.80, .895, .905, .42), (-1.42, .955, 1.005, .56), (-1.05, 1.02, 1.105, .645), (-.68, 1.085, 1.185, .69), (-.34, 1.115, 1.222, .705), (-.02, 1.09, 1.20, .71), (.36, .965, 1.045, .71), (.80, .835, .845, .705)]


def gh_ring(z, off=0):
    for a, b in zip(GH, GH[1:]):
        if a[0] <= z <= b[0]:
            ys, yt, xb = (a[k] + (b[k] - a[k]) * (z - a[0]) / (b[0] - a[0]) for k in (1, 2, 3))
            xs, h = xb - .44 * (ys - .80), yt - ys
            return [(xb + off, .80), (xs + off, ys + off * .4), (xs - .10 + off * .5, ys + h * .72 + off), (xs * .5, yt + off)]


def gh_patch(zs, foot, mat, off):
    """glass that follows the roof from side to side; foot: how far down the sides it reaches"""
    rows = []
    for z in zs:
        (xb, y0), b, c, d = gh_ring(z, off)
        r = [(b[0] + (xb - b[0]) * foot, b[1] + (y0 - b[1]) * foot), b, c, d]
        rows.append([(x, y, z) for x, y in r] + [(-x, y, z) for x, y in reversed(r)])
    for a, b in zip(rows, rows[1:]):
        for k in range(len(a) - 1):
            m.panel([a[k], a[k + 1], b[k + 1], b[k]], mat, (a[k][0] + a[k + 1][0], .8, 0))


m.loft([(z, gh_ring(z)) for z, *_ in GH], lambda n, c: T("ROOF", "y", -.62, .62, -.70, -.02, PAINT, GLOSS) if n.y > .9 and -.7 < c.z < 0 else PAINT, .03, 0)
gh_patch((-1.69, -1.42, -1.05, -.73), .62, "trim", .007); gh_patch((-1.63, -1.42, -1.05, -.78), .50, T("GLASS_REAR", "y", -.62, .62, -.76, -1.66, cap=GLOSS), .013)
gh_patch((.03, .36, .77), .10, "trim", .007); gh_patch((.07, .36, .71), -.02, T("GLASS_SIDE", "y", .62, -.62, .73, .05, cap=GLOSS), .013)
for s in (-1, 1):  # door glass like a drop, black gill behind it
    def strip(cols, mat, off):
        P = [[(s * (gh_ring(z)[0][0] - .44 * (y - .80) + off), y, z) for y in q] for z, *q in cols]
        for a, b in zip(P, P[1:]):
            m.panel([a[0], a[1], b[1], b[0]], mat, (s, .4, 0))
    strip([(.70, .865, .868), (.36, .862, .955), (-.02, .862, 1.078), (-.34, .866, 1.10), (-.56, .885, 1.075), (-.70, .93, 1.02), (-.735, .965, .985)], "trim", .007)
    strip([(.60, .885, .890), (.36, .882, .935), (-.02, .882, 1.055), (-.34, .886, 1.077), (-.50, .895, 1.062)], T("GLASS_SIDE", "x", -.62, .80, .88, 1.08, cap=GLOSS), .013)
for z in (-1.21, 1.22):
    m.arch(z, .32, .345, .378, .82, .912, sfd)
m.box(-.56, .56, .225, .36, -2.215, -1.8, "trim", .012, bevel=.03)
m.loft([(1.72, [(.80, .205), (.80, .235)]), (2.00, [(.70, .20), (.70, .232)]), (2.16, [(.50, .20), (.49, .23)])], "trim", .018, .01)  # thin black lip, bent like the nose
for s in (-1, 1):  # lamps up: rounded lid that falls back to the bonnet, black mask, glass
    x0, x1, z1, yf = .39, .65, 1.93, fd_at(1.93, .52)
    lidm = lambda n, c: "trim" if n.z > .5 else PAINT
    ring = lambda z, y, d: (z, [(s * x, v, z) for x, v in ((x0 + d, yf - .07), (x0 + d, y - .045), (x0 + d + .05, y), (x1 - d - .06, y), (x1 - d, y - .06), (x1 - d, yf - .07))])
    A = [ring(1.52, fd_at(1.52, .52) + .012, .03), ring(1.74, yf + .20, .008), ring(z1, yf + .205, 0)]
    n = 6
    m.part([q for _, r in A for q in r], [tuple(range(n)), tuple(range(2 * n, 3 * n))] + [(k * n + q, k * n + (q + 1) % n, k * n + n + (q + 1) % n, k * n + n + q) for k in range(2) for q in range(n)], lidm, .022, .008)
    u, v = sorted((s * (x0 + .035), s * (x1 - .045)))
    f0, f1 = yf + .035, yf + .175
    m.panel([(u + .02, f0, z1 + .008), (v - .02, f0, z1 + .008), (v, f0 + .02, z1 + .008), (v, f1 - .02, z1 + .008), (v - .02, f1, z1 + .008), (u + .02, f1, z1 + .008), (u, f1 - .02, z1 + .008), (u, f0 + .02, z1 + .008)],
            T("LAMP_BOX", "z", u, v, f0, f1, cap=UNLIT), (0, 0, 1))
m.wing = True
m.loft([(-2.25, [(.70, 1.085), (.70, 1.112)]), (-2.02, [(.70, 1.065), (.70, 1.10)])], PAINT, .022, .008)
slab(m, [(-2.27, 1.055), (-2.12, .955), (-2.00, .875), (-1.56, .925), (-1.72, .985), (-1.98, 1.115), (-2.26, 1.15)], .765, .665, PAINT, bevel=.02)
m.wing = False
for s in (-1, 1):  # round mirrors on a foot
    m.part([(s * x, y, z) for z, d in ((.52, 0), (.68, .035)) for x, y in ((.80, .885 + d * .6), (.955, .895 + d * .6), (.985, .945), (.94, 1.0 - d), (.83, .995 - d), (.785, .94))],
           [tuple(range(6)), tuple(range(6, 12))] + [(k, (k + 1) % 6, 6 + (k + 1) % 6, 6 + k) for k in range(6)], PAINT, .018, .012)
    m.panel([(s * x, y, .512) for x, y in ((.815, .90), (.945, .91), (.965, .945), (.93, .985), (.84, .98), (.805, .94))], "cyan", (0, 0, -1))
plate(m, "DORITO", 0, .43, -2.262); pipes(m, (.50,), .27, -2.24, .078, .10)
wheel_model("DORITO", .325, .125)

# --- NATSUMI Space: a white flying saucer of 1967 ---------------------------------------------------
m = model("CAR_SPACE")
h = Hull(m, "SPACE", [(-2.08, .62, .46, .66, .73), (-1.94, .71, .38, .715, .785), (-1.05, .785, .27, .77, .84), (-.30, .79, .22, .775, .835), (.62, .79, .22, .765, .83, .42, .845), (1.14, .795, .24, .745, .82, .40, .80),
                      (1.62, .755, .29, .67, .755, .36, .70), (1.90, .69, .36, .575, .64, .34, .60), (2.02, .64, .42, .52, .56, .32, .54)], (.68, 1.90), .035)
cab(m, [(-1.22, .84), (-.68, 1.13), (-.32, 1.20), (-.04, 1.19), (.62, .845)], .675, .36, .84, rear=(0,), inset=(.05, .07), frame="chrome",
    wins=[[(-.36, .885), (.46, .875), (-.03, 1.145), (-.36, 1.15)]])
for s in (-1, 1):  # chrome gill on the pillar
    m.box(*sorted((s * .598, s * .632)), .95, 1.05, -.56, -.50, "chrome", .01)
for z, w in ((-1.05, .785), (1.14, .795)):
    m.arch(z, .31, .335, .375, w - .07, w + .012, h.side)
bumper(m, [(1.60, .76, .26, .50), (1.94, .68, .24, .47), (2.07, .52, .24, .44)], bevel=.035)
bumper(m, [(-2.12, .60, .34, .54), (-1.70, .74, .30, .52)], bevel=.035)
lamp(m, .545, .63, 1.85, .112, .13, PAINT); lamp(m, .545, .63, 1.965, .108, .022, "chrome")
face(m, "REAR", "SPACE", -2.142, .06); face(m, "CHIN", "SPACE", 2.082)
m.loft([(1.62, [(.80, .505), (.80, .555)]), (1.95, [(.735, .50), (.735, .56)]), (2.14, [(.50, .50), (.50, .565)])], "chrome", .018, .015)
m.loft([(-2.22, [(.50, .555), (.50, .615)]), (-2.10, [(.70, .555), (.70, .615)]), (-1.66, [(.81, .56), (.81, .60)])], "chrome", .018, .015)
for s in (-1, 1):  # red lamps over and under the bumper
    q = [(s * .36, .625, -2.128), (s * .60, .625, -2.128), (s * .595, .72, -2.095), (s * .44, .72, -2.095)]
    m.panel(q, "trim", (0, 0, -1)); m.panel([(s * .385, .635, -2.133), (s * .588, .635, -2.133), (s * .582, .71, -2.103), (s * .45, .71, -2.103)], T("RED", "z", s * .36, s * .62, .62, .72, cap=UNLIT), (0, 0, -1))
wing_mirrors(m, h, .62, 1.28, PAINT)
plate(m, "SPACE", 0, .43, -2.232, .17, .07); pipes(m, (-.42, -.33), .30, -2.12, .035)
wheel_model("SPACE", .31, .10)

# --- TOTOCAT 1000 GTO: long, low and round, big lamps beside the grille ----------------------------
m = model("CAR_GTO")
h = Hull(m, "GTO", [(-2.10, .62, .46, .69, .755), (-1.94, .74, .36, .78, .845), (-1.16, .805, .25, .84, .92), (-.45, .78, .21, .79, .865), (.62, .775, .21, .76, .825, .42, .835), (1.17, .80, .23, .745, .84, .40, .78),
                    (1.66, .765, .28, .65, .74, .36, .67), (1.92, .70, .35, .55, .61, .34, .575), (2.04, .64, .42, .49, .53, .32, .51)], (.70, 1.92), .04)
cab(m, [(-1.94, .83), (-1.58, .945), (-.86, 1.135), (-.40, 1.20), (-.08, 1.19), (.62, .84)], .67, .38, .85, rear=(1,), inset=(.14, .06), frame="chrome", bevel=.06,
    wins=[[(-.50, .89), (.44, .88), (-.06, 1.145), (-.50, 1.15)], [(-.57, .895), (-1.02, .93), (-.86, 1.05), (-.57, 1.135)]])
for z, w in ((-1.16, .805), (1.17, .80)):
    m.arch(z, .315, .34, .39, w - .07, w + .015, h.side)
bumper(m, [(1.60, .77, .26, .56), (1.94, .70, .24, .52), (2.10, .60, .24, .49)], bevel=.04)
bumper(m, [(-2.14, .60, .34, .52), (-1.70, .75, .30, .52)], bevel=.04)
face(m, "REAR", "GTO", -2.162, .05); face(m, "CHIN", "GTO", 2.115)
for s in (-1, 1):  # round lamps, up: a barrel that sinks into the bonnet behind, chrome ring, glass
    x, z, rr = .50, 1.88, .098
    y = h.y(x, z) + .105
    m.cyl("z", s * x, y - .012, z - .12, rr * .80, .12, PAINT, 14, ink=.02, r2=rr * 1.08)
    m.cyl("z", s * x, y - .012, z + .010, rr * 1.10, .016, "chrome", 14, ink=.016)
    m.panel([(s * x + rr * .97 * math.cos(k * math.pi / 8), y - .012 + rr * .97 * math.sin(k * math.pi / 8), z + .034) for k in range(16)], T("LAMP_ROUND", "z", s * x + rr, s * x - rr, y - .012 - rr, y - .012 + rr, cap=UNLIT), (0, 0, 1))
for s in (-1, 1):  # chrome horns
    m.box(*sorted((s * .20, s * .245)), .31, .49, 2.10, 2.16, "chrome", .009, bevel=.014)
    m.box(*sorted((s * .225, s * .275)), .39, .62, -2.215, -2.15, "chrome", .009, bevel=.014)
wing_mirrors(m, h, .62, 1.12)
plate(m, "GTO", 0, .52, -2.18, .17, .075); pipes(m, (-.12, .12), .26, -2.18, .045)
wheel_model("GTO", .315, .10)

# --- FIORINNA GT45: a race car with plates, one great hoop behind ----------------------------------
m = model("CAR_GT45")
h = Hull(m, "GT45", [(-2.14, .95, .40, .91, .95), (-1.96, .975, .32, .92, .97), (-1.22, .985, .24, .89, .955), (-.55, .965, .22, .83, .885), (.50, .93, .21, .775, .83), (.90, .93, .21, .755, .82, .56, .80),
                     (1.23, .945, .22, .725, .805, .56, .745), (1.80, .90, .26, .56, .62, .52, .585), (2.14, .82, .32, .45, .49, .46, .475)], (.95, 2.08))
X = cab(m, [(-1.86, .955), (-.72, 1.115), (-.30, 1.175), (.02, 1.17), (.98, .80)], .77, .44, .85, rear=(0,), inset=(.10, .05), glass="LOUVRE",
        wins=[[(-.42, .89), (.62, .865), (.02, 1.125), (-.42, 1.135)], [(-.50, .90), (-.92, .925), (-.72, 1.06), (-.50, 1.12)]])
for z, w in ((-1.22, .985), (1.23, .945)):
    m.arch(z, .335, .36, .415, w - .07, w + .015, h.side)
bumper(m, [(-2.22, .94, .24, .56), (-1.98, .98, .24, .57), (-1.66, .985, .24, .52)])
bumper(m, [(1.66, .945, .20, .55), (2.08, .88, .16, .49), (2.28, .78, .15, .46)])
m.box(-.80, .80, .11, .155, 1.90, 2.31, "trim", .015, bevel=.01)
m.sym(.88, .965, .15, .30, -.86, .84, PAINT, .018, top=(.02, 0, 0), bevel=.02)
face(m, "REAR", "GT45", -2.158); face(m, "CHIN", "GT45", 2.295)
raised(m, .50, .78, 1.28, 1.58, .62, .87)
h.decal([(.46, 1.98), (.74, 1.90), (.76, 1.66), (.50, 1.70)], "mesh", .022); h.decal([(.55, 1.90), (.62, 1.88), (.62, 1.76), (.55, 1.78)], "orange", .034); h.decal([(.65, 1.87), (.73, 1.85), (.73, 1.73), (.65, 1.75)], "lens", .034)
h.decal([(.30, 1.36), (.42, 1.44), (.30, 1.50)], "mesh", .012)
m.wing = True
slab(m, [(-2.16, .92), (-1.70, .92), (-1.98, 1.30), (-2.24, 1.32)], lambda y: .95 - .16 * (y - .92), lambda y: .86 - .16 * (y - .92), PAINT, .028, .018)      # the hoop
m.box(-.87, .87, 1.265, 1.32, -2.25, -1.94, PAINT, .028, top=(.0, .01, .04), bevel=.015)
m.wing = False
plate(m, "GT45", 0, .73, -2.176, .19, .07); mirrors(m, .78, .87, .66, PAINT, .19, .11)
pipes(m, (-.11, 0, .11), .33, -2.22, .048)
wheel_model("GT45", .335, .135)

# --- TORINO Coach: a wedge with boxes on its shoulders and a wing like a street sign ---------------
m = model("CAR_COACH")
h = Hull(m, "COACH", [(-2.06, .74, .56, .84, .91), (-1.88, .86, .38, .90, .965), (-1.20, .925, .25, .89, .965), (-.45, .90, .22, .81, .875), (.35, .875, .21, .75, .81), (1.25, .875, .22, .645, .695),
                      (1.90, .82, .27, .49, .53), (2.08, .78, .31, .44, .475)], (1.08, 2.02), .022)
X = cab(m, [(-1.10, .93), (-.44, 1.10), (-.08, 1.115), (1.12, .72)], .765, .55, .82, rear=(0,), inset=(.22, .12), bevel=.03, front=(.05, .05),
        wins=[[(-.36, .87), (.30, .85), (-.04, 1.075), (-.36, 1.075)], [(.36, .845), (.70, .825), (.02, 1.055)]])
for s in (-1, 1):  # air boxes
    a = [(s * .84, .88, -1.55), (s * .50, .92, -1.55), (s * .50, .88, -.42), (s * .84, .84, -.42), (s * .78, 1.00, -1.40), (s * .52, 1.02, -1.40), (s * .52, 1.075, -.66), (s * .76, 1.055, -.66)]
    m.part(a, BOX, PAINT, .025, .02)
    m.panel([(s * .815, .885, -.462), (s * .53, .92, -.462), (s * .54, 1.055, -.625), (s * .745, 1.04, -.625)], T("SLATS", "z", s * .84, s * .50, .87, 1.06, cap=UNLIT), (0, .7, 1))
for z in (-1.20, 1.25):  # square flares
    w = .925 if z < 0 else .875
    m.arch(z, .335, .36, .475, w - .07, w + .075, PAINT, 7)
bumper(m, [(-2.14, .72, .36, .55), (-1.90, .86, .30, .54), (-1.66, .92, .26, .50)], bevel=.02)
m.box(-.60, .60, .24, .54, -2.17, -1.8, "trim", .018, bevel=.02)
bumper(m, [(1.60, .90, .20, .46), (2.06, .84, .17, .42), (2.26, .76, .17, .39)], bevel=.02)
m.sym(.84, .965, .16, .30, -.82, .82, PAINT, .018, top=(.05, 0, 0), bevel=.02)
face(m, "REAR", "COACH", -2.082, -.03); face(m, "CHIN", "COACH", 2.272)
h.decal([(.44, 2.02), (.72, 2.0), (.73, 1.80), (.46, 1.82)], "trim", .022); h.decal([(.45, 2.01), (.58, 2.0), (.59, 1.815), (.47, 1.825)], "lens", .030); h.decal([(.59, 1.997), (.71, 1.99), (.72, 1.81), (.60, 1.814)], "orange", .030)
popped(m, h, .42, .73, 1.44, 1.70, .20, "pair")
m.wing = True
wing = [(-2.36, 1.235), (-1.98, 1.20), (-1.98, 1.235), (-2.36, 1.28)]
m.loft([(z, [(.90, y), (.90, y + .04)]) for z, y in ((-2.36, 1.25), (-1.94, 1.205))], PAINT, .028, .01)
for s in (-1, 1):
    m.box(*sorted((s * .90, s * .945)), 1.17, 1.31, -2.38, -1.92, PAINT, .02, top=(0, .02, .10), bevel=.01)
slab(m, [(-1.98, .95), (-1.66, .95), (-2.02, 1.23), (-2.22, 1.25)], .55, .47, PAINT)
m.wing = False
plate(m, "COACH", 0, .60, -2.105, .18, .06)
for s in (-1, 1):
    m.box(*sorted((s * .82, s * 1.0)), .87, .98, .66, .80, PAINT, .018, top=(.02, .02, .02), bevel=.02)
    m.box(*sorted((s * .84, s * .985)), .885, .965, .647, .66, "cyan", 0)
pipes(m, (-.46, -.34, .34, .46), .38, -2.18, .05)
wheel_model("COACH", .335, .14)

# --- BURITTO 53: racing car of the twenties, everything outside -------------------------------------
m = model("CAR_B53")
s53 = side_t("B53")
B53 = lambda n, c: s53 if abs(n.x) > .6 else "black" if n.y < -.6 else "leather" if abs(n.z) > .9 and -.8 < c.z < .2 else T("BONNET", "y", -.8, .8, .1, 1.12, PAINT, GLOSS) if n.y > .8 and c.z > .2 else PAINT
m.loft([(z, [(w * .55, a), (w, a + (b - a) * .22), (w, a + (b - a) * .62), (w * .80, a + (b - a) * .92), (w * .32, b)]) for z, w, a, b in
        ((-1.98, .045, .50, .64), (-1.70, .17, .42, .75), (-1.30, .31, .36, .86), (-.98, .39, .33, .91), (-.72, .42, .32, .93))], B53, .032, .02)
m.loft([(z, [(w * .55, a), (w, a + (b - a) * .22), (w, a + (b - a) * .66), (w * .84, a + (b - a) * .92), (w * .30, b)]) for z, w, a, b in
        ((.12, .42, .32, .95), (.55, .385, .34, .93), (1.10, .275, .36, .90))], B53, .032, .02)
for s in (-1, 1):  # low sides of the cockpit
    x0, x1 = sorted((s * .365, s * .425))
    m.box(x0, x1, .33, .745, -.75, .15, lambda n, c: s53 if abs(n.x) > .7 and n.x * s > 0 else "leather" if abs(n.x) > .7 else PAINT, .028, bevel=.015)
m.panel([(-.37, .40, -.72), (.37, .40, -.72), (.37, .40, .12), (-.37, .40, .12)], "leather", (0, 1, 0))
m.box(-.36, .36, .40, .50, -.68, -.22, "leather", .012, bevel=.03); m.box(-.36, .36, .46, .90, -.74, -.64, "leather", .012, top=(.02, 0, .02), bevel=.03)
ring = [(.17 + .15 * math.cos(q * math.pi / 5), .835 + .13 * math.sin(q * math.pi / 5), .02 + .07 * math.sin(q * math.pi / 5)) for q in range(11)]
m.tube(ring, .014, "brass", 5, .008); m.tube([(.17, .835, .02), (.17, .78, .14)], .016, "alloy", 5, 0)
for x in (-.17, .17):  # two small windscreens
    m.tube([(x - .13, .90, .28), (x - .12, 1.04, .22), (x + .12, 1.04, .22), (x + .13, .90, .28)], .010, "chrome", 4, .008)
    m.panel([(x - .125, .91, .276), (x + .125, .91, .276), (x + .115, 1.035, .224), (x - .115, 1.035, .224)], T("SCREEN", "z", x - .14, x + .14, .90, 1.05, cap=UNLIT), (0, .3, 1))
m.box(-.235, .235, .34, .925, 1.08, 1.20, "chrome", .028, top=(.05, 0, .01), bevel=.05)                                                               # radiator
face(m, "NOSE", "B53", 1.212, -.012)
m.cyl("y", 0, .955, 1.14, .035, .03, "brass", 8, ink=.01)
lamp(m, .335, .70, 1.21, .105, .05, "chrome")
m.tube([(-.34, .66, 1.18), (0, .60, 1.19), (.34, .66, 1.18)], .018, "alloy", 5, .008)
m.box(-.27, .27, .40, .425, 1.18, 1.46, PAINT, .016, top=(.02, 0, .02))
for z in (-1.18, 1.26):
    m.cyl("x", 0, .36, z, .038, .56, "alloy", 8, ink=.014)
for s in (-1, 1):  # springs, brake drums, tail lamps on stalks
    m.box(*sorted((s * .30, s * .35)), .33, .37, .70, 1.46, "trim", .012); m.box(*sorted((s * .33, s * .38)), .33, .37, -1.60, -.80, "trim", .012)
    for z in (-1.18, 1.26):
        m.cyl("x", s * .52, .36, z, .15, .03, PAINT, 12, ink=.012, side="alloy")
    m.tube([(s * .16, .44, -1.52), (s * .33, .46, -1.54)], .012, "chrome", 4, 0)
    m.cyl("z", s * .35, .47, -1.56, .062, .04, T("RED", "z", s * .35 - .06, s * .35 + .06, .41, .53, cap=UNLIT), 10, ink=.014, side="chrome")
    m.panel([(s * .196, .51, -1.69), (s * .328, .47, -1.32), (s * .328, .645, -1.32), (s * .196, .625, -1.69)], T("NUM_B53", "x", *((-1.70, -1.31) if s > 0 else (-1.31, -1.70)), .47, .65, cap=UNLIT), (s, 0, -.5))
m.tube([(-.36, .40, .55), (-.47, .36, .35), (-.47, .34, -1.50), (-.44, .34, -1.95)], .036, "chrome", 6, .014)                                       # exhaust
m.cyl("x", -.50, .66, .52, .33, .055, T("WHEEL_B53", "x", .19, .85, .33, .99), 16, ink=.018, side="tyre", bevel=.015)                              # spare wheel
for y in (.52, .72):
    m.tube([(-.42, y, .52), (-.57, y, .52)], .02, "leather", 4, 0)
m.sym(.10, .16, .88, .985, -1.10, -1.02, "alloy", .012); m.box(-.26, .06, .975, 1.0, -1.16, -.94, "alloy", .014)                                     # shelf for the magnet arm
m.tube([(.38, .86, .22), (.50, .92, .20)], .012, "chrome", 4, 0); m.cyl("z", .53, .93, .20, .05, .025, "cyan", 8, ink=.012, side="chrome")
wheel_model("B53", .36, .07)

# --- ROLI-POLI Gold Soul: a rolling drawing room -----------------------------------------------------
m = model("CAR_SOUL")
ss = body(m, "SOUL", [(-2.46, .80, .40, .84, .905), (-2.32, .875, .30, .90, .955), (-1.42, .90, .25, .945, 1.0), (.98, .90, .25, .925, .98), (1.95, .885, .28, .87, .935), (2.24, .85, .34, .84, .90)], (1.02, 2.2), bevel=.03)
m.cabin(-1.62, 1.04, -1.06, .24, .775, .62, .97, 1.47, PAINT, [(.60, .935), (.265, .585), (.16, .245)], rear=(.08, .92, .10, .88), bevel=.055)
for z0, z1, zz in ((-2.62, -2.30, -1.94), (2.20, 2.48, 1.86)):  # black bumpers with a bright strip
    a, b = min(z0, zz), max(z1, zz)
    m.box(-.86, .86, .36, .52, z0, z1, "rubber", .028, top=(.01, .01, .01), bevel=.025)
    m.sym(.85, .915, .37, .51, a, b, "rubber", .02, bevel=.02)
    z = z0 - .004 if z0 < 0 else z1 + .004
    m.panel([(-.85, .465, z), (.85, .465, z), (.85, .485, z), (-.85, .485, z)], "chrome", (0, 0, z))
    m.box(-.80, .80, .22, .37, *((z0 + .08, z1) if z0 < 0 else (z0, z1 - .08)), PAINT, .02, bevel=.03)
for z in (-1.42, 1.44):
    m.arch(z, .335, .365, .42, .83, .925, ss)
for s in (-1, 1):
    m.box(*sorted((s * .90, s * .915)), .245, .275, -1.0, 1.02, "chrome", 0); m.box(*sorted((s * .892, s * .912)), .885, .905, -2.30, 2.0, "chrome", 0)
m.box(-.29, .29, .50, .955, 2.12, 2.34, "chrome", .028, top=(.0, .0, .0), bevel=.02)
m.loft([(2.12, [(.30, .95), (.20, 1.02)]), (2.345, [(.30, .95), (.20, 1.02)])], "chrome", .026, .012)
face(m, "NOSE", "SOUL", 2.255); m.panel([(-.26, .52, 2.349), (.26, .52, 2.349), (.26, .94, 2.349), (.185, 1.00, 2.349), (-.185, 1.00, 2.349), (-.26, .94, 2.349)], T("GRILLE_SOUL", "z", .27, -.27, .51, 1.01, cap=UNLIT), (0, 0, 1))
m.cyl("y", 0, 1.035, 2.24, .035, .018, "chrome", 8, ink=.008); m.ball(0, 1.095, 2.24, .052, .92, "brass", 1, .012)                             # mascot: a golden pill bug, rolled up
for q in (-.028, .0, .028):
    m.cyl("z", 0, 1.095, 2.24 + q, .057, .004, "leather", 10, ink=0)
m.tube([(.0, 1.10, 2.29), (.02, 1.15, 2.33)], .007, "brass", 3, 0); m.tube([(.0, 1.10, 2.29), (-.02, 1.15, 2.33)], .007, "brass", 3, 0)
face(m, "REAR", "SOUL", -2.478); plate(m, "SOUL", 0, .655, -2.49, .19, .07)
for s in (-1, 1):  # corner lamps
    m.panel([(s * .862, .60, 2.25), (s * .908, .60, 2.09), (s * .904, .76, 2.09), (s * .86, .76, 2.245)], "orange", (s, 0, .5))
mirrors(m, .78, .985, .72, "chrome", .17, .11)
pipes(m, (.56,), .24, -2.60, .045)
wheel_model("SOUL", .335, .12)

# --- TANAKA XNS: black canopy far forward, long tail with a hoop ------------------------------------
m = model("CAR_XNS")
h = Hull(m, "XNS", [(-2.22, .83, .44, .80, .885), (-2.05, .885, .34, .86, .93), (-1.30, .905, .24, .855, .925), (-.55, .885, .21, .82, .88), (.45, .875, .21, .77, .83), (.95, .88, .21, .74, .81, .50, .79),
                    (1.23, .89, .22, .71, .785, .50, .735), (1.78, .83, .27, .58, .64, .46, .62), (2.04, .74, .34, .50, .54, .42, .53)], (.98, 1.98), .035)
cab(m, [(-1.66, .915), (-.62, 1.125), (-.26, 1.18), (.0, 1.175), (1.0, .80)], .75, .44, .85, mat="jet", rear=(0,), inset=(.10, .06), bevel=.05,
    wins=[[(-.44, .89), (.66, .86), (.0, 1.13), (-.44, 1.14)], [(-.70, .91), (-1.26, .935), (-.76, 1.06)]])
for z, w in ((-1.30, .905), (1.23, .89)):
    m.arch(z, .325, .35, .41, w - .07, w + .018, h.side)
bumper(m, [(-2.34, .82, .32, .58), (-2.08, .90, .28, .60), (-1.70, .91, .25, .52)], bevel=.035)
m.box(-.60, .60, .20, .36, -2.30, -1.9, "trim", .015, bevel=.02)
bumper(m, [(1.60, .88, .23, .54), (1.98, .81, .20, .52), (2.18, .68, .19, .48)], bevel=.035)
m.box(-.70, .70, .13, .20, 1.80, 2.20, "trim", .02, top=(.02, 0, .03), bevel=.015)
face(m, "REAR", "XNS", -2.245, .02); face(m, "CHIN", "XNS", 2.195)
for s in (-1, 1):  # lamps round the corner, hoop
    m.panel([(s * .575, .425, 2.193), (s * .58, .468, 2.19), (s * .755, .468, 2.03), (s * .755, .425, 2.03)], "lens", (s, 0, 1))
m.wing = True
slab(m, [(-2.26, .90), (-1.80, .915), (-2.02, 1.03), (-2.28, 1.04)], .80, .70, PAINT)
m.box(-.74, .74, 1.00, 1.04, -2.29, -2.06, PAINT, .024, top=(0, .01, .03), bevel=.012)
m.wing = False
popped(m, h, .35, .64, 1.68, 1.93, .20)
plate(m, "XNS", 0, .45, -2.355); mirrors(m, .77, .88, .66, PAINT, .18, .11)
pipes(m, (-.42, .42), .26, -2.34, .055)
wheel_model("XNS", .325, .125)
