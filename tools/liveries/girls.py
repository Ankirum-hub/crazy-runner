"""The five drivers' mascots of the itasha liveries, as SVG. Original characters drawn from scratch.
Space of a bust: face centre near (0, 0), chin at y = 78, y down, shoulders at the bottom (y about 230)."""
import math

INK = "#1c1428"
_id = [0]


def uid(p="k"):
    _id[0] += 1
    return p + str(_id[0])


def path(d, fill="none", stroke=INK, w=3.2, extra=""):
    return f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round" {extra}/>'


def flat(d, fill, extra=""):
    return f'<path d="{d}" fill="{fill}" {extra}/>'


def line(d, w=2.4, col=INK):
    return path(d, "none", col, w)


def clip(shape_d, inner):
    i = uid("c")
    return f'<clipPath id="{i}"><path d="{shape_d}"/></clipPath><g clip-path="url(#{i})">{inner}</g>'


def ell(x, y, rx, ry, fill, stroke="none", w=0, rot=0):
    return f'<ellipse cx="{x}" cy="{y}" rx="{rx}" ry="{ry}" fill="{fill}" stroke="{stroke}" stroke-width="{w}" transform="rotate({rot} {x} {y})"/>'


def spline(pts):
    """smooth curve through points (Catmull-Rom as cubic Beziers), without the first M"""
    s = ""
    for k in range(len(pts) - 1):
        a, b, c, d = pts[max(k - 1, 0)], pts[k], pts[k + 1], pts[min(k + 2, len(pts) - 1)]
        s += "C%.1f,%.1f %.1f,%.1f %.1f,%.1f " % (b[0] + (c[0] - a[0]) / 6, b[1] + (c[1] - a[1]) / 6, c[0] - (d[0] - b[0]) / 6, c[1] - (d[1] - b[1]) / 6, c[0], c[1])
    return s


def sides(spine, widths, f0=-1.0, f1=1.0):
    """points on both sides of a spine; f = -1 left edge .. 1 right edge"""
    L, R = [], []
    for k, (x, y) in enumerate(spine):
        a, b = spine[max(k - 1, 0)], spine[min(k + 1, len(spine) - 1)]
        dx, dy = b[0] - a[0], b[1] - a[1]
        n = math.hypot(dx, dy) or 1
        nx, ny = -dy / n, dx / n
        L.append((x + nx * widths[k] * f0, y + ny * widths[k] * f0)); R.append((x + nx * widths[k] * f1, y + ny * widths[k] * f1))
    return L, R


def ribbon_d(spine, widths, f0=-1.0, f1=1.0):
    L, R = sides(spine, widths, f0, f1)
    R = R[::-1]
    return "M%.1f,%.1f " % L[0] + spline(L) + "L%.1f,%.1f " % R[0] + spline(R) + "Z"


def tail(spine, widths, pal, shade=(.15, 1.0), lines=(-.35, .3), light=None, w=3.2):
    """a lock of hair along a spine: flat colour, one shade, ink lines"""
    base, dark, hi = pal
    d = ribbon_d(spine, widths)
    inner = flat(ribbon_d(spine, widths, *shade), dark)
    if light:
        inner += flat(ribbon_d(spine, widths, *light), hi)
    s = path(d, base, INK, w) + clip(d, inner)
    for f in lines:
        L, _ = sides(spine, widths, f, f)
        L = L[1:] if len(L) > 3 else L
        s += line("M%.1f,%.1f " % L[0] + spline(L), 1.9)
    return s + path(d, "none", INK, w)


def strand(a, tip, b, pal, bend=0.0, sh=.42, w=3.0):
    """one pointed lock of a fringe hanging from a..b to its tip. bend: sideways bulge"""
    base, dark, _ = pal
    q = lambda p, k: ((p[0] + tip[0]) / 2 + bend + k, p[1] * .42 + tip[1] * .58)
    c1, c2 = q(a, (a[0] - tip[0]) * .22), q(b, (b[0] - tip[0]) * .22)
    d = f"M{a[0]},{a[1]} Q{c1[0]:.1f},{c1[1]:.1f} {tip[0]},{tip[1]} Q{c2[0]:.1f},{c2[1]:.1f} {b[0]},{b[1]} Z"
    m = (b[0] + (a[0] - b[0]) * sh, b[1] + (a[1] - b[1]) * sh)
    c3 = q(m, (m[0] - tip[0]) * .2)
    dd = f"M{m[0]},{m[1]} Q{c3[0]:.1f},{c3[1]:.1f} {tip[0]},{tip[1]} Q{c2[0]:.1f},{c2[1]:.1f} {b[0]},{b[1]} Z"
    return path(d, base, INK, w) + flat(dd, dark) + path(d, "none", INK, w)


