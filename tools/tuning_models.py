# What the garage sells for the cars (rims, wings, lucky charms) and the furniture that comes with a larger collection.
# Run by build_models.py inside its own namespace, with PAGE = "cars"; pictures: paint_tuning.py. The lists follow the order
# of cars.h. Rims have the size of the wheel of the HORIZON 31, view.c scales them.
import paint_tuning

C.update(tint=((255, 255, 255), GLOSS), brocade=((255, 206, 84), MATTE), cord=((250, 246, 240), MATTE), cup=((255, 196, 40), METAL),
         neonp=((255, 120, 200), UNLIT), neonc=((110, 230, 255), UNLIT), drum=((40, 104, 176), MATTE), cat=((255, 204, 60), GLOSS), pink=((255, 130, 160), UNLIT),
         board=((110, 72, 56), MATTE), sofa=((176, 40, 60), MATTE), box1=((226, 60, 66), MATTE), box2=((60, 130, 210), MATTE), box3=((250, 200, 70), MATTE))

for n in ("SIX", "MESH", "DEEP", "FAN", "SAKURA"):
    q = model("RIM_" + n)
    q.cyl("x", 0, 0, 0, .31, .12, T("RIM_" + n, "x", -.31, .31, -.31, .31), 18, ink=.02, side="tyre", bevel=.02)

# --- wings: y = 0 on the boot, z = 0 at its rear end; everything is
# multiplied by the paint of the car (add_wing in view.c), so only white and black parts keep their look ---------
w = model("WING_DUCK")
w.loft([(-.05, [(.70, .085), (.69, .135)]), (.10, [(.73, -.02), (.72, .085)]), (.34, [(.72, -.03), (.71, .015)])], "tint", .026, .015)


def blade(m, y, z0, z1, hw, mat="tint", t=.022, up=.035):
    """one blade, its rear edge higher; z0 rear, z1 front"""
    m.loft([(z0, [(hw, y + up), (hw, y + up + t)]), ((z0 + z1) / 2, [(hw, y - .004), (hw, y + t * 1.5)]), (z1, [(hw, y), (hw, y + t)])], mat, .024, .008)


def ends(m, x, y0, y1, z0, z1, mat):
    for s in (-1, 1):
        m.box(*sorted((s * x, s * (x + .022))), y0, y1, z0, z1, mat, .018, top=(0, 0, .05), bevel=.008)


def stand(m, x, y, z0, z1, lean, mat="trim", t=.03):
    for s in (-1, 1):
        a, b = sorted((s * x, s * (x + t)))
        p = [(a, -.05, z0), (b, -.05, z0), (b, -.05, z1), (a, -.05, z1), (a, y, z0 + lean + .02), (b, y, z0 + lean + .02), (b, y, z1 + lean - .03), (a, y, z1 + lean - .03)]
        m.part(p, BOX, mat, .018, .006)


w = model("WING_GT")
blade(w, .27, -.20, .10, .76); ends(w, .76, .20, .37, -.23, .12, "trim"); stand(w, .40, .28, -.02, .16, -.07)
w.box(-.76, .76, .318, .345, -.205, -.19, "trim", 0)
w = model("WING_TWIN")
blade(w, .20, -.10, .16, .74); blade(w, .37, -.25, .02, .74); ends(w, .74, .12, .46, -.28, .18, "tint"); stand(w, .36, .21, .02, .20, -.05)
for s in (-1, 1):  # a bolt on each end plate
    w.cyl("x", s * .765, .30, -.05, .035, .006, "trim", 8, ink=0)
w = model("WING_SKY")  # as high as the roof and higher: the fashion of car parks at midnight
blade(w, .66, -.36, .06, .82, up=.06); ends(w, .82, .52, .82, -.42, .10, "tint")
for s in (-1, 1):
    w.tube([(s * .50, -.05, .20), (s * .50, .28, .02), (s * .50, .66, -.14)], .026, "chrome", 6, .014)
    w.tube([(s * .50, -.05, -.02), (s * .50, .66, -.22)], .020, "chrome", 5, .012)
    w.tube([(s * .50, .30, -.02), (s * .06, .67, -.16)], .012, "chrome", 4, .008)

# --- lucky charms, hung by their cord: the origin is where they are tied to the mirror ---------------------------------
for name, _, _ in paint_tuning.CHARMS:
    m = model("CHARM_" + name)
    t, tb = T("CHARM_" + name, "z", -.155, .155, -.62, -.20), T("CHARM_" + name, "z", .155, -.155, -.62, -.20)
    o = [(-.155, -.62), (.155, -.62), (.155, -.30), (.095, -.20), (-.095, -.20), (-.155, -.30)]  # the top is folded like a parcel
    m.part([(x, y, z) for z in (-.028, .028) for x, y in o], [tuple(range(6)), tuple(range(6, 12))] + [(k, (k + 1) % 6, 6 + (k + 1) % 6, 6 + k) for k in range(6)],
           lambda n, c: t if n.z < -.5 else tb if n.z > .5 else "brocade", .016, .012)
    m.tube([(0, 0, 0), (-.012, -.10, 0), (0, -.19, 0)], .009, "cord", 4, .008); m.tube([(0, 0, 0), (.012, -.10, 0), (0, -.19, 0)], .009, "cord", 4, .008)
    for s in (-1, 1):  # the double knot: two loops and two ends
        m.tube([(0, -.215, -.035), (s * .055, -.180, -.040), (s * .075, -.215, -.040), (s * .050, -.245, -.040), (0, -.222, -.035)], .011, "cord", 4, .009)
        m.tube([(0, -.22, -.036), (s * .024, -.255, -.040), (s * .032, -.285, -.040)], .010, "cord", 4, .008)
    m.ball(0, -.220, -.036, .020, 1, "cord", 1, .009)
