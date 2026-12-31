"""Models of the roadside of Himeji, Nagoya, Morioka and Hakodate, for place_models.py, whose shapes they use.
place_models.py calls setup(its own names), then PLACE[page](model). Origin on the ground of the place, seen from -z."""
import math


def setup(names):
    globals().update({k: v for k, v in names.items() if not k.startswith("__") and k not in globals()})


def begin(ns):
    """the shapes of build_models.py, for the page of the place being built"""
    global _n
    _n = ns


SOFT = (214, 212, 236)


def wall(cell, x0, x1, y0, y1, z0, z1, other="grey", glow=False):
    """material of a box whose four sides carry the same picture; glow: lit by its own lamps at any hour"""
    cap = dict(cap=_n.UNLIT) if glow else {}
    return lambda n, c: T(cell, "z", x0, x1, y0, y1, **cap) if abs(n.z) > .5 else T(cell, "x", z0, z1, y0, y1, SOFT if glow else SHADE, **cap) if abs(n.x) > .5 else other


def picture(m, cell, x0, x1, y0, y1, z):
    m.panel([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], T(cell, "z", x0, x1, y0, y1, cap=_n.UNLIT), (0, 0, -1))


def sign(m, cell, x0, x1, y0, y1, z, back="night", ink=.06):
    m.box(x0, x1, y0, y1, z - .35, z, lambda n, c: T(cell, "z", x0, x1, y0, y1, cap=_n.UNLIT) if n.z < -.5 else back, ink)


def group(m, cell, trees, turn=.2):
    """trees on one flat picture each: (x, z, width, height)"""
    for x, z, w, h in trees:
        cards(m, cell, x, z, w, h, turn, one=1 if z > 0 else -1)


# ---- Himeji ----------------------------------------------------------------------------------------------
def castle_keep(m, x, z, y, w, d, floors, h, base, over=1.7, gables=True):
    m.box(x - w - base * .34, x + w + base * .34, y, y + base, z - d - base * .34, z + d + base * .34, wall("STONE", x - w - 3, x + w + 3, y, y + base, z - d - 3, z + d + 3, glow=True), .12, top=(base * .30, base * .30, base * .30))
    y += base
    for k in range(floors):
        m.box(x - w, x + w, y, y + h, z - d, z + d, wall("KEEP", x - w, x + w, y, y + h, z - d, z + d, "dark", True), .1)
        last = k == floors - 1
        hip_roof(m, w + over, d + over, y + h - .3, 2.9 if last else 1.7, .42 if last else (w * .86) / (w + over), x=x, z=z, ink=.1)
        if gables and k % 2 == 1 and not last:
            g = w * .62
            picture(m, "GABLE", x - g, x + g, y + h - .1, y + h + g * .92, z - d - over * .72)
        y += h + 1.25
        w *= .84; d *= .84; h *= .95
    y += 1.3
    for s in (-1, 1):  # golden fish at the ends of the roof
        m.tube([(x + s * w * .62, y - .4, z), (x + s * w * .74, y + .5, z), (x + s * w * .62, y + 1.4, z)], [.34, .26, .08], "orange", 5, .05)