def shine(pts, col, w=5):
    """broken band of light across the hair: short upright dashes"""
    return "".join(line(f"M{x},{y} q{dx},{h * .5} {dx * .6},{h}", w, col) for x, y, h, dx in pts)


def eye(s, iris, look=(0, 0), wide=1.0, lid=0.0, wing=9):
    """s: -1 = on the left of the picture. iris: (dark, mid, light). lid: 0 open .. 1 half closed"""
    x, y = s * 33, 14
    h = 24 * wide
    top = y - h * (1 - .55 * lid)
    out, inn = x + s * 21, x - s * 18
    white = f"M{inn},{y - 6} Q{x - s * 8},{top - 3} {x + s * 4},{top} Q{x + s * 17},{top + 2} {out},{y - 3} Q{x + s * 17},{y + 20} {x + s * 2},{y + 23} Q{x - s * 13},{y + 20} {inn},{y - 6} Z"
    ix, iy = x + look[0] - s * 0.5, y + look[1]
    g = uid("g")
    s_ = f'<linearGradient id="{g}" x1="0" y1="0" x2="0" y2="1"><stop offset=".12" stop-color="{iris[0]}"/><stop offset=".55" stop-color="{iris[1]}"/><stop offset="1" stop-color="{iris[2]}"/></linearGradient>'
    inner = flat(f"M{x - 40},{top - 10} h80 v{18} h-80 Z", "#cfc6e2")
    inner += ell(ix, iy, 15, 22.5, f"url(#{g})", INK, 2.6) + ell(ix, iy + 1, 6, 9.5, iris[0])
    inner += flat(f"M{ix - 10},{iy + 11} Q{ix},{iy + 23} {ix + 10},{iy + 11} Q{ix},{iy + 17} {ix - 10},{iy + 11}Z", iris[2])
    s_ += flat(white, "#ffffff") + clip(white, inner)
    s_ += ell(ix - 6, iy - 9, 5.6, 6.6, "#ffffff") + ell(ix + 7, iy + 9, 2.8, 3.2, "#ffffff")
    # upper lash: thick, with a wing outwards
    s_ += flat(f"M{inn - s * 2},{y - 4} Q{x - s * 9},{top - 8} {x + s * 4},{top - 5.5} Q{x + s * 18},{top - 4} {out + s * wing},{y - 7 - wing * .4} Q{out + s * 1},{y - 5} {out + s * 1.5},{y + 5} Q{out - s * 5},{top + 8} {x + s * 4},{top + 2.5} Q{x - s * 9},{top + 1} {inn - s * 2},{y - 4} Z", INK)
    s_ += line(f"M{x - s * 9},{y + 22.5} Q{x + s * 4},{y + 25.5} {x + s * 14},{y + 18}", 2)
    s_ += line(f"M{x - s * 11},{top - 11} Q{x + s * 5},{top - 15} {x + s * 18},{top - 8}", 1.7)
    return s_


def brow(s, dy=0, tilt=0, col=INK):
    return line(f"M{s * 17},{-29 + dy - tilt} Q{s * 32},{-38 + dy} {s * 50},{-29 + dy + tilt}", 3, col)


FACE = "M-65,-40 C-67,0 -61,28 -45,47 C-31,63 -12,77 0,78 C12,77 31,63 45,47 C61,28 67,0 65,-40 C50,-80 -50,-80 -65,-40 Z"
SKIN, SKIN_D, BLUSH = "#ffe6d6", "#f2b9aa", "#ff9d9d"


def head(iris, mouth, brows, blush=.55, skin=(SKIN, SKIN_D), **k):
    s = "".join(path(f"M{q * 62},4 C{q * 74},-8 {q * 80},4 {q * 74},20 C{q * 71},30 {q * 63},32 {q * 59},28 Z", skin[0]) + line(f"M{q * 66},8 Q{q * 73},8 {q * 69},20", 1.7) for q in (-1, 1))
    s += path(FACE, skin[0]) + clip(FACE, flat("M-80,-90 H80 V-34 Q40,-20 0,-24 Q-40,-20 -80,-34 Z", skin[1]))
    s += "".join(ell(q * 42, 42, 12, 6, BLUSH, rot=0).replace("/>", f' opacity="{blush}"/>') for q in (-1, 1))
    s += "".join(line(f"M{q * 42 + d - 1.5},45 l3,-6", 1.6, "#e8707c") for q in (-1, 1) for d in (-5, 1, 7))
    s += eye(-1, iris, **k) + eye(1, iris, **k) + line("M1,37 l2,3", 2.2, "#a8584f") + mouth + "".join(brow(q, *brows) for q in (-1, 1))
    return s


