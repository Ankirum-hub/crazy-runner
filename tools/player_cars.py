# The cars the player can buy. build_models.py runs this file inside its own namespace (Model, T, shell, coupe...),
# with PAGE = "cars": the pictures come from paint_cars.py. Wheels are separate models, because they steer and turn.
# Every car stands on y = 0, wheels at the places written in CAR_LOOK (src/core/view.c).
from paint_cars import SIDE, REAR, NOSE, CHIN

C.update(soft=((44, 42, 56), MATTE), trim=((34, 34, 46), MATTE), rim=((206, 210, 224), METAL), seat=((54, 50, 72), MATTE),
         stripe=((214, 34, 44), UNLIT), amber=((255, 160, 50), UNLIT), fog=((255, 206, 30), UNLIT), wood=((176, 124, 78), MATTE),
         leaf=((96, 186, 74), MATTE), carrot=((255, 134, 40), MATTE), radish=((246, 236, 240), MATTE), bulb=((255, 248, 214), UNLIT))


def side_t(key, cell=None):
    return T(cell or "SIDE_" + key, "x", *SIDE[key], PAINT, GLOSS)


def body(m, key, st, bonnet, round_=False, bevel=.022, inner=()):
    """st: (z, half width, sill y, shoulder y, deck y). round_: soft shoulders, for the small roadsters.
    inner: places along z where an end closes a cockpit and is dark"""
    s = side_t(key)
    if round_:
        ring = lambda w, yb, ys, yd: [(w - .12, yb), (w - .025, yb + .08), (w, yb + (ys - yb) * .55), (w - .025, ys - .04), (w - .09, ys + (yd - ys) * .45), (w - .24, yd)]
    else:
        ring = lambda w, yb, ys, yd: [(w - .07, yb), (w - .005, yb + .09), (w + .012, yb + (ys - yb) * .58), (w - .03, ys), (w - .11, yd)]

    def pick(n, c):
        if abs(n.x) > .55:
            return s
        if abs(n.z) > .9 and any(abs(c.z - q) < .03 for q in inner):
            return "trim"
        if n.y > .8 and bonnet[0] < c.z < bonnet[1]:
            return T("BONNET", "y", -.8, .8, *bonnet, PAINT, GLOSS)
        return "black" if n.y < -.5 else PAINT
    m.loft([(z, ring(w, yb, ys, yd)) for z, w, yb, ys, yd in st], pick, .035, bevel)
    return s


def face(m, kind, key, z, dz=0.0, w=None):
    """REAR_, NOSE_ or CHIN_ picture, flat or leaning by dz at the top"""
    hw, y0, y1 = w or {"REAR": REAR, "NOSE": NOSE, "CHIN": CHIN}[kind][key]
    s = -1 if kind == "REAR" else 1
    m.panel([(-hw, y0, z), (hw, y0, z), (hw, y1, z + dz), (-hw, y1, z + dz)], T(kind + "_" + key, "z", s * hw, -s * hw, y0, y1, cap=UNLIT), (0, 0, s))


def nose(m, key, z, xb, xo, zo):
    """NOSE_ picture bent round the corners: flat to xb, then back to (xo, zo)"""
    hw, y0, y1 = NOSE[key]
    t = T("NOSE_" + key, "z", hw, -hw, y0, y1, cap=UNLIT)
    m.panel([(-xb, y0, z), (xb, y0, z), (xb, y1, z), (-xb, y1, z)], t, (0, 0, 1))
    for s in (-1, 1):
        m.panel([(s * xb, y0, z), (s * xo, y0, zo), (s * xo, y1, zo), (s * xb, y1, z)], t, (s, 0, 1))


def plate(m, key, x, y, z, w=.17, h=.075):
    m.panel([(x - w, y - h, z), (x + w, y - h, z), (x + w, y + h, z), (x - w, y + h, z)], T("PLATE_" + key, "z", x - w, x + w, y - h, y + h, cap=UNLIT), (0, 0, -1))