def himeji(new):
    m = new("HI_KEEP")  # the great keep and two of its small ones
    castle_keep(m, 0, 0, 0, 9.0, 7.4, 5, 3.9, 6.5)
    castle_keep(m, -15.5, 1.5, 0, 4.2, 3.8, 3, 2.9, 6.0, 1.2, False); castle_keep(m, 15.5, -1, 0, 4.6, 4.0, 3, 3.1, 6.0, 1.2, False)
    for s in (-1, 1):
        x0, x1 = sorted((s * 8.4, s * 11.8))
        m.box(x0, x1, 5.6, 9.4, -2, 3, wall("KEEP", x0 - 4, x1 + 4, 5.6, 9.4, -4, 5, "dark", True), .08); m.box(x0, x1, 9.4, 10, -2.8, 3.8, "dark", .08)
    m = new("HI_TURRET"); castle_keep(m, 0, 0, 0, 3.4, 3.0, 2, 2.9, 5.2, 1.2, False)
    m = new("HI_GATE")
    for s in (-1, 1):
        m.box(s * 5.0 - 1.9, s * 5.0 + 1.9, 0, 3.4, -2.2, 2.2, wall("STONE", s * 5 - 2, s * 5 + 2, 0, 3.4, -2.2, 2.2), .08, top=(.2, .3, .3))
    m.box(-3.2, 3.2, 0, 4.0, -.8, .8, wall("GATE", -3.2, 3.2, 0, 4.0, -.8, .8), .06)
    m.box(-6.4, 6.4, 4.0, 7.0, -2, 2, wall("KEEP", -6.4, 6.4, 4.0, 7.0, -2, 2, "dark", True), .08); hip_roof(m, 7.7, 3.3, 6.8, 2.2, .7, ink=.09)
    m = new("HI_SAKURA"); cards(m, "SAKURA", 0, 0, 8.6, 8.6)
    m = new("HI_SAKURAS"); group(m, "SAKURA", ((-3.8, 1.5, 9.6, 9.4), (3.4, -1.2, 8.4, 8.2)))
    for name, cell, roof in (("HI_SHOP", "SHOP", "ROOF"), ("HI_SHOP2", "SHOP2", "ROOF2")):
        m = new(name); house(m, 6.4, 4.4, 5.8, 2.2, cell, cell, roof, over=.7)
    m = new("HI_LAMPS")  # festival lanterns between two poles
    for x in (-3.4, 3.4):
        m.tube([(x, 0, 0), (x, 4.6, 0)], .08, "trunk", 4, .025)
    m.box(-3.4, 3.4, 4.3, 4.42, -.05, .05, "trunk", 0)
    for k in range(5):
        x = -2.7 + k * 1.35
        m.box(x - .42, x + .42, 3.0, 4.25, -.3, .3, lambda n, c: T("LANTERN", "z", x - .42, x + .42, 3.0, 4.25, cap=_n.UNLIT) if abs(n.z) > .5 else "lamp", .035)
    m = new("HI_HERONS")
    for x, z, h in ((-1.6, 0, 2.4), (1.5, .8, 2.0)):
        picture(m, "HERON", x - h / 2, x + h / 2, 0, h, z)
    board(new("HI_SIGN"))


# ---- Nagoya ----------------------------------------------------------------------------------------------
def dolphin(m, x, y, z, k, s):
    """golden shachi: head on its stand, tail up; s: side it turns to"""
    gold = lambda n, c: T("SCALES", "z", x - 2.4 * k, x + 2.4 * k, y, y + 5.6 * k, cap=_n.UNLIT) if abs(n.z) > .35 else T("SCALES", "x", z - 2 * k, z + 2 * k, y, y + 5.6 * k, (226, 196, 190), _n.UNLIT)
    m.tube([(x - s * 1.7 * k, y + .75 * k, z), (x - s * .5 * k, y + .95 * k, z), (x + s * .9 * k, y + 1.8 * k, z), (x + s * 1.3 * k, y + 3.2 * k, z), (x + s * .6 * k, y + 4.5 * k, z)], [.62 * k, .98 * k, .92 * k, .6 * k, .24 * k], gold, 8, .1)
    for a, b in ((1.25, 5.7), (-.55, 5.9), (.4, 6.3)):  # tail
        m.part([(x + s * .42 * k, y + 4.2 * k, z - .16 * k), (x + s * .86 * k, y + 4.3 * k, z - .16 * k), (x + s * (.5 + a) * k, y + b * k, z), (x + s * .42 * k, y + 4.2 * k, z + .16 * k), (x + s * .86 * k, y + 4.3 * k, z + .16 * k)],
               [(0, 1, 2), (3, 4, 2), (0, 1, 4, 3), (1, 4, 2), (0, 3, 2)], "orange", .07)
    for q in range(4):  # fins along the back
        t = q / 3
        px, py = x + s * (.5 + 1.1 * math.sin(t * 2.0)) * k + s * .55 * k, y + (1.4 + t * 2.4) * k
        m.box(px - .3 * k, px + .3 * k, py - .28 * k, py + .28 * k, z - .1 * k, z + .1 * k, "orange", .05)
    for d in (-1, 1):
        m.ball(x - s * 1.25 * k, y + 1.32 * k, z + d * .56 * k, .24 * k, 1, "white", 1, .04); m.ball(x - s * 1.36 * k, y + 1.32 * k, z + d * .72 * k, .11 * k, 1, "black", 1, 0)
        m.box(x - s * .3 * k - .5 * k, x - s * .3 * k + .5 * k, y + .3 * k, y + .75 * k, z + d * 1.0 * k - .1, z + d * 1.0 * k + .1, "orange", .05)
    m.box(x - s * 2.25 * k - .16 * k, x - s * 2.25 * k + .3 * k, y + .55 * k, y + .75 * k, z - .5 * k, z + .5 * k, "red", 0)


