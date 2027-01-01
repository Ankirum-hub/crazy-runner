# The three challenge cars, won and never sold (texture "cars", pictures in paint_cars3.py). Run by build_models.py after
# player_cars2.py, whose helpers it uses. Same rules: y = 0 is the road, wheels are placed by CAR_LOOK (view.c).
import paint_cars3  # adds its sizes to SIDE, REAR, NOSE and CHIN

C.update(cream2=((250, 226, 196), GLOSS), brown=((120, 72, 50), MATTE), fur=((166, 114, 78), MATTE), fur2=((126, 82, 62), MATTE), yuzu=((255, 206, 56), MATTE), towel=((250, 246, 240), MATTE),
         paper=((250, 250, 252), GLOSS), water=((150, 214, 240), UNLIT), ink=((30, 30, 42), GLOSS))



def tag(m, cell, z0, z1, y0, y1, x0, x1):
    """words on both sides, never mirrored; x0, x1: half width at the foot and at the top"""
    for s in (-1, 1):
        m.panel([(s * x0, y0, z0), (s * x0, y0, z1), (s * x1, y1, z1), (s * x1, y1, z0)], T(cell, "x", *((z0, z1) if s > 0 else (z1, z0)), y0, y1, cap=UNLIT), (s, 0, 0))


def front_plate(m, key, y, z, w=.16, h=.068):
    m.panel([(-w, y - h, z), (w, y - h, z), (w, y + h, z), (-w, y + h, z)], T("PLATE_" + key, "z", w, -w, y - h, y + h, cap=UNLIT), (0, 0, 1))


# --- TOTOCAT 86: the little hatchback that delivers tofu, black under the waist, lamps up, a cup of water on the bonnet -----------
m = model("CAR_T86")
h = Hull(m, "T86", [(-2.08, .72, .40, .78, .83), (-1.96, .775, .30, .835, .885), (-1.18, .80, .23, .865, .91), (-.40, .785, .21, .85, .885), (.80, .785, .21, .81, .85), (1.19, .80, .22, .775, .82),
                    (1.76, .775, .26, .70, .745), (2.05, .725, .34, .645, .675)], (.86, 1.96), bevel=.022)
cab(m, [(-2.00, .875), (-1.86, .925), (-.86, 1.285), (-.02, 1.295), (.84, .835)], .685, .30, .85, rear=(1,), inset=(.09, .07), front=(.06, .08),
    wins=[[(-.50, .905), (.66, .872), (.60, .925), (.02, 1.225), (-.50, 1.225)], [(-.58, .905), (-1.36, .94), (-.90, 1.205), (-.58, 1.22)]])
for z in (-1.18, 1.19):
    m.arch(z, .305, .34, .392, .74, .838, h.side)
bumper(m, [(-2.28, .74, .24, .52), (-2.08, .79, .22, .53), (-1.62, .805, .22, .52)], "ink", bevel=.02)
bumper(m, [(1.64, .805, .22, .49), (2.06, .77, .20, .49), (2.24, .70, .20, .47)], "ink", bevel=.02)
m.box(-.70, .70, .13, .21, 1.98, 2.26, "ink", .02, top=(.01, 0, .02), bevel=.012)
m.sym(.72, .822, .15, .27, -.80, .82, "ink", .018, bevel=.02)
m.box(-.735, .735, .47, .505, -2.30, -2.24, "rubber", .008); m.box(-.70, .70, .445, .475, 2.20, 2.262, "rubber", .008)
face(m, "REAR", "T86", -2.098, .012); face(m, "NOSE", "T86", 2.075, -.02); face(m, "CHIN", "T86", 2.255)
m.wing = True
m.box(-.72, .72, .885, .955, -2.13, -1.93, "ink", .022, top=(.02, .01, .12), bevel=.014)                                     # lip on the hatch
m.wing = False
t = T("LAMP_POP", "z", .62, .32, .70, .86, cap=UNLIT)                                                                          # lamps up: this car only comes out at night
for s in (-1, 1):
    m.box(*sorted((s * .32, s * .64)), .66, .885, 1.56, 1.84, lambda n, c: PAINT if n.y > .4 or abs(n.x) > .6 else "trim", .022, top=(.012, .15, 0), bevel=.015)
    x0, x1 = sorted((s * .345, s * .615))
    m.panel([(x0, .735, 1.847), (x1, .735, 1.847), (x1, .868, 1.847), (x0, .868, 1.847)], T("LAMP_POP", "z", x1, x0, .735, .868, cap=UNLIT), (0, 0, 1))
