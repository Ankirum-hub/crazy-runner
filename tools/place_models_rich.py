"""Richer models for the roadside, on the same pages as those of place_models.py. Each has a plain version (..._FAR) that
the game draws beyond 34 m, so the detail near the road costs little. Pictures: paint_places_rich.py."""
import math


def setup(g):
    globals().update({k: g[k] for k in ("LIT", "SHADE", "torii", "hip_roof")})


def begin(ns):
    global n_, T
    n_, T = ns, ns.T


def cells():
    return n_.paint.UVS[n_.PAGE]


def both(new, name, shape):
    """the model and its version for the distance"""
    here = n_.Model.part.__globals__
    for far in (False, True):
        here["FAR"] = far
        shape(new(name), far)
    here["FAR"] = False


# ---- pieces ---------------------------------------------------------------------------------------
def tree(m, cell, x, z, w, h, y=0.0, turn=.3, one=0, col=(255, 255, 255)):
    for s in (1, -1):
        if one and s != one:
            continue
        dx, dz, c = math.cos(turn) * w / 2, math.sin(turn * s) * w / 2, col if s > 0 else tuple(int(q * .84) for q in col)
        m.panel([(x - dx, y, z - dz), (x + dx, y, z + dz), (x + dx, y + h, z + dz), (x - dx, y + h, z - dz)], T(cell, "z", x - dx, x + dx, y, y + h, c, n_.UNLIT), (0, 0, -1))


def face(cell, n, x0, x1, y0, y1, z0, z1, wall=(255, 255, 255), cap=None):
    """picture of a wall, the right way round on every side"""
    cap = n_.MATTE if cap is None else cap
    if abs(n.z) > .5:
        return T(cell, "z", *((x0, x1) if n.z < 0 else (x1, x0)), y0, y1, wall, cap)
    return T(cell, "x", *((z0, z1) if n.x > 0 else (z1, z0)), y0, y1, tuple(int(q * .93) for q in wall), cap)


GLOW = {  # lit windows of a picture: x0, y0, x1, y1, in shares of it, y down
    "HOUSE": [(.27, .23, .80, .75), (.062, .29, .2, .54)], "SIDE": [(.325, .2, .6, .44)],
    "HOME": [(.08, .14, .32, .375), (.07, .625, .395, .875)], "HOME_B": [(.08, .14, .32, .375), (.55, .11, .86, .43), (.07, .625, .395, .875)],
    "HOME_C": [(.08, .14, .32, .375), (.55, .11, .86, .43), (.07, .625, .395, .875)],
    "STORE": [(.05, .38, .95, .95)], "RAMEN": [(0, 0, 1, .36), (.05, .43, .95, .87)], "DINERWALL": [(0, 0, 1, .22), (.02, .28, .98, .79)], "KONBINI": [(0, 0, 1, .95)],
    **{s: [(.012, .34, .988, .54), (.02, .66, .98, .96)] for s in ("SHOPS", "SHOPS2")},
}


def body(m, x0, x1, y0, y1, z0, z1, front, side, ink=.06, wall=(255, 255, 255), glow=True, far=False, sides=(1, 1, 1)):
    """walls; the lit windows shine on their own. sides: which of -z, -x, +x have shining windows"""
    m.box(x0, x1, y0, y1, z0, z1, lambda n, c: "dark" if abs(n.y) > .5 else face(front if abs(n.z) > .5 else side, n, x0, x1, y0, y1, z0, z1, wall), ink)
    if far or not glow:
        return
    e = .03
    for on, cell, nx, nz in ((sides[0], front, 0, -1), (sides[1], side, -1, 0), (sides[2], side, 1, 0)):
        for a, b, c, d in GLOW.get(cell, ()) if on else ():
            lo, hi = y1 + (y0 - y1) * d, y1 + (y0 - y1) * b
            t = face(cell, type("N", (), dict(x=nx, y=0, z=nz)), x0, x1, y0, y1, z0, z1, (255, 255, 255), n_.UNLIT)
            if nz:
                p, q = x0 + (x1 - x0) * a, x0 + (x1 - x0) * c
                m.panel([(p, lo, z0 - e), (q, lo, z0 - e), (q, hi, z0 - e), (p, hi, z0 - e)], t, (0, 0, -1))
            else:
                s, f = (z0, z1) if nx > 0 else (z1, z0)
                p, q, x = s + (f - s) * a, s + (f - s) * c, x1 + e if nx > 0 else x0 - e
                m.panel([(x, lo, p), (x, lo, q), (x, hi, q), (x, hi, p)], t, (nx, 0, 0))