def nagoya(new):
    m = new("NA_TOWER")  # television tower: four legs, two floors, a mast
    P = ((0, 9.5), (13, 5.2), (30, 2.7), (50, 1.3))
    for (y0, w0), (y1, w1) in zip(P, P[1:]):
        for sx, sz in ((0, -1), (0, 1), (-1, 0), (1, 0)):
            a = [(-w0, y0), (w0, y0), (w1, y1), (-w1, y1)]
            pts = [(u, y, sz * (w0 if y == y0 else w1)) if sz else (sx * (w0 if y == y0 else w1), y, u) for u, y in a]
            rep = 1
            m.panel(pts, T("LATTICE", "z" if sz else "x", -w0, w0, y0, y1, (255, 236, 206) if sz < 0 or sx else (150, 146, 180), _n.UNLIT), (sx, 0, sz))
    for sx in (-1, 1):
        for sz in (-1, 1):
            m.tube([(sx * w, y, sz * w) for y, w in P], [.5, .42, .3, .2], "white", 4, .09)
    for y, w, h in ((12.4, 6.8, 2.6), (29.6, 4.0, 2.4)):
        m.box(-w, w, y, y + h, -w, w, wall("DECK", -w, w, y, y + h, -w, w, "white", True), .1)
    sign(m, "CLOCK", -3.0, 3.0, 17.2, 20.2, -4.7)
    m.tube([(0, 50, 0), (0, 62, 0)], [.5, .16], "red", 5, .08)
    for y in (52.5, 55.5, 58.5):
        m.box(-.55, .55, y, y + .7, -.55, .55, "white", 0)
    m = new("NA_UFO")  # glass ring full of light over a square
    for k in range(4):
        a = k * math.pi / 2 + .785
        m.tube([(7.4 * math.cos(a), 0, 5.4 * math.sin(a)), (5.6 * math.cos(a), 7.2, 4.0 * math.sin(a))], [.3, .24], "white", 5, .06)
    n = 18
    pts = [(r * math.cos(2 * math.pi * k / n), y, r * .74 * math.sin(2 * math.pi * k / n)) for r, y in ((8.4, 6.6), (12, 8.6), (9.0, 10.2)) for k in range(n)]
    f = [(q * n + k, q * n + (k + 1) % n, (q + 1) * n + (k + 1) % n, (q + 1) * n + k) for q in range(2) for k in range(n)] + [tuple(range(n)), tuple(range(2 * n, 3 * n))]
    m.part(pts, f, lambda nn, c: "lamp" if nn.y < -.9 else "cyan" if nn.y > .9 or int(math.atan2(c.z / .74, c.x) * n / math.pi) % 2 else "white", .12)
    m.box(-4.5, 4.5, 0, .5, -3.5, 3.5, "concrete", .06)
    m = new("NA_SHACHI")  # the pair of golden dolphins, larger than on their castle
    m.box(-7.4, 7.4, 0, 1.2, -2.8, 2.8, "concrete", .08); m.box(-6.8, 6.8, 1.2, 2.6, -2.2, 2.2, "dark", .08, top=(.4, .4, .4))
    dolphin(m, -3.7, 2.4, 0, 1.25, -1); dolphin(m, 3.7, 2.4, 0, 1.25, 1)
    m = new("NA_OFFICE")
    m.box(-7, 7, 0, 30, -6, 6, wall("OFFICE", -7, 7, 0, 30, -6, 6, "night2", True), .1); m.box(-3, 3, 30, 32, -3, 3, "night2", .06)
    m = new("NA_OFFICE2")
    m.box(-8, 8, 0, 19, -6, 6, wall("OFFICE", -8, 8, 4, 30, -6, 6, "night2", True), .1); sign(m, "NEON", -6, 6, 19.6, 23.4, -5.2, ink=.09)
    for x in (-4, 4):
        m.box(x - .15, x + .15, 19, 20, -4.6, -4.3, "grey", 0)
    m = new("NA_FOOD")
    m.box(-5.4, 5.4, 0, 18, -5, 5, wall("FOOD", -5.4, 5.4, 0, 18, -5, 5, "night2", True), .1)
    sign(m, "V_MISO", -7.6, -5.55, 6, 14.4, -4.4); sign(m, "V_EBI", 5.55, 7.6, 4.6, 13, -4.4)
    m = new("NA_WORKS")  # car factory with a saw-tooth roof
    m.box(-15, 15, 0, 7.4, -7, 7, lambda n, c: T("WORKS", "z", -15, 15, 0, 7.4) if abs(n.z) > .5 else T("WORKS", "x", -7, 7, 0, 7.4, SHADE) if abs(n.x) > .5 else "grey", .1)
    for k in range(5):
        x = -15 + k * 6
        m.part([(x, 7.4, -7), (x + 6, 7.4, -7), (x, 10, -7), (x, 7.4, 7), (x + 6, 7.4, 7), (x, 10, 7)], [(0, 1, 2), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (0, 2, 5, 3)], lambda n, c: "lamp" if n.x < -.9 else "grey" if n.y > .1 else "concrete", .08)
    sign(m, "NEON", -7, 7, 10.6, 15, -6.6, ink=.09)
    m = new("NA_CHIMNEYS")
    for x, h in ((-3.4, 30), (3.2, 25)):
        for k in range(5):
            y0, y1 = h * k / 5, h * (k + 1) / 5
            m.cyl("y", x, (y0 + y1) / 2, 0, 1.5 - .12 * k, h / 10, "white" if k % 2 else "flap", 8, .06, r2=1.38 - .12 * k)
        m.box(x - .3, x + .3, h, h + .5, -.3, .3, "red", 0)
    m = new("NA_TREE"); cards(m, "TREE", 0, 0, 6.6, 6.8)
    board(new("NA_SIGN"))