def mirrors(m, x, y, z, mat, w=.20, h=.12):
    for s in (-1, 1):
        m.box(*sorted((s * x, s * (x + w))), y, y + h, z, z + .13, mat, .018, bevel=.02)
        m.box(*sorted((s * (x + .035), s * (x + w - .02))), y + .015, y + h - .015, z - .015, z, "cyan", 0)


def wheel_model(name, r, w=.12):
    q = model("WHEEL_" + name)
    q.cyl("x", 0, 0, 0, r, w, T("WHEEL_" + name, "x", -r, r, -r, r), 18, ink=.02, side="tyre", bevel=.02)


# --- ANKI Horizon 31: coupe() is in build_models.py -------------------------------------------
h = model("HORIZON")
coupe(h, PAINT, "SIDE_COUPE")
# one-piece spoiler standing on the boot, its ends running down to the wings
h.wing = True
sp = lambda n, c: T("SPOILER", "z", -.78, .78, .93, 1.075, PAINT, GLOSS) if n.z < -.6 else PAINT
h.loft([(-2.30, [(.755, .955), (.745, 1.075)]), (-2.17, [(.785, .90), (.765, 1.085)]), (-1.98, [(.79, .88), (.765, 1.03)]), (-1.80, [(.78, .87), (.75, .925)])], sp, 0.028, .018)
h.panel([(-.71, .965, -2.314), (-.47, .965, -2.314), (-.47, 1.05, -2.310), (-.71, 1.05, -2.310)], T("BADGE", "z", -.71, -.47, .965, 1.05, cap=UNLIT), (0, 0, -1))
h.wing = False
h.tube([(-.56, 1.27, .10), (-.56, 1.30, .02)], .02, "black", 4, ink=0)

w = model("WHEEL")  # the player's wheels steer and turn: outer face towards +x
w.cyl("x", 0, 0, 0, 0.31, 0.12, T("WHEEL_SPORT", "x", -.31, .31, -.31, .31), 18, ink=0.02, side="tyre", bevel=.02)

# --- ANKI Horizon 32: wide arches, four round lamps, a tall wing -----------------------------
m = model("CAR_H32")
two = body(m, "H32", [(-2.24, .78, .38, .84, .895), (-2.12, .84, .28, .895, .95), (-1.30, .865, .23, .905, .96), (-.30, .845, .22, .875, .925), (.90, .85, .22, .845, .895),
                      (1.55, .85, .24, .785, .835), (2.02, .815, .28, .70, .745), (2.14, .77, .34, .66, .70)], (.92, 2.0))
m.cabin(-1.66, .98, -.88, .08, .745, .565, .915, 1.33, PAINT, [(.43, .93), (.245, .405)], rear=(.06, .94, .08, .90), bevel=.05)
m.loft([(-2.38, [(.76, .24), (.80, .30), (.80, .50), (.75, .55)]), (-2.22, [(.84, .22), (.865, .29), (.865, .51), (.83, .565)]), (-1.72, [(.84, .22), (.868, .29), (.868, .50), (.83, .55)])], PAINT, .03, .02)
m.box(-.66, .66, .15, .25, -2.32, -2.0, "trim", .015)
m.loft([(1.70, [(.83, .24), (.86, .30), (.86, .50), (.82, .57)]), (2.16, [(.80, .22), (.835, .30), (.835, .50), (.79, .57)]), (2.32, [(.70, .22), (.75, .30), (.75, .49), (.71, .55)])], PAINT, .03, .02)
m.box(-.76, .76, .13, .22, 1.98, 2.36, PAINT, .02, top=(.02, 0, .05), bevel=.015)
m.sym(.76, .865, .17, .29, -.86, .88, PAINT, .02, bevel=.025)
for z in (-1.30, 1.31):
    m.arch(z, .325, .36, .44, .79, .90, two)
face(m, "REAR", "H32", -2.258); face(m, "NOSE", "H32", 2.155, -.02); face(m, "CHIN", "H32", 2.335, w=(.735, .235, .54))
for s in (-1, 1):  # orange corner lamps run round to the sides
    m.panel([(s * .77, .60, 2.15), (s * .832, .61, 1.95), (s * .826, .70, 1.95), (s * .765, .705, 2.13)], "amber", (s, 0, .6))
