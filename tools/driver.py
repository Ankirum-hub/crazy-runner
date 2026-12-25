"""The driver: the princess of Sacha's other game, in a Japanese school uniform. Used by build_models.py and paint.py.

GIRL, GIRL_HEAD, GIRL_ARM, GIRL_LIDS: standing, detailed, for the car selection (view.c: add_girl).
GIRL_SEAT, GIRL_SEAT_HEAD: at the wheel, very light, because she is about 15 pixels tall there.

Like the cars she looks towards +z, so her right hand is at +x. Heads and the arm have their origin at the joint."""
import math

SKIN, LASH = (252, 200, 152), (58, 18, 28)
NAVY, WHITE = (38, 58, 142), (242, 242, 250)
COLOURS = dict(skin=(SKIN, 0), shirt=(WHITE, 0), navy=(NAVY, 0), scarf=((214, 40, 58), 0), crown=((255, 196, 40), 1), ruby=((226, 30, 72), 1),
               gem=((90, 196, 255), 1), sock=((34, 40, 84), 0), shoe=((112, 58, 40), 1), lash=(LASH, 3), piping=((255, 200, 60), 0))
FW, FH = 96, 72                       # the face picture, and the part of the head it covers: x +-.21, y 0 to .315
FX, FY = .21, .315


def paint_face(cell):
    c = cell("FACE", FW, FH, SKIN)
    for s in (-1, 1):                 # s: towards the outer corner of the eye
        X = lambda u: 48 + s * (23.5 + u)
        cy = 36
        c.poly([(X(-11), cy - 5), (X(-6), cy - 11), (X(4), cy - 12), (X(11), cy - 7), (X(11), cy + 3), (X(6), cy + 8.5), (X(-5), cy + 8.5), (X(-9), cy + 4)], (250, 248, 255))
        c.poly([(X(-11), cy - 5), (X(-6), cy - 11), (X(4), cy - 12), (X(11), cy - 7), (X(11), cy - 4), (X(-10), cy - 3)], (204, 196, 226))  # shadow of the lid
        x = X(-.5)
        c.ell(x, cy - .5, 8.2, 10.6, (44, 16, 84)); c.ell(x, cy, 7, 9.4, (92, 38, 160)); c.ell(x, cy + 4, 5.4, 5, (158, 92, 228))
        c.ell(x, cy - 1, 3.4, 5, (28, 10, 52)); c.ell(x + 2.6, cy - 5, 3, 3.2, (255, 255, 255)); c.ell(x - 3, cy + 4.4, 1.5, 1.5, (232, 208, 255))
        c.poly([(X(-14), cy - 14), (X(-14), cy - 4), (X(-11), cy - 6), (X(-6), cy - 10), (X(4), cy - 11), (X(11), cy - 7), (X(16), cy - 9), (X(16), cy - 16)], SKIN)
        L = [(-12, cy - 4, 1.4), (-8.5, cy - 8, 3), (-2, cy - 10.4, 4), (5, cy - 10, 4.4), (11, cy - 6, 4.4), (16.5, cy - 9.5, .8)]
        for (a, b, w), (d, e, v) in zip(L, L[1:]):
            c.line(X(a), b, X(d), e, w, LASH, 1, v); c.ell(X(d), e, v / 2, v / 2, LASH)
        c.line(X(11), cy - 6, X(15), cy - 3.4, 2.6, LASH, 1, .5); c.line(X(11), cy - 5, X(10.5), cy + 2, 2, LASH, 1, .8)
        c.line(X(-5), cy + 9, X(6), cy + 8.6, 1, (150, 78, 74))
        c.line(X(-7), cy - 14.6, X(2), cy - 16.4, .9, (206, 128, 96)); c.line(X(2), cy - 16.4, X(10), cy - 13.4, .9, (206, 128, 96))
        c.line(X(-9), cy - 21, X(2), cy - 24, 1.6, (126, 50, 24), 1, 2); c.line(X(2), cy - 24, X(12), cy - 20.5, 2, (126, 50, 24), 1, .8)
        for k in (0, 5):
            c.line(X(3 + k), cy + 12, X(3 + k) - 2.2, cy + 16, 1.4, (242, 132, 118))
    c.line(47.6, 48.4, 48.6, 50, 1.6, (170, 88, 72))
    P = [(40.5, 55), (43.5, 57.4), (48, 58.4), (52.5, 57.4), (55.5, 55)]
    for a, b in zip(P, P[1:]):
        c.line(*a, *b, 1.5, (156, 48, 52))