tag(m, "TAG_T86", -.42, .66, .57, .835, .812, .775)
front_plate(m, "T86", .36, 2.275)
m.sym(.50, .70, .36, .40, -2.29, -2.27, "red", 0)                                                                               # reflectors
mirrors(m, .72, .88, .62, "ink", .18, .11)
m.tube([(-.20, .955, -1.80), (.24, 1.06, -1.50)], .013, "black", 3, 0)                                                         # rear wiper
pipes(m, (-.52,), .235, -2.27, .05)
m.cyl("y", .36, .965, .96, .058, .085, "paper", 10, ink=.012, r2=.078)                                                          # not a drop may leave it
m.panel([(.36 + .066 * math.cos(q * math.pi / 5), 1.053, .96 + .066 * math.sin(q * math.pi / 5)) for q in range(10)], "water", (0, 1, 0))
wheel_model("T86", .305, .11)

# --- CAPYBARA VAN: a tiny van carrying its own hot bath, and the bather --------------------------------------------------------------
m = model("CAR_CAPY")
sc = side_t("CAPY")
sl = T("SIDE_CAPY", "x", *SIDE["CAPY"], (255, 255, 255), GLOSS)                                                                # the foot of the van is cream whatever the paint
two = lambda n, c: (sl if c.y < .56 else sc) if abs(n.x) > .55 and c.y < 1.0 else "black" if n.y < -.5 else PAINT if c.y > .57 else "cream2"
XB = .655
m.loft([(z, [(w - .05, yb), (w, yb + .08), (w + .012, .56), (w, .98), (w - .03, 1.02)]) for z, w, yb in ((-1.56, XB, .34), (-1.46, XB + .035, .27), (1.36, XB + .035, .27), (1.50, XB + .01, .30))], two, .035, .03)
X = cab(m, [(-1.53, 1.00), (-1.47, 1.44), (-1.36, 1.50), (.70, 1.50), (.84, 1.45), (1.42, 1.00)], XB + .01, .16, 1.0, rear=(0,), inset=(.10, .10), front=(.05, .07), bevel=.03,
        wins=[[(.42, 1.06), (1.24, 1.06), (.80, 1.40), (.42, 1.41)], [(-.38, 1.06), (.32, 1.06), (.32, 1.41), (-.38, 1.41)], [(-1.34, 1.06), (-.48, 1.06), (-.48, 1.41), (-1.31, 1.41)]])
for z, s, w in ((1.504, 1, .60), (-1.566, -1, .60)):
    m.panel([(-w, .33, z), (w, .33, z), (w, .56, z), (-w, .56, z)], "cream2", (0, 0, s))
tag(m, "TAG_CAPY", .40, 1.00, .635, .775, XB + .052, XB + .048)
m.panel([(-.30, .70, -1.590), (.30, .70, -1.590), (.30, .85, -1.590), (-.30, .85, -1.590)], T("TAG_CAPY", "z", -.30, .30, .70, .85, cap=UNLIT), (0, 0, -1))
front_plate(m, "CAPY", .47, 1.636, .15, .062)
face(m, "NOSE", "CAPY", 1.512); face(m, "REAR", "CAPY", -1.575)
lp = lambda s: T("LAMP_CAPY", "z", s * .47 + .125, s * .47 - .125, .60, .85, cap=UNLIT)
for s in (-1, 1):  # two round surprised eyes
    m.cyl("z", s * .47, .725, 1.52, .150, .045, "chrome", 14, ink=.016)
    m.panel([(s * .47 + .125 * math.cos(q * math.pi / 7), .725 + .125 * math.sin(q * math.pi / 7), 1.572) for q in range(14)], lp(s), (0, 0, 1))
for z0, z1 in ((-1.67, -1.54), (1.50, 1.62)):  # thin chrome bumpers
    m.box(-.68, .68, .34, .43, z0, z1, "chrome", .018, top=(.02, .01, .01), bevel=.025)
for z in (-.94, .96):
    m.arch(z, .265, .30, .345, .655, .728, "cream2", 8)
mirrors(m, .68, 1.10, 1.16, "chrome", .13, .17)
# the bath: a wooden tub on a rack, steam is added by the game
m.sym(.40, .46, 1.49, 1.56, -1.18, .16, "trim", .012)
TX, TZ, TC, Y0, Y1 = .50, .66, -.50, 1.55, 1.83
def staves(n, c):
    return T("TUB", "x", TC - TZ, TC + TZ, Y0, Y1) if abs(n.x) > .7 else T("TUB", "z", -TX, TX, Y0, Y1) if abs(n.z) > .7 else "brown"
for x0, x1, z0, z1 in ((-TX, TX, TC - TZ, TC - TZ + .07), (-TX, TX, TC + TZ - .07, TC + TZ), (-TX, -TX + .07, TC - TZ + .07, TC + TZ - .07), (TX - .07, TX, TC - TZ + .07, TC + TZ - .07)):
    m.box(x0, x1, Y0, Y1, z0, z1, staves, .022)