plate(m, "H32", 0, .40, -2.392); m.box(-.24, .24, .30, .50, -2.386, -2.36, "trim", 0)
m.box(-.79, .79, .255, .275, -2.392, -2.36, "trim", 0)
mirrors(m, .74, .94, .62, PAINT)
m.wing = True
m.box(-.77, .77, 1.165, 1.215, -2.40, -2.04, PAINT, .03, top=(.01, .05, .02), bevel=.02)                      # wing
m.box(-.74, .74, 1.21, 1.235, -2.40, -2.34, "trim", 0)
for s in (-1, 1):  # its ends come down into the boot
    a = [(s * .775, .90, -2.12), (s * .66, .90, -2.12), (s * .66, .90, -1.80), (s * .775, .90, -1.80), (s * .775, 1.17, -2.38), (s * .66, 1.17, -2.38), (s * .66, 1.17, -2.06), (s * .775, 1.17, -2.06)]
    m.part(a, BOX, PAINT, .025, .015)
m.wing = False
m.cyl("z", -.50, .20, -2.40, .085, .10, "black", 12, ink=.015, side="chrome")
wheel_model("H32", .325, .125)

# --- TANAKA Minimo: a kei truck with vegetables in the bed -----------------------------------
m = model("CAR_MINIMO")
m.sym(.30, .42, .30, .50, -1.70, 1.2, "trim", .015); m.box(-.60, .60, .36, .56, -1.55, .5, "trim", .015)                              # frame
m.box(-.71, .71, .56, .62, -1.76, .40, "trim", .02)
SB = lambda s: T("SIDE_MINIMO", "x", -1.78, .36, .60, .96, PAINT, GLOSS)
m.box(-.73, -.67, .60, .95, -1.78, .38, lambda n, c: SB(-1) if n.x < -.7 else PAINT, .03, bevel=.012)
m.box(.67, .73, .60, .95, -1.78, .38, lambda n, c: SB(1) if n.x > .7 else PAINT, .03, bevel=.012)
m.box(-.73, .73, .60, .95, -1.80, -1.74, PAINT, .03, bevel=.012)
m.box(-.72, .72, .60, .95, .32, .38, PAINT, .02)
m.panel([(-.67, .66, -1.74), (.67, .66, -1.74), (.67, .66, .32), (-.67, .66, .32)], "dark", (0, 1, 0))
m.box(-.735, .735, .935, .965, -1.80, -1.73, "trim", .01); m.sym(.665, .738, .935, .965, -1.73, .38, "trim", .01)
face(m, "REAR", "MINIMO", -1.815)
m.box(-.70, .70, .40, .575, -1.80, -1.70, "trim", .02)
ca = T("CAB_MINIMO", "x", .40, 1.72, .30, 1.10, PAINT, GLOSS)
cab_p = [(.42, [(.66, .34), (.72, .42), (.735, .80), (.72, 1.06), (.60, 1.70), (.54, 1.74)]), (1.02, [(.66, .34), (.72, .42), (.735, .80), (.72, 1.06), (.60, 1.72), (.54, 1.76)]),
         (1.30, [(.66, .34), (.72, .42), (.735, .80), (.715, 1.06), (.665, 1.34), (.61, 1.385)]), (1.52, [(.66, .34), (.72, .42), (.735, .80), (.70, 1.06), (.69, 1.09), (.66, 1.10)]),
         (1.70, [(.62, .36), (.69, .42), (.705, .72), (.69, .96), (.68, .97), (.66, .98)])]