NECK = "M-19,58 L-20,104 Q0,122 20,104 L19,58 Z"


def neck(skin=(SKIN, SKIN_D)):
    return path(NECK, skin[0]) + clip(NECK, flat("M-30,50 H30 V84 Q0,98 -30,78 Z", skin[1]))


SMILE = path("M-13,53 Q0,57 13,53 Q10,68 0,68.5 Q-10,68 -13,53 Z", "#b23a4c", INK, 2.3) + flat("M-7,64 Q0,58 7,64 Q3,68 0,68 Q-3,68 -7,64Z", "#ff8d92")
GRIN = path("M-16,52 Q0,58 17,50 Q14,66 1,67 Q-12,67 -16,52 Z", "#ffffff", INK, 2.4) + line("M-13,59 Q1,64 14,57", 1.3, "#b0a4c0")
SOFT = line("M-9,57 Q0,62 9,56", 2.5)
SMALL = line("M-6,58 Q0,56 6,58", 2.5)
WAVY = path("M-9,56 Q-4,52 0,56 Q5,59 10,55 Q8,64 0,64 Q-8,64 -9,56 Z", "#b23a4c", INK, 2.2)


def bow(x, y, k, col, dark, rot=0, knot=None, edge=None):
    """ribbon bow; edge: colour of a checkered border"""
    s = ""
    for q in (-1, 1):
        loop = f"M0,0 C{q * 14},-26 {q * 46},-34 {q * 54},-20 C{q * 58},-6 {q * 56},14 {q * 48},22 C{q * 34},26 {q * 14},14 0,0 Z"
        end = f"M0,0 L{q * 14},12 L{q * 30},50 L{q * 17},44 L{q * 7},54 L{q * 1},14 Z"
        s += path(end, dark, INK, 3 / k)
        s += path(loop, col, INK, 3 / k)
        inner = flat(f"M0,0 C{q * 20},4 {q * 40},4 {q * 58},-2 L{q * 58},40 L0,30 Z", dark)
        if edge:
            for n in range(6):
                inner += f'<rect x="{q * 45 - 5}" y="{-34 + n * 10}" width="10" height="5" fill="{edge}" transform="skewY({q * -4})"/>'
        s += clip(loop, inner) + path(loop, "none", INK, 3 / k) + line(f"M{q * 10},-4 Q{q * 22},-12 {q * 32},-13", 2 / k) + line(f"M{q * 10},3 Q{q * 22},6 {q * 30},11", 2 / k)
    s += path("M-9,-9 Q0,-13 9,-9 Q12,0 9,9 Q0,13 -9,9 Q-12,0 -9,-9 Z", knot or col, INK, 3 / k)
    return f'<g transform="translate({x} {y}) rotate({rot}) scale({k})">{s}</g>'


def cap(pal, top=-104, w=76, base=-22):
    """hair over the skull; the fringe locks hang below it"""
    d = f"M{-w},{base} C{-w - 6},{top * .72:.0f} {-w * .55:.0f},{top} 0,{top} C{w * .55:.0f},{top} {w + 6},{top * .72:.0f} {w},{base}"
    return d


def skull(pal, extra="", **k):
    d = cap(pal, **k)
    low = d + f" Q40,-58 0,-60 Q-40,-58 {-k.get('w', 76)},{k.get('base', -22)} Z"
    return flat(low, pal[0]) + clip(low, extra) + line(d, 3.4)


def torso(col, dark, w=104, y=226, neckw=24):
    d = f"M{-neckw},92 C-50,104 {-w + 8},108 {-w},140 L{-w - 8},{y} L{w + 8},{y} L{w},140 C{w - 8},108 50,104 {neckw},92 Q0,112 {-neckw},92 Z"
    return d, path(d, col) + clip(d, flat(f"M{-w - 20},100 L{-w * .72:.0f},140 L{-w * .62:.0f},{y} H{-w - 20} Z M{w + 20},100 L{w * .72:.0f},140 L{w * .62:.0f},{y} H{w + 20} Z", dark)) + path(d)


