"""What replaces the tunnel between two places (passages.h): an avenue of cherry trees, a row of great torii, a bridge in the
mist, a glass tunnel under the sea. On the main texture. Road along z, seen from -z; half width inside: TUBE_HW in scenery.h."""
import math

HW = 9.55
LEFT, RIGHT = -HW, 17.6  # the bridge carries the other carriageway too
_n = None


def hill(m, near, far, top=17.0, x0=-13.8, x1=22.8):
    """the slopes of the tunnel's hill, with other colours"""
    R = [(-95, -10, 34), (-58, 13, 22), (-35, 21, 10), (x0, 19, 1.2), (4.5, 27, 7), (x1, 19, 1.2), (45, 22, 10), (70, 12, 24), (110, -10, 36)]
    for (a, y0, z0), (b, y1, z1) in zip(R, R[1:]):
        inner = a >= x0 and b <= x1
        lo = top - .4 if inner else -12
        m.panel([(a, lo, z0 if not inner else .9), (b, lo, z1 if not inner else .9), (b, y1, z1), (a, y0, z0)], near if (a + b) < 0 or inner else far, (0, .2, -1))
        m.panel([(a, y0, z0), (b, y1, z1), (b * 1.05, y1 + 6, z1 + 22), (a * 1.05, y0 + 6, z0 + 22)], far if (a + b) < 0 or inner else near, (0, .8, -1))


def ring(cx, r, wall, rise, n=8):
    return [(cx - r, -1)] + [(cx - r * math.cos(math.pi * k / n), wall + rise * math.sin(math.pi * k / n)) for k in range(n + 1)] + [(cx + r, -1)]


def front(m, mat, top=17.0, x0=-13.8, x1=22.8):
    """a flat wall round the two openings: the road's and the other carriageway's"""
    for pts, a, b in ((ring(0, HW, 6.6, 7.13), x0, 9.78), (ring(14.4, 4.3, 6.6, 3.96), 9.78, x1)):
        f = lambda x: a + (b - a) * (x - pts[0][0]) / (pts[-1][0] - pts[0][0])
        m.panel([(a, -1, 0), (pts[0][0], -1, 0), (*pts[1], 0), (a, top, 0)], mat, (0, 0, -1))
        for p, q in zip(pts[1:-2], pts[2:-1]):
            m.panel([(*p, 0), (*q, 0), (f(q[0]), top, 0), (f(p[0]), top, 0)], mat, (0, 0, -1))
        m.panel([(pts[-1][0], -1, 0), (b, -1, 0), (b, top, 0), (*pts[-2], 0)], mat, (0, 0, -1))


def blossom(m, x, y, z, r, col=(255, 255, 255), ink=.05, sub=1):
    T = _n.T
    m.ball(x, y, z, r, .78, lambda n, c: T("BLOSSOM", "z", x - r, x + r, y - r, y + r, col) if abs(n.z) > .5 else
           T("BLOSSOM", "x", z - r, z + r, y - r, y + r, col) if abs(n.x) > .5 else T("BLOSSOM", "y", x - r, x + r, z - r, z + r, col), sub, ink, .10)


def gate(m, w, h, r, z=0.0, ink=.06):
    """a torii across the road"""
    for s in (-1, 1):
        m.tube([(s * (w + .35), -.2, z), (s * w, h, z)], [r, r * .84], "flap", 8, ink)
        m.cyl("y", s * (w + .34), .45, z, r * 1.25, .75, "black", 8, ink)
    m.box(-w - .9, w + .9, h * .84, h * .84 + r * 1.5, z - r * .55, z + r * .55, "flap", ink)
    n, pts = 4, []
    for k in range(-n, n + 1):  # curved top beam
        x, up = k / n * (w + 2.0), h + (k / n) ** 2 * r * 1.6
        pts += [(x, up, z - r), (x, up, z + r), (x, up + r * 2.2, z + r * 1.3), (x, up + r * 2.2, z - r * 1.3)]
    f = [(k * 4 + q, k * 4 + (q + 1) % 4, k * 4 + 4 + (q + 1) % 4, k * 4 + 4 + q) for k in range(2 * n) for q in range(4)] + [(0, 1, 2, 3), tuple(8 * n + q for q in range(4))]
    m.part(pts, f, lambda a, c: "black" if a.y > .6 else "flap", ink)