m.loft(cab_p, lambda n, c: ca if abs(n.x) > .55 and c.y < 1.08 else T("ROOF", "y", -.6, .6, .42, 1.05, PAINT, GLOSS) if n.y > .9 and c.y > 1.6 else "black" if n.y < -.6 else PAINT, .035, .018)
g = lambda u, v: (u * (.655 - .115 * v), 1.112 + .66 * v, 1.538 - .50 * v)                                                               # windscreen
m.panel([g(-.97, .04), g(.97, .04), g(.97, .90), g(-.97, .90)], T("GLASS_SIDE", "z", .66, -.66, 1.10, 1.70, cap=GLOSS), (0, .5, 1))
for s in (-1, 1):
    m.panel([(s * .737, 1.09, .52), (s * .737, 1.09, 1.40), (s * .640, 1.56, 1.06), (s * .640, 1.58, .52)], T("GLASS_SIDE", "x", .5, 1.4, 1.08, 1.58, cap=GLOSS), (s, .2, 0))
m.panel([(-.58, 1.10, .408), (.58, 1.10, .408), (.54, 1.64, .408), (-.54, 1.64, .408)], T("CABBACK", "z", -.58, .58, 1.08, 1.66, cap=GLOSS), (0, 0, -1))
m.tube([(-.66, .96, .28), (-.60, 1.80, .30), (.60, 1.80, .30), (.66, .96, .28)], .028, "trim", 5, .015)                                    # guard behind the cab
m.box(-.72, .72, .34, .68, 1.62, 1.80, "trim", .03, top=(.03, 0, .03), bevel=.03)
face(m, "NOSE", "MINIMO", 1.715, -.012); face(m, "CHIN", "MINIMO", 1.812, -.02)
mirrors(m, .76, 1.12, 1.26, "trim", .13, .20)
for z in (-1.02, .98):
    m.arch(z, .28, .31, .36, .69, .748, PAINT if z > 0 else "trim", 7)
for x, z, veg in ((-.34, -1.30, "leaf"), (.33, -1.22, "carrot"), (-.32, -.50, "radish"), (.34, -.44, "leaf")):
    k = T("CRATE", "z", x - .27, x + .27, .66, .94); kx = T("CRATE", "x", z - .27, z + .27, .66, .94)
    m.box(x - .27, x + .27, .66, .94, z - .27, z + .27, lambda n, c: k if abs(n.z) > .7 else kx if abs(n.x) > .7 else "wood", .02)
    if veg == "leaf":
        for dx, dz in ((-.12, -.11), (.13, -.09), (0, .12)):
            m.ball(x + dx, 1.0, z + dz, .135, .8, veg, 1, .018, .08)
    else:
        for q in range(4):
            m.cyl("x", x + (q % 2) * .04 - .02, .965 + (q % 2) * .05, z - .18 + q * .12, .062, .20, veg, 6, ink=.012, r2=.03)
m.cyl("z", .46, .30, -1.72, .035, .10, "black", 8, ink=.01, side="chrome")
wheel_model("MINIMO", .28, .085)

# --- RENÉ 12 Turbo: boxy saloon, one long red and black lamp band, wing on feet ---------------
m = model("CAR_R12")
two = body(m, "R12", [(-2.22, .80, .36, .87, .935), (-2.12, .835, .27, .91, .965), (-1.28, .845, .23, .925, .98), (.98, .845, .23, .875, .925), (1.90, .83, .26, .80, .845), (2.15, .79, .32, .765, .805)], (1.0, 2.05))
m.cabin(-1.74, 1.10, -1.06, .20, .755, .60, .935, 1.38, PAINT, [(.62, .935), (.325, .595), (.155, .295)], rear=(.06, .94, .10, .90), bevel=.035)
m.loft([(-2.38, [(.79, .23), (.825, .27), (.825, .47), (.79, .53)]), (-2.18, [(.83, .22), (.865, .26), (.865, .48), (.83, .54)]), (-1.68, [(.83, .22), (.865, .26), (.865, .48), (.83, .54)])], PAINT, .03, .015)
m.loft([(1.72, [(.83, .20), (.86, .25), (.86, .47), (.82, .53)]), (2.18, [(.82, .19), (.85, .24), (.85, .47), (.80, .53)]), (2.31, [(.78, .18), (.81, .22), (.81, .47), (.78, .52)])], PAINT, .03, .015)
m.box(-.80, .80, .15, .205, 2.10, 2.35, PAINT, .015)
m.sym(.76, .865, .17, .29, -.88, .92, PAINT, .02, bevel=.02)
for z in (-1.28, 1.33):
    m.arch(z, .315, .35, .405, .775, .872, two)