def checks(x0, y0, n, m, s, a="#ffffff", b="#1f1a2c"):
    return "".join(f'<rect x="{x0 + i * s}" y="{y0 + j * s}" width="{s + .3}" height="{s + .3}" fill="{a if (i + j) % 2 else b}"/>' for i in range(n) for j in range(m))


# ---- the five ------------------------------------------------------------------------------------
def kurumi():
    """black twin tails, twin turbo: racing jacket, turbo snails holding the bows"""
    P = ("#34304a", "#1f1b30", "#7f79a8")
    pink, pd = "#ff3f8e", "#c51e68"
    back = ""
    for q in (-1, 1):
        sp = [(q * 70, -74), (q * 112, -84), (q * 142, -40), (q * 146, 30), (q * 132, 100), (q * 150, 172)]
        back += tail([(q * 78, -70), (q * 112, -52), (q * 120, 20), (q * 106, 84), (q * 112, 140)], [8, 22, 24, 17, 1], P, shade=(-1, 1), lines=())
        back += tail(sp, [9, 25, 32, 31, 22, 1], P, shade=(-1.0, -.35) if q > 0 else (.35, 1.0), light=(.45, .62) if q > 0 else (-.62, -.45))
    back += flat("M-70,-40 L-64,70 Q-40,96 -18,88 L18,88 Q40,96 64,70 L70,-40 Z", P[1])
    d, body = torso("#2a2638", "#191524")
    body += clip(d, flat("M-112,150 L-60,122 L-48,226 L-120,226 Z M112,150 L60,122 L48,226 L120,226 Z", pink) + flat("M-34,100 L0,150 L34,100 L22,240 L-22,240 Z", "#f4f1fa")
                 + checks(-24, 176, 6, 3, 8) + line("M0,150 V230", 2.4) + line("M-60,122 L-48,226 M60,122 L48,226", 2.6)) + path(d)
    body += "".join(path(f"M{q * 22},88 L{q * 46},104 L{q * 22},142 L0,118 Z", pink) for q in (-1, 1))
    body += f'<circle cx="78" cy="162" r="13" fill="#ffd23c" stroke="{INK}" stroke-width="2.6"/><text x="78" y="168" font-family="Arial Black" font-size="16" text-anchor="middle" fill="{INK}">2</text>'
    face = head(("#5a0f3a", "#e0287a", "#ff9cc4"), GRIN, (2, -4))
    front = "".join([strand((-74, -40), (-70, 74), (-48, -56), P, -5), strand((48, -56), (70, 74), (74, -40), P, 5, .6),
                     strand((-68, -58), (-50, -6), (-34, -76), P, -3), strand((68, -58), (52, -6), (34, -76), P, 3), strand((-46, -76), (-26, 4), (-8, -78), P, -3),
                     strand((8, -78), (30, 0), (48, -74), P, 3), strand((-20, -80), (4, 8), (20, -80), P, 2)])
    front += skull(P, shine([(-52, -76, 13, -4), (-40, -82, 15, -3), (-29, -84, 11, -2), (28, -86, 13, 2), (39, -82, 15, 3), (50, -77, 12, 4)], P[2], 4.5) + line("M0,-106 Q-3,-84 2,-66", 2))
    for q in (-1, 1):
        front += bow(q * 74, -84, .78, pink, pd, q * 24, edge="#ffffff")
        front += f'<g transform="translate({q * 74} -84) scale({q} 1)">' + ell(0, 0, 11, 11, "#c9cde0", INK, 2.6) + path("M4,-10 L20,-12 L20,-2 L10,0", "#c9cde0", INK, 2.6) + ell(0, 0, 5, 5, INK) + ell(0, 0, 2, 2, "#ffffff") + "</g>"
    return back, neck() + body, face + front