m.panel([(-TX + .06, 1.775, TC - TZ + .06), (TX - .06, 1.775, TC - TZ + .06), (TX - .06, 1.775, TC + TZ - .06), (-TX + .06, 1.775, TC + TZ - .06)], T("BATH", "y", -TX, TX, TC - TZ, TC + TZ, cap=UNLIT), (0, 1, 0))
# the bather looks back at the road, eyes shut
fc = T("CAPY", "z", -.19, .19, 1.80, 2.20, cap=UNLIT)
m.loft([(-.62, [(.17, 1.70), (.23, 1.80), (.21, 1.95), (.10, 2.00)]), (-.20, [(.22, 1.70), (.28, 1.82), (.25, 1.98), (.12, 2.04)]), (-.02, [(.16, 1.70), (.20, 1.80), (.17, 1.92), (.08, 1.96)])], "fur", .022, .02)   # back
m.loft([(-.99, [(.145, 1.83), (.175, 1.88), (.165, 2.08), (.11, 2.14)]), (-.90, [(.165, 1.80), (.195, 1.86), (.185, 2.12), (.12, 2.20)]), (-.52, [(.16, 1.80), (.19, 1.86), (.18, 2.10), (.11, 2.17)])],
       lambda n, c: fc if n.z < -.75 else "fur", .022, .018)                                                                    # square head
for s in (-1, 1):
    m.ball(s * .135, 2.19, -.60, .052, 1.0, "fur2", 1, .012)
m.box(-.115, .115, 2.185, 2.225, -.86, -.66, "towel", .012, bevel=.01)                                                         # a folded towel, and a yuzu on it
m.ball(0, 2.275, -.76, .062, .88, "yuzu", 1, .014)
for x, z in ((-.33, -.95), (.34, -.42), (-.31, -.05)):
    m.ball(x, 1.79, z, .055, .8, "yuzu", 1, .012)
pipes(m, (.36,), .27, -1.63, .035)
wheel_model("CAPY", .265, .10)

# --- TOTOCAT ARROW of the police: the saloon that used to follow the player -----------------------------------------------------------
m = model("CAR_COP")
h = Hull(m, "COP", [(-2.10, .73, .34, .765, .825), (-1.97, .795, .25, .82, .88), (-1.24, .815, .22, .83, .885), (-.40, .80, .21, .81, .865), (.88, .80, .21, .775, .83), (1.26, .81, .22, .74, .795),
                    (1.84, .785, .24, .665, .72), (2.04, .72, .31, .61, .645)], (.92, 1.94), bevel=.025)
cab(m, [(-1.72, .855), (-.98, 1.225), (.10, 1.24), (1.00, .815)], .70, .33, .84, rear=(0,), inset=(.08, .08), front=(.06, .08),
    wins=[[(.18, .885), (.84, .862), (.74, .91), (.18, 1.175)], [(-.60, .895), (.08, .888), (.08, 1.18), (-.60, 1.18)], [(-1.36, .91), (-.69, .898), (-.69, 1.178), (-.94, 1.17)]])
for z in (-1.24, 1.26):
    m.arch(z, .30, .332, .385, .75, .842, h.side)
bumper(m, [(-2.26, .75, .22, .45), (-2.06, .80, .21, .46), (-1.62, .815, .21, .45)], "ink")
bumper(m, [(1.68, .81, .20, .43), (2.06, .775, .19, .43), (2.23, .69, .19, .42)], "ink")
m.sym(.74, .835, .14, .26, -.86, .88, "ink", .018, bevel=.02)
for s in (-1, 1):  # chrome line round the bumpers
    z = (-2.268, -2.255) if s < 0 else (2.232, 2.24)
    m.box(-.70 if s < 0 else -.64, .70 if s < 0 else .64, .40, .418, *z, "chrome", 0)
face(m, "REAR", "COP", -2.118, .012); face(m, "NOSE", "COP", 2.062, -.03)
tag(m, "TAG_COP", -.40, .72, .40, .53, .812, .822)
front_plate(m, "COP", .32, 2.250)
m.box(-.70, .70, .89, .925, -2.12, -1.94, PAINT, .018, top=(.03, .0, .05), bevel=.01)
mirrors(m, .73, .865, .74, PAINT, .18, .11)
for s in (-1, 1):  # aerials on the boot
    m.tube([(s * .55, .87, -1.84), (s * .57, 1.42, -1.98)], .009, "black", 3, 0)
m.box(-.56, .56, 1.235, 1.285, -.56, -.26, "dark", .014)                                                                        # turning red lamps on a grey foot
br = lambda n, c: T("BAR_COP", "z", -.54, .54, 1.285, 1.415, cap=UNLIT) if abs(n.z) > .5 else "red" if abs(c.x) > .2 else "chrome"
m.box(-.54, .54, 1.285, 1.415, -.54, -.28, br, .02, top=(.03, .04, .04), bevel=.012)
pipes(m, (.50,), .22, -2.25, .045)
wheel_model("COP", .30, .11)