face(m, "REAR", "R12", -2.238); face(m, "NOSE", "R12", 2.168, -.015); face(m, "CHIN", "R12", 2.326)
m.box(-.825, .825, .40, .42, -2.392, -2.36, "trim", 0)
for s in (-1, 1):  # side indicators
    m.box(*sorted((s * .84, s * .866)), .60, .65, 1.70, 1.80, "amber", 0)
mirrors(m, .755, .955, .72, PAINT)
m.wing = True
m.box(-.68, .68, 1.085, 1.125, -2.24, -2.03, PAINT, .025, top=(.02, .03, .01), bevel=.012)
for x in (-.62, -.22, .22, .62):
    m.box(x - .035, x + .035, .95, 1.09, -2.17, -2.08, PAINT, .015)
m.wing = False
m.tube([(-.10, 1.38, .10), (-.10, 1.74, -.24)], .008, "black", 3, 0)
m.cyl("z", -.42, .20, -2.36, .055, .08, "black", 10, ink=.012, side="chrome")
wheel_model("R12", .315)

# --- PAULO 520 GTX: small three-door, black strips with a red line -----------------------------
m = model("CAR_P520")
two = body(m, "P520", [(-1.84, .765, .36, .87, .935), (-1.72, .79, .28, .895, .955), (-1.20, .80, .24, .90, .96), (.72, .80, .24, .855, .905), (1.45, .785, .26, .785, .835), (1.76, .745, .32, .73, .775)], (.74, 1.66))
m.cabin(-1.80, .84, -1.24, -.08, .72, .575, .915, 1.375, PAINT, [(.485, .925), (.265, .455)], rear=(.07, .93, .10, .90), bevel=.05)
m.wing = True
m.box(-.56, .56, 1.345, 1.385, -1.36, -1.20, "trim", .012, top=(.02, .02, 0))                                                          # lip above the hatch
m.wing = False
for a, b, zz in ((-1.95, -1.56, 1), (1.60, 1.90, -1)):  # bumpers: black band over the painted skirt
    m.box(-.80, .80, .42, .575, a, b, "trim", .025, top=(.015, .015, .015), bevel=.025)
    m.box(-.785, .785, .22, .43, a + .02, b - .02, PAINT, .025, bevel=.03)
    z = a - .004 if zz > 0 else b + .004
    m.panel([(-.785, .505, z), (.785, .505, z), (.785, .525, z), (-.785, .525, z)], "stripe", (0, 0, -zz))
m.sym(.79, .822, .435, .565, -.80, .82, "trim", .015, bevel=.01)
for s in (-1, 1):
    for z0, z1 in ((-.79, .81), (-1.92, -1.60), (1.62, 1.86)):
        x = .826 if z0 == -.79 else .804
        m.panel([(s * x, .505, z0), (s * x, .505, z1), (s * x, .525, z1), (s * x, .525, z0)], "stripe", (s, 0, 0))
    m.panel([(s * .715, .985, -1.44), (s * .715, .985, -1.24), (s * .688, 1.075, -1.24), (s * .688, 1.075, -1.40)],
            T("TAG_P520", "x", *((-1.42, -1.24) if s > 0 else (-1.24, -1.42)), .985, 1.075, cap=UNLIT), (s, .2, 0))
for z in (-1.20, 1.22):
    m.arch(z, .30, .335, .415, .75, .85, "trim")
face(m, "REAR", "P520", -1.856); face(m, "NOSE", "P520", 1.776, -.015); face(m, "CHIN", "P520", 1.886); plate(m, "P520", 0, .33, -1.936, .19, .065)
for x in (-.36, .36):
    m.box(x - .06, x + .06, .30, .36, -1.936, -1.92, "stripe", 0)
mirrors(m, .72, .93, .56, "trim")
m.tube([(-.24, 1.02, -1.77), (.30, 1.00, -1.80)], .012, "black", 3, 0)                                                                  # wiper
m.cyl("z", -.42, .20, -1.94, .045, .08, "black", 8, ink=.012, side="chrome")
wheel_model("P520", .30)