def koharu():
    """blonde side tail, mechanic: goggles on the head, overalls, red neckerchief"""
    P = ("#ffd84e", "#e39c22", "#fff6bd")
    red, rd = "#e8343f", "#a81a30"
    back = tail([(-66, -70), (-112, -92), (-146, -44), (-138, 34), (-150, 104), (-126, 176)], [10, 27, 34, 33, 25, 1], P, shade=(.3, 1), light=(-.62, -.42))
    back += flat("M-68,-40 L-62,66 Q0,100 62,66 L68,-40 Z", P[1])
    d, body = torso("#f6f3ee", "#cfc7de")
    ov = "M-58,152 L58,152 L66,232 L-66,232 Z"
    body += clip(d, path("M-74,100 L-48,100 L-40,160 L-60,160 Z M74,100 L48,100 L40,160 L60,160 Z", "#2f6fb8") + path(ov, "#2f6fb8") + clip(ov, flat("M30,140 H80 V240 H36 Z", "#1f4c8c")) + path("M-24,178 H24 V214 H-24 Z", "#2f6fb8", INK, 2.4))
    body += "".join(ell(q * 50, 160, 6, 6, "#ffd23c", INK, 2.4) for q in (-1, 1)) + path(d)
    body += path("M-5,196 L-5,172 A11,11 0 0,1 -8,153 L-5,163 L5,163 L8,153 A11,11 0 0,1 5,172 L5,196 Z", "#c9cde0", INK, 2.2)  # spanner in the pocket
    body += path("M-24,88 L-50,106 L-26,132 L0,112 L26,132 L50,106 L24,88 Q0,110 -24,88 Z", "#ffffff") + bow(0, 122, .74, red, rd)
    face = head(("#0f4a3c", "#25a878", "#b4f7c8"), SMILE, (-3, 2), look=(1, 0))
    front = "".join([strand((-76, -36), (-66, 84), (-46, -56), P, -6), strand((46, -56), (68, 88), (76, -36), P, 6, .6), strand((56, -56), (56, 24), (72, -44), P, 6, .6),
                     strand((-66, -60), (-56, -2), (-30, -76), P, -4), strand((66, -60), (50, -8), (28, -76), P, 4), strand((-42, -76), (-34, 2), (-8, -78), P, -4),
                     strand((-14, -80), (-8, 0), (16, -80), P, 0), strand((4, -80), (28, 2), (44, -76), P, 5)])
    front += skull(P, flat("M40,-120 Q92,-70 80,-10 L60,-40 Q60,-80 40,-120Z", P[1]) + shine([(-56, -68, 12, -4), (-46, -74, 14, -3), (38, -76, 14, 3), (49, -71, 12, 4)], P[2], 5))
    front += path("M2,-102 C-10,-128 10,-146 34,-140 C18,-134 14,-120 16,-103 Z", P[0])  # one lock standing up
    band = "M-79,-66 Q0,-116 79,-66 L76,-52 Q0,-100 -76,-52 Z"
    front += path(band, "#5a4a44")
    for q in (-1, 1):
        front += ell(q * 27, -86, 24, 18, "#c9cde0", INK, 3, q * 12) + ell(q * 27, -86, 17, 12, "#57d3e8", INK, 2.4, q * 12) + line(f"M{q * 27 - 9},-84 l9,-9 M{q * 27 - 2},-81 l8,-8", 3, "#ffffff")
    front += path("M-5,-90 h10 v7 h-10 Z", "#8d90aa") + ell(-78, -74, 11, 13, red, INK, 3, -30)
    return back, neck() + body, face + front