# ---- Morioka ---------------------------------------------------------------------------------------------
def morioka(new):
    m = new("MO_APPLE"); cards(m, "APPLE", 0, 0, 6.6, 6.6)
    m = new("MO_APPLES"); group(m, "APPLE", ((-4.6, 1.2, 6.6, 6.4), (.2, -1.4, 7.2, 7.0), (5.0, .9, 6.4, 6.2)))
    m = new("MO_LARCHES"); group(m, "LARCH", ((-4.8, 2, 5.6, 12), (-1.2, -2.5, 6.8, 15), (2.6, 1.5, 6.2, 13.5), (6, -1.4, 5.2, 11)), .25)
    m = new("MO_BANK")  # the old bank, brick and stone, a green dome on its corner
    m.box(-7, 7, 0, 9.4, -5, 5, wall("BANK", -7, 7, 0, 9.4, -5, 5), .09); hip_roof(m, 7.6, 5.6, 9.2, 2.8, .55, ink=.09)
    m.box(-9.6, -5.4, 0, 12.4, -6.2, -2.0, wall("BANK", -11.4, -3.6, 0, 12.4, -8, 0), .09); m.box(-9.9, -5.1, 12.4, 13.0, -6.5, -1.7, "cream", .07)
    m.cyl("y", -7.5, 14.4, -4.1, 2.35, 1.4, "green", 8, .08, r2=1.7); m.ball(-7.5, 15.6, -4.1, 1.75, 1.0, "green", 1, .08); m.tube([(-7.5, 17, -4.1), (-7.5, 19.4, -4.1)], [.12, .04], "yellow", 4, .03)
    m.box(4.6, 6.6, 9.6, 12.8, -3, -1, "flap", .06)
    m = new("MO_FARM")  # farmhouse bent like an L, the horses live in the short wing
    house(m, 7.0, 3.8, 3.2, 3.9, "FARM", "FARM", "THATCH", over=1.1); house(m, 3.0, 3.6, 3.0, 3.2, "FARM", "FARM", "THATCH", x=6.2, z=-5.4, along="z", over=.9)
    m = new("MO_HORSES")  # festival horses along the fence
    for x, z, h, turn in ((-2.3, 0, 4.0, 1), (2.4, .9, 3.6, -1)):
        x0, x1 = x - h / 2, x + h / 2
        m.panel([(x0, 0, z), (x1, 0, z), (x1, h, z), (x0, h, z)], T("HORSE", "z", *((x0, x1) if turn > 0 else (x1, x0)), 0, h), (0, 0, -1))
    m = new("MO_KETTLE")  # giant iron kettle, pride of the town
    m.box(-3.4, 3.4, 0, 1.5, -2.8, 2.8, "concrete", .08, top=(.3, .3, .3)); sign(m, "TETSUBIN", -2.7, 2.7, -.1, 1.6, -2.9, "trunk", .05)
    n, ring = 12, ((1.5, 1.7), (2.7, 2.7), (3.0, 3.9), (2.5, 5.0), (1.2, 5.7))
    pts = [(r * math.cos(2 * math.pi * (k + .5) / n), y, r * math.sin(2 * math.pi * (k + .5) / n)) for r, y in ring for k in range(n)]
    f = [(q * n + k, q * n + (k + 1) % n, (q + 1) * n + (k + 1) % n, (q + 1) * n + k) for q in range(4) for k in range(n)] + [tuple(range(n)), tuple(range(4 * n, 5 * n))]
    m.part(pts, f, lambda nn, c: T("IRON", "z", -3, 3, 1.7, 5.7) if abs(nn.z) > abs(nn.x) else T("IRON", "x", -3, 3, 1.7, 5.7, SHADE), .1, sharp=70)
    m.cyl("y", 0, 5.9, 0, 1.35, .2, "black", 10, .07); m.ball(0, 6.5, 0, .42, 1, "yellow", 1, .06)
    m.tube([(2.5, 3.9, -.4), (3.7, 4.5, -.7), (4.2, 5.5, -.9)], [.62, .44, .34], "black", 6, .08)
    m.tube([(-2.3, 5.0, 0), (-2.2, 7.4, 0), (-1.0, 8.5, 0), (1.0, 8.5, 0), (2.2, 7.4, 0), (2.3, 5.0, 0)], .2, "black", 5, .07)
    m = new("MO_STALL")
    m.box(-3.6, 3.6, 0, 3.4, -1.2, 1.4, wall("STALL", -3.6, 3.6, 0, 3.4, -1.2, 1.4, "flap", True), .07); m.box(-4, 4, 3.4, 3.7, -1.9, 1.8, "flap", .06)
    m = new("MO_SOBA")  # noodle house and its tower of bowls
    house(m, 5.4, 4, 3.6, 2.2, "FARM", "FARM", "ROOF", over=.8); sign(m, "SOBA", -7.9, -6.3, .4, 5.0, -4.2, "trunk", .05)
    for k in range(7):
        m.cyl("y", 7.4, .35 + k * .62, -3.4, .62, .3, "flap" if k % 2 else "black", 8, .04, r2=.95)
    board(new("MO_SIGN"))