# --- TANAKA Bite: tiny mid-engined roadster, soft top closed --------------------------------------
m = model("CAR_BITE")
two = body(m, "BITE", [(-1.72, .62, .40, .70, .77), (-1.60, .70, .28, .77, .85), (-1.12, .745, .22, .82, .905), (-.40, .735, .20, .79, .865), (.62, .735, .20, .735, .80), (1.12, .735, .22, .655, .72),
                       (1.50, .69, .27, .60, .655), (1.70, .56, .33, .555, .60)], (.70, 1.45), True)
m.cabin(-1.06, .74, -.60, .04, .665, .49, .775, 1.20, "soft", [(.425, .935)], rear=(.16, .84, .16, .84), bevel=.07)
m.tube([(-.675, .765, .77), (-.495, 1.20, .05), (.495, 1.20, .05), (.675, .765, .77)], .032, PAINT, 5, .015)                               # windscreen frame
m.loft([(-1.80, [(.56, .24), (.62, .29), (.62, .47), (.58, .52)]), (-1.62, [(.68, .22), (.725, .28), (.725, .48), (.68, .53)]), (-1.42, [(.70, .22), (.742, .28), (.742, .46), (.70, .50)])], PAINT, .028, .02)
m.loft([(1.38, [(.69, .22), (.725, .27), (.725, .40), (.69, .45)]), (1.62, [(.62, .20), (.66, .25), (.66, .39), (.62, .43)]), (1.79, [(.46, .20), (.50, .25), (.50, .37), (.46, .41)])], PAINT, .028, .02)
for z in (-1.14, 1.13):
    m.arch(z, .275, .305, .355, .675, .757, two)
face(m, "REAR", "BITE", -1.838, .075); nose(m, "BITE", 1.715, .555, .70, 1.51)
m.panel([(-.49, .20, 1.804), (.49, .20, 1.804), (.49, .40, 1.80), (-.49, .40, 1.80)], T("CHIN_BITE", "z", .62, -.62, .20, .40, cap=UNLIT), (0, 0, 1))
mirrors(m, .68, .85, .46, PAINT, .17, .10)
m.wing = True
m.box(-.52, .52, .845, .875, -1.60, -1.50, PAINT, .015, top=(.02, .02, .02))
m.wing = False
m.cyl("z", .34, .22, -1.80, .05, .07, "black", 10, ink=.012, side="chrome")
wheel_model("BITE", .275, .10)

# --- NATSUMI Matata: open roadster, lamps up, roll bar for the magnet -----------------------------
m = model("CAR_MATATA")
m.flush = MF, MB = .50, -.94  # the cockpit is a real hole between a front, a rear and two doors
ST = [(-1.95, .66, .42, .70, .765), (-1.80, .78, .30, .79, .86), (-1.13, .835, .22, .835, .91), (MB, .83, .215, .825, .90)], [(MF, .82, .20, .77, .835), (.62, .82, .20, .765, .83), (1.16, .83, .22, .72, .785), (1.62, .77, .27, .615, .675), (1.88, .62, .33, .515, .565)]
for st in ST:
    two = body(m, "MATATA", st, (.75, 1.75), True, inner=(MB, MF))
for s in (-1, 1):  # doors
    ring = lambda w, yb, ys, yd: [(.60, .30), (w - .12, yb), (w - .025, yb + .08), (w, yb + (ys - yb) * .55), (w - .025, ys - .04), (w - .09, ys + (yd - ys) * .45), (w - .17, yd - .01), (.60, yd - .02)]
    pts = [(s * x, y, z) for z, r in ((MB, ring(.83, .215, .825, .90)), (-.30, ring(.815, .20, .79, .86)), (MF, ring(.82, .20, .77, .835))) for x, y in r]
    f = [(q * 8 + k, q * 8 + (k + 1) % 8, q * 8 + 8 + (k + 1) % 8, q * 8 + 8 + k) for q in (0, 1) for k in range(8)] + [tuple(range(8)), tuple(range(16, 24))]
    m.part(pts, f, lambda n, c: "trim" if n.x * s < -.5 else two if abs(n.x) > .55 else "black" if n.y < -.5 else PAINT, .035, .0, 62)