def shiori():
    """blue hair in a low bun, huge scarf with a chequered end, winter jacket: the cold start"""
    P = ("#5b86c4", "#38578f", "#b9d8f4")
    back = ell(70, 50, 34, 36, P[0], INK, 3.2) + clip("M36,50 a34,36 0 1,0 68,0 a34,36 0 1,0 -68,0", flat("M60,96 Q110,90 100,20 Q100,70 50,76Z", P[1]) + line("M48,40 Q70,24 94,44 M46,56 Q70,44 98,60", 2))
    back += path("M68,30 L104,-10 A12,12 0 0,1 117,-28 L113,-16 L121,-9 L132,-13 A12,12 0 0,1 113,-1 L78,40 Z", "#c9cde0", INK, 2.6)  # spanner hairpin
    back += flat("M-68,-40 L-64,74 Q0,100 64,74 L68,-40 Z", P[1])
    d, body = torso("#e2703a", "#b04a24", 116)
    body += clip(d, line("M-124,164 Q-90,176 -50,166 M124,164 Q90,176 50,166 M-124,200 Q-90,212 -46,202 M124,200 Q90,212 46,202", 2.8) + flat("M-9,120 h18 v110 h-18 Z", "#7d3018")) + path(d)
    # scarf: two turns and a hanging end
    end = "M14,128 L62,122 L74,232 L22,236 Z"
    body += path(end, "#f6f3ee") + clip(end, flat("M0,120 h90 v28 h-90 Z", "#c93a44") + flat("M0,148 h90 v14 h-90 Z", "#23365e") + checks(12, 172, 8, 8, 9)) + path(end)
    face = head(("#2b2350", "#6c58b8", "#c8bcf6"), "", (4, 1, "#2c3f6c"), lid=.42, wing=11)
    scarf = ""
    for spine, wd in (([(-98, 108), (-50, 124), (0, 130), (52, 122), (100, 100)], [19, 25, 27, 25, 17]), ([(-84, 62), (-48, 84), (0, 94), (48, 84), (86, 58)], [16, 22, 23, 22, 16])):
        dd = ribbon_d(spine, wd)
        L, R = sides(spine, wd, -1.2, 1.2)
        bands, cols = "", ["#c93a44", "#f6f3ee", "#23365e", "#3f8f7a"]
        n = 9
        x0, x1 = spine[0][0] - 24, spine[-1][0] + 24
        for k in range(n):
            a, b = x0 + (x1 - x0) * k / n, x0 + (x1 - x0) * (k + 1) / n
            bands += flat(f"M{a:.0f},30 Q{a - 10:.0f},100 {a + 4:.0f},170 L{b + 5:.0f},170 Q{b - 9:.0f},100 {b + 1:.0f},30 Z", cols[k % 4])
        bands += flat(ribbon_d(spine, wd, .35, 1.1), "#1c1428", 'opacity=".28"') + flat(ribbon_d(spine, wd, -1.1, -.35) if False else "M0,0", "none")
        scarf += path(dd, "#c93a44") + clip(dd, bands) + path(dd) + line(f"M{spine[1][0]},{spine[1][1] + 2} q12,8 26,8 M{spine[3][0]},{spine[3][1]} q-10,8 -20,10", 2)
    front = "".join([strand((-76, -36), (-58, 86), (-44, -56), P, -10), strand((44, -56), (60, 86), (76, -36), P, 10, .6), strand((-70, -52), (-62, 6), (-34, -74), P, -5),
                     strand((70, -52), (62, 6), (40, -74), P, 5), strand((44, -78), (40, 2), (62, -62), P, 3), strand((-30, -82), (32, 2), (50, -76), P, 14, .3), strand((-50, -72), (-34, 0), (-16, -82), P, -6)])
    front += skull(P, shine([(-54, -70, 12, -4), (-44, -77, 14, -3), (-34, -81, 10, -2), (16, -88, 12, 2), (27, -86, 14, 3), (38, -82, 11, 4)], P[2], 4.5) + line("M-22,-104 Q-34,-88 -30,-68", 2.2))
    # snowflakes on the fringe
    front += "".join(f'<g transform="translate({x} {y}) scale({k})">' + "".join(f'<path d="M0,-9 V9" stroke="#ffffff" stroke-width="3" stroke-linecap="round" transform="rotate({a})"/>' for a in (0, 60, 120)) + "</g>" for x, y, k in ((-58, -44, .9), (6, -98, .8), (58, -58, .7)))
    puff = "".join(ell(x, y, r, r * .8, "#ffffff") for x, y, r in ((-104, 26, 13), (-120, 16, 10), (-132, 4, 7)))  # breath in the cold
    return back, neck() + body, face + scarf + front + f'<g opacity=".9">{puff}</g>'