m = model("MIRROR")  # the driver's mirror and a piece of the windscreen frame, seen from the seats
m.box(-.86, .86, .20, .31, .10, .20, "trim", .024, bevel=.03)
m.tube([(0, .24, .10), (0, .16, .04)], .022, "trim", 6, .012)
m.box(-.30, .30, .02, .185, -.03, .035, "trim", .020, top=(.02, 0, 0), bevel=.022)
m.panel([(-.278, .038, -.034), (.278, .038, -.034), (.262, .168, -.034), (-.262, .168, -.034)], T("GLASS_REAR", "z", -.28, .28, .03, .18, cap=UNLIT), (0, 0, -1))


# --- the workshop grows with the collection: DECOR_n appears at garage_level n, over the ones before it ------------------
# Room: x -5 to 5, back wall at z = 3.4, ceiling 3.7, the camera looks towards +z; see build_workshop in view.c.
def tyres(m, x, z, n, r=.36):
    for k in range(n):
        dx = .03 * (k % 2)
        m.cyl("y", x + dx, .13 + k * .25, z, r, .115, "dark" if k < n - 1 else "tyre", 14, ink=.03, side="tyre", bevel=.04)
    m.cyl("y", x + .03 * ((n - 1) % 2), .13 + (n - 1) * .25 + .118, z, r * .62, .004, "grey", 12, ink=0)
    m.cyl("y", x + .03 * ((n - 1) % 2), .13 + (n - 1) * .25 + .124, z, r * .30, .004, "black", 8, ink=0)


m = model("DECOR_2")  # three cars: the tools arrive
tyres(m, -4.50, 2.75, 4); tyres(m, -3.78, 2.95, 2, .33)
m.box(4.90, 4.97, 1.35, 2.35, .30, 2.30, lambda n, c: T("TOOL_BOARD", "x", 2.30, .30, 1.35, 2.35) if n.x < -.5 else "board", .03)
m.cyl("y", 4.55, .42, .95, .30, .42, "drum", 14, ink=.035)  # oil drums
m.cyl("y", 4.50, .42, 1.65, .30, .42, "box1", 14, ink=.035)
for y in (.28, .56):
    for z in (.95, 1.65):
        m.cyl("y", 4.55 if z < 1 else 4.50, y, z, .312, .014, "dark", 14, ink=0)
m.box(-4.86, -3.24, 1.46, 2.30, 3.28, 3.36, lambda n, c: "board" if n.z > -.5 else "wood", .035, bevel=.02)  # board for the keys, in place of a poster: see build_decor in view.c

m = model("DECOR_3")  # six: something to drink, something to look at
m.box(-4.92, -4.02, 0, 2.02, .72, 1.44, lambda n, c: T("VENDING", "z", -4.92, -4.02, 0, 2.02, cap=UNLIT) if n.z < -.5 else "flap", .04, bevel=.03)
m.panel([(4.02, 1.50, 3.33), (4.78, 1.50, 3.33), (4.78, 2.55, 3.33), (4.02, 2.55, 3.33)], T("POSTER_PASS", "z", 4.02, 4.78, 1.50, 2.55), (0, 0, -1))
for k in range(12):  # little flags on a string, from wall to wall
    x = -4.6 + k * .80
    y = 3.42 - .16 * math.sin(math.pi * ((x + 4.6) % 4.6) / 4.6)
    m.panel([(x, y, 2.9), (x + .42, y, 2.9), (x + .21, y - .36, 2.9)], ("box1", "box3", "box2", "white")[k % 4], (0, 0, -1))
    m.panel([(x - .19, y + .012, 2.905), (x + .61, y + .012, 2.905), (x + .61, y - .006, 2.905), (x - .19, y - .006, 2.905)], "dark", (0, 0, -1))