m.flush = ()
m.panel([(-.62, .32, MB), (.62, .32, MB), (.62, .32, MF), (-.62, .32, MF)], "black", (0, 1, 0))
m.box(-.09, .09, .32, .50, MB, .30, "trim", .015, bevel=.02)                                                                               # tunnel
m.box(-.61, .61, .60, .90, .40, .72, "trim", .018, top=(.03, .06, .10), bevel=.03)                                                        # dashboard
m.box(-.62, .62, .83, .945, -1.16, -.92, "soft", .025, top=(.04, .05, .03), bevel=.03)                                                    # folded top
for x in (-.34, .34):  # seats; the driver's hip point is (.34, .54, -.35); her seat is low and has no headrest, so that she shows from behind
    top = .96 if x > 0 else 1.10
    k = T("SEAT", "z", x - .22, x + .22, .62, 1.10)
    m.box(x - .23, x + .23, .32, .42, -.66, -.08, "seat", .02, bevel=.03)
    m.box(x - .22, x + .22, .38, top, -.86, -.66, lambda n, c: k if abs(n.z) > .7 else "seat", .02, top=(.04, .0, .06), bevel=.03)
    if x < 0:
        m.box(x - .13, x + .13, 1.09, 1.24, -.85, -.74, "seat", .018, top=(.02, .01, .01), bevel=.025)
m.tube([(-.60, .86, -.90), (-.57, 1.22, -.90), (-.48, 1.31, -.90), (.48, 1.31, -.90), (.57, 1.22, -.90), (.60, .86, -.90)], .034, "chrome", 6, .02)
wx = lambda u, v: (u * (.66 - .13 * v), .85 + .40 * v, .84 - .50 * v)                                                                      # windscreen
m.tube([(-.69, .78, .87), wx(-1, .92), wx(-.9, 1), wx(.9, 1), wx(1, .92), (.69, .78, .87)], .030, "trim", 5, .015)
gl = [wx(-.96, .04), wx(.96, .04), wx(.93, .95), wx(-.93, .95)]
m.panel(gl, T("GLASS_SIDE", "z", .66, -.66, .85, 1.25, cap=GLOSS), (0, .5, 1)); m.panel(gl, T("SCREEN", "z", -.66, .66, .85, 1.25, cap=UNLIT), (0, -.5, -1))
m.loft([(-2.04, [(.62, .27), (.68, .32), (.68, .46), (.63, .52)]), (-1.84, [(.76, .24), (.80, .30), (.80, .49), (.76, .55)]), (-1.50, [(.80, .22), (.835, .28), (.835, .47), (.79, .52)])], PAINT, .03, .02)
m.loft([(1.50, [(.78, .22), (.82, .27), (.82, .43), (.77, .49)]), (1.82, [(.69, .20), (.73, .25), (.73, .42), (.68, .47)]), (2.02, [(.46, .20), (.51, .25), (.51, .40), (.47, .44)])], PAINT, .03, .02)
for z in (-1.13, 1.15):
    m.arch(z, .30, .33, .385, .765, .848, two)
face(m, "REAR", "MATATA", -2.07, .09); face(m, "NOSE", "MATATA", 2.03, -.13)
m.panel([(-.46, .21, 2.034), (.46, .21, 2.034), (.46, .40, 2.03), (-.46, .40, 2.03)], T("CHIN_MATATA", "z", .62, -.62, .20, .40, cap=UNLIT), (0, 0, 1))
for s in (-1, 1):  # pop-up lamps, fully raised: the bonnet is at .68 in front of them
    x0, x1 = sorted((s * .36, s * .62))
    m.box(x0, x1, .60, .935, 1.30, 1.60, lambda n, c: PAINT if n.y > .5 else "trim", .022, top=(.015, .10, 0), bevel=.02)
    m.cyl("z", s * .49, .81, 1.605, .092, .012, "bulb", 12, ink=.0, side="chrome")
    m.box(*sorted((s * .835, s * .855)), .47, .51, 1.52, 1.62, "amber", 0)