# ---- Hakodate --------------------------------------------------------------------------------------------
def hakodate(new):
    m = new("HK_BRICKS")  # two warehouses side by side
    for x, w in ((-6.4, 6.1), (6.4, 6.1)):
        t = wall("BRICKSIDE", x - w, x + w, 0, 5, -8, 8)
        prof = [(x - w, 0), (x + w, 0), (x + w, 5.2), (x, 9.4), (x - w, 5.2)]
        pts = [(a, b, z) for z in (-8, 8) for a, b in prof]
        f = [(0, 1, 2, 3, 4), (5, 6, 7, 8, 9)] + [(k, (k + 1) % 5, 5 + (k + 1) % 5, 5 + k) for k in range(5)]
        m.part(pts, f, lambda n, c: T("BRICKS", "z", x - w, x + w, 0, 9.4) if abs(n.z) > .5 else T("BRICKSIDE", "x", -8, 8, 0, 5.2, SHADE) if abs(n.x) > .95 else "dark" if n.y < -.5 else T("ROOF", "x", -8, 8, 5.2, 9.4), .1)
        for s in (-1, 1):  # stone edge of the gable
            m.part([(x + s * (w + .3), 4.9, -8.25), (x, 9.4, -8.25), (x, 9.95, -8.25), (x + s * (w + .3), 5.5, -8.25), (x + s * (w + .3), 4.9, -7.8), (x, 9.4, -7.8), (x, 9.95, -7.8), (x + s * (w + .3), 5.5, -7.8)], _n.BOX, "cream", .05)
    m = new("HK_CHURCH")  # white church with green onion domes
    G = "green"
    m.box(-4.2, 4.2, 0, 7.2, -2, 8, wall("CHURCH", -4.2, 4.2, 0, 7.2, -2, 8, "grey", True), .09); hip_roof(m, 4.8, 5.6, 7.0, 2.6, .5, "ROOF2", .09, z=3)
    m.box(-2.3, 2.3, 0, 10.6, -5.6, -1.4, wall("CHURCH", -2.9, 2.9, -.4, 10.6, -6.4, -.6, "white", True), .08)
    m.cyl("y", 0, 11.6, -3.5, 2.1, 1.0, "white", 8, .07); m.cyl("y", 0, 14.0, -3.5, 2.35, 1.5, G, 8, .08, r2=.4)
    def onion(x, y, z, k):
        m.cyl("y", x, y + .35 * k, z, .42 * k, .4 * k, "white", 6, .05); m.ball(x, y + 1.25 * k, z, .78 * k, 1.05, G, 1, .06); m.cyl("y", x, y + 2.2 * k, z, .34 * k, .4 * k, G, 6, .04, r2=.03)
        m.box(x - .05 * k, x + .05 * k, y + 2.5 * k, y + 3.9 * k, z - .05, z + .05, "yellow", .03); m.box(x - .36 * k, x + .36 * k, y + 3.3 * k, y + 3.42 * k, z - .05, z + .05, "yellow", .03)
    onion(0, 15.3, -3.5, 1.15); onion(0, 9.3, 3, 1.25)
    for sx in (-1, 1):
        onion(sx * 3.2, 7.6, 6.6, .8); onion(sx * 3.2, 7.6, -.8, .8)
    m = new("HK_HALL")  # blue and yellow hall of the open port
    m.box(-8.6, 8.6, 0, 8, -4, 4, wall("HALL", -8.6, 8.6, 0, 8, -4, 4), .09); hip_roof(m, 9.3, 4.7, 7.8, 2.6, .7, ink=.09)
    m.box(-2.6, 2.6, 0, 8.6, -5.8, -4, wall("HALL", -8, 8, 0, 8.6, -10, 0), .08)
    m.part([(-3.1, 8.6, -6.2), (3.1, 8.6, -6.2), (0, 11, -6.2), (-3.1, 8.6, -2), (3.1, 8.6, -2), (0, 11, -2)], [(0, 1, 2), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (0, 2, 5, 3)], lambda n, c: "yellow" if abs(n.z) > .5 else "dark", .08)
    m = new("HK_HOUSE"); house(m, 5.0, 4.2, 6.0, 2.4, "HOUSE", "HOUSE", "ROOF2", over=.6)
    m = new("HK_HOUSES"); house(m, 4.4, 4, 5.8, 2.2, "HOUSE", "HOUSE", "ROOF", along="z", wall=(206, 232, 236)); house(m, 4.2, 3.8, 5.4, 2.4, "HOUSE", "HOUSE", "ROOF2", x=9.4, z=2, y=1.2, along="z", wall=(255, 238, 196))
    m = new("HK_SQUIDBOAT")  # its lamps can be seen from the other side of the strait
    m.loft([(-7, [(1.5, -.5), (2.1, 1.7)]), (2.5, [(1.7, -.5), (2.3, 1.7)]), (7.6, [(.1, -.1), (.6, 2.9)])], lambda n, c: T("BOAT", "x", *((-7, 7.6) if n.x > 0 else (7.6, -7)), -.5, 2.3) if abs(n.x) > .6 else "cream", .08)
    m.box(-1.4, 1.4, 1.6, 4.6, -4.6, -1.2, lambda n, c: "lamp" if abs(n.z) > .5 and c.y > 2 else "white", .06)
    for x in (-1.7, 1.7):
        m.panel([(x, 4.0, -6.4), (x, 4.0, 6.4), (x, 5.6, 6.4), (x, 5.6, -6.4)], T("BULBS", "x", -6.4, 6.4, 4.0, 5.6, cap=_n.UNLIT), (x, 0, 0))
        m.panel([(x, 4.0, -6.4), (x, 4.0, 6.4), (x, 5.6, 6.4), (x, 5.6, -6.4)], T("BULBS", "x", -6.4, 6.4, 4.0, 5.6, cap=_n.UNLIT), (-x, 0, 0))
    m.panel([(-2.2, 4.2, -6.4), (2.2, 4.2, -6.4), (2.2, 5.5, -6.4), (-2.2, 5.5, -6.4)], T("BULBS", "z", -5.2, 5.2, 4.2, 5.5, cap=_n.UNLIT), (0, 0, -1))
    for z in (-6.4, 6.4):
        m.tube([(0, 1.4, z), (0, 7.4 if z < 0 else 6.2, z)], .1, "grey", 4, .03)
    m = new("HK_TRAM")  # tramcar waiting beside the road, its front to the player
    m.box(-1.25, 1.25, .5, 3.5, -5.6, 5.6, lambda n, c: T("TRAMFRONT", "z", -1.25, 1.25, .3, 3.5, cap=_n.UNLIT) if abs(n.z) > .5 else T("TRAM", "x", -5.6, 5.6, .3, 3.5, (236, 226, 236), _n.UNLIT) if abs(n.x) > .5 else "grey", .06)
    m.box(-1.0, 1.0, .1, .5, -4.4, 4.4, "black", 0); m.box(-.7, .7, 3.5, 3.9, -3, 3, "grey", .04); m.tube([(0, 3.9, 0), (0, 5.4, 1.4)], .05, "dark", 3, .02); m.box(-.7, .7, 5.35, 5.45, 1.35, 1.45, "dark", 0)
    m = new("HK_MARKET")
    m.box(-7, 7, 0, 5, -3, 3, wall("MARKET", -7, 7, 0, 5, -3, 3, "blue", True), .08); m.box(-7.3, 7.3, 5, 5.4, -3.9, 3.3, "grey", .06)
    sign(m, "SQUID", 7.6, 10.4, 3.2, 7.4, -2.6); m.tube([(9, 0, -2.4), (9, 3.2, -2.4)], .12, "grey", 5, .03)
    m = new("HK_LAMP")  # iron lamp of the slopes
    m.tube([(0, 0, 0), (0, 3.6, 0)], [.12, .08], "dark", 5, .03); m.box(-.7, .7, 3.4, 3.5, -.06, .06, "dark", .02)
    for x in (-.7, .7):
        m.box(x - .2, x + .2, 3.5, 4.1, -.2, .2, "lamp", .03, top=(-.06, -.06, -.06)); m.box(x - .3, x + .3, 4.1, 4.3, -.3, .3, "dark", .03, top=(.2, .2, .2))
    board(new("HK_SIGN"))


PLACE = dict(HIMEJI=himeji, NAGOYA=nagoya, MORIOKA=morioka, HAKODATE=hakodate)