m = model("DECOR_4")  # ten: a name over the door, and a game for the evenings
m.box(-2.30, .70, 1.98, 2.70, 3.06, 3.18, lambda n, c: T("NEON_SIGN", "z", -2.30, .70, 1.98, 2.70, cap=UNLIT) if n.z < -.5 else "night", .04, bevel=.02)
x0, x1 = 3.72, 4.42  # arcade cabinet: side view (z, y)
side = [(2.62, 0), (1.92, 0), (1.92, .86), (1.78, .94), (1.80, 1.02), (2.12, 1.14), (2.22, 1.62), (2.00, 1.70), (2.00, 1.96), (2.62, 1.96)]
ar = T("ARCADE", "z", x0, x1, 0, 1.96, cap=UNLIT)
m.part([(x, y, z) for x in (x0, x1) for z, y in side], [tuple(range(10)), tuple(range(10, 20))] + [(k, (k + 1) % 10, 10 + (k + 1) % 10, 10 + k) for k in range(10)],
       lambda n, c: "police" if abs(n.x) > .9 else ar if n.z < -.2 or n.y > .5 and c.y < 1.5 else "dark", .035, .0)
m.cyl("y", 3.98, .24, 1.42, .20, .035, "sofa", 12, ink=.025, bevel=.02); m.tube([(3.98, 0, 1.42), (3.98, .24, 1.42)], .035, "chrome", 6, .015); m.cyl("y", 3.98, .02, 1.42, .16, .02, "chrome", 10, ink=.015)

m = model("DECOR_5")  # fifteen: cups on a shelf, and a turntable under the car
m.box(1.86, 3.96, 1.62, 1.68, 2.98, 3.36, "board", .03, bevel=.012)
for k, h in enumerate((.36, .46, .62, .46, .36)):
    x, z = 2.14 + k * .385, 3.17
    m.box(x - .10, x + .10, 1.68, 1.76, z - .10, z + .10, "dark", .014)
    y, r = 1.76, h * .26
    m.cyl("y", x, y + h * .10, z, r * .55, h * .10, "cup", 10, ink=.012, r2=r * .22)
    m.cyl("y", x, y + h * .58, z, r * .50, h * .32, "cup", 12, ink=.018, r2=r * 1.05)
    for s in (-1, 1):
        m.tube([(x + s * r * .95, y + h * .80, z), (x + s * r * 1.65, y + h * .74, z), (x + s * r * 1.45, y + h * .46, z), (x + s * r * .62, y + h * .38, z)], .014, "cup", 5, .010)
m.cyl("y", -.9, .012, 0, 2.62, .012, "dark", 36, ink=.0, side="neonc")
m.cyl("y", -.9, .028, 0, 2.50, .004, "grey", 36, ink=0)
m.cyl("y", -.9, .034, 0, 2.38, .003, "dark", 36, ink=0)

m = model("DECOR_6")  # all of them: the golden cat that waves, on its red cushion
cx, cz = -2.86, 2.30
m.box(cx - .52, cx + .52, 0, .50, cz - .42, cz + .42, "board", .035, bevel=.03); m.box(cx - .46, cx + .46, .50, .62, cz - .36, cz + .36, "sofa", .03, top=(.03, .03, .03), bevel=.05)
m.ball(cx, .98, cz, .36, 1.12, "cat", 2, .035); m.ball(cx, 1.52, cz - .04, .31, .90, "cat", 2, .035)
for s in (-1, 1):
    m.part([(cx + s * .27, 1.62, cz - .10), (cx + s * .08, 1.76, cz - .10), (cx + s * .25, 1.92, cz - .03), (cx + s * .27, 1.62, cz + .08), (cx + s * .08, 1.76, cz + .08)],
           [(0, 1, 2), (3, 4, 2), (0, 1, 4, 3), (0, 3, 2), (1, 4, 2)], "cat", .022)
    m.panel([(cx + s * .235, 1.66, cz - .112), (cx + s * .13, 1.74, cz - .112), (cx + s * .235, 1.84, cz - .068)], "pink", (0, 0, -1))
    m.ball(cx + s * .20, .72, cz - .28, .12, .72, "cat", 1, .02)                                                    # feet
    m.tube([(cx + s * .15 - .055, 1.55, cz - .338), (cx + s * .15, 1.585, cz - .345), (cx + s * .15 + .055, 1.55, cz - .338)], .013, "black", 4, 0)  # smiling eyes
    m.ball(cx + s * .19, 1.455, cz - .285, .035, .7, "pink", 1, 0)
m.ball(cx, 1.485, cz - .345, .024, .8, "pink", 1, 0)
m.cyl("y", cx, 1.265, cz - .02, .255, .032, "sofa", 14, ink=.014); m.ball(cx, 1.21, cz - .28, .058, 1, "cup", 1, .014)
m.tube([(cx - .28, 1.02, cz - .16), (cx - .20, .98, cz - .36)], .085, "cat", 6, .022)
m.cyl("z", cx, .92, cz - .385, .17, .022, "cup", 14, ink=.018); m.box(cx - .035, cx + .035, .885, .955, cz - .412, cz - .405, "sofa", 0)  # its coin
m = model("DECOR_PAW")  # the arm that waves, hung at the shoulder
m.tube([(0, 0, 0), (.03, .22, -.05), (0, .42, -.11)], [.095, .085, .085], "cat", 7, .022); m.ball(0, .47, -.13, .105, .9, "cat", 1, .022)
