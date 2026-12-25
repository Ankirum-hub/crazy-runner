"""The driver: the princess of Sacha's other game as an anime schoolgirl in a navy blazer. Used by build_models.py and paint.py.

GIRL, GIRL_HEAD, GIRL_ARM, GIRL_LIDS: standing, detailed, for the car selection (view.c: add_girl).
GIRL_SEAT, GIRL_SEAT_HEAD: at the wheel, very light, because she is small on the screen there.

Like the cars she looks towards +z, so her right hand is at +x. Heads and the arm have their origin at the joint.
Heads are drawn .42 tall and then made smaller by HEAD_SIZE."""
import math

HEAD_SIZE = .64
SKIN, LASH = (255, 210, 172), (58, 20, 30)
NAVY = (32, 41, 90)
COLOURS = dict(skin=(SKIN, 0), shirt=((244, 244, 250), 0), navy=(NAVY, 0), lapel=((46, 57, 116), 0), skirt=((29, 37, 80), 0), ribbon=((206, 36, 54), 0),
               brass=((255, 204, 72), 1), sock=((26, 28, 54), 0), shoe=((104, 54, 40), 1), lash=(LASH, 3))
FW, FH = 96, 96                       # the face picture, and the part of the head it covers: x +-.155, y 0 to .31
FX, FY = .155, .31


def paint_face(cell):
    c = cell("FACE", FW, FH, SKIN)
    E, cy = 1.04, 46
    for s in (-1, 1):                 # s: towards the outer corner of the eye
        X, Y = lambda u: 48 + s * (21.5 + u * E), lambda v: cy + v * E
        poly = lambda P, col: c.poly([(X(a), Y(b)) for a, b in P], col)
        ell = lambda a, b, rx, ry, col: c.ell(X(0) + a * E, Y(b), rx * E, ry * E, col)   # highlights sit on the same side in both eyes
        line = lambda a, b, d, e, w, col, v=None: c.line(X(a), Y(b), X(d), Y(e), w, col, 1, v)
        poly([(-11, -4), (-6, -10), (4, -11), (11, -7), (11, 2), (6, 8), (-5, 8), (-9, 4)], (250, 248, 255))
        poly([(-11, -4), (-6, -10), (4, -11), (11, -7), (11, -4), (-10, -3)], (206, 198, 228))  # shadow of the lid
        ell(0, -.5, 7.4, 10, (44, 16, 84)); ell(0, 0, 6.3, 8.9, (92, 38, 160)); ell(0, 4, 4.8, 4.6, (160, 96, 230))
        ell(0, -1, 3, 4.6, (28, 10, 52)); ell(-2.6, -4.6, 2.7, 3, (255, 255, 255)); ell(2.6, 4.2, 1.4, 1.4, (234, 212, 255))
        poly([(-14, -15), (-14, -3), (-11, -5), (-6, -9.2), (4, -10.4), (11, -6), (17, -8), (17, -16)], SKIN)
        L = [(-12, -3, 1.2), (-8.5, -7, 2.4), (-2, -9.4, 3.2), (5, -9, 3.6), (11, -5, 3.6), (15.5, -7.6, .7)]
        for (a, b, w), (d, e, v) in zip(L, L[1:]):
            line(a, b, d, e, w, LASH, v); c.ell(X(d), Y(e), v / 2, v / 2, LASH)
        line(11, -5, 14, -2.2, 2.2, LASH, .5); line(11, -4, 10.4, 3, 1.6, LASH, .7)
        line(-4, 8.8, 6, 8.2, 1, (166, 92, 86))
        line(-7, -13.4, 2, -15, .9, (214, 146, 116)); line(2, -15, 10, -12, .9, (214, 146, 116))
        line(-9, -20, 2, -23, 1.5, (132, 56, 28), 1.9); line(2, -23, 13, -19, 1.9, (132, 56, 28), .7)
        for k in (0, 4.5):
            line(3 + k, 12.5, 1.2 + k, 16, 1.1, (246, 150, 132))
    c.line(48.6, 61, 49.8, 63.6, 1.2, (206, 130, 104)); c.line(49.8, 63.6, 47.8, 64.2, 1.2, (206, 130, 104), 1, .6)
    P = [(40.5, 73.6), (44, 76), (48, 76.8), (52, 76), (55.5, 73.6)]
    for a, b in zip(P, P[1:]):
        c.line(*a, *b, 1.3, (166, 62, 62))
    c.line(46.5, 80, 49.5, 80, .9, (226, 150, 124))