def gable_roof(m, x0, x1, z0, z1, y, rise, cell, gable, along="x", over=.7, thick=.28, ink=.07, far=False, caps=True, wall=(255, 255, 255)):
    """two slopes with a real thickness, a painted triangle under each end, a ridge with its end tiles"""
    a0, a1, b0, b1 = (x0, x1, z0, z1) if along == "x" else (z0, z1, x0, x1)
    P = (lambda a, h, b: (a, h, b)) if along == "x" else (lambda a, h, b: (b, h, a))
    mid, half = (b0 + b1) / 2, (b1 - b0) / 2
    k = rise / (half + over)
    lo, top = y + (rise - k * half) * 0 - k * over * .55, y + k * half + .1
    ring = [(b0 - over, lo), (mid, top), (b1 + over, lo), (b1 + over, lo + thick), (mid, top + thick * 1.25), (b0 - over, lo + thick)]
    pts = [P(a, h, b) for a in (a0 - over, a1 + over) for b, h in ring]
    f = [(q, (q + 1) % 6, 6 + (q + 1) % 6, 6 + q) for q in range(6)] + [(0, 1, 4, 5), (1, 2, 3, 4), (6, 7, 10, 11), (7, 8, 9, 10)]
    ax = "z" if along == "x" else "x"
    m.part(pts, f, lambda n, c: T(cell, ax, a0 - over, a1 + over, lo, top + thick) if n.y > .15 else "dark", ink)
    for s, a in ((-1, a0), (1, a1)):
        t = T(gable, "x" if along == "x" else "z", b0, b1, y - .02, top, wall)
        m.panel([P(a + s * .01, y - .02, b0), P(a + s * .01, y - .02, b1), P(a + s * .01, top, mid)], t, P(s, 0, 0))
    if caps and not far:
        q = [P(a, h, b) for a in (a0 - over - .05, a1 + over + .05) for b, h in ((mid - .24, top + thick * .9), (mid + .24, top + thick * .9), (mid + .16, top + thick + .42), (mid - .16, top + thick + .42))]
        m.part(q, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], "dark", .045)
    return top


def pent(m, x0, x1, z0, z1, y, rise, cell, face_=(0, -1), ink=.05):
    """small roof leaning against a wall; face_: the side it slopes to"""
    hi = lambda x, z: y + rise * ((x - x0 if face_[0] < 0 else x1 - x) / (x1 - x0) if face_[0] else (z - z0) / (z1 - z0))
    p = [(x, hi(x, z) + t, z) for t in (0, .2) for x, z in ((x0, z0), (x1, z0), (x1, z1), (x0, z1))]
    m.part(p, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], lambda n, c: T(cell, "x" if face_[0] else "z", *((z0, z1) if face_[0] else (x0, x1)), y - .5, y + rise + .2) if n.y > .3 else "dark", ink)


def aerial(m, x, y, z):
    m.tube([(x, y, z), (x, y + 2.3, z)], .045, "grey", 3, 0)
    for k, w in ((2.2, .8), (1.9, .6), (1.6, .45)):
        m.box(x - w, x + w, y + k, y + k + .06, z - .03, z + .03, "grey", 0)


def cooler(m, x, y, z):
    m.box(x - .45, x + .45, y, y + .65, z - .2, z + .2, "cream", .03); m.box(x - .22, x + .2, y + .1, y + .55, z - .23, z - .2, "dark", 0)


def hedge(m, x, z0, z1, h=1.5, t=.45):
    """wall with a hedge, along the road"""
    m.box(x - t, x + t, -.4, h, z0, z1, lambda n, c: "green" if n.y > .5 else "dark" if n.y < -.5 else T("WALL", "x", *((z0, z1) if n.x > 0 else (z1, z0)), 0, h) if abs(n.x) > .5 else T("WALL", "z", x - 5, x + 5, 0, h), .05)