def build(ns, new):
    global _n
    _n = ns
    # ---- cherry trees
    m = new("PS_GROVE")
    F = lambda c: _n.T("BLOSSOM", "z", -40, 40, -14, 30, c)
    hill(m, F((206, 176, 222)), F((170, 144, 200)))
    front(m, F((150, 122, 184)), 17.4)
    for k in range(9):  # round the opening, then a second row behind
        a = math.pi * (k + .1) / 8.2
        x, y = -math.cos(a) * 11.6, 6.4 + math.sin(a) * 8.6
        blossom(m, x, y, -.6 - (k % 2) * .9, 3.1 + (k * 7 % 3) * .35)
    for x, y, r in ((-14.6, 3.4, 3.4), (-17.8, 7.6, 3.9), (-14.8, 13.6, 4.0), (-7, 18.2, 4.0), (1.5, 19.4, 4.2), (10.8, 17.4, 4.0), (19.6, 14.4, 4.2), (22.6, 8.4, 4.0), (21.2, 3.2, 3.2), (15.6, 12.6, 3.0),
                    (-22, 12.4, 4.6), (-25, 4.6, 4.4), (-12, 21.6, 4.6), (-3, 24, 4.8), (7, 23.6, 4.8), (15.6, 20, 4.6), (26, 15.6, 4.8), (28.6, 6.4, 4.6), (-33, 10, 5.4), (36, 12.4, 5.6)):
        blossom(m, x, y, .8, r, (232, 216, 236))
    for x in (-12.6, 12.0):
        m.tube([(x, -1, -2), (x * .97, 3.4, -1.8), (x * .90, 7.4, -1.2)], [.62, .46, .30], "trunk", 7, .07)
    m = new("PS_CHERRY")  # one pair of trees over the road, every twelve metres
    for s in (-1, 1):
        m.tube([(s * 9.9, 0, 0), (s * 9.3, 3.4, .2), (s * 8.0, 6.6, 0), (s * 5.2, 9.2, -.3)], [.46, .36, .26, .14], "trunk", 5, .05)
        m.tube([(s * 9.3, 3.4, .2), (s * 9.0, 6.4, 2.6), (s * 7.2, 9.2, 4.2)], [.24, .17, .08], "trunk", 4, 0)
        for x, y, z, r, c in ((9.6, 7.4, .8, 2.3, 255), (7.0, 10.6, -.6, 2.6, 246), (9.0, 9.2, 5.4, 2.6, 236), (3.2, 12.8, 2.4, 2.5, 246), (6.0, 11.8, 7.4, 2.5, 238)):
            blossom(m, s * x, y, z + (s > 0) * 1.4, r, (c, c - 6, c), .045)
    m = new("PS_LANTERNS")  # a string of paper lanterns across the road
    n = 8
    q = [(-9 + 18 * k / n, 10.4 - 2.1 * (1 - (2 * k / n - 1) ** 2), 0) for k in range(n + 1)]
    m.tube(q, .035, "black", 3, 0)
    for k in range(1, n):
        x, y, _ = q[k]
        m.cyl("y", x, y - .62, 0, .36, .40, "sodium" if k % 2 else "lamp", 5, .05)
        m.box(x - .15, x + .15, y - .24, y - .1, -.15, .15, "black", 0)
    # ---- torii
    m = new("PS_SHRINE")
    hill(m, "hill2", "hill")
    front(m, "hill2", 17.4)
    gate(m, 11.0, 13.6, .82, -2.4, .10)
    for s in (-1, 1):  # stone lanterns
        x = s * 14.4 if s < 0 else 13.3
        m.box(x - .9, x + .9, -1, .6, -5.4, -3.6, "concrete", .06); m.box(x - .34, x + .34, .6, 2.6, -4.84, -4.16, "concrete", .05)
        m.box(x - .72, x + .72, 2.6, 3.9, -5.2, -3.8, lambda a, c: "lamp" if abs(a.y) < .5 else "concrete", .05)
        m.box(x - 1.15, x + 1.15, 3.9, 4.7, -5.65, -3.35, "grey", .06, top=(.8, .8, .8))
    m = new("PS_GATE")
    gate(m, 8.95, 12.3, .42)
    # ---- bridge
    m = new("PS_TOWER")
    legs = (LEFT - 1.6, RIGHT + 1.4)
    for x in legs:
        m.box(x - 1.05, x + 1.05, -40, 40, -1.4, 1.4, "flap", .10, top=(.25, .3, .3))
        m.box(x - .34, x + .34, 40, 40.7, -.34, .34, "red", 0)
    for y in (13.5, 25, 36):
        m.box(legs[0] + .9, legs[1] - .9, y, y + 1.7, -.95, .95, "flap", .09)
    for a, b in ((15.2, 25), (26.7, 36)):  # crossed bars
        for x0, x1 in (legs, legs[::-1]):
            m.tube([(x0, a, 0), (x1, b, 0)], .34, "flap", 4, .06)
    # ---- under the sea
    m = new("PS_RIB")  # one ring of the glass tunnel
    p = ring(0, HW - .05, 6.6, 7.1, 10)
    for a, b in zip(p[1:-2], p[2:-1]):
        i = lambda s: (s[0] * .965, s[1] - .30 * max(0, (s[1] - 6) / 7.7))
        A, B = i(a), i(b)
        m.panel([(*a, 0), (*b, 0), (*B, 0), (*A, 0)], "grey", (0, 0, -1))
        m.panel([(*A, 0), (*B, 0), (*B, .7), (*A, .7)], "dark", (-A[0] - B[0], -8, 0))
    for s in (-1, 1):
        m.panel([(s * HW, .98, 0), (s * HW, 6.6, 0), (s * HW * .965, 6.6, 0), (s * HW * .965, .98, 0)], "grey", (0, 0, -1))
        m.panel([(s * HW * .965, .98, 0), (s * HW * .965, 6.6, 0), (s * HW * .965, 6.6, .7), (s * HW * .965, .98, .7)], "dark", (-s, 0, 0))
    # flat fish on the glass, nose towards +z, lying in the plane x = 0 and seen from both sides
    def fish(name, body, mat, belly=None):
        m = new(name)
        for s in (-1, 1):
            m.panel([(0, y, z) for z, y in body[0]], mat, (s, 0, 0))
            for extra in body[1:]:
                m.panel([(s * .01, y, z) for z, y in extra], belly or mat, (s, 0, 0))
    fish("PS_FISH", [[(1.0, 0), (.55, .30), (-.1, .36), (-.7, .10), (-.7, -.10), (-.1, -.34), (.55, -.26)], [(-.62, 0), (-1.15, .36), (-1.0, 0), (-1.15, -.36)]], "sodium", "orange")
    fish("PS_RAY", [[(1.5, 0), (.5, .35), (-.6, 1.7), (-.4, .3), (-1.0, .06), (-3.0, 0), (-1.0, -.06), (-.4, -.3), (-.6, -1.7), (.5, -.35)]], "night2")
    m = new("PS_WHALE")  # a whale shark, whole length ten metres
    for s in (-1, 1):
        m.panel([(0, y, z) for z, y in ((5, .3), (4.6, .9), (2.5, 1.35), (-1, 1.1), (-4, .35), (-4, -.1), (-1, -.7), (2.5, -.9), (4.7, -.45))], "blue", (s, 0, 0))
        m.panel([(s * .01, y, z) for z, y in ((4.7, -.45), (2.5, -.9), (-1, -.7), (-4, -.1), (-1, -.15), (2.5, -.25))], "cyan", (s, 0, 0))
        m.panel([(0, y, z) for z, y in ((-3.8, .2), (-5.6, 1.9), (-5.0, .1), (-5.5, -1.0))], "blue", (s, 0, 0))
        m.panel([(0, y, z) for z, y in ((.2, 1.2), (-1.4, 2.2), (-1.1, 1.05))], "blue", (s, 0, 0))
        m.panel([(s * .02, y, z) for z, y in ((2.2, -.5), (.6, -1.9), (1.0, -.5))], "night2", (s, 0, 0))
        for k in range(16):
            z, y = 3.6 - (k // 2) * .85, .75 - (k % 2) * .5 - (k // 2) * .03
            m.panel([(s * .02, y - .1, z), (s * .02, y, z + .1), (s * .02, y + .1, z), (s * .02, y, z - .1)], "white", (s, 0, 0))