def lune():
    """silver-haired witch of the night roads: hat with a speedometer brooch"""
    P = ("#e6e9fb", "#aeb2de", "#ffffff")
    v, vd, vl = "#3d2c6e", "#271a4c", "#7a58c8"
    back = tail([(-54, -30), (-92, 30), (-104, 100), (-96, 160), (-124, 226)], [22, 34, 37, 33, 4], P, shade=(.35, 1), lines=(-.45, 0, .4))
    back += tail([(54, -30), (92, 30), (104, 100), (96, 160), (124, 226)], [22, 34, 37, 33, 4], P, shade=(-1, -.35), lines=(-.45, 0, .4))
    back += flat("M-66,-40 L-60,96 L60,96 L66,-40 Z", P[1])
    d, body = torso(v, vd)
    body += clip(d, flat("M-22,96 L0,150 L22,96 Z", "#ffffff") + line("M-60,120 Q-40,180 -44,230 M60,120 Q40,180 44,230", 2.6) + "".join(ell(x, y, 2.6, 2.6, "#ffd86b") for x, y in ((-84, 170), (-70, 200), (80, 160), (70, 206), (-92, 210))))
    body += "".join(path(f"M{q * 24},88 L{q * 58},106 Q{q * 48},138 {q * 30},152 L0,124 Z", vl) + line(f"M{q * 22},98 L{q * 47},110 Q{q * 40},132 {q * 28},142", 2, "#ffd86b") for q in (-1, 1))
    body += path("M0,122 L-24,152 L-14,186 L0,146 L14,186 L24,152 Z", "#ffd86b") + ell(0, 134, 10, 10, "#54d3e6", INK, 2.6)
    face = head(("#1f2470", "#5a63e0", "#b9ecff"), SOFT, (-2, 1, "#77749c"), look=(0, -1))
    front = "".join([strand((-78, -34), (-74, 112), (-44, -56), P, -8), strand((44, -56), (74, 112), (78, -34), P, 8, .6), strand((-68, -56), (-54, 4), (-32, -76), P, -4),
                     strand((68, -56), (56, 4), (32, -76), P, 4), strand((-44, -76), (-30, 0), (-10, -78), P, -4), strand((-16, -80), (6, 10), (18, -80), P, 4), strand((12, -80), (32, 0), (48, -74), P, 4)])
    front += skull(P)
    for y in range(3):  # small plait on one side
        front += path(f"M62,{40 + y * 17} q13,4 9,17 q-14,6 -20,-2 q-2,-12 11,-15 Z", P[0], INK, 2.4)
    front += bow(66, 98, .34, vl, v)
    crown = "M-60,-82 C-54,-128 -36,-166 -10,-186 C14,-204 58,-208 92,-182 C70,-184 56,-176 52,-160 C50,-132 58,-106 62,-82 Q0,-58 -60,-82 Z"
    brim = "M-168,-50 C-150,-92 -70,-104 0,-102 C70,-104 150,-92 168,-50 C120,-74 60,-66 0,-64 C-60,-66 -120,-74 -168,-50 Z"
    under = "M-168,-50 C-120,-74 -60,-66 0,-64 C60,-66 120,-74 168,-50 C120,-50 60,-42 0,-42 C-60,-42 -120,-50 -168,-50 Z"
    front += path(under, vl) + path(crown, v) + clip(crown, flat("M20,-220 L110,-200 L70,-70 L30,-70 Q40,-140 20,-220Z", vd) + flat("M-80,-112 Q0,-88 80,-112 L84,-70 L-80,-70 Z", "#ffd86b") + line("M-80,-112 Q0,-88 80,-112", 2.6)) + path(crown)
    front += path(brim, v) + clip(brim, flat("M-170,-44 C-120,-80 -60,-76 0,-74 C60,-76 120,-80 170,-44 L170,-30 H-170Z", vd)) + path(brim)
    front += ell(0, -104, 21, 21, "#f6f3ff", INK, 3.2) + ell(0, -104, 16, 16, "#241a40")
    front += "".join(line(f"M{13 * math.cos(a):.1f},{-104 - 13 * math.sin(a):.1f} L{9.5 * math.cos(a):.1f},{-104 - 9.5 * math.sin(a):.1f}", 2, "#ffffff") for a in [math.radians(210 - 40 * k) for k in range(7)])
    front += line("M0,-104 L9,-112", 3, "#ff4a5c") + ell(0, -104, 2.8, 2.8, "#ff4a5c")
    front += path("M84,-184 a13,13 0 1,0 16,16 a10,10 0 1,1 -16,-16 Z", "#ffd86b", INK, 2.6)
    return back, neck() + body, face + front