def hedge_across(m, x0, x1, z, h=1.5, t=.4):
    m.box(x0, x1, -.4, h, z - t, z + t, lambda n, c: "green" if n.y > .5 else "dark" if n.y < -.5 else T("WALL", "z", x0, x1, 0, h) if abs(n.z) > .5 else T("WALL", "x", z - 5, z + 5, 0, h), .05)


def lantern(m, x, y, z, r=.32):
    m.cyl("y", x, y, z, r, r * 1.25, "flap", 7, .035); m.cyl("y", x, y, z, r * 1.03, r * .7, "red", 7, 0)
    m.box(x - r * .6, x + r * .6, y + r * 1.2, y + r * 1.5, z - r * .6, z + r * .6, "black", 0)


# ---- countryside -------------------------------------------------------------------------------------
def country(new):
    def minka(m, far):  # great thatched farmhouse with a tiled skirt
        body(m, -6.6, 6.6, 0, 3.3, -4, 4, "HOUSE", "SIDE", .07, far=far)
        hip_roof(m, 8.0, 5.5, 2.9, 1.3, .80)
        gable_roof(m, -5.0, 5.0, -3.2, 3.2, 4.0, 4.9, "THATCH", "GABLE", over=1.0, thick=.75, far=True)
        if not far:
            m.box(-6.0, 6.0, 8.2, 8.75, -.55, .55, "trunk", .06)
            for x in (-4.6, -2.3, 0, 2.3, 4.6):
                m.box(x - .16, x + .16, 7.9, 9.15, -.85, .85, "trunk", .04)
            m.box(-3.4, 3.8, .25, .5, -5.0, -4, "trunk", .04)
            for x in (-3.2, -.9, 1.4, 3.6):
                m.box(x - .09, x + .09, .4, 3.0, -5.0, -4.8, "trunk", .03)
        body(m, 7.4, 11.6, 0, 2.7, -1.6, 3, "SIDE", "SIDE", .05, far=far); gable_roof(m, 7.4, 11.6, -1.6, 3, 2.7, 1.7, "ROOF", "GABLE", over=.5, far=far)
        hedge_across(m, -7.6, -2.4, -7.4); tree(m, "KAKI", -8.4, -5.4, 5.4, 5.8)
    both(new, "CX_MINKA", minka)

    def farm(m, far):  # two floors, a wing with its gable to the road
        body(m, -5.6, 5.0, 0, 5.4, -3, 4, "HOUSE", "SIDE", .07, far=far)
        gable_roof(m, -5.6, 5.0, -3, 4, 5.4, 2.6, "ROOF", "GABLE", over=.8, far=far)
        body(m, 2.0, 7.6, 0, 4.2, -6.4, -1, "SIDE", "HOUSE", .06, far=far)
        gable_roof(m, 2.0, 7.6, -6.4, -1, 4.2, 2.1, "ROOF", "GABLE", "z", .7, far=far)
        pent(m, -6.2, 2.0, -4.6, -3, 2.5, .8, "ROOF")
        if not far:
            aerial(m, -3.8, 7.6, .5); cooler(m, .9, 3.6, -3.25); m.cyl("z", -5.0, .8, -3.7, .5, .5, "blue", 8, .04)
            for x in (-5.8, -2.0):
                m.box(x - .08, x + .08, 0, 2.5, -4.5, -4.34, "trunk", .03)
        hedge_across(m, -7.6, .6, -7.6); tree(m, "ZELKOVA", -8.6, 1.6, 6.8, 8.2, one=1)
    both(new, "CX_FARM", farm)

    def kura(m, far):  # storehouses, one behind the other
        for x, z, h, w in ((-1.6, -1, 4.9, 2.9), (5.2, 3, 4.2, 2.5)):
            body(m, x - w, x + w, 0, h, z - 3.4, z + 3.4, "KURA", "KURA", .07)
            gable_roof(m, x - w, x + w, z - 3.4, z + 3.4, h, 2.1, "ROOF", "GABLE_W", "z", .55, far=far)
        if not far:
            m.box(-2.6, -.6, 2.6, 2.8, -5.3, -4.4, "dark", .04)
        hedge_across(m, -5.4, 8.2, -6.4); tree(m, "KAKI", 2.4, -4.8, 4.8, 5.2)
    both(new, "CX_KURA", kura)

    def store(m, far):  # the only lit window for miles
        body(m, -4.6, 4.6, 0, 3.3, -3, 3, "STORE", "STORE", .06, far=far)
        body(m, -3.8, 4.0, 3.2, 5.6, -1.6, 3, "SIDE", "SIDE", .05, far=far)
        gable_roof(m, -3.8, 4.0, -1.6, 3, 5.6, 1.8, "ROOF", "GABLE", over=.6, far=far)
        pent(m, -5.0, 5.0, -3.6, -1.4, 3.1, .8, "ROOF")
        m.box(5.0, 6.2, 0, 1.95, -3.4, -2.5, lambda n, c: T("VENDING", "z", 5.0, 6.2, 0, 1.95, cap=n_.UNLIT) if n.z < -.5 else "flap", .04)
        if not far:
            m.cyl("y", -5.6, .7, -3.4, .32, .7, "flap", 8, .04); m.ball(-5.6, 1.42, -3.4, .34, .5, "flap", 1, .04)  # letter box
            m.box(-3.4, -.6, .4, .55, -3.9, -3.4, "blue", .03); aerial(m, 2.6, 7.2, .8)
    both(new, "CX_STORE", store)

    def shrine(m, far):  # an old tree and the small shrine at its foot
        tree(m, "ZELKOVA", 1.0, 3.4, 13.5, 15.5); torii(m, 1.7, 4.4, .19, x=-1.6, z=-4.4)
        m.box(-3.0, -.2, 0, .6, -.6, 2.0, "concrete", .05); m.box(-2.4, -.8, .6, 2.2, .0, 1.5, lambda n, c: T("SIDE", "z", -2.4, -.8, .2, 2.2) if abs(n.z) > .5 else "trunk", .04)
        gable_roof(m, -2.4, -.8, 0, 1.5, 2.2, 1.0, "ROOF", "GABLE", "z", .5, .16, .05, far)
        if not far:
            for x in (-4.0, .8):
                m.box(x - .3, x + .3, 0, .25, -3.3, -2.7, "concrete", .03); m.box(x - .13, x + .13, .2, 1.1, -3.13, -2.87, "concrete", .03)
                m.box(x - .26, x + .26, 1.1, 1.55, -3.26, -2.74, "lamp", .03); hip_roof(m, .5, .5, 1.55, .4, .2, ink=.03, x=x, z=-3)
            m.tube([(-3.2, 3.3, -4.4), (-1.6, 2.9, -4.4), (0, 3.3, -4.4)], [.07, .13, .07], "cream", 5, .03)
    both(new, "CX_SHRINE", shrine)

    def cedars(m, far):
        for cell, x, z, h, s in (("CEDAR", 5.4, 1.8, 13.5, 1), ("CEDAR2", -5.0, 1.5, 15.5, 1), ("CEDAR", -.6, -.4, 17, -1), ("CEDAR2", 2.8, -2.2, 12.5, -1)):
            tree(m, cell, x, z, h * (.53 if cell == "CEDAR" else .43), h, one=s, turn=.2)
        if not far:
            tree(m, "SHRUB", -1.4, -2.8, 7, 2.2, one=1, turn=.1)
    both(new, "CX_CEDARS", cedars)

    def edge_wood(m, far):  # leafy trees at the edge of the cedars
        tree(m, "CEDAR2", 1.6, 2.4, 6.4, 15, one=1, turn=.2); tree(m, "ZELKOVA", -3.8, .8, 9.2, 10.4, one=1, turn=.2); tree(m, "ZELKOVA", 4.6, -1.6, 7.4, 8.2, one=-1, turn=.2, col=(232, 240, 216))
        if not far:
            for k, (x, y) in enumerate(((-1.4, .35), (-.6, .35), (.2, .35), (-1.0, 1.0), (-.2, 1.0), (-.6, 1.65))):  # stacked logs
                m.cyl("z", x, y, -3.0, .38, 1.7, "trunk", 7, .04); m.cyl("z", x, y, -4.72, .30, .03, "cream", 7, 0)
    both(new, "CX_WOOD", edge_wood)

    def bamboo(m, far):
        for x, z, h, s in ((-4.2, 1.8, 10.5, 1), (4.6, 1.2, 11.5, 1), (.4, -1.4, 12.5, -1)):
            tree(m, "BAMBOO", x, z, 8.2, h, one=s, turn=.18)
        if not far:
            tree(m, "SHRUB", 0, -2.2, 8, 2, one=1, turn=.1)
    both(new, "CX_BAMBOO", bamboo)

    def vinyl(m, far):  # greenhouses with the lights on
        for x in (-3.3, 3.3):
            w, h, d, n = 2.8, 3.1, 7.5, 3 if far else 5
            ring = [(x + w * math.cos(math.pi * k / n), h * math.sin(math.pi * k / n) ** .8 if 0 < k < n else 0) for k in range(n + 1)]
            p = [(a, b, z) for z in (-d, d) for a, b in ring]
            f = [tuple(range(n + 1)), tuple(range(n + 1, 2 * n + 2))] + [(k, k + 1, n + 2 + k, n + 1 + k) for k in range(n)]
            m.part(p, f, lambda q, c: T("VINYL", "z", x - w * 1.1, x + w * 1.1, 0, h, cap=n_.UNLIT) if abs(q.z) > .5 else T("VINYL", "x", -d, d, 0, h * 1.02, cap=n_.UNLIT) if q.y > -.5 else "dark", .05)
            if not far:
                m.box(x - .65, x + .65, 0, 2.1, -d - .08, -d, "grey", .04); m.box(x - .5, x + .5, .9, 1.9, -d - .1, -d - .08, "lamp", 0)
    both(new, "CX_VINYL", vinyl)
    m = new("CX_RACK")
    for x, z in ((0, -2.4), (2.4, 2.4)):
        m.panel([(x - 5, 0, z), (x + 5, 0, z), (x + 5, 3.2, z), (x - 5, 3.2, z)], T("RACK", "z", x - 5, x + 5, 0, 3.2), (0, 0, -1))
    m = new("CX_SCARE")
    for x, z, h in ((-1.8, 1, 2.8), (1.6, -1.5, 3.2)):
        tree(m, "SCARE", x, z, h * .75, h, one=1, turn=.15)
    m = new("CX_CARP")
    m.tube([(0, 0, 0), (0, 11.2, 0)], [.12, .06], "grey", 5, .035); m.ball(0, 11.4, 0, .3, 1, "gold", 1, .03)
    m.panel([(.05, 4.4, 0), (5.6, 4.0, .8), (5.6, 10.6, .8), (.05, 11.0, 0)], T("CARP", "z", 0, 5.6, 4.1, 11), (0, 0, -1))

    def wall(m, far):
        hedge(m, 0, -5.4, 5.4, 1.8)
    both(new, "CX_WALL", wall)

    def jizo(m, far):  # stone guardians with red bibs under a little roof
        m.box(-2.7, 2.7, 0, .5, -.7, .7, "concrete", .05)
        for k in range(5):
            x = -2 + k
            m.cyl("y", x, .95, 0, .3, .5, "grey", 6, .035, r2=.2); m.ball(x, 1.62, 0, .27, 1, "grey", 1, .035); m.box(x - .24, x + .24, 1.0, 1.36, -.36, -.2, "flap", .02)
        for x in (-2.6, 2.6):
            m.box(x - .08, x + .08, .4, 2.7, .4, .56, "trunk", .03)
        gable_roof(m, -2.6, 2.6, -.7, .8, 2.6, .8, "ROOF", "GABLE", over=.4, thick=.15, far=True, ink=.05)
        m.box(-3.4, -3.0, .9, 1.5, -.5, -.1, "lamp", .03); m.box(-3.26, -3.14, 0, .9, -.36, -.24, "trunk", 0)
    both(new, "CX_JIZO", jizo)