mirrors(m, .75, .87, .62, PAINT, .17, .11)
m.cyl("z", .40, .23, -2.03, .05, .08, "black", 10, ink=.012, side="chrome")
wheel_model("MATATA", .30, .105)

# --- ANKI Horizon 33 500L: rounder and wider, tall wing with a dark blade, deep front bumper ---
m = model("CAR_H33")
three = body(m, "H33", [(-2.30, .77, .38, .82, .885), (-2.14, .85, .28, .90, .955), (-1.36, .885, .23, .925, .985), (-.30, .855, .22, .885, .935), (.95, .865, .22, .845, .90),
                        (1.60, .865, .24, .765, .825), (2.05, .82, .28, .67, .73), (2.22, .75, .34, .62, .67)], (1.0, 2.08), bevel=.03)
m.cabin(-1.80, 1.06, -.82, .10, .755, .555, .92, 1.34, PAINT, [(.44, .93), (.235, .415)], rear=(.07, .93, .08, .90), bevel=.07)
m.loft([(-2.44, [(.74, .24), (.80, .30), (.80, .49), (.74, .55)]), (-2.26, [(.85, .22), (.885, .29), (.885, .51), (.84, .575)]), (-1.80, [(.86, .22), (.89, .29), (.89, .50), (.85, .55)])], PAINT, .03, .03)
m.box(-.60, .60, .15, .25, -2.38, -2.0, "trim", .015)
m.loft([(1.76, [(.85, .22), (.885, .29), (.885, .50), (.84, .57)]), (2.22, [(.81, .20), (.85, .28), (.85, .48), (.80, .56)]), (2.42, [(.70, .20), (.76, .27), (.76, .47), (.70, .545)])], PAINT, .03, .03)
m.box(-.745, .745, .12, .20, 2.02, 2.435, PAINT, .02, top=(.01, 0, .02), bevel=.015)
m.sym(.78, .895, .15, .30, -.90, .92, PAINT, .02, top=(.03, 0, 0), bevel=.03)
for z in (-1.36, 1.36):
    m.arch(z, .335, .37, .465, .81, .925, three)
face(m, "REAR", "H33", -2.318); face(m, "NOSE", "H33", 2.262, -.03); face(m, "CHIN", "H33", 2.438, w=(.755, .20, .535))
for s in (-1, 1):
    m.panel([(s * .772, .567, 2.255), (s * .838, .585, 1.99), (s * .834, .685, 1.99), (s * .77, .69, 2.235)], "night", (s, 0, .6))  # lamps run round the corner
    q = [(-1.98, .885), (-1.70, .895)] if s > 0 else [(-1.70, .895), (-1.98, .885)]
    m.panel([(s * (x + .012), .765, z) for z, x in q] + [(s * (x - .002), .845, z) for z, x in reversed(q)], T("LOGO_H33", "x", q[0][0], q[1][0], .765, .845, cap=UNLIT), (s, 0, 0))
plate(m, "H33", 0, .40, -2.452); m.box(-.24, .24, .30, .50, -2.446, -2.42, "trim", 0)
mirrors(m, .755, .93, .70, PAINT)
m.wing = True
m.box(-.70, .70, 1.175, 1.215, -2.44, -2.10, "trim", .03, top=(0, .05, .02), bevel=.015)                       # dark blade between
for s in (-1, 1):                                                                                              # painted ends
    a = [(s * .80, .92, -2.20), (s * .70, .92, -2.20), (s * .70, .92, -1.72), (s * .80, .92, -1.72), (s * .80, 1.26, -2.50), (s * .70, 1.26, -2.50), (s * .70, 1.26, -2.14), (s * .80, 1.26, -2.14)]
    m.part(a, BOX, PAINT, .025, .015)
m.wing = False
m.cyl("z", -.54, .20, -2.46, .095, .10, "black", 12, ink=.015, side="chrome")
wheel_model("H33", .335, .13)