def build(model, T, C):
    C.update(COLOURS)
    OUTLINE = (14, 12, 30)
    BOX8 = [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]

    class Hair:
        """colour by strand and height: light at the crown of the head, dark tips. along: which coordinate runs along the strands"""
        def __init__(self, y0, y1, k=9.0, along=1, tone=1.0):
            self.y0, self.y1, self.k, self.along, self.tone = y0, y1, k, along, tone

        def at(self, p):
            t = min(1, max(0, (p[self.along] - self.y0) / (self.y1 - self.y0)))
            stops = ((.0, (160, 44, 16)), (.35, (210, 74, 20)), (.70, (242, 108, 34)), (.88, (255, 160, 82)), (1.0, (238, 104, 30)))
            for (a, ca), (b, cb) in zip(stops, stops[1:]):
                if t <= b:
                    f = (t - a) / (b - a)
                    c = [ca[k] + (cb[k] - ca[k]) * f for k in range(3)]
                    break
            q = self.tone + .13 * math.sin(math.atan2(p[0], p[2]) * self.k + p[1] * 3)
            return tuple(int(min(255, v * q)) for v in c) + (255,), 0

    def lift(m, start, keep, up=(0, .80, .52)):
        """turns the shading normals of the vertices made since `start` towards the light, for a clear, even tone"""
        for i in range(start, len(m.v)):
            q = m.v[i]
            if q[7:10] == OUTLINE:
                continue
            n = [q[3 + k] / 127 * keep + up[k] * (1 - keep) for k in range(3)]
            d = math.sqrt(sum(v * v for v in n)) or 1
            m.v[i] = q[:3] + tuple(round(v / d * 127) for v in n) + q[6:]

    def fine(m, start, k=.55):
        """thinner outline for the vertices made since `start`"""
        for i in range(start, len(m.v)):
            if m.v[i][7:10] == OUTLINE:
                m.v[i] = m.v[i][:6] + (max(1, int(m.v[i][6] * k)),) + m.v[i][7:]

    def shrink(m):
        m.v = [tuple(round(c * HEAD_SIZE, 4) for c in q[:3]) + q[3:] for q in m.v]

    def rings(m, R, mat, n=12, ink=.03, sharp=70, pleat=0.0, x=0.0):
        """closed shape from level ellipses (y, rx, rz, cz), bottom to top"""
        pts = []
        for y, rx, rz, cz in R:
            for k in range(n):
                a, q = 2 * math.pi * k / n, 1 + (pleat * (y - R[-1][0]) / (R[0][0] - R[-1][0]) if k % 2 else 0)
                pts.append((x + rx * q * math.sin(a), y, cz + rz * q * math.cos(a)))
        f = [(s * n + k, s * n + (k + 1) % n, s * n + n + (k + 1) % n, s * n + n + k) for s in range(len(R) - 1) for k in range(n)]
        m.part(pts, f + [tuple(range(n)), tuple(range(len(pts) - n, len(pts)))], mat, ink, 0, sharp)

    def front(R, x, y):
        """z of the front of such a shape at (x, y)"""
        for (a, rx, rz, cz), (b, sx, sz, dz) in zip(R, R[1:]):
            if y <= b:
                f = max(0, (y - a) / (b - a))
                rx, rz, cz = rx + (sx - rx) * f, rz + (sz - rz) * f, cz + (dz - cz) * f
                break
        return cz + rz * math.sqrt(max(0, 1 - (x / rx) ** 2))

    HEAD = [(.0, .024, .022, .098), (.025, .066, .058, .076), (.075, .110, .108, .042), (.14, .140, .143, .020), (.21, .152, .162, .006), (.30, .150, .164, 0), (.38, .100, .112, 0)]
    face_z = lambda x, y: front(HEAD, x, y)
    face = T("FACE", "z", FX, -FX, 0, FY)
    skin = lambda n, c: face if n.z > .2 and c.y < .31 else "skin"

    def lock(m, P, mat, lift=.012, thick=.03, ink=.03):
        """a pointed strand lying on the head; P: (x, y, half width), z follows the head unless given"""
        pts = []
        for k, p in enumerate(P):
            a, b = P[max(k - 1, 0)], P[min(k + 1, len(P) - 1)]
            dx, dy = b[0] - a[0], b[1] - a[1]
            d = math.hypot(dx, dy)
            nx, ny, w = -dy / d, dx / d, p[2]
            z = p[3] if len(p) > 3 else face_z(max(-.143, min(.143, p[0])), min(.35, p[1])) + lift
            t = thick * min(1, w / .02)
            pts += [(p[0] + nx * w, p[1] + ny * w, z - t * .25), (p[0], p[1], z + t), (p[0] - nx * w, p[1] - ny * w, z - t * .25), (p[0], p[1], z - t * .6)]
        f = [(s * 4 + q, s * 4 + (q + 1) % 4, s * 4 + 4 + (q + 1) % 4, s * 4 + 4 + q) for s in range(len(P) - 1) for q in range(4)]
        m.part(pts, f + [(0, 1, 2, 3), tuple(range(len(pts) - 4, len(pts)))], mat, ink, 0, 75)

    def curtain(m, cols, levels, tips, mat, thick=.05, ink=.03, top=.34):
        """long hair around the back. levels: (t, rx, rz, cz, a) with t 0 = top, 1 = tip, a = angle of the front edge"""
        pts = []
        for wall in (0, 1):
            for t, rx, rz, cz, a in levels:
                for k in range(cols + 1):
                    b = a + (2 * math.pi - 2 * a) * k / cols
                    y = top + (tips[k % len(tips)] * (1 if t > .95 else .95) - top) * t
                    q = thick * (1 - t * .85) if wall else 0
                    pts.append(((rx - q) * math.sin(b), y, cz + (rz - q) * math.cos(b)))
        n, L = cols + 1, len(levels)
        i = lambda w, l, k: w * L * n + l * n + k
        f = [(i(w, l, k), i(w, l, k + 1), i(w, l + 1, k + 1), i(w, l + 1, k)) for w in (0, 1) for l in range(L - 1) for k in range(cols)]
        f += [(i(0, l, k), i(0, l + 1, k), i(1, l + 1, k), i(1, l, k)) for l in range(L - 1) for k in (0, cols)]
        f += [(i(0, l, k), i(0, l, k + 1), i(1, l, k + 1), i(1, l, k)) for l in (0, L - 1) for k in range(cols)]
        m.part(pts, f, mat, ink, 0, 70)

    # outside of the hair, bottom to top: y, rx, rz, cz
    SHELL = [(-.55, .180, .095, -.112), (-.32, .218, .112, -.112), (-.14, .210, .138, -.092), (0, .190, .178, -.040), (.17, .186, .202, -.024),
             (.31, .180, .195, -.016), (.37, .160, .175, -.012), (.415, .114, .128, -.010), (.445, .046, .052, -.008)]

    def strand(m, P, mat, thick=.020, ink=.03):
        """a pointed strand lying on the outside of the hair; P: (angle, y, half width in radians, lift). Angle 0 = front, pi = back"""
        def at(a, y, off):
            for (y0, *e0), (y1, *e1) in zip(SHELL, SHELL[1:]):
                if y <= y1:
                    f = max(0, (y - y0) / (y1 - y0))
                    rx, rz, cz = (u + (v - u) * f for u, v in zip(e0, e1))
                    break
            return ((rx + off) * math.sin(a), y, cz + (rz + off) * math.cos(a))
        pts = []
        for a, y, w, up in P:
            t = thick * min(1, w / .08)
            pts += [at(a - w, y, up - t * .3), at(a, y, up + t), at(a + w, y, up - t * .3), at(a, y, up - t)]
        f = [(s * 4 + q, s * 4 + (q + 1) % 4, s * 4 + 4 + (q + 1) % 4, s * 4 + 4 + q) for s in range(len(P) - 1) for q in range(4)]
        m.part(pts, f + [(0, 1, 2, 3), tuple(range(len(pts) - 4, len(pts)))], mat, ink, 0, 60)

    # --- standing: head; the chin is at y 0 ------------------------------------------------------
    h = model("GIRL_HEAD")
    rings(h, HEAD, skin, 20, .022, 80)
    h.part([(-.011, .100, face_z(0, .10) - .004), (.011, .100, face_z(0, .10) - .004), (0, .150, face_z(0, .15) - .002), (0, .108, face_z(0, .108) + .017)],
           [(0, 1, 2), (0, 1, 3), (1, 2, 3), (2, 0, 3)], "skin", 0)   # nose
    lift(h, 0, .35)
    hair = Hair(-.50, .44)
    rings(h, [(.25, .158, .150, -.020), (.31, .176, .190, -.016), (.37, .158, .172, -.012), (.415, .112, .125, -.010), (.445, .045, .050, -.008)], hair, 20, .03, 80)
    curtain(h, 12, [(0, .150, .155, -.018, 1.20), (.23, .178, .194, -.024, 1.26), (.48, .180, .168, -.040, 1.48), (.68, .200, .126, -.092, 1.72), (1, .200, .090, -.112, 1.80)],
            [-.34, -.28], Hair(-.50, .44, tone=.72))
    # the back, in two layers of strands that part from the top of the head: long ones, then shorter ones over them
    n0 = len(h.v)
    for j in range(8):
        a = math.pi + (j - 3.5) * .37
        end, bend = (-.44, -.36, -.47, -.40, -.45, -.38, -.46, -.37)[j], (.05, -.04, .03, -.05, .05, -.03, .04, -.05)[j]
        strand(h, [(a, .26, .15, .000), (a, .08, .20, .006), (a + bend, -.10, .20, .010), (a + bend * .4, -.27, .15, .014), (a + bend * 2.6, end, .008, .020)],
               Hair(-.50, .44, 5, tone=(.88, 1.0)[j % 2]), .022)
    for j in range(7):
        a = math.pi + (j - 3) * .43
        end, bend = (-.02, -.13, -.05, -.17, -.07, -.14, -.01)[j], (-.06, .05, -.05, .05, -.05, .04, .06)[j]
        b = math.pi + (j - 3) * .40
        strand(h, [(b, .425, .20, -.004), (a, .36, .23, .008), (a, .22, .235, .014), (a + bend, .06, .16, .020), (a + bend * 2.4, end, .008, .026)],
               Hair(-.30, .445, 5, tone=(1.04, .94)[j % 2]), .020)
    fine(h, n0, .7)
    fr, n0 = Hair(-.04, .45, 14), len(h.v)
    lock(h, [(-.022, .425, .024), (.050, .375, .042), (.112, .300, .034), (.158, .235, .016), (.184, .205, .002)], fr, .014, .030)
    lock(h, [(-.022, .395, .024), (.036, .330, .038), (.088, .258, .029), (.132, .200, .013), (.158, .172, .002)], fr, .010, .026)
    lock(h, [(-.036, .425, .024), (-.094, .365, .042), (-.138, .280, .032), (-.162, .195, .017), (-.168, .13, .002)], fr, .014, .030)
    lock(h, [(-.040, .415, .016), (-.038, .345, .031), (-.018, .262, .026), (.004, .190, .014), (.014, .140, .002)], fr, .018, .028, 0)
    lock(h, [(-.060, .400, .016), (-.074, .325, .028), (-.074, .260, .018), (-.066, .210, .002)], fr, .010, .022, 0)
    lock(h, [(.010, .400, .016), (.030, .320, .024), (.042, .255, .015), (.046, .215, .002)], fr, .012, .020, 0)
    for s in (-1, 1):                 # strands framing the face, down to the chest
        lock(h, [(s * .150, .30, .024, .070), (s * .170, .18, .030, .078), (s * .168, .04, .028, .082), (s * .162, -.09, .020, .096), (s * .150, -.20, .002, .125)], Hair(-.30, .44, 14), 0, .030)
    lift(h, n0, .6); fine(h, n0)
    shrink(h)

    # --- eyelids, shown for a moment when she blinks -----------------------------------------------
    e = model("GIRL_LIDS")
    for s in (-1, 1):
        X = [s * (.0695 + u) for u in (-.036, -.019, 0, .019, .040)]
        z = lambda x, y, d=.004: (x, y, face_z(x, y) + d)
        for a, b in zip(X, X[1:]):
            for y0, y1 in ((.134, .165), (.165, .205)):
                e.panel([z(a, y0), z(b, y0), z(b, y1), z(a, y1)], "skin", (0, 0, 1))
        Y = (.158, .150, .147, .150, .158)
        for k in range(4):
            a, b, w = X[k], X[k + 1], .0045
            e.panel([z(a, Y[k] - w, .007), z(b, Y[k + 1] - w, .007), z(b, Y[k + 1] + w, .007), z(a, Y[k] + w, .007)], "lash", (0, 0, 1))
    lift(e, 0, .35)
    shrink(e)

    # --- standing: body, 1.6 m tall, feet at y 0, chin at y 1.36 ---------------------------------------
    JACKET = [(.845, .160, .116, 0), (.93, .142, .104, 0), (1.03, .116, .088, .002), (1.12, .130, .100, .006), (1.19, .136, .102, .006), (1.25, .136, .086, 0),
              (1.285, .100, .066, -.006), (1.31, .060, .048, -.010)]

    def on(R, P, d, dy=0):
        return [(x, y + dy, front(R, x, y) + d) for x, y in P]

    def slab(m, P, t, mat, ink):
        n = len(P)
        m.part(P + [(x, y, z - t) for x, y, z in P], [tuple(range(n)), tuple(range(n, 2 * n))] + [(k, (k + 1) % n, (k + 1) % n + n, k + n) for k in range(n)], mat, ink, 0, 50)

    def jacket(m, dy, R, n, detail):
        rings(m, [(y + dy, a, b, c) for y, a, b, c in R], "navy", n, .026, 60)
        rings(m, [(1.27 + dy, .044, .042, -.004), (1.33 + dy, .040, .040, -.002), (1.40 + dy, .042, .042, .006)], "skin", 10 if detail else 5, 0)
        # white shirt in the opening, its collar, a ribbon, then the lapels
        d = .009 if detail else .016
        V = [(1.302, .050), (1.27, .052), (1.235, .046), (1.19, .038), (1.14, .021), (1.090, .001)]
        for (y0, w0), (y1, w1) in zip(V, V[1:]):
            for s in (-1, 1):
                m.panel(on(R, [(0, y0), (s * w0, y0), (s * w1, y1), (0, y1)], d, dy), "shirt", (0, 0, 1))
        for s in (-1, 1):
            slab(m, on(R, [(s * .046, 1.292), (s * .098, 1.262), (s * .080, 1.196), (s * .006, 1.082), (s * .002, 1.108), (s * .040, 1.205)][::1], d + .012, dy) if not detail else
                 on(R, [(s * .036, 1.232), (s * .086, 1.208), (s * .010, 1.078), (s * .001, 1.102)], d + .012, dy), .010, "lapel", .016)
        if not detail:
            return
        for s in (-1, 1):
            slab(m, on(R, [(s * .050, 1.300), (s * .100, 1.264), (s * .080, 1.224), (s * .040, 1.236)], d + .013, dy), .010, "lapel", .016)
            slab(m, [(s * .004, 1.292, .058), (s * .040, 1.268, .062), (s * .058, 1.318, .030), (s * .040, 1.334, .034)], .008, "shirt", .014)
            n0 = len(m.v)
            slab(m, [(s * .006, 1.290, .076), (s * .046, 1.302, .074), (s * .050, 1.256, .076), (s * .006, 1.274, .078)], .014, "ribbon", .014)   # bow
            slab(m, [(s * .003, 1.274, .076), (s * .016, 1.272, .076), (s * .034, 1.196, .102), (s * .014, 1.190, .104)], .008, "ribbon", .012)
            lift(m, n0, .5)
        m.box(-.010, .010, 1.268, 1.296, .070, .090, "ribbon", .012)
        for y in (1.055, .985):       # buttons, seam of the opening, pockets, crest
            m.cyl("z", .012, y, front(R, .012, y) + .004, .011, .005, "brass", 8, .010)
        for a, b in ((1.085, 1.02), (1.02, .94), (.94, .85)):
            m.panel([(x, y, front(R, 0, y) + .0025) for x, y in ((-.0035, a), (.0015, a), (.0015, b), (-.0035, b))], "sock", (0, 0, 1))
        for s in (-1, 1):
            slab(m, on(R, [(s * .055, .945), (s * .115, .945), (s * .118, .918), (s * .055, .918)], .008), .008, "lapel", .010)
        slab(m, on(R, [(-.094, 1.188), (-.058, 1.188), (-.060, 1.160), (-.076, 1.146), (-.092, 1.160)], .008), .006, "brass", .008)

    b = model("GIRL")
    jacket(b, 0, JACKET, 18, True)
    rings(b, [(.475, .208, .184, 0), (.62, .190, .164, 0), (.76, .168, .140, 0), (.88, .138, .104, 0)], "skirt", 32, .026, 20, .11)   # to the knee
    for s, fz in ((-1, .020), (1, -.012)):
        leg = lambda R: [(y, a, a, c + fz) for y, a, c in R]
        rings(b, leg([(.39, .046, .006), (.45, .048, .008), (.56, .060, .004)]), "skin", 10, .020, 70, 0, s * .068)
        rings(b, leg([(.055, .031, -.010), (.10, .031, -.010), (.20, .041, -.012), (.30, .052, -.010), (.38, .047, .002), (.405, .050, .004)]), "sock", 10, .022, 70, 0, s * .068)
        x = s * .072                  # loafer
        f = [(-.046, .030, .062), (.0, .034, .070), (.055, .040, .056), (.115, .040, .042), (.152, .026, .030)]
        pts = [(x + q * w, y * t, z + fz) for z, w, y in f for q, t in ((-1, 0), (1, 0), (.72, 1), (-.72, 1))]
        b.part(pts, [(k * 4 + q, k * 4 + (q + 1) % 4, k * 4 + 4 + (q + 1) % 4, k * 4 + 4 + q) for k in range(4) for q in range(4)] + [(0, 1, 2, 3), (16, 17, 18, 19)], "shoe", .020, 0, 40)
    n0 = len(b.v)
    b.tube([(-.105, 1.262, -.002), (-.142, 1.236, 0), (-.166, 1.16, -.004), (-.190, 1.05, -.008), (-.208, .90, .028), (-.213, .845, .046)], [.028, .044, .046, .041, .036, .038], "navy", 10, .024)
    b.tube([(-.2155, .850, .044), (-.217, .832, .050)], .034, "shirt", 10, .014)

    def hand(m, P, fingers, thumb):
        """palm from 8 points, straight fingers"""
        m.part(P, BOX8, "skin", .014, .005)
        for p, q in fingers:
            m.tube([p, tuple((a + c) / 2 for a, c in zip(p, q)), q], [.0095, .0090, .0065], "skin", 5, .010)
        m.tube(thumb, [.0105, .0095, .007], "skin", 5, .010)
    hand(b, [(-.228, .838, .032), (-.206, .838, .032), (-.206, .838, .072), (-.228, .838, .072), (-.230, .765, .036), (-.212, .765, .036), (-.212, .765, .088), (-.230, .765, .088)],
         [((-.221, .770, .043 + k * .0125), (-.216, .690 + abs(k - 1.6) * .010, .050 + k * .0125)) for k in range(4)], [(-.212, .815, .072), (-.204, .785, .094), (-.204, .755, .098)])
    lift(b, n0, .75)

    a = model("GIRL_ARM")             # her right arm, raised; origin at the shoulder
    a.tube([(-.048, .004, -.002), (-.012, -.020, 0), (.020, -.080, .014), (.082, -.178, .045), (.126, -.055, .110), (.140, .010, .128)], [.028, .044, .046, .042, .037, .038], "navy", 10, .024)
    a.tube([(.139, .004, .1265), (.143, .022, .132)], .034, "shirt", 10, .014)
    hand(a, [(.124, .016, .122), (.166, .016, .122), (.166, .016, .144), (.124, .016, .144), (.118, .090, .134), (.172, .088, .134), (.172, .088, .152), (.118, .090, .152)],
         [((.125 + k * .0135, .086, .143), (.112 + k * .0215, .160 - abs(k - 1.4) * .011, .146)) for k in range(4)], [(.124, .036, .138), (.102, .064, .146), (.094, .092, .148)])
    lift(a, 0, .75)

    # --- at the wheel: origin on the seat cushion ------------------------------------------------------
    q = model("GIRL_SEAT")
    jacket(q, -.80, [JACKET[k] for k in (0, 2, 4, 5, 7)], 8, False)
    for s in (-1, 1):
        q.tube([(s * .072, .085, -.02), (s * .085, .100, .40)], [.092, .070], "skirt", 5, .022)
        q.tube([(s * .125, .448, 0), (s * .185, .275, .13), (s * .140, .300, .34)], [.042, .042, .036], "navy", 5, .022)
        q.box(*sorted((s * .112, s * .160)), .275, .335, .335, .390, "skin", .014)
    q.tube([(.150 * math.cos(k * math.pi / 4), .290 + .140 * math.sin(k * math.pi / 4), .375 - .06 * math.sin(k * math.pi / 4)) for k in range(9)], .012, "black", 3, 0)

    k = model("GIRL_SEAT_HEAD")
    rings(k, [HEAD[0], HEAD[2], HEAD[4], HEAD[6]], skin, 10, 0, 80)
    lift(k, 0, .35)
    sh = Hair(-.12, .44)
    # The side the player sees while driving, a few pixels tall: a round, shiny head, a first layer of locks that ends at
    # the neck, then a wider one blown to the sides. Few black lines: at that size they would turn into stripes.
    rings(k, [(.20, .156, .140, -.020), (.31, .172, .172, -.008), (.39, .132, .134, -.004), (.445, .045, .050, -.004)], sh, 12, .028, 80)
    curtain(k, 12, [(0, .150, .150, -.018, 1.20), (.42, .166, .156, -.044, 1.40), (.72, .236, .150, -.110, 1.66), (1, .290, .130, -.185, 1.78)],
            [-.24, -.46, -.30, -.40], Hair(-.62, .40, 5, tone=.80), ink=.026)
    curtain(k, 10, [(0, .085, .098, -.012, 1.10), (.16, .166, .182, -.014, 1.10), (.40, .200, .216, -.022, 1.18), (.72, .194, .206, -.040, 1.34), (1, .214, .216, -.072, 1.46)],
            [.10, -.09, .05, -.05], Hair(-.16, .46, 5, tone=1.08), ink=.022, top=.428)
    for j in range(5):                # partings, and shine between them
        a = math.pi + (j - 2) * .52
        strand(k, [(math.pi + (j - 2) * .36, .385, .02, .012), (a, .25, (.08, .12, .08, .11, .08)[j], .020), (a + (.05, -.05)[j % 2], .05, .008, .026)],
               Hair(-.16, .46, 5, tone=(.80, 1.25)[j % 2]), .010, 0)
    for s in (-1, 1):                 # locks that fly out on both sides
        for y, w, out, end, back, tone in ((.10, .050, .330, .02, -.20, 1.0), (.00, .055, .385, -.13, -.26, .86), (-.12, .055, .350, -.30, -.30, .95)):
            lock(k, [(s * .120, y + .06, w * .8, -.12), (s * .200, y + .01, w, -.17), (s * (out + .17) / 2, (y + end) / 2 - .01, w * .7, -.21), (s * out, end + (.03 if s > 0 else 0), .003, back)],
                 Hair(-.50, .30, 5, tone=tone), 0, .030, .022)
    n0 = len(k.v)
    for P in ([(-.02, .41, .025), (.08, .34, .055), (.168, .21, .004)], [(-.035, .42, .025), (-.115, .32, .055), (-.166, .13, .004)], [(-.04, .40, .02), (-.02, .28, .03), (.014, .14, .003)]):
        lock(k, P, sh, .016, .026, 0)
    lift(k, n0, .6)
    shrink(k)