def momoka():
    """pink hair, petrol station maid: dice in the hair, full service"""
    P = ("#ff9cc0", "#e0608f", "#ffe0ec")
    back = tail([(-52, -40), (-88, 20), (-98, 90), (-92, 160), (-104, 228)], [24, 34, 36, 34, 16], P, shade=(.3, 1), lines=(-.4, .05, .4))
    back += tail([(52, -40), (88, 20), (98, 90), (92, 160), (104, 228)], [24, 34, 36, 34, 16], P, shade=(-1, -.3), lines=(-.4, .05, .4))
    back += flat("M-68,-40 L-70,110 L70,110 L68,-40 Z", P[1])
    d, body = torso("#2c2a40", "#1b1a2a", 100)
    ap = "M-40,112 L40,112 L52,232 L-52,232 Z"
    body += clip(d, path(ap, "#ffffff") + clip(ap, flat("M26,100 H70 V240 H34 Z", "#d6d0ea")) + path(ap)) + path(d)
    for q in (-1, 1):  # frilled straps
        body += path(f"M{q * 30},100 q{q * 14},-6 {q * 20},4 q{q * 14},0 {q * 15},12 q{q * 12},4 {q * 9},16 q{q * 8},10 {q * 1},20 q{q * 4},12 {q * -6},20 L{q * 46},182 Q{q * 48},130 {q * 30},100 Z", "#ffffff") + line(f"M{q * 36},106 Q{q * 58},128 {q * 54},172", 2, "#a9a0c8")
    body += path("M-26,88 L-46,106 L-20,124 L0,110 L20,124 L46,106 L26,88 Q0,108 -26,88 Z", "#ffffff") + bow(0, 122, .72, "#25b6a4", "#14786f")
    body += '<g transform="translate(0 122)">' + ell(0, 0, 9, 9, "#ffffff", INK, 2.4) + line("M-8,0 H8 M0,0 V8", 2.4) + ell(0, 0, 2.6, 2.6, INK) + "</g>"
    body += f'<text x="0" y="196" font-family="Arial Black" font-size="21" text-anchor="middle" fill="#e0608f">FULL</text>'
    face = head(("#0c4560", "#1fa3c4", "#b2fbe6"), WAVY, (0, -5, "#8c3458"), look=(-1, -1), blush=.8)
    front = "".join([strand((-78, -34), (-72, 118), (-42, -58), P, -7), strand((42, -58), (72, 118), (78, -34), P, 7, .6), strand((-68, -56), (-54, 2), (-34, -76), P, -3), strand((68, -56), (54, 2), (34, -76), P, 3),
                     strand((-46, -76), (-28, 6), (-12, -80), P, -2), strand((12, -80), (30, 4), (46, -76), P, 2), strand((-20, -82), (2, 18), (22, -82), P, 0)])
    front += skull(P, shine([(-54, -66, 11, -4), (-43, -72, 13, -3), (30, -78, 13, 2), (41, -74, 13, 3), (52, -68, 11, 4)], P[2], 5))
    # frilled headband
    fr = "M-84,-58 "
    n = 9
    pts = [(-84 + 168 * k / n, -58 - 62 * math.sin(math.pi * k / n)) for k in range(n + 1)]
    for k in range(n):
        a, b = pts[k], pts[k + 1]
        mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
        l = math.hypot(mx, my + 20)
        fr += f"Q{mx + mx / l * 26:.1f},{my + (my + 20) / l * 26:.1f} {b[0]:.1f},{b[1]:.1f} "
    fr += "L74,-52 Q0,-138 -74,-52 Z"
    front += path(fr, "#ffffff") + line("M-79,-54 Q0,-146 79,-54", 4.5, "#25b6a4") + "".join(line(f"M{x:.0f},{y - 3:.0f} l{x * .07:.1f},-9", 1.8, "#a9a0c8") for x, y in pts[1:-1])
    for x, y, r, dots in ((-76, -34, -14, ((-6, -6), (6, 6), (0, 0))), (-88, -8, 12, ((-6, -6), (6, 6), (6, -6), (-6, 6)))):  # fuzzy dice
        front += f'<g transform="translate({x} {y}) rotate({r})">' + path("M-12,-12 h24 v24 h-24 Z", "#ffffff", INK, 3) + "".join(ell(a, b, 2.7, 2.7, INK) for a, b in dots) + "</g>"
    return back, neck() + body, face + front


GIRLS = dict(
    kurumi=dict(name="KURUMI", tag="TWIN TURBO", jp="胡桃", col=("#ff3f8e", "#2a2638", "#ffd23c"), draw=kurumi),
    koharu=dict(name="KOHARU", tag="SIDE DRIFT", jp="小春", col=("#e8343f", "#2f6fb8", "#ffd84e"), draw=koharu),
    shiori=dict(name="SHIORI", tag="COLD START", jp="詩織", col=("#3f8f7a", "#23365e", "#e2703a"), draw=shiori),
    lune=dict(name="LUNE", tag="NIGHT WITCH", jp="月魔女", col=("#7a58c8", "#271a4c", "#ffd86b"), draw=lune),
    momoka=dict(name="MOMOKA", tag="FULL SERVICE", jp="桃花", col=("#ff6fa5", "#25b6a4", "#ffffff"), draw=momoka),
)


def bust(key, tilt=0):
    """back hair, body, tilted head"""
    b, body, h = GIRLS[key]["draw"]()
    return f'<g>{b}{body}<g transform="rotate({tilt} 0 70)">{h}</g></g>'