def build(model, T, C):
    C.update(COLOURS)

    class Hair:
        """colour by strand and height: light at the crown of the head, dark tips"""
        def __init__(self, y0, y1, k=9.0):
            self.y0, self.y1, self.k = y0, y1, k

        def at(self, p):
            t = min(1, max(0, (p[1] - self.y0) / (self.y1 - self.y0)))
            stops = ((.0, (150, 38, 14)), (.35, (206, 70, 18)), (.70, (240, 104, 30)), (.86, (255, 158, 78)), (1.0, (236, 100, 28)))
            for (a, ca), (b, cb) in zip(stops, stops[1:]):
                if t <= b:
                    f = (t - a) / (b - a)
                    c = [ca[k] + (cb[k] - ca[k]) * f for k in range(3)]
                    break
            q = 1 + .15 * math.sin(math.atan2(p[0], p[2]) * self.k + p[1] * 3)
            return tuple(int(min(255, v * q)) for v in c) + (255,), 0

    def rings(m, R, mat, n=12, ink=.03, sharp=70, pleat=0.0):
        """closed shape from level ellipses (y, rx, rz, cz), bottom to top"""
        pts = []
        for y, rx, rz, cz in R:
            for k in range(n):
                a, q = 2 * math.pi * k / n, 1 + (pleat * (y - R[-1][0]) / (R[0][0] - R[-1][0]) if k % 2 else 0)
                pts.append((rx * q * math.sin(a), y, cz + rz * q * math.cos(a)))
        f = [(s * n + k, s * n + (k + 1) % n, s * n + n + (k + 1) % n, s * n + n + k) for s in range(len(R) - 1) for k in range(n)]
        m.part(pts, f + [tuple(range(n)), tuple(range(len(pts) - n, len(pts)))], mat, ink, 0, sharp)

    def lift(m, start, keep, up=(0, .80, .52)):
        """turns the shading normals of the vertices made since `start` towards the light, for a clear, even tone"""
        for i in range(start, len(m.v)):
            q = m.v[i]
            if q[7:10] == (14, 12, 30):
                continue              # outline
            n = [q[3 + k] / 127 * keep + up[k] * (1 - keep) for k in range(3)]
            d = math.sqrt(sum(v * v for v in n)) or 1
            m.v[i] = q[:3] + tuple(round(v / d * 127) for v in n) + q[6:]

    def fine(m, start, k=.55):
        """thinner outline for the vertices made since `start`"""
        for i in range(start, len(m.v)):
            if m.v[i][7:10] == (14, 12, 30):
                m.v[i] = m.v[i][:6] + (max(1, int(m.v[i][6] * k)),) + m.v[i][7:]

    HEAD = [(.0, .045, .035, .085), (.025, .105, .09, .055), (.075, .160, .140, .025), (.145, .198, .168, .012), (.22, .210, .178, .005), (.30, .200, .172, 0), (.38, .13, .12, 0)]

    def face_z(x, y):
        """front of the head at (x, y)"""
        for (a, rx, rz, cz), (b, sx, sz, dz) in zip(HEAD, HEAD[1:]):
            if y <= b:
                f = max(0, (y - a) / (b - a))
                rx, rz, cz = rx + (sx - rx) * f, rz + (sz - rz) * f, cz + (dz - cz) * f
                break
        return cz + rz * math.sqrt(max(0, 1 - (x / rx) ** 2))

    def lock(m, P, mat, lift=.012, thick=.03, ink=.03):
        """a pointed strand lying on the head; P: (x, y, half width), z follows the head unless given"""
        pts = []
        for k, p in enumerate(P):
            a, b = P[max(k - 1, 0)], P[min(k + 1, len(P) - 1)]
            dx, dy = b[0] - a[0], b[1] - a[1]
            d = math.hypot(dx, dy)
            nx, ny, w = -dy / d, dx / d, p[2]
            z = p[3] if len(p) > 3 else face_z(max(-.19, min(.19, p[0])), min(.34, p[1])) + lift
            t = thick * min(1, w / .02)
            pts += [(p[0] + nx * w, p[1] + ny * w, z - t * .25), (p[0], p[1], z + t), (p[0] - nx * w, p[1] - ny * w, z - t * .25), (p[0], p[1], z - t * .6)]
        f = [(s * 4 + q, s * 4 + (q + 1) % 4, s * 4 + 4 + (q + 1) % 4, s * 4 + 4 + q) for s in range(len(P) - 1) for q in range(4)]
        m.part(pts, f + [(0, 1, 2, 3), tuple(range(len(pts) - 4, len(pts)))], mat, ink, 0, 75)

    def curtain(m, cols, levels, tips, mat, thick=.05, ink=.03):
        """long hair around the back. levels: (t, rx, rz, cz, a) with t 0 = top, 1 = tip, a = angle of the front edge"""
        top, pts = .33, []
        for wall in (0, 1):
            for t, rx, rz, cz, a in levels:
                for k in range(cols + 1):
                    b = a + (2 * math.pi - 2 * a) * k / cols
                    y = top + (tips[k % len(tips)] * (1 if t > .8 else .9) - top) * t
                    q = thick * (1 - t * .85) if wall else 0
                    pts.append(((rx - q) * math.sin(b), y, cz + (rz - q) * math.cos(b)))
        n, L = cols + 1, len(levels)
        i = lambda w, l, k: w * L * n + l * n + k
        f = [(i(w, l, k), i(w, l, k + 1), i(w, l + 1, k + 1), i(w, l + 1, k)) for w in (0, 1) for l in range(L - 1) for k in range(cols)]
        f += [(i(0, l, k), i(0, l + 1, k), i(1, l + 1, k), i(1, l, k)) for l in range(L - 1) for k in (0, cols)]
        f += [(i(0, l, k), i(0, l, k + 1), i(1, l, k + 1), i(1, l, k)) for l in (0, L - 1) for k in range(cols)]
        m.part(pts, f, mat, ink, 0, 70)

    def crown(m, n, gems=True):
        """n points, one of them in front"""
        pts, N = [], n * 2
        for r, inner in ((0, 0), (1, 0), (1, 1), (0, 1)):
            for k in range(N):
                a = 2 * math.pi * k / N
                h = (.15 if k == 0 else .115) if k % 2 == 0 else .055
                rad = (.120 + (.045 if k % 2 == 0 else .018) * r) - .016 * inner
                pts.append((rad * math.sin(a), .385 + h * r + .01, rad * math.cos(a) - .005))
        f = [(s * N + k, s * N + (k + 1) % N, (s + 1) % 4 * N + (k + 1) % N, (s + 1) % 4 * N + k) for s in range(4) for k in range(N)]
        m.part(pts, f, "crown", .028, 0, 40)
        if gems:
            m.ball(0, .448, .142, .026, 1, "ruby", 1, .02)

    face = T("FACE", "z", FX, -FX, 0, FY)
    skin = lambda n, c: face if n.z > .2 and c.y < .31 else "skin"

    # --- standing: head ---------------------------------------------------------------------
    h = model("GIRL_HEAD")            # origin: top of the neck; the chin is at y 0
    rings(h, HEAD, skin, 20, .022, 80)
    lift(h, 0, .35)
    hair = Hair(-.52, .42)
    rings(h, [(.255, .212, .160, -.022), (.31, .228, .200, -.018), (.365, .195, .175, -.012), (.41, .125, .115, -.008), (.43, .05, .045, -.005)],
          hair, 20, .03, 80)
    curtain(h, 16, [(0, .205, .172, -.02, 1.12), (.20, .243, .212, -.03, 1.18), (.45, .262, .20, -.055, 1.42), (.72, .300, .17, -.075, 1.62), (.90, .285, .14, -.085, 1.70), (1, .235, .115, -.09, 1.75)],
            [-.56, -.46], hair)
    fr, n0 = Hair(-.06, .43, 14), len(h.v)
    lock(h, [(-.03, .405, .030), (.07, .355, .055), (.155, .285, .042), (.225, .235, .018), (.262, .225, .002)], fr, .016, .034)
    lock(h, [(-.03, .37, .030), (.05, .315, .048), (.125, .245, .036), (.195, .195, .016), (.238, .182, .002)], fr, .010, .030)
    lock(h, [(-.05, .41, .030), (-.13, .345, .055), (-.190, .255, .040), (-.222, .165, .022), (-.226, .10, .002)], fr, .016, .034)
    lock(h, [(-.055, .40, .020), (-.050, .33, .040), (-.020, .245, .033), (.008, .175, .018), (.022, .125, .002)], fr, .022, .036)
    lock(h, [(-.08, .385, .020), (-.095, .315, .034), (-.090, .255, .022), (-.080, .215, .002)], fr, .010, .026)
    for s in (-1, 1):                 # strands framing the cheeks
        lock(h, [(s * .205, .27, .030, .075), (s * .222, .16, .034, .085), (s * .212, .04, .028, .085), (s * .190, -.07, .002, .09)], fr, 0, .034)
    lift(h, n0, .6); fine(h, n0)
    n0 = len(h.v); crown(h, 7); lift(h, n0, .6)

    # --- eyelids, shown for a moment when she blinks ------------------------------------------
    e = model("GIRL_LIDS")
    for s in (-1, 1):
        X = [s * (.103 + u) for u in (-.050, -.027, 0, .027, .052)]
        z = lambda x, y, d=.004: (x, y, face_z(x, y) + d)
        for a, b in zip(X, X[1:]):
            for y0, y1 in ((.110, .150), (.150, .212)):
                e.panel([z(a, y0), z(b, y0), z(b, y1), z(a, y1)], "skin", (0, 0, 1))
        Y = (.146, .134, .130, .134, .148)
        for k in range(4):
            a, b, w = X[k], X[k + 1], .006
            e.panel([z(a, Y[k] - w, .007), z(b, Y[k + 1] - w, .007), z(b, Y[k + 1] + w, .007), z(a, Y[k] + w, .007)], "lash", (0, 0, 1))

    # --- standing: body, feet at y 0, neck at y .93 -----------------------------------------------
    TORSO = [(.63, .112, .085, 0), (.72, .118, .090, .002), (.81, .132, .096, .002), (.875, .140, .082, 0), (.912, .085, .062, 0), (.925, .05, .045, 0)]

    def shirt(m, dy, n, detail):
        rings(m, [(y + dy, a, b, c) for y, a, b, c in TORSO], "shirt", n, .026, 60)
        m.cyl("y", 0, .93 + dy, .005, .042, .035, "skin", 8 if detail else 5, ink=0)
        # sailor collar: square at the back, two lapels meeting under the scarf
        m.box(-.128, .128, .765 + dy, .905 + dy, -.108, -.080, "navy", .018, top=(.005, -.02, .0))
        for s in (-1, 1):
            pts = [(s * .010, .765, .118), (s * .060, .785, .122), (s * .150, .866, .074), (s * .160, .892, -.070), (s * .055, .930, -.055), (s * .052, .926, .088)]
            pts = [(x, y + dy, z) for x, y, z in pts]
            m.part(pts + [(x * .96, y - .022, z - .012) for x, y, z in pts], [(0, 1, 2, 5), (5, 2, 3, 4), (6, 7, 8, 11), (11, 8, 9, 10)] + [(k, (k + 1) % 6, (k + 1) % 6 + 6, k + 6) for k in range(6)], "navy", .018, 0, 50)
            if detail:                # white line along the lapel
                for (a, b) in (((s * .026, .784, .125), (s * .064, .800, .127)), ((s * .064, .800, .127), (s * .144, .874, .082))):
                    q = Hairline(a, b, .006, dy)
                    m.panel(q, "shirt", (0, .3, 1))
        if detail:
            for s in (-1, 1):         # scarf
                m.part([(x, y + dy, z) for x, y, z in ((0, .772, .118), (s * .035, .768, .112), (s * .062, .672, .118), (s * .022, .660, .124), (0, .752, .104), (s * .030, .752, .098), (s * .058, .672, .106), (s * .020, .660, .110))],
                       BOX8, "scarf", .018)
            m.ball(0, .770 + dy, .122, .021, 1, "gem", 1, .018)

    def Hairline(a, b, w, dy):
        return [(a[0], a[1] - w + dy, a[2]), (b[0], b[1] - w + dy, b[2]), (b[0], b[1] + w + dy, b[2] - .002), (a[0], a[1] + w + dy, a[2] - .002)]

    BOX8 = [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    b = model("GIRL")
    shirt(b, 0, 14, True)
    # pleated skirt below the knee, with the golden line of her gown
    rings(b, [(.290, .222, .198, 0), (.314, .218, .194, 0), (.332, .214, .190, 0), (.47, .180, .152, 0), (.60, .132, .104, 0), (.655, .118, .091, 0)],
          lambda n, c: "piping" if .314 < c.y < .332 else "navy", 28, .028, 20, .10)
    for s in (-1, 1):
        b.tube([(s * .062, .36, 0), (s * .062, .17, -.004), (s * .064, .05, 0)], [.046, .046, .036], "sock", 8, .022)
        b.box(*sorted((s * .064 - .044, s * .064 + .044)), 0, .062, -.055, .105, "shoe", .022, top=(.010, .008, .045), bevel=.014)
    n0 = len(b.v)
    b.tube([(-.128, .868, 0), (-.196, .765, .005), (-.212, .640, .045)], [.046, .044, .047], "shirt", 8, .024)
    b.tube([(-.211, .650, .042), (-.213, .622, .051)], .050, "navy", 8, .018)
    b.part([(x * 1, y, z) for x, y, z in ((-.240, .625, .035), (-.190, .625, .035), (-.190, .625, .075), (-.240, .625, .075), (-.232, .540, .060), (-.196, .540, .060), (-.196, .545, .092), (-.232, .545, .092))],
           BOX8, "skin", .018, .010)
    lift(b, n0, .7)

    a = model("GIRL_ARM")             # her right arm, raised; origin at the shoulder
    a.tube([(-.012, -.002, 0), (.090, -.018, .030), (.160, .045, .055), (.185, .135, .065)], [.046, .045, .043, .046], "shirt", 8, .024)
    a.tube([(.183, .128, .064), (.191, .156, .067)], .050, "navy", 8, .018)
    a.part([(.164, .150, .052), (.218, .150, .052), (.218, .150, .084), (.164, .150, .084), (.160, .212, .058), (.232, .208, .058), (.232, .208, .082), (.160, .212, .082)], BOX8, "skin", .018, .008)
    for x0, x1, y in ((.169, .160, .262), (.187, .187, .276), (.206, .214, .272), (.224, .240, .254)):
        a.tube([(x0, .200, .070), (x1, y, .070)], [.0125, .010], "skin", 5, .014)
    a.tube([(.168, .165, .072), (.138, .205, .078)], [.014, .010], "skin", 5, .014)

    lift(a, 0, .6)

    # --- at the wheel: origin on the seat cushion -----------------------------------------------
    q = model("GIRL_SEAT")
    D = -.56
    shirt(q, D, 8, False)
    q.box(-.15, .15, .0, .13, -.09, .34, "navy", .022, top=(.02, 0, .02))
    for s in (-1, 1):
        q.tube([(s * .130, .305, 0), (s * .200, .200, .15), (s * .115, .235, .33)], [.046, .043, .040], "shirt", 5, .022)
        q.box(*sorted((s * .085, s * .145)), .205, .270, .325, .385, "skin", .016)
    W = [(.135 * math.cos(k * math.pi / 4), .235 + .125 * math.sin(k * math.pi / 4), .365 - .05 * math.sin(k * math.pi / 4)) for k in range(9)]
    q.tube(W, .013, "black", 3, 0)

    k = model("GIRL_SEAT_HEAD")
    rings(k, [HEAD[0], HEAD[2], HEAD[4], HEAD[6]], skin, 10, 0, 80)
    lift(k, 0, .35)
    sh = Hair(-.12, .42)
    rings(k, [(.22, .222, .150, -.055), (.31, .228, .200, -.018), (.38, .175, .16, -.012), (.43, .06, .055, -.005)], sh, 10, .028, 80)
    # long hair blown back over the seat
    S = [(.02, .10, .17, .28), (-.20, .06, .235, .33), (-.38, .06, .23, .29), (-.56, .11, .17, .25), (-.70, .165, .05, .21)]  # z, bottom, half width, top
    pts = []
    for z, y0, w, y1 in S:
        pts += [(-w, y0 + .03, z), (0, y0, z), (w, y0 + .03, z), (w * .8, y1 - .03, z), (0, y1, z), (-w * .8, y1 - .03, z)]
    f = [(s * 6 + j, s * 6 + (j + 1) % 6, s * 6 + 6 + (j + 1) % 6, s * 6 + 6 + j) for s in range(len(S) - 1) for j in range(6)]
    k.part(pts, f + [tuple(range(6)), tuple(range(len(pts) - 6, len(pts)))], Blown(Hair), .028, 0, 60)
    for P in ([(-.03, .39, .03), (.10, .33, .07), (.225, .22, .004)], [(-.05, .40, .03), (-.15, .31, .07), (-.222, .12, .004)], [(-.05, .38, .025), (-.03, .27, .04), (.02, .13, .003)]):
        n0 = len(k.v); lock(k, P, sh, .018, .03, 0); lift(k, n0, .6)
    n0 = len(k.v); crown(k, 5, False); lift(k, n0, .6)


def Blown(Hair):
    """same colours, from the head (z 0) to the tips (z -.7)"""
    base = Hair(-.75, .12)

    class B:
        def at(self, p):
            return base.at((p[0], p[2], .2))
    return B()
