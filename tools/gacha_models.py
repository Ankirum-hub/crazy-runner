# The capsule machine of the garage (texture "cars", pictures in paint_cars3.py). Run by build_models.py after player_cars3.py.
# Its front looks towards -z: the camera of the garage stands there. The knob and the two halves of a capsule move on their own.
C.update(shell=((226, 52, 66), GLOSS), shell2=((172, 34, 58), GLOSS), rim=((250, 246, 240), GLOSS), half=((255, 112, 160), GLOSS), clear=((226, 246, 255), GLOSS))

m = model("GACHA")
for s in (-1, 1):  # feet
    for z in (-.17, .17):
        m.box(*sorted((s * .20, s * .28)), 0, .07, z - .04, z + .04, "black", .012)
m.box(-.32, .32, .06, .13, -.26, .26, "shell2", .016, bevel=.012)
m.box(-.30, .30, .13, .64, -.24, .24, "shell", .02, bevel=.02)
m.box(-.32, .32, .64, .69, -.26, .26, "rim", .014, bevel=.012)
gl = T("GACHA_GLASS", "z", -.28, .28, .69, 1.21, cap=UNLIT)
sd = T("GACHA_GLASS", "x", -.23, .23, .69, 1.21, cap=UNLIT)
m.box(-.28, .28, .69, 1.21, -.23, .23, lambda n, c: gl if abs(n.z) > .5 else sd if abs(n.x) > .5 else "rim", .02)
for s in (-1, 1):
    for z in (-.235, .235):  # posts at the corners of the glass
        m.box(*sorted((s * .265, s * .305)), .69, 1.21, z - .02, z + .02, "rim", .01)
m.box(-.32, .32, 1.21, 1.27, -.26, .26, "shell", .016, bevel=.014)
m.box(-.27, .27, 1.27, 1.50, -.05, .05, "shell2", .018, bevel=.016)
m.panel([(-.25, 1.29, -.054), (.25, 1.29, -.054), (.25, 1.48, -.054), (-.25, 1.48, -.054)], T("GACHA_SIGN", "z", -.25, .25, 1.29, 1.48, cap=UNLIT), (0, 0, -1))
m.panel([(-.27, .15, -.243), (.27, .15, -.243), (.27, .62, -.243), (-.27, .62, -.243)], T("GACHA_FRONT", "z", -.27, .27, .15, .62, cap=GLOSS), (0, 0, -1))
m.box(-.13, .13, .155, .185, -.36, -.24, "rim", .012, bevel=.01)                                                             # the tray

m = model("GACHA_KNOB")
m.cyl("z", 0, 0, 0, .085, .015, "rim", 14, ink=.012)
m.box(-.075, .075, -.018, .018, -.05, -.012, "chrome", .010, bevel=.008)


def half(name, s, mat):
    """half a capsule of radius 1 with its flat side at y = 0"""
    m = model(name)
    n, rings = 12, [(1, 0), (.93, .37), (.71, .71), (.36, .93)]
    pts = [(r * math.cos(2 * math.pi * k / n), s * y, r * math.sin(2 * math.pi * k / n)) for r, y in rings for k in range(n)] + [(0, s, 0)]
    f = [(a * n + k, a * n + (k + 1) % n, a * n + n + (k + 1) % n, a * n + n + k) for a in range(3) for k in range(n)]
    f += [(3 * n + k, 3 * n + (k + 1) % n, 4 * n) for k in range(n)] + [tuple(range(n))]
    m.part(pts, f, mat, .07, 0, 60)


half("CAPSULE_TOP", 1, "clear")
half("CAPSULE_FOOT", -1, "half")