# ---- small town --------------------------------------------------------------------------------------------
def town(new):
    def home(name, cell, gable, roof, along, w, d, h, rise, deco):
        def shape(m, far):
            body(m, -w, w, 0, h, -d, d, cell, cell, .065, far=far)
            gable_roof(m, -w, w, -d, d, h, rise, roof, gable, along, .75, far=far)
            deco(m, far)
        both(new, name, shape)

    def balcony(m, x0, x1, y, z, far, t=1.2):
        m.box(x0, x1, y - .2, y, z - t, z, "grey", .04)
        m.panel([(x0, y - .1, z - t), (x1, y - .1, z - t), (x1, y + 1.7, z - t), (x0, y + 1.7, z - t)], T("BALCONY", "z", x0, x1, y - .1, y + 1.7), (0, 0, -1))

    def one(m, far):
        balcony(m, -.6, 4.6, 2.9, -4, far); hedge_across(m, -5.4, -1.0, -6.6); tree(m, "GARDEN", -6.2, -4.8, 4.2, 4.0)
        if not far:
            aerial(m, -2.6, 7.0, .4); cooler(m, -4.0, .1, -4.3)
    home("TX_HOME1", "HOME", "GABLE", "ROOF", "x", 5.0, 4.0, 5.5, 2.3, one)

    def two(m, far):  # carport
        m.box(4.6, 8.6, 2.6, 2.8, -4.4, 1.6, "cream", .05); m.box(8.3, 8.5, 0, 2.6, -4.2, -4.0, "grey", .03)
        hedge_across(m, -5.4, .4, -6.4); tree(m, "TREE", -6.4, -1.4, 5.2, 6.4, one=1)
        if not far:
            m.box(8.3, 8.5, 0, 2.6, 1.2, 1.4, "grey", .03); cooler(m, 3.4, 3.2, -4.9); aerial(m, 1.0, 7.0, 1.6)
            m.box(-3.0, -.4, 6.15, 6.3, -.6, 1.5, "blue", .04)
    home("TX_HOME2", "HOME_B", "GABLE_B", "ROOF2", "z", 4.6, 4.6, 5.4, 2.5, two)

    def three(m, far):  # old wooden house, lower annexe in front
        body(m, -5.6, .4, 0, 2.7, -6.2, -3.4, "HOME_C", "HOME_C", .05, glow=False)
        pent(m, -6.2, 1.0, -6.8, -3.6, 2.6, 1.3, "ROOF"); tree(m, "GARDEN", 3.6, -6.0, 4.8, 4.6)
        if not far:
            m.box(4.9, 5.6, 0, 1.6, -2.4, -1.2, "grey", .04); aerial(m, 2.6, 7.2, 0)
    home("TX_HOME3", "HOME_C", "GABLE", "ROOF", "x", 5.4, 3.8, 5.5, 2.1, three)

    def four(m, far):  # modern: flat roofs, stepped
        body(m, -4.8, 3.4, 0, 5.8, -3.6, 4, "HOME_B", "HOME_B", .065, (255, 244, 228), far=far); m.box(-5.0, 3.6, 5.8, 6.3, -3.8, 4.2, "cream", .06)
        body(m, 2.6, 6.8, 0, 3.0, -5.0, 2, "HOME", "HOME", .055, glow=False); balcony(m, 2.6, 6.8, 3.05, -3.8, far)
        tree(m, "TREE", -6.8, -2.6, 4.6, 5.6, one=1); hedge_across(m, -6.4, 1.4, -6.2)
        if not far:
            m.cyl("y", .8, 7.1, 1.4, .8, .7, "cream", 8, .05); aerial(m, -3.0, 6.3, 1)
    both(new, "TX_HOME4", four)

    def flats(m, far):  # block of flats, washing on every balcony, stairs outside
        m.box(-8, 8, 0, 11.2, -4, 4, lambda n, c: "dark" if abs(n.y) > .5 else face("FLATS", n, -8, 8, 0, 11.2, -4, 4, cap=n_.UNLIT), .08); m.box(-8.3, 8.3, 11.2, 11.8, -4.3, 4.3, "grey", .06)
        if not far:
            for r in range(4):
                m.box(-8.1, 8.1, 2.8 * r, 2.8 * r + .95, -5.0, -4.6, lambda n, c, r=r: T("FLATS", "z", -8, 8, 0, 11.2, cap=n_.UNLIT) if abs(n.z) > .5 else "grey", .04)
        m.box(-2, 2, 11.8, 13.4, -1.5, 2.5, "cream", .06);
        if not far:
            m.cyl("y", 5.2, 13.2, .4, 1.5, 1.2, "cream", 8, .06)
        m.box(-3.9, 3.9, 0, .5, -7.2, -6.4, "green", .04)
    both(new, "TX_FLATS", flats)

    def row(name, cell, H, roofs):  # four shops side by side along the road
        def shape(m, far):
            L = 5.4
            for k in range(4):
                z0, z1, h, w = -2 * L + k * L, -L + k * L, H[k], 4.4
                pick = lambda n, c, k=k, h=h: "dark" if n.y > .5 else T(cell, "x", -2 * L, 2 * L, 0, 6.4) if n.x > .5 else T(cell, "x", 2 * L, -2 * L, 0, 6.4) if n.x < -.5 else T("HOME" if k % 2 else "HOME_C", "z", -w, w, 0, h)
                m.box(-w, w, 0, h, z0, z1, pick, .06)
                if not far:
                    for s in (-1, 1):
                        kk = k if s > 0 else 3 - k
                        for lo, hi in ((.05, .34), (.46, .66)):
                            m.panel([(s * (w + .03), 6.4 * lo, z0 + .1), (s * (w + .03), 6.4 * lo, z1 - .1), (s * (w + .03), 6.4 * hi, z1 - .1), (s * (w + .03), 6.4 * hi, z0 + .1)], T(cell, "x", *((-2 * L, 2 * L) if s > 0 else (2 * L, -2 * L)), 0, 6.4, cap=n_.UNLIT), (s, 0, 0))
                        x0, x1 = sorted((s * w, s * (w + 1.3)))  # awning over the pavement
                        pent(m, x0, x1, z0 + .15, z1 - .15, 2.35, .75, cell, (s, 0), .04) if False else m.box(x0, x1, 2.5, 2.75, z0 + .15, z1 - .15, ("green", "blue", "flap", "yellow")[(kk + (cell == "SHOPS2") * 2) % 4], .04, top=(.0, 0, 0))
                if roofs[k] == "flat" and far:
                    pass
                elif roofs[k] == "flat":
                    m.box(-w - .1, w + .1, h, h + .45, z0, z1, "grey", .05)
                    if not far:
                        m.box(-1.2, 1.4, h + .4, h + 1.8, z0 + 1.2, z0 + 3.4, "cream", .05)
                else:
                    gable_roof(m, -w, w, z0 + .2, z1 - .2, h, 1.7, roofs[k], "GABLE", over=.35, far=far)
            for s in () if far else (-1, 1):  # hanging signs
                x0, x1 = sorted((s * 4.5, s * 5.7))
                m.box(x0, x1, 3.4, 6.6, -2.2, -1.95, lambda n, c: T("FLAG", "z", x0, x1, 3.4, 6.6, cap=n_.UNLIT) if n.z < -.5 else "red", .05)
        both(new, name, shape)
    row("TX_SHOPS", "SHOPS", (6.4, 8.0, 6.4, 7.0), ("ROOF", "flat", "ROOF2", "flat"))
    row("TX_SHOPS2", "SHOPS2", (7.4, 6.4, 6.8, 6.4), ("flat", "ROOF", "flat", "ROOF"))

    def gas(m, far):  # filling station: a bright roof on two posts
        m.box(-7, 7, 0, .15, -8, 6, "concrete", 0)
        m.box(-7, 7, 5.2, 6.5, -8, 1, lambda n, c: face("GAS", n, -7, 7, 5.2, 6.5, -8, 1, cap=n_.UNLIT) if abs(n.y) < .5 else "lamp" if n.y < 0 else "grey", .08)
        for x in (-3.6, 3.6):
            m.box(x - .2, x + .2, 0, 5.2, -3.7, -3.3, "cream", .05)
            for z in (-5.2, -1.8):
                m.box(x - .6, x + .6, .15, 2.1, z - .35, z + .35, lambda n, c: T("PUMP", "z", x - .6, x + .6, .15, 2.1, cap=n_.UNLIT) if abs(n.z) > .5 else "white", .04)
        m.box(-5.6, 5.6, 0, 3.6, 2.4, 6, lambda n, c: T("KONBINI", "z", -9, 9, -.6, 5.6, cap=n_.UNLIT) if n.z < -.5 else "cream", .06)
        m.tube([(8.2, 0, -7), (8.2, 9.4, -7)], .16, "grey", 5, .04)
        m.box(6.5, 9.9, 7.2, 9.6, -7.2, -6.8, lambda n, c: T("GAS", "z", 6.2, 14.6, 6.9, 9.6, cap=n_.UNLIT) if abs(n.z) > .5 else "red", .06)
        if not far:
            for k in range(3):
                m.cyl("z", -6.2 + k * .1, .5 + k * .0, 1.0 - k * .5, .45, .16, "tyre", 9, .03)
    both(new, "TX_GAS", gas)

    def ramen(m, far):
        body(m, -5, 5, 0, 3.7, -3, 3, "RAMEN", "RAMEN", .06, far=far)
        gable_roof(m, -5, 5, -3, 3, 3.7, 1.7, "ROOF", "GABLE", over=.6, far=far)
        for x in () if far else (-5.2, 5.2):
            lantern(m, x, 2.4, -3.5, .5)
        m.box(6.0, 7.2, .4, 4.2, -3.4, -3.1, lambda n, c: T("FLAG", "z", 6.0, 7.2, .4, 4.2, cap=n_.UNLIT) if n.z < -.5 else "red", .05)
        if not far:
            m.box(2.6, 3.4, 4.6, 7.2, .6, 1.4, "grey", .05); m.box(-3.9, -2.5, 0, .7, -4.2, -3.6, "blue", .04); m.box(-1.9, -.7, 0, .5, -4.1, -3.6, "yellow", .04)
    both(new, "TX_RAMEN", ramen)

    def diner(m, far):  # family restaurant raised over its car park
        for x in (-5.4, 0, 5.4):
            for z in (-3.6, 3.6):
                m.box(x - .3, x + .3, 0, 2.7, z - .3, z + .3, "concrete", .05)
        m.box(-6.4, 6.4, 0, 2.6, 3.4, 4, "dark", 0)
        body(m, -6.6, 6.6, 2.6, 6.2, -4.4, 4.4, "DINERWALL", "DINERWALL", .07, far=far); hip_roof(m, 7.4, 5.2, 6.1, 2.0, .55, "ROOF2")
        m.tube([(8.8, 0, -4.2), (8.8, 11.2, -4.2)], .2, "grey", 5, .05)
        m.box(7.0, 10.6, 8.4, 12.0, -4.5, -3.9, lambda n, c: face("DINER", n, 7.0, 10.6, 8.4, 12.0, -6, -2.4, cap=n_.UNLIT) if abs(n.y) < .5 else "yellow", .08)
        if not far:
            m.box(-6.9, -6.6, 0, 3.6, -6.4, -4.4, "grey", .04, top=(0, 1.8, 0))
    both(new, "TX_DINER", diner)
    m = new("TX_TREES"); tree(m, "TREE", -2.2, 1, 6.2, 7.4, one=1); tree(m, "TREE", 2.6, -1, 5.2, 6.0, one=-1, col=(232, 240, 216))
    m = new("TX_PINE"); tree(m, "GARDEN", 0, 0, 5.4, 5.2)
    m = new("TX_FLAGS")  # banners along a car park
    for k in range(3):
        z = -3 + k * 3
        m.tube([(0, 0, z), (0, 3.9, z)], .05, "grey", 3, 0)
        m.panel([(.05, .9, z), (1.05, .9, z), (1.05, 3.8, z), (.05, 3.8, z)], T("FLAG", "z", .05, 1.05, .9, 3.8, cap=n_.UNLIT), (0, 0, -1))

    def wall(m, far):
        hedge(m, 0, -5.4, 5.4, 1.7)
    both(new, "TX_WALL", wall)


PLACE = dict(COUNTRY=country, TOWN=town)
