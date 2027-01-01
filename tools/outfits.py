"""The clothes Hinata can wear instead of her school uniform. Called at the end of driver.build(), which lends its helpers.

Each outfit makes three models: GIRL_<NAME> (standing, without head and right arm), GIRL_<NAME>_ARM (her raised right arm,
origin at the shoulder) and GIRL_<NAME>_SEAT (at the wheel, very light). Head, hair and eyelids are shared: see driver.py.
GIRL_<NAME>_HAT, if any, is worn on the head: same origin and size as the heads, for both of them."""
import math

COLOURS = dict(
    vest=((50, 48, 60), 0), lapel_black=((74, 72, 88), 0), bottom=((58, 56, 64), 0), bottom_dark=((36, 35, 42), 0), vest_dark=((118, 116, 134), 0), blouse=((246, 246, 250), 0), scarf=((44, 164, 172), 0), scarf_dark=((26, 118, 130), 0),
    pump=((40, 36, 48), 1), strap=((52, 104, 190), 0), badge=((250, 250, 252), 0), badge_blue=((70, 130, 214), 0),
    violet=((104, 62, 176), 0), violet_dark=((62, 36, 112), 0), teal=((38, 190, 184), 0), white2=((242, 242, 248), 0), jeans=((92, 122, 172), 0),
    jeans_light=((132, 160, 204), 0), glove=((34, 32, 42), 0), sole=((236, 236, 240), 0), pink=((240, 84, 150), 0), steel=((190, 198, 214), 1),
    maid=((44, 42, 58), 0), apron=((250, 250, 252), 0), lace=((222, 222, 238), 0), wine=((150, 28, 50), 0),
    kimono=((255, 200, 206), 0), kimono_check=((208, 74, 112), 0), petal=((236, 92, 134), 0), hakama=((122, 34, 66), 0), hakama_dark=((86, 20, 46), 0), cream=((250, 242, 222), 0), boot=((92, 52, 34), 1),
    sky=((120, 206, 246), 0), candy=((255, 128, 176), 0), gold=((255, 208, 72), 0), hose=((236, 222, 224), 0),
    ivory=((244, 234, 214), 0), ivory_dark=((206, 190, 164), 0), ink=((34, 32, 40), 0), silk=((26, 140, 128), 0), red=((196, 30, 44), 1),
    furi=((20, 116, 122), 0), furi_mid=((18, 82, 104), 0), furi_low=((22, 52, 86), 0), furi_dark=((12, 58, 74), 0), blossom=((255, 226, 234), 0), blossom_red=((226, 62, 88), 0), cord=((206, 40, 58), 0), brocade=((168, 40, 66), 0),
    obi=((246, 234, 212), 0), obi_shade=((226, 206, 178), 0), obi_gold=((206, 158, 66), 0), obi_pink=((240, 150, 170), 0),
    satin2=((104, 98, 124), 0), crimson_dark=((126, 12, 40), 0), vest_black=((44, 42, 54), 0), vest_satin=((58, 54, 74), 1),
    capy=((176, 116, 72), 0), capy_dark=((122, 76, 50), 0), capy_line=((84, 50, 40), 0), capy_belly=((244, 216, 172), 0), capy_snout=((206, 152, 104), 0), capy_nose=((58, 34, 32), 0), capy_in=((134, 82, 62), 0), capy_ear=((226, 150, 128), 0), capy_eye=((30, 20, 28), 0),
    mikan=((255, 150, 32), 0), leaf=((74, 168, 72), 0), stalk=((92, 74, 44), 0),
    royal=((34, 68, 190), 0), royal_light=((66, 116, 238), 0), royal_dark=((18, 32, 104), 0), gem=((110, 206, 255), 1), ruby=((232, 38, 84), 1))


def build(model, C, h):
    """h: the helpers and shapes of driver.build"""
    C.update(COLOURS)
    rings, slab, on, front, lift, BODY = h.rings, h.slab, h.on, h.front, h.lift, h.JACKET
    F = (0, 0, 1)

    # --- shared parts -----------------------------------------------------------------------------
    LEFT = [(-.105, 1.262, -.002), (-.142, 1.236, 0), (-.166, 1.16, -.004), (-.190, 1.05, -.008), (-.208, .90, .028), (-.213, .845, .046)]
    RIGHT = [(-.048, .004, -.002), (-.012, -.020, 0), (.020, -.080, .014), (.082, -.178, .045), (.126, -.055, .110), (.140, .010, .128)]

    def left_arm(m, mat, r, cuff, palm="skin"):
        n0 = len(m.v)
        m.tube(LEFT, r, mat, 10, .024)
        if cuff:
            m.tube([(-.2115, .862, .040), (-.217, .832, .050)], r[-1] + .003, cuff, 10, .014)
        h.hand(m, *h.LEFT_HAND, palm)
        lift(m, n0, .75)

    def right_arm(name, mat, r, cuff, palm="skin"):
        a = model(name)
        a.tube(RIGHT, r, mat, 10, .024)
        if cuff:
            a.tube([(.1375, -.008, .123), (.143, .022, .132)], r[-1] + .003, cuff, 10, .014)
        h.hand(a, *h.RIGHT_HAND, palm)
        lift(a, 0, .75)
        return a

    def neck(m, n, dy=0):
        rings(m, [(1.27 + dy, .044, .042, -.004), (1.33 + dy, .040, .040, -.002), (1.40 + dy, .042, .042, .006)], "skin", n, 0)

    def checks(two, rows, n, wide=1):
        """materials of a tube of n sides: two colours in squares, `wide` faces each; the ends come last"""
        return [two[(s + k // wide) % 2] for s in range(rows) for k in range(n)] + [two[0], two[0]]

    def finer(P):
        """the same line with a point more in the middle of each stretch"""
        mid = lambda p, q: tuple((u + v) / 2 for u, v in zip(p, q)) if type(p) is tuple else (p + q) / 2
        return [v for p, q in zip(P, P[1:]) for v in (p, mid(p, q))] + [P[-1]]

    def gild(m, k=.35):
        """gold catches the light from everywhere: no brown shadows"""
        for i, q in enumerate(m.v):
            if q[7:10] == C["gold"][0]:
                n0 = [q[3 + j] / 127 * k + (0, .80, .52)[j] * (1 - k) for j in range(3)]
                d = math.sqrt(sum(v * v for v in n0)) or 1
                m.v[i] = q[:3] + tuple(round(v / d * 127) for v in n0) + q[6:]

    def seated(name, top, sleeve, lap):
        """the light body at the wheel; returns the model for a few more details"""
        q = model(name)
        rings(q, [(y - .80, a, b, c) for y, a, b, c in (BODY[k] for k in (0, 2, 4, 5, 7))], checks(top, 4, 8) if type(top) is tuple else top, 8, .026, 60)
        neck(q, 5, -.80)
        for s in (-1, 1):
            q.tube([(s * .072, .085, -.02), (s * .085, .100, .40)], [.092, .070], lap, 5, .022)
            P, r = [(s * .125, .448, 0), (s * .185, .275, .13), (s * .140, .300, .34)], [.042, .042, .036]
            if type(sleeve) is tuple:
                P, r = finer(P), finer(r)
                q.tube(P, r, checks(sleeve, 4, 6), 6, .022)
            else:
                q.tube(P, r, sleeve, 5, .022)
            q.box(*sorted((s * .112, s * .160)), .275, .335, .335, .390, "skin", .014)
        q.tube([(.150 * math.cos(k * math.pi / 4), .290 + .140 * math.sin(k * math.pi / 4), .375 - .06 * math.sin(k * math.pi / 4)) for k in range(9)], .012, "black", 3, 0)
        return q

    # --- office lady: black blazer and straight skirt, white blouse, scarf, black tights, low pumps ----
    b = model("GIRL_OFFICE")
    SLEEVE = [.029, .046, .048, .043, .038, .040]
    BLAZER = [(.820, .168, .124, 0)] + [(y, a + .003, c + .003, z) for y, a, c, z in BODY[1:]]
    rings(b, BLAZER, "vest", 18, .026, 60)
    neck(b, 10)
    V = [(1.302, .050), (1.27, .052), (1.235, .048), (1.19, .040), (1.14, .029), (1.08, .015), (1.030, .001)]    # the blouse in the opening
    for (y0, w0), (y1, w1) in zip(V, V[1:]):
        for s in (-1, 1):
            b.panel(on(BLAZER, [(0, y0), (s * w0, y0), (s * w1, y1), (0, y1)], .009), "blouse", F)
    for s in (-1, 1):                 # lapels, collar of the blouse, pockets
        slab(b, on(BLAZER, [(s * .037, 1.232), (s * .092, 1.200), (s * .070, 1.120), (s * .010, 1.012), (s * .001, 1.036), (s * .026, 1.130)], .021), .010, "lapel_black", .014)
        slab(b, on(BLAZER, [(s * .050, 1.300), (s * .100, 1.264), (s * .084, 1.220), (s * .040, 1.236)], .022), .010, "lapel_black", .014)
        slab(b, [(s * .004, 1.292, .060), (s * .040, 1.268, .064), (s * .060, 1.318, .032), (s * .040, 1.334, .034)], .008, "blouse", .014)
        slab(b, on(BLAZER, [(s * .058, .930), (s * .120, .930), (s * .123, .908), (s * .058, .908)], .008), .008, "lapel_black", .010)
    n0 = len(b.v)
    for s in (-1, 1):
        slab(b, [(s * .006, 1.288, .078), (s * .040, 1.312, .072), (s * .064, 1.284, .070), (s * .044, 1.252, .080), (s * .006, 1.270, .082)], .016, "scarf", .014)
        slab(b, [(s * .003, 1.272, .080), (s * .020, 1.268, .080), (s * .044, 1.196, .108), (s * .012, 1.182, .112)], .008, "scarf_dark", .012)
    b.box(-.012, .012, 1.262, 1.296, .072, .094, "scarf", .012)
    b.v[n0:] = [q[:2] + (round(q[2] + .014, 4),) + q[3:] for q in b.v[n0:]]     # clear of the blouse
    lift(b, n0, .5)
    for y in (.995, .935):
        b.cyl("z", .010, y, front(BLAZER, .010, y) + .004, .011, .005, "vest_dark", 8, .008)
    b.panel([(x, y, front(BLAZER, 0, y) + .003) for x, y in ((-.004, 1.025), (.000, 1.025), (.000, .825), (-.004, .825))], "ink", F)
    slab(b, on(BLAZER, [(-.116, 1.105), (-.076, 1.105), (-.076, 1.076), (-.116, 1.076)], .012), .006, "badge", .008)   # name badge
    b.panel(on(BLAZER, [(-.116, 1.105), (-.076, 1.105), (-.076, 1.096), (-.116, 1.096)], .014), "badge_blue", F)
    b.panel(on(BLAZER, [(-.109, 1.089), (-.083, 1.089), (-.083, 1.085), (-.109, 1.085)], .014), "vest_dark", F)
    rings(b, [(.500, .134, .112, .002), (.62, .152, .124, .002), (.76, .166, .134, 0), (.88, .139, .106, 0)], "vest", 20, .026, 60)
    b.panel([(-.005, .502, -.112), (.005, .502, -.112), (.003, .60, -.124), (-.003, .60, -.124)], "vest_dark", (0, 0, -1))
    for s, fz in ((-1, .020), (1, -.012)):
        x = s * .068
        rings(b, [(y, a, a, c + fz) for y, a, c in ((.040, .030, -.010), (.10, .031, -.010), (.20, .041, -.012), (.30, .052, -.010), (.38, .047, .002), (.45, .048, .008), (.56, .056, .004))], "tights", 10, .022, 70, 0, x)
        x = s * .071
        f = [(-.046, .028, .024, .066), (.0, .032, .016, .050), (.050, .038, .004, .040), (.110, .038, 0, .034), (.152, .020, 0, .022)]  # z, half width, sole, top
        pts = [(x + q * w, y, z + fz) for z, w, y0, y1 in f for q, y in ((-1, y0), (1, y0), (.76, y1), (-.76, y1))]
        b.part(pts, h.SHOE_FACES, "pump", .020, 0, 40)
        b.box(x - .017, x + .017, 0, .030, -.044 + fz, -.012 + fz, "pump", .014)
        b.tube([(x, .062, -.012 + fz), (x, .040, .050 + fz), (x, .028, .080 + fz)], [.028, .027, .018], "tights", 8, 0)   # top of the foot
    left_arm(b, "vest", SLEEVE, None)
    b.tube([(-.2155, .850, .044), (-.217, .830, .051)], .035, "blouse", 10, .014)                                    # cuffs of the blouse
    a = right_arm("GIRL_OFFICE_ARM", "vest", SLEEVE, None)
    a.tube([(.139, .004, .1265), (.143, .024, .1325)], .035, "blouse", 10, .014)
    seated("GIRL_OFFICE_SEAT", "vest", "vest", "vest")

    # --- street racer: team jacket of the nineties over a white T-shirt, jeans, high trainers, driving gloves ------
    b = model("GIRL_RACER")
    grow = lambda R, d: [(y, rx + d, rz + d, c) for y, rx, rz, c in R]
    JACKET = [(.905, .158, .118, 0), (.96, .152, .114, 0), (1.03, .138, .106, .002), (1.12, .141, .110, .006), (1.19, .144, .110, .006), (1.25, .141, .092, 0), (1.285, .104, .070, -.006), (1.305, .066, .054, -.010)]
    SLEEVE = [.030, .050, .053, .049, .045, .044]

    def band(m, R, y0, y1, mat, n, d=.003):
        """a flat stripe all around the shape R"""
        def at(y):
            for (a, *p), (c, *q) in zip(R, R[1:]):
                if y <= c:
                    return tuple(u + (v - u) * (y - a) / (c - a) for u, v in zip(p, q))
        P = [(y, *at(y)) for y in [y0] + [r[0] for r in R if y0 < r[0] < y1] + [y1]]
        rings(m, grow(P, d), mat, n, 0, 60)
    rings(b, JACKET, "violet", 16, .026, 60)
    band(b, JACKET, 1.085, 1.150, "white2", 16)
    band(b, JACKET, 1.100, 1.135, "teal", 16, .005)
    rings(b, [(.870, .146, .108, 0), (.885, .150, .112, 0), (.912, .152, .114, 0)], "violet_dark", 16, .022, 60)       # ribbed hem
    neck(b, 10)
    V = [(1.300, .040), (1.25, .036), (1.19, .030), (1.12, .024), (1.03, .017), (.96, .010), (.915, .002)]            # half open: T-shirt, then the zip
    for (y0, w0), (y1, w1) in zip(V, V[1:]):
        for s in (-1, 1):
            b.panel(on(JACKET, [(0, y0), (s * w0, y0), (s * w1, y1), (0, y1)], .008), "white2", F)
            b.panel(on(JACKET, [(s * w0, y0), (s * (w0 + .006), y0), (s * (w1 + .006), y1), (s * w1, y1)], .010), "steel", F)
    for s in (-1, 1):                 # turned-up collar, slanted pockets
        slab(b, [(s * .036, 1.275, .070), (s * .082, 1.262, .036), (s * .078, 1.340, .012), (s * .044, 1.338, .048)], .012, "violet_dark", .016)
        slab(b, on(JACKET, [(s * .075, 1.010), (s * .086, 1.014), (s * .106, .945), (s * .095, .941)], .006), .006, "teal", .006)
    slab(b, [(.082, 1.262, .030), (-.082, 1.262, .030), (-.078, 1.335, -.050), (.078, 1.335, -.050)], .012, "violet_dark", .014)
    slab(b, on(JACKET, [(-.108, 1.212), (-.062, 1.212), (-.062, 1.176), (-.108, 1.176)], .008), .006, "pink", .008)     # team patch
    b.panel(on(JACKET, [(-.102, 1.198), (-.068, 1.198), (-.068, 1.190), (-.102, 1.190)], .012), "white2", F)
    rings(b, [(.690, .060, .052, 0), (.735, .118, .076, 0), (.785, .1445, .090, 0), (.83, .146, .104, 0), (.88, .138, .102, 0)], "jeans", 14, .012, 80)
    for s, fz in ((-1, .020), (1, -.012)):
        x = s * .070
        rings(b, [(y, a, a * 1.05, c + fz) for y, a, c in ((.085, .054, -.004), (.20, .054, -.008), (.32, .057, -.006), (.44, .059, .002), (.58, .068, .002), (.70, .0745, 0), (.80, .073, 0))], "jeans", 10, .022, 70, 0, x)
        rings(b, [(y, a, a * 1.05, -.004 + fz) for y, a in ((.080, .058), (.112, .057))], "jeans_light", 10, .016, 70, 0, x)      # turned-up ends
        f = [(-.054, .034, .022, .078), (.0, .038, .022, .080), (.055, .043, .022, .060), (.112, .043, .022, .050), (.152, .030, .022, .040)]
        pts = [(s * .073 + q * w, y, z + fz) for z, w, y0, y1 in f for q, y in ((-1, y0), (1, y0), (.76, y1), (-.76, y1))]
        b.part(pts, h.SHOE_FACES, "white2", .020, 0, 40)
        pts = [(s * .073 + q * (w + .004), y, z * 1.03 + fz) for z, w, y0, y1 in f for q, y in ((-1, 0), (1, 0), (1, .024), (-1, .024))]
        b.part(pts, h.SHOE_FACES, "teal", .016, 0, 40)
    left_arm(b, "white2", SLEEVE, "violet_dark", "glove")
    a = right_arm("GIRL_RACER_ARM", "white2", SLEEVE, "violet_dark", "glove")
    for m, P in ((b, LEFT), (a, RIGHT)):     # a stripe around each sleeve
        p, q = P[2], P[3]
        mid = lambda t: tuple(u + (v - u) * t for u, v in zip(p, q))
        m.tube([mid(.10), mid(.42)], .0555, "teal", 10, 0)
        m.tube([mid(.48), mid(.60)], .0550, "pink", 10, 0)
    q = seated("GIRL_RACER_SEAT", "violet", "white2", "jeans")

    # --- maid: long black dress, white apron with a frill, puffed shoulders, bow at the back ---------------------
    b = model("GIRL_MAID")
    DRESS = [(.88, .140, .104, 0), (.93, .134, .100, 0), (1.03, .117, .089, .002), (1.12, .131, .101, .006), (1.19, .137, .103, .006), (1.25, .136, .086, 0), (1.285, .100, .066, -.006), (1.315, .058, .050, -.008)]
    SKIRT = [(.130, .255, .235, 0), (.30, .232, .208, 0), (.52, .200, .174, 0), (.74, .166, .138, 0), (.90, .134, .101, 0)]
    SLEEVE = [.034, .056, .050, .040, .037, .037]
    rings(b, DRESS, "maid", 16, .026, 60)
    rings(b, SKIRT, "maid", 24, .026, 20, .07)
    rings(b, [(.118, .254, .234, 0), (.150, .256, .236, 0)], "lace", 24, .016, 20, .05)                               # petticoat showing under the hem
    neck(b, 10)
    rings(b, [(1.300, .066, .058, -.008), (1.335, .056, .052, -.006)], "apron", 12, .014, 60)                         # stand-up collar
    # apron: a sheet lying on the front of the skirt, with a frill of small tongues
    def sheet(R, y, a, d):
        for (y0, *p), (y1, *q) in zip(R, R[1:]):
            if y <= y1:
                rx, rz, cz = (u + (v - u) * (y - y0) / (y1 - y0) for u, v in zip(p, q))
                break
        return ((rx + d) * math.sin(a), y, cz + (rz + d) * math.cos(a))
    BIB = [(1.225, .070), (1.19, .070), (1.155, .069), (1.12, .068), (1.075, .064), (1.03, .060), (.965, .064), (.90, .070)]
    n0 = len(b.v)
    levels = [(.885, .62, .008), (.74, .80, .014), (.52, .88, .018), (.330, .84, .022)]
    for (y0, a0, d0), (y1, a1, d1) in zip(levels, levels[1:]):
        for j in range(6):
            u, v = j / 3 - 1, (j + 1) / 3 - 1
            b.panel([sheet(SKIRT, y0, a0 * u, d0), sheet(SKIRT, y0, a0 * v, d0), sheet(SKIRT, y1, a1 * v, d1), sheet(SKIRT, y1, a1 * u, d1)], "apron", F)
    edge = [sheet(SKIRT, y, -a, d + .003) for y, a, d in levels[1:]] + [sheet(SKIRT, .330, .84 * u, .025) for u in (-.6, -.2, .2, .6)] + [sheet(SKIRT, y, a, d + .003) for y, a, d in levels[:0:-1]]
    b.tube(edge, .016, "lace", 4, .014)
    for (y0, w0), (y1, w1) in zip(BIB, BIB[1:]):   # bib
        for u, v in ((-1, -.33), (-.33, .33), (.33, 1)):
            b.panel(on(DRESS, [(w0 * u, y0), (w0 * v, y0), (w1 * v, y1), (w1 * u, y1)], .013), "apron", F)
    lift(b, n0, .45)
    rings(b, [(.880, .147, .112, 0), (.925, .141, .107, 0)], "apron", 16, .016, 60)                                   # waistband
    for s in (-1, 1):                 # frilled straps, bow at the back
        b.tube([(s * .070, 1.02, .098), (s * .084, 1.14, .108), (s * .096, 1.250, .066), (s * .088, 1.288, -.004), (s * .074, 1.24, -.082), (s * .040, .92, -.104)], [.012, .018, .024, .024, .018, .012], "lace", 4, .014)
        slab(b, [(s * .008, .905, -.118), (s * .110, .960, -.128), (s * .122, .880, -.128), (s * .008, .885, -.118)], .018, "apron", .016)
        slab(b, [(s * .004, .895, -.120), (s * .040, .890, -.124), (s * .080, .560, -.196), (s * .030, .545, -.200)], .010, "apron", .014)
    n0 = len(b.v)
    for s in (-1, 1):                 # ribbon and brooch
        slab(b, [(s * .004, 1.296, .062), (s * .046, 1.310, .058), (s * .050, 1.262, .068), (s * .004, 1.276, .070)], .012, "wine", .014)
    b.cyl("z", 0, 1.286, .074, .013, .007, "brass", 8, .010)
    lift(b, n0, .5)
    for s, fz in ((-1, .020), (1, -.012)):
        x = s * .070
        rings(b, [(.050, .030, .034, -.008 + fz), (.200, .040, .042, -.010 + fz)], "tights", 8, .020, 70, 0, x)
        f = [(-.046, .030, 0, .062), (.0, .034, 0, .070), (.055, .040, 0, .056), (.115, .040, 0, .042), (.152, .026, 0, .030)]
        b.part([(x + q * w, y, z + fz) for z, w, y0, y1 in f for q, y in ((-1, y0), (1, y0), (.72, y1), (-.72, y1))], h.SHOE_FACES, "pump", .020, 0, 40)
    left_arm(b, "maid", SLEEVE, "apron")
    right_arm("GIRL_MAID_ARM", "maid", SLEEVE, "apron")
    c = model("GIRL_MAID_HAT")        # headband with a frill
    A = [(-1.32 + 2.64 * j / 8) for j in range(9)]
    P = lambda a, r, z: (math.sin(a) * (.168 + r), .268 + math.cos(a) * (.180 + r), z)
    c.tube([P(a, .010, .050) for a in A], .013, "maid", 4, .012)
    pts = [P(a, d, z) for a, up in zip([-1.25 + 2.5 * j / 12 for j in range(13)], [.030, .062, .046] + [.070, .050] * 4 + [.062, .030]) for d, z in ((.012, .058), (up, .066), (up, .046), (.012, .040))]
    c.part(pts, [(k * 4 + q, k * 4 + (q + 1) % 4, k * 4 + 4 + (q + 1) % 4, k * 4 + 4 + q) for k in range(12) for q in range(4)] + [(0, 1, 2, 3), (48, 49, 50, 51)], "apron", .016, 0, 60)
    lift(c, 0, .6); h.shrink(c)
    q = seated("GIRL_MAID_SEAT", "maid", "maid", "maid")
    for s in (-1, 1):
        q.tube([(s * .074, .36, .100), (s * .092, .478, .030), (s * .060, .40, -.100), (s * .035, .10, -.120)], .020, "apron", 4, .012)
        slab(q, [(s * .006, .130, -.126), (s * .105, .185, -.134), (s * .115, .080, -.134), (s * .006, .100, -.126)], .016, "apron", .014)

    def collars(m, R, over, low=9):
        """crossed collars on the shape R: white under, `over` on top; her left side lies on the right one. low: number of points, fewer under a high obi"""
        for s, d, y in ((1, .013, 0), (-1, .018, 0)):
            L = [(-s * .046, 1.302), (-s * .036, 1.278), (-s * .022, 1.255), (-s * .006, 1.232), (s * .008, 1.205), (s * .020, 1.165), (s * .030, 1.11), (s * .038, 1.045)]
            for (x0, y0), (x1, y1) in zip(L[:low], L[1:low]):
                for mat, o, w in (("cream", .000, .012), (over, .012, .022)):
                    m.panel(on(R, [(x0 - s * o, y0), (x0 - s * (o + w), y0), (x1 - s * (o + w), y1), (x1 - s * o, y1)], d), mat, F)
            if s == 1:
                m.panel(on(R, [(-.040, 1.300), (.040, 1.300), (.006, 1.238), (-.006, 1.238)], .010), "skin", F)
        m.tube([(-.058, 1.296, .046), (-.066, 1.318, -.010), (-.040, 1.332, -.062), (.040, 1.332, -.062), (.066, 1.318, -.010), (.058, 1.296, .046)], .014, over, 5, .012)

    # --- hakama: pink kimono in checks, very dark grey hakama tied high, laced boots, as for a graduation ---------------
    b = model("GIRL_HAKAMA")
    KIMONO = [(.96, .124, .096, 0), (1.03, .121, .093, .002), (1.10, .131, .101, .005), (1.17, .139, .105, .006), (1.235, .140, .094, .001), (1.285, .102, .068, -.006), (1.31, .066, .052, -.010)]
    TWO = ("kimono", "kimono_check")
    HAKAMA = [(.170, .222, .180, 0), (.40, .204, .164, 0), (.66, .176, .142, 0), (.88, .146, .112, 0), (1.03, .127, .099, .002)]
    rings(b, KIMONO, checks(TWO, 6, 12), 12, .024, 60)
    rings(b, HAKAMA, "bottom", 28, .026, 20, .09)
    rings(b, [(.985, .134, .106, .002), (1.045, .131, .104, .002)], "bottom_dark", 16, .016, 60)                      # belt, and its knot
    n0 = len(b.v)
    for s in (-1, 1):
        slab(b, [(s * .004, 1.030, .122), (s * .050, 1.046, .118), (s * .052, 1.000, .120), (s * .004, 1.008, .124)], .012, "bottom_dark", .014)
        slab(b, [(s * .002, 1.010, .118), (s * .018, 1.010, .118), (s * .034, .800, .146), (s * .010, .790, .150)], .008, "bottom_dark", .012)
    neck(b, 10)
    collars(b, KIMONO, "hakama")

    def petals(m, P, to):
        """five-petal flowers lying on the cloth; P: centre, radius"""
        for (x, y, z), r in P:
            for j in range(5):
                a = 2 * math.pi * j / 5
                u, v = (0, 1) if abs(to[0]) > .5 else (1, 0)
                q = [(0, 0), (r * .62 * math.cos(a - .5), r * .62 * math.sin(a - .5)), (r * math.cos(a), r * math.sin(a)), (r * .62 * math.cos(a + .5), r * .62 * math.sin(a + .5))]
                m.panel([(x + c * u, y + e, z + c * v) for c, e in q], "petal", to)

    def drape(m, L):
        """hanging sleeve from its loops of four points (front, front, back, back), in checks"""
        mid = lambda p, q: tuple((u + v) / 2 for u, v in zip(p, q))
        R = [L[0]] + [x for p, q in zip(L, L[1:]) for x in ([mid(u, v) for u, v in zip(p, q)], q)]
        pts = [x for a0, a1, a2, a3 in R for x in (a0, a1, mid(a1, a2), a2, a3, mid(a3, a0))]
        k = len(R) - 1
        m.part(pts, [(s * 6 + q, s * 6 + (q + 1) % 6, s * 6 + 6 + (q + 1) % 6, s * 6 + 6 + q) for s in range(k) for q in range(6)] + [tuple(range(6)), tuple(range(k * 6, k * 6 + 6))], checks(TWO, k, 6), .024, 0, 50)
    n0 = len(b.v)
    b.tube(finer(LEFT[:4])[1:], finer([.030, .052, .052, .048])[1:], checks(TWO, 5, 8, 2), 8, .022)
    pts = []
    for (x, y, z), w, a in (((-.176, 1.12, -.004), .048, .058), ((-.196, 1.00, 0), .046, .098), ((-.222, .860, .030), .044, .150)):
        pts.append([(x - w * .62, y, z + .052), (x + w * .62, y, z + .052), (x + w * .62, y - a * .55, z - a), (x - w * .62, y - a * .55, z - a)])
    drape(b, pts)
    b.tube([(-.2155, .870, .046), (-.217, .832, .050)], .030, "cream", 8, .012)
    h.hand(b, *h.LEFT_HAND)
    lift(b, n0, .75)
    petals(b, [((-.120, .330, front(HAKAMA, .120, .330) + .012), .042), ((-.075, .250, front(HAKAMA, .075, .250) + .012), .030), ((-.140, .235, front(HAKAMA, .140, .235) + .012), .018)], F)
    for s, fz in ((-1, .020), (1, -.012)):     # laced boots
        x = s * .070
        rings(b, [(.045, .034, .040, -.008 + fz), (.12, .037, .042, -.010 + fz), (.26, .046, .048, -.010 + fz)], "boot", 8, .020, 70, 0, x)
        f = [(-.050, .032, 0, .070), (.0, .036, 0, .078), (.055, .040, 0, .060), (.115, .039, 0, .044), (.152, .024, 0, .032)]
        b.part([(x + q * w, y, z + fz) for z, w, y0, y1 in f for q, y in ((-1, y0), (1, y0), (.72, y1), (-.72, y1))], h.SHOE_FACES, "boot", .020, 0, 40)
    a = model("GIRL_HAKAMA_ARM")
    a.tube(finer(RIGHT[:5])[1:] + RIGHT[5:], finer([.030, .052, .052, .046, .036])[1:] + [.034], checks(TWO, 8, 8, 2), 8, .022)
    pts = []
    for (x, y, z), d in (((.030, -.095, .016), .06), ((.086, -.185, .046), .17), ((.142, -.020, .124), .20)):   # the sleeve hangs from the raised forearm
        pts.append([(x - .010, y + .030, z + .034), (x + .040, y + .026, z + .020), (x + .036, y - d, z - .020), (x - .006, y - d, z + .006)])
    drape(a, pts)
    a.tube([(.1385, -.002, .125), (.143, .022, .132)], .030, "cream", 8, .012)
    h.hand(a, *h.RIGHT_HAND)
    lift(a, 0, .75)
    c = model("GIRL_HAKAMA_HAT")      # big ribbon at the back of the head
    for s in (-1, 1):
        slab(c, [(s * .012, .335, -.215), (s * .120, .405, -.222), (s * .215, .385, -.185), (s * .220, .290, -.185), (s * .120, .265, -.225), (s * .012, .305, -.215)], .034, "hakama", .022)
        slab(c, [(s * .006, .315, -.222), (s * .050, .310, -.226), (s * .105, .110, -.236), (s * .060, .085, -.240)], .012, "hakama_dark", .018)
    c.box(-.026, .026, .285, .355, -.262, -.212, "hakama_dark", .018)
    lift(c, 0, .7); h.shrink(c)
    q = seated("GIRL_HAKAMA_SEAT", TWO, TWO, "bottom")
    rings(q, [(.045, .170, .128, 0), (.150, .142, .110, 0), (.225, .130, .102, .002)], "bottom", 8, .020, 60)

    def star(m, x, y, z, r, mat, to, inner=.30, n=4):
        """flat star with n points, facing along z"""
        for j in range(n):
            a = math.pi / 2 + 2 * math.pi * j / n
            w = math.pi / n
            m.panel([(x, y, z), (x + r * inner * math.cos(a - w), y + r * inner * math.sin(a - w), z), (x + r * math.cos(a), y + r * math.sin(a), z), (x + r * inner * math.cos(a + w), y + r * inner * math.sin(a + w), z)], mat, to)

    def ball(m, x, y, z, r, mat, ink=.010):
        rings(m, [(y - r * .8, r * .55, r * .55, z), (y, r, r, z), (y + r * .8, r * .55, r * .55, z)], mat, 6, ink, 80, 0, x)

    # --- idol: white stage jacket with gold braid, skirt in three tiers to the knee, white boots, headset ----------
    b = model("GIRL_IDOL")
    TOP = [(.90, .136, .102, 0), (.96, .127, .096, 0), (1.03, .120, .092, .002), (1.12, .134, .104, .006), (1.19, .140, .106, .006), (1.25, .138, .088, 0), (1.285, .102, .068, -.006), (1.31, .062, .050, -.010)]
    rings(b, TOP, "white2", 16, .026, 60)
    neck(b, 10)
    TIERS = [("sky", (.500, .232, .208), (.70, .176, .146)), ("white2", (.610, .222, .196), (.80, .162, .132)), ("candy", (.720, .206, .178), (.91, .134, .100))]
    for mat, (y0, a, c), (y1, d, e) in TIERS:
        rings(b, [(y0, a, c, 0), (y1, d, e, 0)], mat, 24, .022, 20, .13)
    rings(b, [(.895, .143, .109, 0), (.935, .139, .106, 0)], "gold", 16, .014, 60)
    for (y0, w0), (y1, w1) in zip([(1.255, .046), (1.19, .046), (1.12, .042), (1.03, .036)], [(1.19, .046), (1.12, .042), (1.03, .036), (.94, .036)]):   # coloured front panel
        for u, v in ((-1, 0), (0, 1)):
            b.panel(on(TOP, [(w0 * u, y0), (w0 * v, y0), (w1 * v, y1), (w1 * u, y1)], .009), "sky", F)
    for y, w in ((1.165, .058), (1.105, .054), (1.045, .048), (.985, .046)):                 # braid and buttons
        slab(b, on(TOP, [(-w, y + .007), (0, y + .007), (w, y + .007), (w, y - .007), (0, y - .007), (-w, y - .007)], .015), .006, "gold", .006)
    n0 = len(b.v)
    for s in (-1, 1):
        slab(b, [(s * .006, 1.294, .078), (s * .056, 1.322, .070), (s * .064, 1.250, .084), (s * .006, 1.268, .084)], .018, "candy", .016)
        slab(b, [(s * .004, 1.272, .084), (s * .022, 1.270, .084), (s * .046, 1.186, .116), (s * .016, 1.180, .118)], .008, "candy", .012)
        slab(b, [(s * .100, 1.292, .040), (s * .166, 1.268, .036), (s * .166, 1.262, -.040), (s * .100, 1.290, -.046)], .012, "gold", .012)     # shoulder boards
    lift(b, n0, .5)
    star(b, 0, 1.282, .092, .024, "gold", F, .42, 5)
    for s in (-1, 1):                 # bow at the back of the waist
        slab(b, [(s * .008, .925, -.112), (s * .120, .985, -.124), (s * .135, .885, -.130), (s * .008, .900, -.114)], .020, "candy", .016)
        slab(b, [(s * .004, .910, -.116), (s * .050, .905, -.128), (s * .100, .610, -.216), (s * .045, .600, -.222)], .010, "candy", .014)
    for s, fz in ((-1, .020), (1, -.012)):
        x = s * .068
        leg = lambda R: [(y, a, a, c + fz) for y, a, c in R]
        rings(b, leg([(.36, .046, .004), (.45, .048, .008), (.60, .060, .004)]), "hose", 10, .020, 70, 0, x)
        rings(b, leg([(.050, .036, -.010), (.12, .036, -.010), (.22, .046, -.012), (.32, .055, -.010), (.395, .054, .002)]), "white2", 10, .022, 70, 0, x)
        rings(b, leg([(.375, .057, .002), (.405, .058, .002)]), "candy", 10, .012, 70, 0, x)
        f = [(-.050, .032, .012, .072), (.0, .035, .012, .078), (.055, .040, .012, .058), (.112, .039, .012, .046), (.152, .024, .012, .034)]
        x = s * .071
        b.part([(x + q * w, y, z + fz) for z, w, y0, y1 in f for q, y in ((-1, y0), (1, y0), (.74, y1), (-.74, y1))], h.SHOE_FACES, "white2", .020, 0, 40)
        b.part([(x + q * (w + .003), y, z + fz) for z, w, y0, y1 in f for q, y in ((-1, 0), (1, 0), (1, .016), (-1, .016))], h.SHOE_FACES, "candy", .012, 0, 40)
    SLEEVE = [.030, .052, .050, .042, .038, .040]
    left_arm(b, "white2", SLEEVE, "gold", "white2")
    right_arm("GIRL_IDOL_ARM", "white2", SLEEVE, "gold", "white2")
    gild(b)
    q = seated("GIRL_IDOL_SEAT", "white2", "white2", "candy")
    rings(q, [(.040, .185, .140, 0), (.120, .142, .110, 0)], "candy", 8, .020, 60)
    c = model("GIRL_IDOL_HAT")        # ribbon with a star on one side of the head, and the microphone of the headset
    for s in (-1, 1):
        slab(c, [(.150, .345 + s * .010, .040), (.158 + s * .012, .345 + s * .075, .070), (.182 + s * .006, .345 + s * .085, .010), (.186, .345 + s * .070, -.050), (.176, .345 + s * .008, -.020)], .030, "candy", .020)
    ball(c, .186, .345, .008, .030, "gold", .014)
    for s in (-1, 1):
        slab(c, [(s * .012, .400, -.180), (s * .110, .455, -.180), (s * .165, .400, -.165), (s * .150, .325, -.190), (s * .012, .365, -.205)], .030, "candy", .020)
    c.box(-.022, .022, .350, .415, -.222, -.178, "gold", .016)
    c.tube([(-.158, .170, .030), (-.150, .105, .095), (-.092, .070, .150)], .007, "ink", 4, .006)
    ball(c, -.084, .068, .154, .015, "ink", .008)
    lift(c, 0, .6); h.shrink(c)

    # --- designer clothes: long ivory coat over a black turtleneck dress, silk scarf, beret, red bag -----------------
    b = model("GIRL_DESIGNER")
    DRESS = [(.88, .138, .102, 0), (.93, .132, .098, 0), (1.03, .114, .086, .002), (1.12, .128, .098, .006), (1.19, .133, .100, .006), (1.25, .130, .084, 0), (1.285, .096, .064, -.006), (1.310, .056, .050, -.008)]
    COAT = [(.342, .226, .192, 0), (.60, .204, .170, 0), (.80, .182, .148, 0), (1.03, .144, .110, .002), (1.15, .151, .117, .006), (1.25, .146, .100, 0), (1.29, .106, .076, -.006)]
    rings(b, DRESS, "ink", 10, .022, 60)
    rings(b, [(.450, .150, .128, .004), (.60, .158, .134, .002), (.76, .160, .130, 0), (.89, .137, .101, 0)], "ink", 12, .022, 60)
    rings(b, [(1.290, .054, .050, -.006), (1.345, .049, .048, -.002), (1.350, .042, .042, 0)], "ink", 12, .016, 60)     # turtleneck
    rings(b, [(.930, .139, .105, 0), (.960, .134, .102, 0)], "gold", 12, .010, 60)                                     # chain belt
    yt = lambda y: (1.29 - y) / (1.29 - .342)
    A = dict(zip([r[0] for r in COAT], (.62, .60, .58, .50, .46, .44, .50)))
    # the coat is a sheet open at the front: curtain() counts its levels from the top (0) to the hem (1)
    h.curtain(b, 12, [(yt(y) if y > .4 else 1, rx, rz, cz, A[y]) for y, rx, rz, cz in COAT[::-1]], [.342], "ivory", .022, .026, 1.29)
    for s in (-1, 1):                 # lapels, buttons, pockets
        x = lambda y, k: s * k
        slab(b, on(COAT, [(s * .040, 1.292), (s * .094, 1.262), (s * .118, 1.180), (s * .084, 1.150), (s * .064, 1.040), (s * .058, 1.160)], .012), .012, "ivory_dark", .016)
        for y in (1.000, .900):
            b.cyl("z", s * .092, y, front(COAT, .092, y) + .006, .013, .006, "gold", 8, .010)
        slab(b, on(COAT, [(s * .110, .800), (s * .160, .815), (s * .160, .790), (s * .110, .775)], .008), .008, "ivory_dark", .010)
    slab(b, [(-.110, .985, -.112), (.110, .985, -.112), (.112, .945, -.116), (-.112, .945, -.116)], .014, "ivory_dark", .012)   # half belt at the back
    for s in (-1, 1):
        b.cyl("z", s * .085, .965, -.128, .012, .005, "gold", 8, .008)
    n0 = len(b.v)
    b.tube([(-.060, 1.300, .034), (-.066, 1.320, -.022), (0, 1.318, -.066), (.066, 1.320, -.022), (.060, 1.300, .034), (.022, 1.272, .078), (-.022, 1.272, .078), (-.060, 1.300, .034)], .021, "silk", 5, .014)
    slab(b, [(.004, 1.276, .098), (.040, 1.268, .094), (.056, 1.120, .124), (.006, 1.090, .130)], .012, "silk", .014)
    slab(b, [(-.004, 1.270, .100), (-.030, 1.262, .098), (-.044, 1.170, .124), (-.008, 1.150, .128)], .012, "silk", .014)
    b.panel([(.008, 1.128, .1315), (.055, 1.146, .1235), (.056, 1.132, .1265), (.008, 1.112, .1325)], "gold", F)
    lift(b, n0, .55)
    for s, fz in ((-1, .020), (1, -.012)):     # ankle boots with a red sole
        x = s * .068
        rings(b, [(y, a, a, c + fz) for y, a, c in ((.10, .033, -.010), (.20, .041, -.012), (.30, .052, -.010), (.38, .047, .002), (.47, .049, .008))], "tights", 8, .022, 70, 0, x)
        rings(b, [(.055, .034, .036, -.010 + fz), (.150, .040, .042, -.010 + fz)], "pump", 10, .018, 70, 0, x)
        f = [(-.046, .029, .030, .076), (.0, .033, .022, .076), (.050, .038, .010, .052), (.110, .036, .006, .040), (.156, .016, .006, .024)]
        x = s * .071
        b.part([(x + q * w, y, z + fz) for z, w, y0, y1 in f for q, y in ((-1, y0), (1, y0), (.74, y1), (-.74, y1))], h.SHOE_FACES, "pump", .020, 0, 40)
        b.part([(x + q * w, y, z + fz) for z, w, y0, y1 in f for q, y in ((-1, y0 - .008), (1, y0 - .008), (1, y0), (-1, y0))], h.SHOE_FACES, "red", .010, 0, 40)
        b.box(x - .016, x + .016, 0, .034, -.042 + fz, -.014 + fz, "pump", .012)
    SLEEVE = [.034, .052, .054, .049, .045, .046]
    left_arm(b, "ivory", SLEEVE, "ivory_dark")
    b.box(-.250, -.190, .455, .585, -.035, .155, "red", .022, top=(.010, 0, .016), bevel=.012)                        # bag
    b.box(-.254, -.246, .520, .545, .045, .075, "gold", .008)
    b.tube([(-.220, .580, -.010), (-.219, .670, .030), (-.218, .700, .060), (-.219, .670, .090), (-.220, .580, .130)], .007, "gold", 4, .008)
    right_arm("GIRL_DESIGNER_ARM", "ivory", SLEEVE, "ivory_dark")
    gild(b)
    q = seated("GIRL_DESIGNER_SEAT", "ivory", "ivory", "ink")
    rings(q, [(.515, .078, .070, -.010), (.575, .070, .064, -.006)], "silk", 6, .014, 60)
    c = model("GIRL_DESIGNER_HAT")    # beret, tilted
    n0 = len(c.v)
    rings(c, [(.340, .150, .160, -.030), (.365, .205, .212, -.034), (.415, .222, .226, -.036), (.462, .180, .184, -.034), (.486, .080, .082, -.030)], "ink", 14, .026, 80)
    c.v[n0:] = [(v[0] + (v[1] - .34) * .22, v[1] - v[0] * .22) + v[2:] for v in c.v[n0:]]
    c.tube([(.030, .478, -.030), (.036, .515, -.034)], .010, "ink", 5, .012)
    star(c, -.112, .400, .176, .030, "gold", F, .42, 5)
    gild(c)
    h.shrink(c)

    # --- the gown of the princess of CrazyJumper: royal blue, golden stars, pearls, hem and belt, puffed sleeves --------
    b = model("GIRL_PRINCESS")
    BODICE = [(.93, .130, .098, 0), (.98, .123, .094, 0), (1.03, .123, .095, .002), (1.12, .138, .108, .006), (1.19, .144, .110, .006), (1.232, .143, .100, .002)]
    GOWN = [(.075, .400, .372, 0), (.22, .366, .338, 0), (.42, .306, .278, 0), (.66, .226, .198, 0), (.95, .128, .097, 0)]
    N = 24
    folds = [("royal", "royal_dark", "royal_light")[(k + 1) % 3] for s in range(len(GOWN) - 1) for k in range(N)] + ["royal", "royal"]     # broad folds, as in the pixel picture
    rings(b, BODY[4:], "skin", 14, .018, 60)
    rings(b, BODICE, "royal", 16, .026, 60)
    neck(b, 10)
    rings(b, GOWN, folds, N, .028, 60, .05)
    sheet_at = lambda y, a, d: sheet(GOWN, y, a, d)
    hem = [sheet_at(.080 + .040 * max(0, 1 - abs(math.sin(a / 2)) * 5), a, .010) for a in (2 * math.pi * k / 24 for k in range(24))]
    b.tube(hem + hem[:1], .030, "gold", 5, .018)
    for k in range(12):               # pearls above the hem
        x, y, z = sheet_at(.165, 2 * math.pi * k / 12, .012)
        ball(b, x, y, z, .019, "gold", .010)
    rings(b, [(.930, .139, .107, 0), (.968, .133, .102, 0)], "gold", 16, .014, 60)                                     # belt, its stone
    ball(b, 0, .949, .114, .026, "gem", .014)
    for s in (-1, 1):
        x, y, z = sheet_at(.905, s * .95, .012)
        ball(b, x, y, z, .018, "gold", .010)

    def on_gown(y, a, r):
        """a four-pointed star lying on the skirt"""
        d = .016
        o, k = sheet_at(y, a, d + .006), .28
        up, dn, l, r2 = sheet_at(y + r, a, d), sheet_at(y - r, a, d), sheet_at(y, a - r / .34, d), sheet_at(y, a + r / .34, d)
        q = [sheet_at(y + r * k * v, a + u * r * k / .34, d + .003) for u, v in ((1, 1), (1, -1), (-1, -1), (-1, 1))]
        for tip, i, j in ((up, 3, 0), (r2, 0, 1), (dn, 1, 2), (l, 2, 3)):
            b.panel([o, q[i], tip, q[j]], "gold", (math.sin(a), .3, math.cos(a)))
    for y, a, r in ((.64, -.62, .046), (.67, .48, .046), (.40, -.24, .046), (.45, .86, .046), (.33, .14, .042), (.36, -1.05, .044), (.60, 1.75, .046), (.38, 2.35, .046), (.62, 2.95, .046), (.40, 3.65, .046), (.58, 4.25, .046)):
        on_gown(y, a, r)
    rings(b, [(1.204, .147, .110, .005), (1.238, .146, .102, .002)], "royal_light", 16, .012, 60)                      # light band along the neckline
    BARE = [.026, .038, .035, .031, .026, .023]
    left_arm(b, "skin", BARE, None)
    rings(b, [(1.165, .044, .050, -.004), (1.200, .068, .070, -.002), (1.250, .066, .066, 0), (1.282, .036, .038, 0)], "royal", 10, .022, 80, 0, -.148)
    a = right_arm("GIRL_PRINCESS_ARM", "skin", BARE, None)
    rings(a, [(-.092, .044, .050, .010), (-.056, .068, .070, .004), (-.006, .066, .066, 0), (.026, .036, .038, 0)], "royal", 10, .022, 80, 0, -.004)
    gild(b)
    q = seated("GIRL_PRINCESS_SEAT", "royal", "skin", "royal")
    rings(q, [(.030, .200, .150, 0), (.150, .134, .104, 0)], "royal", 8, .022, 60)
    rings(q, [(.130, .145, .112, 0), (.170, .138, .106, 0)], "gold", 8, .012, 60)
    for s in (-1, 1):
        rings(q, [(.370, .046, .052, 0), (.415, .068, .070, 0), (.470, .052, .054, 0)], "royal", 6, .018, 80, 0, s * .138)
    c = model("GIRL_PRINCESS_HAT")    # crown with a ruby
    M, base = 10, .418
    pts = []
    for d in (0, .016):
        for k in range(M):
            a = 2 * math.pi * k / M
            pts += [((.104 - d) * math.sin(a), base, -.012 + (.112 - d) * math.cos(a))]
        for k in range(M):
            a = 2 * math.pi * k / M
            up = .175 if k == 0 else .125 if k % 2 == 0 else .058
            pts += [((.128 - d) * math.sin(a), base + up, -.012 + (.136 - d) * math.cos(a))]
    f = [(k, (k + 1) % M, M + (k + 1) % M, M + k) for k in range(M)]
    f += [tuple(2 * M + v for v in q2) for q2 in f]
    f += [(M + k, M + (k + 1) % M, 3 * M + (k + 1) % M, 3 * M + k) for k in range(M)] + [(k, (k + 1) % M, 2 * M + (k + 1) % M, 2 * M + k) for k in range(M)]
    c.part(pts, f, "gold", .022, 0, 40)
    ball(c, 0, base + .066, .112, .027, "ruby", .014)
    gild(c, .6)
    h.shrink(c)

    # --- kimono: furisode of the new year. Peacock green going to night blue at the hem, cherry blossoms, ivory obi with fine golden lines and a plump bow,
    #     long hanging sleeves, white tabi in sandals, flowers in the hair. The hakama above is trousers over a short kimono; this is one long robe
    b = model("GIRL_KIMONO")
    ROBE = [(.80, .158, .120, 0), (.90, .150, .114, 0), (1.03, .136, .106, .002), (1.12, .139, .107, .005), (1.18, .141, .106, .005), (1.235, .140, .094, .001), (1.285, .102, .068, -.006), (1.31, .066, .052, -.010)]
    LONG = [(.050, .148, .126, .004), (.17, .149, .127, .004), (.33, .153, .129, .003), (.55, .159, .131, .002), (.72, .163, .130, 0), (.86, .154, .118, 0)]
    rings(b, ROBE, "furi", 16, .026, 60)
    rings(b, LONG, [m for m in ("furi_low", "furi_low", "furi_mid", "furi", "furi") for k in range(20)] + ["furi_low", "furi"], 20, .026, 60)
    neck(b, 10)
    collars(b, ROBE, "furi_dark", 6)
    on_long = lambda y, a, d: sheet(LONG, y, a, d)
    edge = [(.855, .10), (.72, .02), (.55, -.08), (.33, -.20), (.17, -.28), (.052, -.33)]    # her left side crosses over: its edge runs down the front
    for (y0, a0), (y1, a1) in zip(edge, edge[1:]):
        for w0, w1, mat, d in ((0, .085, "furi_dark", .007), (-.022, 0, "gold", .006)):
            b.panel([on_long(y0, a0 + w0, d), on_long(y0, a0 + w1, d), on_long(y1, a1 + w1, d), on_long(y1, a1 + w0, d)], mat, F)
    OBI = [(.955, .153, .121, .001), (1.05, .150, .120, .003), (1.135, .151, .118, .005)]
    rings(b, [(.905, .160, .124, 0), (.940, .163, .127, 0), (.958, .152, .118, 0)], "furi", 16, .016, 60)            # the fold under the obi
    def blossom(m, at, r, mat, to, heart="gold"):
        """five petals with a notch, on a surface: at(u, v) = the point u to the side and v up from the middle"""
        for j in range(5):
            a = 2 * math.pi * j / 5 + .3
            P = [(0, 0), (.62, -.52), (1, -.20), (.84, 0), (1, .20), (.62, .52)]
            pts = [at(r * d * math.sin(a + t), r * d * math.cos(a + t)) for d, t in P]
            m.panel([pts[0], pts[1], pts[2], pts[3]], mat, to)
            m.panel([pts[0], pts[3], pts[4], pts[5]], mat, to)
        m.panel([at(r * .26 * math.sin(k * math.pi / 2), r * .26 * math.cos(k * math.pi / 2)) for k in range(4)], heart, to)
    rings(b, OBI, "obi", 20, .024, 60)
    rings(b, [(1.128, .150, .116, .005), (1.142, .152, .118, .005), (1.158, .144, .110, .005)], "blossom_red", 20, .012, 60)      # silk scarf along the top
    for y, t in ((.968, .004), (.982, .0018), (1.108, .0018), (1.122, .004)):                                       # fine woven lines
        rings(b, [(y - t, .1540, .1220, .003), (y + t, .1540, .1220, .003)], "obi_gold", 20, 0, 60)
    for a, y, r, mat in ((.36, 1.076, .030, "blossom_red"), (-.44, 1.012, .031, "blossom_red"), (.80, 1.012, .024, "obi_pink"), (-.90, 1.078, .025, "obi_pink"), (1.25, 1.076, .026, "blossom_red"), (-1.35, 1.014, .026, "blossom_red")):
        blossom(b, lambda u, v: sheet(OBI, y + v, a + u / .150, .007), r, mat, (math.sin(a), 0, math.cos(a)), "obi_gold")
    rings(b, [(1.039, .157, .125, .003), (1.051, .157, .125, .003)], "furi_dark", 20, .008, 60)                     # cord, its knot with two tassels
    n0 = len(b.v)
    for s in (-1, 1):
        b.tube([(s * .004, 1.045, .132), (s * .026, 1.062, .134), (s * .040, 1.045, .131), (s * .004, 1.043, .134)], .006, "furi_dark", 4, .006)
    ball(b, 0, 1.045, .136, .011, "obi_gold", .008)
    lift(b, n0, .5)

    def bow(m, y, z, k, ink):
        """the obi tied at the back like a plump bow: two layers of rounded wings, a fold over the middle, two short ends. k: size"""
        for s in (-1, 1):
            def wing(P, z0, t, mat, edge):
                slab(m, [(s * x * k, y + v * k, z0 - w) for x, v, w in P], t, mat, ink)
                (x0, v0, w0), (x1, v1, w1), (x2, v2, w2) = P[2:5]      # golden line along the outer end
                for (p, q, w), (p2, q2, w3) in (((x0, v0, w0), (x1, v1, w1)), ((x1, v1, w1), (x2, v2, w2))):
                    m.panel([(s * p * .90 * k, y + q * .90 * k, z0 - w - t - .003), (s * p2 * .90 * k, y + q2 * .90 * k, z0 - w3 - t - .003), (s * p2 * .84 * k, y + q2 * .84 * k, z0 - w3 - t - .003), (s * p * .84 * k, y + q * .84 * k, z0 - w - t - .003)], edge, (0, 0, -1))
            slab(m, [(s * .010 * k, y - .030 * k, z), (s * .074 * k, y - .040 * k, z), (s * .098 * k, y - .180 * k, z - .012), (s * .060 * k, y - .196 * k, z - .014), (s * .026 * k, y - .186 * k, z - .012)], .014, "obi", ink)
            m.panel([(s * .036 * k, y - .160 * k, z - .0275), (s * .088 * k, y - .152 * k, z - .0275), (s * .090 * k, y - .163 * k, z - .0285), (s * .035 * k, y - .171 * k, z - .0285)], "obi_gold", (0, 0, -1))
            wing([(.010, .020, 0), (.080, .040, 0), (.158, .020, 0), (.172, -.040, 0), (.146, -.094, 0), (.070, -.074, 0), (.010, -.030, 0)], z - .004, .018, "obi_shade", "obi_gold")
            wing([(.010, .034, 0), (.074, .086, 0), (.146, .090, 0), (.166, .040, 0), (.150, -.018, 0), (.076, -.022, 0), (.010, -.020, 0)], z - .024, .022, "obi", "obi_gold")
            for x, v, r in ((.098, .036, .026),):
                blossom(m, lambda u, w: (s * x * k + u, y + v * k + w, z - .050), r * k, "blossom_red", (0, 0, -1), "obi_gold")
        slab(m, [(-.024 * k, y + .058 * k, z - .012), (.024 * k, y + .058 * k, z - .012), (.032 * k, y + .008 * k, z - .012), (.024 * k, y - .046 * k, z - .012), (-.024 * k, y - .046 * k, z - .012), (-.032 * k, y + .008 * k, z - .012)], .046, "blossom_red", ink)
    bow(b, 1.040, -.124, 1, .018)

    hem = lambda y, a, d=.012: lambda u, v: on_long(max(.052, min(.858, y + v)), a + u / .150, d + .004 * (abs(u) + abs(v) < .012))
    for y, a, r, mat in ((.150, .42, .062, "blossom"), (.270, .74, .050, "blossom_red"), (.120, .98, .046, "blossom"), (.390, .52, .040, "blossom"), (.105, -.62, .044, "blossom_red"), (.230, -.86, .054, "blossom"), (.500, .86, .030, "blossom_red"),
                         (.140, 1.75, .056, "blossom_red"), (.290, 2.15, .050, "blossom"), (.130, 2.75, .058, "blossom"), (.250, 3.35, .048, "blossom_red"), (.130, 3.95, .054, "blossom"), (.310, 4.35, .046, "blossom"), (.150, 4.85, .046, "blossom_red")):
        blossom(b, hem(y, a), r, mat, (math.sin(a), 0, math.cos(a)))

    def sleeve(m, L, mats, ink=.022):
        """hanging sleeve from loops of four corners, top to bottom, one colour for each stretch"""
        m.part([p for q in L for p in q], [(k * 4 + j, k * 4 + (j + 1) % 4, k * 4 + 4 + (j + 1) % 4, k * 4 + 4 + j) for k in range(len(L) - 1) for j in range(4)] + [(0, 1, 2, 3), tuple(len(L) * 4 - 4 + j for j in range(4))],
               [q for q in mats for j in range(4)] + [mats[0], mats[-1]], ink, 0, 40)
    n0 = len(b.v)
    b.tube(LEFT[:4], [.032, .054, .055, .052], "furi", 10, .022)
    loop = lambda x, y, w, z0, z1: [(x - w, y, z0), (x + w, y, z0), (x + w, y, z1), (x - w, y, z1)]
    sleeve(b, [loop(-.178, 1.13, .044, .052, -.056), loop(-.198, 1.00, .044, .062, -.090), loop(-.217, .875, .040, .090, -.118), loop(-.222, .845, .034, .022, -.128), loop(-.228, .66, .028, .016, -.140), loop(-.232, .50, .026, .014, -.144), loop(-.234, .400, .024, .010, -.142)],
           ["furi", "furi", "furi", "furi", "furi_mid", "furi_low"])
    b.tube([(-.2145, .872, .045), (-.217, .832, .051)], .031, "cream", 8, .012)
    h.hand(b, *h.LEFT_HAND)
    lift(b, n0, .75)
    side = lambda y, z: lambda u, v: (-.2635 + (y + v - .5) * .02, y + v, z + u)
    for y, z, r, mat in ((.480, -.040, .046, "blossom"), (.590, -.090, .038, "blossom_red"), (.690, -.040, .030, "blossom")):
        blossom(b, side(y, z), r, mat, (-1, 0, 0))
    for s, fz in ((-1, .016), (1, -.008)):     # white tabi, sandals with a red strap
        x = s * .066
        fo = [(-.050, .030, .026, .080), (.0, .034, .026, .084), (.055, .038, .026, .064), (.110, .037, .026, .052), (.146, .022, .026, .042)]
        b.part([(x + q * w, y, z + fz) for z, w, y0, y1 in fo for q, y in ((-1, y0), (1, y0), (.72, y1), (-.72, y1))], h.SHOE_FACES, "white2", .020, 0, 40)
        b.part([(x + q * (w + .006), y, z * 1.06 + fz) for z, w, *_ in fo for q, y in ((-1, 0), (1, 0), (1, .024), (-1, .024))], h.SHOE_FACES, "brocade", .016, 0, 40)
        for q in (-1, 1):
            b.tube([(x, .058, .112 + fz), (x + q * .024, .062, .060 + fz), (x + q * .035, .036, .024 + fz)], .006, "cord", 4, 0)
    gild(b)
    a = model("GIRL_KIMONO_ARM")
    a.tube(RIGHT, [.032, .054, .055, .050, .036, .034], "furi", 10, .022)
    sleeve(a, [[(.058, -.130, .060), (.176, .012, .136), (.166, .016, .108), (.040, -.120, .020)], [(.058, -.250, .060), (.190, -.180, .128), (.180, -.180, .096), (.044, -.250, .020)], [(.060, -.400, .058), (.202, -.385, .116), (.192, -.385, .084), (.048, -.400, .022)],
               [(.062, -.520, .056), (.206, -.515, .106), (.196, -.515, .076), (.050, -.520, .024)], [(.064, -.610, .054), (.206, -.605, .098), (.196, -.605, .070), (.052, -.610, .026)]], ["furi", "furi", "furi_mid", "furi_low"])
    a.tube([(.1385, -.002, .125), (.143, .022, .132)], .031, "cream", 8, .012)
    h.hand(a, *h.RIGHT_HAND)
    lift(a, 0, .75)
    flat = lambda x, y, d=.008: lambda u, v: (x + u, y + v, .056 + (x + u - .062) * (.36 - .06 * (-.4 - y)) + d)
    for x, y, r, mat in ((.150, -.520, .046, "blossom"), (.098, -.430, .036, "blossom_red"), (.152, -.330, .034, "blossom")):
        blossom(a, flat(x, y), r, mat, F)

    q = seated("GIRL_KIMONO_SEAT", "furi", "furi", "furi_low")
    rings(q, [(.170, .148, .116, .002), (.325, .146, .114, .004)], "obi", 8, .020, 60)
    rings(q, [(.236, .152, .120, .003), (.258, .152, .120, .003)], "furi_dark", 8, 0, 60)
    bow(q, .250, -.124, .95, .020)
    rings(q, [(.490, .066, .058, -.010), (.545, .058, .052, -.006)], "cream", 6, .012, 60)
    for s in (-1, 1):                 # the sleeves hang over the seat
        slab(q, [(s * .186, .300, .120), (s * .200, .290, .010), (s * .206, .060, .000), (s * .196, .060, .120)], .020, "furi_mid", .016)
    gild(q)

    c = model("GIRL_KIMONO_HAT")      # flowers on one side of the head, golden pendants
    def flower(x, y, z, r, mat):
        """a blossom standing out from the hair, turned half to the front and half to the side; seen from behind too"""
        for d in (0, -.030):
            blossom(c, lambda u, v: (x + u * .72 + d * .70, y + v, z - u * .70 + d * .72), r, mat, (.70, 0, .72) if d == 0 else (-.70, 0, -.72))
        rings(c, [(y - r * .55, r * .5, r * .5, z - .012), (y, r * .72, r * .72, z - .012), (y + r * .55, r * .5, r * .5, z - .012)], mat, 6, .020, 80, 0, x - .012)
    flower(.176, .330, .072, .078, "blossom")
    flower(.190, .245, .010, .058, "blossom_red")
    flower(.150, .405, -.010, .056, "blossom_red")
    for k, (x, z) in enumerate(((.192, .070), (.206, .040), (.206, .008))):
        c.tube([(x, .235, z), (x + .004, .120 - k * .018, z)], .0055, "gold", 4, .006)
        ball(c, x + .004, .104 - k * .018, z, .014, "cord", .008)
    lift(c, 0, .6); gild(c); h.shrink(c)

    # --- rabbit: white blouse, fitted waistcoat, bow tie, flared skirt over opaque tights, ears on a band ----
    b = model("GIRL_RABBIT")
    SHIRT = [(.96, .104, .080, .001), (1.03, .106, .082, .002), (1.12, .131, .101, .006), (1.19, .137, .103, .006), (1.25, .136, .086, 0), (1.285, .100, .066, -.006), (1.31, .060, .048, -.010)]
    VEST = [(.925, .137, .105, 0), (.955, .123, .096, 0), (.990, .115, .091, .001), (1.03, .117, .092, .002), (1.09, .132, .102, .005), (1.150, .141, .109, .006), (1.195, .143, .109, .006)]
    rings(b, SHIRT, "blouse", 18, .024, 60)
    rings(b, VEST, "vest_satin", 20, .024, 60)
    neck(b, 10)
    V = [(1.200, .062), (1.15, .046), (1.10, .024), (1.062, .001)]                                  # the shirt in the opening of the waistcoat
    for (y0, w0), (y1, w1) in zip(V, V[1:]):
        for s in (-1, 1):
            b.panel(on(VEST, [(0, y0), (s * w0, y0), (s * w1, y1), (0, y1)], .006), "blouse", F)
    WHOLE = VEST[:-1] + [(1.195, .143, .109, .006), (1.25, .141, .091, 0), (1.29, .100, .068, -.006)]
    for s in (-1, 1):                 # lapels, straps over the shoulders, pointed hem, collar and pleats of the shirt
        slab(b, on(WHOLE, [(s * .060, 1.212), (s * .078, 1.204), (s * .066, 1.140), (s * .003, 1.036), (s * .001, 1.058), (s * .046, 1.140)], .014), .010, "white2", .012)
        b.tube([(s * .092, 1.170, front(VEST, .092, 1.170) - .004), (s * .098, 1.240, .072), (s * .096, 1.286, .010), (s * .092, 1.262, -.066), (s * .084, 1.170, -.092)], [.022, .021, .020, .021, .022], "vest_black", 6, .016)
        slab(b, on(VEST, [(s * .002, .945), (s * .066, .945), (s * .032, .888), (s * .010, .908)], .006), .010, "vest_black", .014)
        slab(b, [(s * .004, 1.300, .058), (s * .042, 1.274, .062), (s * .066, 1.330, .030), (s * .040, 1.348, .034)], .008, "blouse", .014)
    for s in (-1, 1):                 # golden embroidery on the waistcoat
        for P in ([(.040, .972), (.060, 1.000), (.066, 1.036), (.088, 1.066), (.100, 1.104)], [(.062, 1.010), (.084, 1.012), (.092, .992), (.080, .980)], [(.070, 1.046), (.052, 1.062), (.056, 1.082), (.070, 1.078)]):
            b.tube([(x, y, z) for x, y, z in on(VEST, [(s * x, y) for x, y in P], .004)], .0036, "gold", 4, 0)
    for y in (1.022, .984, .946):
        b.cyl("z", 0, y, front(VEST, 0, y) + .004, .010, .005, "gold", 8, .008)
    n0 = len(b.v)
    for s in (-1, 1):                 # bow tie
        slab(b, [(s * .008, 1.272, .092), (s * .062, 1.300, .084), (s * .066, 1.230, .094), (s * .008, 1.254, .098)], .018, "ink", .014)
    b.box(-.013, .013, 1.246, 1.282, .082, .106, "ink", .012)
    ball(b, 0, 1.264, .108, .010, "gem", .008)
    lift(b, n0, .5)
    for s in (-1, 1):                 # ribbon tied at the back of the waist
        slab(b, [(s * .006, .985, -.108), (s * .080, 1.022, -.116), (s * .086, .954, -.118), (s * .006, .970, -.110)], .014, "satin2", .012)
    b.box(-.013, .013, .962, .994, -.132, -.104, "ink", .012)
    OVER = [(.560, .216, .200, -.010), (.70, .190, .168, -.005), (.84, .155, .122, 0), (.945, .124, .097, 0)]
    # an overskirt open at the front, long at the back, white lining along the edge
    pts, M = [], 14
    for d in (0, .010):
        for l, t in enumerate((0, .34, .70, 1)):
            for k in range(M + 1):
                a = .62 + .20 * t + (2 * math.pi - 2 * (.62 + .20 * t)) * k / M
                low = .800 - .370 * math.sin((k / M) * math.pi) ** .8
                y = .945 + (low - .945) * t
                (y0, *u), (y1, *v) = next((p, q) for p, q in zip(OVER, OVER[1:]) if y <= q[0] or q is OVER[-1])
                f = min(1, max(-.4, (y - y0) / (y1 - y0)))
                rx, rz, cz = (m + (n - m) * f for m, n in zip(u, v))
                fold = 1 + .035 * t * (1 if k % 2 else -1)
                pts.append(((rx * fold + .006 - d) * math.sin(a), y, cz + (rz * fold + .006 - d) * math.cos(a)))
    ix = lambda w, l, k: w * 4 * (M + 1) + l * (M + 1) + k
    fs = [(ix(w, l, k), ix(w, l, k + 1), ix(w, l + 1, k + 1), ix(w, l + 1, k)) for w in (0, 1) for l in range(3) for k in range(M)]
    fs += [(ix(0, l, k), ix(0, l + 1, k), ix(1, l + 1, k), ix(1, l, k)) for l in range(3) for k in (0, M)] + [(ix(0, l, k), ix(0, l, k + 1), ix(1, l, k + 1), ix(1, l, k)) for l in (0, 3) for k in range(M)]
    b.part(pts, fs, ["vest_black"] * (3 * M) + ["crimson_dark"] * (3 * M) + ["white2"] * (6 + 2 * M), .020, 0, 50)
    b.tube([tuple(c * q for c, q in zip(pts[ix(0, 3, k)], (1.006, 1, 1.006))) for k in range(M + 1)], .009, "white2", 4, .010)
    # flared skirt in pleats, to the middle of the thigh, white line at the hem
    SKATER = [(.580, .184, .164, .004), (.68, .168, .147, .003), (.80, .150, .118, .001), (.88, .132, .101, 0), (.945, .116, .091, 0)]
    rings(b, SKATER, "vest_black", 28, .022, 20, .09)
    rings(b, [(.572, .1865, .1665, .004), (.584, .1855, .1655, .004)], "white2", 28, .012, 20, .09)
    for s, fz in ((-1, .020), (1, -.012)):
        x = s * .068
        rings(b, [(y, a, a, c + fz) for y, a, c in ((.085, .031, -.010), (.12, .032, -.010), (.20, .041, -.012), (.30, .052, -.010), (.38, .047, .002), (.45, .048, .008), (.56, .058, .004), (.66, .066, .002))], "tights", 12, .022, 70, 0, x)
        x = s * .071
        fo = [(-.046, .026, .056, .090), (.0, .030, .036, .068), (.050, .037, .006, .042), (.110, .036, 0, .034), (.156, .015, 0, .022)]      # court shoes with a strap
        b.part([(x + q * w, y, z + fz) for z, w, y0, y1 in fo for q, y in ((-1, y0), (1, y0), (.76, y1), (-.76, y1))], h.SHOE_FACES, "pump", .020, 0, 40)
        b.box(x - .009, x + .009, 0, .058, -.044 + fz, -.024 + fz, "pump", .012)
        b.tube([(x, .100, -.010 + fz), (x, .058, .046 + fz), (x, .032, .082 + fz)], [.031, .028, .018], "tights", 8, 0)
        rings(b, [(.108, .036, .036, -.010 + fz), (.120, .036, .036, -.010 + fz)], "pump", 10, .010, 60, 0, x)
        ball(b, x + s * .036, .114, -.004 + fz, .007, "gold", .005)
    n0 = len(b.v)                     # tail
    rings(b, [(.770, .030, .030, -.168), (.790, .046, .046, -.172), (.820, .055, .055, -.174), (.847, .046, .046, -.172), (.867, .028, .028, -.168)], "white2", 12, .018, 25, .08)
    lift(b, n0, .5)
    BARE = [.030, .040, .036, .031, .026, .023]
    for s in (-1, 1):                 # edge of the armholes
        b.tube([(s * .112, 1.272, -.002), (s * .134, 1.254, -.001)], [.040, .045], "blouse", 10, .016)
    left_arm(b, "skin", BARE, None)
    b.tube([(-.2135, .872, .038), (-.2170, .828, .051)], [.031, .036], "white2", 10, .016)
    ball(b, -.250, .846, .056, .010, "gold", .006)
    a = right_arm("GIRL_RABBIT_ARM", "skin", BARE, None)
    a.tube([(.1365, -.020, .122), (.1430, .026, .133)], [.031, .036], "white2", 10, .016)
    ball(a, .150, .006, .163, .010, "gold", .006)
    gild(b)
    q = seated("GIRL_RABBIT_SEAT", "vest_black", "skin", "vest_black")
    rings(q, [(.500, .062, .056, -.008), (.545, .056, .052, -.004)], "blouse", 6, .014, 60)
    c = model("GIRL_RABBIT_HAT")
    B = [(-1.32 + 2.64 * j / 8) for j in range(9)]
    c.tube([(math.sin(a) * .180, .268 + math.cos(a) * .192, .030) for a in B], .014, "ink", 4, .012)
    def ear(m, P, z, flip=1):
        """P: centre line (x, y, half width, z), from the band to the tip"""
        out, inn = [], []
        for w, L in ((1, out), (.52, inn)):
            left, right = [], []
            for k, (x, y, r, dz) in enumerate(P):
                (x0, y0, *_), (x1, y1, *_) = P[max(k - 1, 0)], P[min(k + 1, len(P) - 1)]
                d = math.hypot(x1 - x0, y1 - y0)
                nx, ny = -(y1 - y0) / d, (x1 - x0) / d
                left.append((x + nx * r * w, y + ny * r * w, z + dz)); right.append((x - nx * r * w, y - ny * r * w, z + dz))
            L += [left, right]
        for k in range(len(P) - 1):
            l, r = out
            slab(m, [l[k], l[k + 1], r[k + 1], r[k]], .026, "ink", .020)
            if 0 < k:
                l, r = inn
                m.panel([(x, y, zz + .009) for x, y, zz in (l[k], l[k + 1], r[k + 1], r[k])], "satin2", F)
    ear(c, [(-.070, .435, .022, 0), (-.095, .540, .046, 0), (-.125, .680, .058, -.006), (-.150, .800, .050, -.016), (-.166, .880, .018, -.026)], .040)
    ear(c, [(.070, .435, .022, 0), (.092, .530, .044, 0), (.118, .640, .052, .002), (.200, .705, .056, .014), (.300, .690, .046, .030), (.372, .650, .016, .044)], .040)
    lift(c, 0, .6); h.shrink(c)

    # --- capybara: wide one-piece pyjamas. The hood is the animal's head: a broad square muzzle over the forehead, eyes at the sides ----
    def soft(R, k=3):
        """the rows of numbers R with k steps between two of them, along a curve"""
        out = []
        for j in range(len(R) - 1):
            p, q, r, t = R[max(j - 1, 0)], R[j], R[j + 1], R[min(j + 2, len(R) - 1)]
            for i in range(k):
                u = i / k
                out.append(tuple(.5 * (2 * b_ + (c_ - a_) * u + (2 * a_ - 5 * b_ + 4 * c_ - d_) * u * u + (3 * b_ - a_ - 3 * c_ + d_) * u ** 3) for a_, b_, c_, d_ in zip(p, q, r, t)))
        return out + [R[-1]]

    def box_ring(z, rx, ry, cy, n, p):
        """a section across z: p 1 = ellipse, smaller = squarer"""
        f = lambda v: math.copysign(abs(v) ** p, v)
        return [(rx * f(math.sin(2 * math.pi * (k + .5) / n)), cy + ry * f(math.cos(2 * math.pi * (k + .5) / n)), z) for k in range(n)]

    def along(m, S, n, p, mat, ink, x=0.0):
        """closed shape from sections (z, rx, ry, cy)"""
        pts = [(x + a_, b_, c_) for q in S for a_, b_, c_ in box_ring(*q, n, p)]
        L = len(S)
        m.part(pts, [(l * n + k, l * n + (k + 1) % n, l * n + n + (k + 1) % n, l * n + n + k) for l in range(L - 1) for k in range(n)] + [tuple(range(n)), tuple(range(len(pts) - n, len(pts)))], mat, ink, 0, 88)

    def stroke(m, P, r=.0042, mat="capy_line"):
        """a fold or a seam: a thin line, pointed at both ends"""
        P = soft(P, 2)
        m.tube(P, [max(.0008, r * math.sin(math.pi * k / (len(P) - 1)) ** .6) for k in range(len(P))], mat, 3, 0)

    SUIT = soft([(.330, .100, .090, .004), (.370, .170, .140, .006), (.45, .214, .182, .008), (.58, .236, .208, .010), (.74, .236, .210, .010), (.90, .214, .184, .008), (1.04, .188, .154, .005), (1.15, .172, .134, .002), (1.235, .146, .108, -.002), (1.290, .104, .084, -.006), (1.325, .074, .068, -.006)], 2)
    def skin_of(a, y, d=0.0):
        """the point of the suit at the angle a (0 = front) and the height y, d outside it"""
        for (y0, *u), (y1, *v) in zip(SUIT, SUIT[1:]):
            if y <= y1:
                f = max(0, (y - y0) / (y1 - y0))
                rx, rz, cz = (g + (w - g) * f for g, w in zip(u, v))
                break
        return ((rx + d) * math.sin(a), y, cz + (rz + d) * math.cos(a))

    b = model("GIRL_CAPYBARA")
    rings(b, SUIT, "capy", 24, .024, 88)
    lift(b, 0, .72)
    # the belly follows the suit; its edge is a seam
    n0, BEL = len(b.v), []
    for k in range(13):
        t = (1 - math.cos(math.pi * k / 12)) / 2
        BEL.append((.430 + .770 * t, .74 * math.sin(math.pi * k / 12) ** .9 * (1 - .20 * t)))
    for (y0, a0), (y1, a1) in zip(BEL, BEL[1:]):
        for j in range(8):
            u, v = j / 4 - 1, (j + 1) / 4 - 1
            b.panel([skin_of(a0 * u, y0, .006), skin_of(a0 * v, y0, .006), skin_of(a1 * v, y1, .006), skin_of(a1 * u, y1, .006)], "capy_belly", F)
    for i in range(n0, len(b.v)):     # round, not in facets
        q = b.v[i]
        x, y, z = q[:3]
        d = math.sqrt(x * x * .8 + .0001 + z * z)
        b.v[i] = q[:3] + tuple(round(w * 127) for w in (x * .9 / d, 0, z / d)) + q[6:]
    lift(b, n0, .38)
    edge = [skin_of(w, y, .006) for y, w in BEL] + [skin_of(-w, y, .006) for y, w in reversed(BEL)]
    b.tube(edge + edge[:1], .0060, "capy_dark", 5, 0)
    b.tube([skin_of(0, y, .0075) for y in (1.19, 1.05, .90, .74, .58, .44)], .0036, "capy_snout", 4, 0)
    for y in (1.085, .915, .735):     # three round buttons
        x0, _, z0 = skin_of(0, y, .010)
        n0 = len(b.v)
        b.cyl("z", 0, y, z0 - .002, .029, .004, "capy_line", 14, 0)
        b.cyl("z", 0, y, z0 + .005, .024, .005, "capy_dark", 14, 0)
        lift(b, n0, .25)
        for s in (-1, 1):
            b.cyl("z", s * .0075, y, z0 + .0105, .0036, .001, "capy_line", 6, 0)
    for s in (-1, 1):                 # folds of the wide cloth: under the arms, at the hips, at the back
        stroke(b, [skin_of(s * 1.02, 1.120, .002), skin_of(s * .96, 1.050, .002), skin_of(s * 1.06, .975, .002)])
        stroke(b, [skin_of(s * .98, .560, .002), skin_of(s * 1.16, .500, .002), skin_of(s * 1.42, .470, .002)], .0050)
        stroke(b, [skin_of(s * 1.10, .660, .002), skin_of(s * 1.26, .610, .002), skin_of(s * 1.44, .590, .002)])
        stroke(b, [skin_of(s * 2.25, .530, .002), skin_of(s * 2.50, .490, .002), skin_of(s * 2.80, .480, .002)], .0050)
        stroke(b, [skin_of(s * 2.10, 1.080, .002), skin_of(s * 2.25, 1.010, .002), skin_of(s * 2.20, .930, .002)])
    stroke(b, [skin_of(math.pi, y, .002) for y in (1.24, 1.05, .90, .78)], .0060)                   # seam of the back
    for s, fz in ((-1, .014), (1, -.008)):
        x, n0 = s * .104, len(b.v)
        LEG = soft([(.108, .058, 0), (.126, .088, .002), (.165, .110, .004), (.230, .118, .005), (.320, .116, .006), (.420, .106, .006)], 2)
        rings(b, [(y, r, r * 1.06, c + fz) for y, r, c in LEG], "capy", 16, .022, 88, 0, x)
        rings(b, [(.072, .060, .064, fz), (.084, .066, .070, fz), (.108, .066, .070, fz), (.120, .060, .064, fz)], "capy_dark", 14, .014, 80, 0, x)   # tight cuff
        lift(b, n0, .72)
        for a0, y, w in ((-.5, .168, .36), (.55, .186, .30), (.1, .262, .34)):                      # cloth gathered over it
            at = lambda a, y: (x + .1205 * math.sin(a), y, .004 + fz + .1275 * math.cos(a))
            stroke(b, [at(a0 - w, y + .012), at(a0, y), at(a0 + w, y + .016)], .0040)
        x, n0 = s * .112, len(b.v)    # round slippers, two lines for the toes
        along(b, soft([(-.100 + fz, .030, .026, .034), (-.078 + fz, .058, .042, .044), (.000 + fz, .070, .050, .050), (.080 + fz, .084, .050, .050), (.140 + fz, .078, .044, .044), (.180 + fz, .050, .030, .032)], 2), 14, .86, "capy_dark", .020, x)
        lift(b, n0, .7)
        for t in (-1, 1):
            stroke(b, [(x + t * .026, .034, .186 + fz), (x + t * .030, .062, .175 + fz), (x + t * .030, .088, .142 + fz)], .0065, "capy_nose")
    n0 = len(b.v)
    b.ball(0, .640, -.222, .058, 1, "capy_dark", 2, .018)                                           # round tail
    rings(b, [(1.292, .088, .082, -.004), (1.312, .104, .096, -.004), (1.338, .100, .092, -.004), (1.352, .078, .074, -.004)], "capy", 18, .018, 88)   # the foot of the hood lies on the shoulders
    lift(b, n0, .7)

    def sleeve_of(m, P, r):
        n0 = len(m.v)
        Q = soft([p + (w,) for p, w in zip(P, r)], 3)
        m.tube([q[:3] for q in Q], [q[3] for q in Q], "capy", 14, .022)
        d = [(v - u) for u, v in zip(P[-2], P[-1])]
        k = math.sqrt(sum(v * v for v in d))
        at = lambda t: tuple(v + w / k * t for v, w in zip(P[-1], d))
        m.tube([at(-.012), at(-.002), at(.022), at(.030)], [.040, .045, .045, .039], "capy_dark", 12, .014)     # tight cuff
        lift(m, n0, .72)
    sleeve_of(b, [(-.085, 1.262, -.002), (-.146, 1.215, 0), (-.200, 1.120, -.002), (-.246, 1.010, .004), (-.272, .925, .022), (-.270, .872, .036), (-.266, .850, .044)], [.040, .074, .082, .084, .080, .060, .038])
    out = lambda P: [(x - .050, y, z) for x, y, z in P]      # her hand clears the wide hips
    n0 = len(b.v)
    h.hand(b, out(h.LEFT_HAND[0]), [out(P) for P in h.LEFT_HAND[1]], out(h.LEFT_HAND[2]))
    lift(b, n0, .75)
    for P in ([(-.302, .935, .088), (-.266, .918, .103), (-.230, .930, .095)], [(-.290, 1.050, .068), (-.248, 1.030, .088), (-.210, 1.046, .074)]):
        stroke(b, P)
    a = model("GIRL_CAPYBARA_ARM")
    sleeve_of(a, [(-.060, .004, -.002), (-.010, -.026, 0), (.040, -.092, .012), (.092, -.168, .040), (.136, -.110, .082), (.142, -.040, .112), (.141, -.008, .124)], [.042, .074, .080, .080, .080, .062, .038])
    h.hand(a, *h.RIGHT_HAND)
    stroke(a, [(.062, -.130, .102), (.092, -.112, .120), (.116, -.082, .134)])

    def hood(m, fine):
        """drawn at the size of the heads before they are made smaller, chin at 0"""
        n, k, n0 = (28, 2, len(m.v)) if fine else (14, 1, len(m.v))
        H = soft([(.126, .196, .236, .196), (.070, .226, .268, .206), (-.030, .240, .288, .212), (-.130, .224, .272, .206), (-.210, .168, .208, .196), (-.250, .080, .104, .190)], k)
        H = H[::-1] + [(.131, .170, .215, .198), (.030, .164, .208, .206)]                          # from the back to the rim, then inside as far as the hair
        L = len(H)
        pts = [p for q in H for p in box_ring(*q, n, .90)]
        m.part(pts, [(l * n + j, l * n + (j + 1) % n, l * n + n + (j + 1) % n, l * n + n + j) for l in range(L - 1) for j in range(n)] + [tuple(range(n)), tuple(range(len(pts) - n, len(pts)))],
               ["capy"] * (n * (L - 2)) + ["capy_in"] * n + ["capy", "capy_in"], .024, 0, 88)
        rim = box_ring(.130, .176, .221, .197, n, .90)
        m.tube(rim + rim[:1], .015, "capy_dark", 6 if fine else 4, .012)
        # the head of the animal: nearly as wide as the hood, flat on top, blunt in front
        S = soft([(-.190, .104, .050, .430), (-.120, .172, .096, .446), (-.020, .198, .116, .470), (.080, .180, .104, .482), (.160, .160, .092, .480), (.235, .154, .086, .474), (.272, .138, .074, .472), (.290, .098, .048, .472)], k)
        along(m, S, 20 if fine else 12, .66, lambda q, c: "capy_snout" if c.z > .215 else "capy", .024)
        for s in (-1, 1):
            m.ball(s * .078, .516, .276, .024, .80, "capy_nose", 2, 0)               # wide nostrils
            m.ball(s * .126, .5515, .150, .031, .95, "capy_eye", 2, 0)               # eyes high on the sides
            if fine:
                m.ball(s * .126 - .008, .568, .173, .0095, 1, "white2", 1, 0)
                stroke(m, [(s * .090, .578, .152), (s * .122, .592, .146), (s * .158, .570, .140)], .0085, "capy_line")      # sleepy lid
            m.ball(s * .160, .574, -.090, .056, 1.0, "capy_dark", 2 if fine else 1, .018)           # small ears, far back
            if fine:
                m.ball(s * .164, .579, -.054, .034, 1.0, "capy_ear", 1, 0)
        if fine:                      # mouth, seam of the hood
            stroke(m, [(0, .506, .290), (0, .484, .2955), (0, .462, .294)], .0090, "capy_nose")
            stroke(m, [(-.104, .480, .281), (-.060, .452, .287), (0, .464, .2945), (.060, .452, .287), (.104, .480, .281)], .0090, "capy_nose")
            stroke(m, [(0, .500, -.160), (0, .400, -.238), (0, .250, -.256), (0, .080, -.236)], .0060)
        m.ball(0, .648, -.030, .090, .80, "mikan", 3 if fine else 1, .020)                          # mandarin and its leaf
        m.tube([(0, .710, -.030), (.004, .744, -.032)], [.010, .009], "stalk", 5, .008)
        slab(m, [(.004, .728, -.022), (.030, .756, -.014), (.066, .766, -.012), (.104, .752, -.018), (.066, .732, -.018), (.030, .724, -.020)], .012, "leaf", .012)
        lift(m, n0, .66)

    c = model("GIRL_CAPYBARA_HEAD")
    h.bare_head(c)
    hair = h.Hair(-.50, .44)
    rings(c, [(.010, .110, .060, .010), (.090, .152, .084, .014), (.20, .166, .112, .004), (.31, .160, .168, -.006), (.37, .144, .158, -.004), (.415, .104, .118, -.004)], hair, 16, 0, 80)
    h.fringe(c)
    hood(c, True)
    h.shrink(c)
    q = seated("GIRL_CAPYBARA_SEAT", "capy", "capy", "capy")
    c = model("GIRL_CAPYBARA_SEAT_HEAD")
    rings(c, [h.HEAD[0], h.HEAD[2], h.HEAD[4], h.HEAD[6]], h.skin, 10, 0, 80)
    lift(c, 0, .35)
    n0 = len(c.v)
    rings(c, [(.22, .146, .116, -.010), (.33, .156, .164, -.006), (.415, .104, .118, -.004)], h.sh, 10, 0, 80)
    for P in ([(-.02, .41, .025), (.08, .34, .055), (.160, .21, .004)], [(-.035, .42, .025), (-.110, .32, .055), (-.158, .13, .004)], [(-.04, .40, .02), (-.02, .28, .03), (.014, .14, .003)]):
        h.lock(c, P, h.sh, .016, .026, 0)
    lift(c, n0, .6)
    hood(c, False)
    h.shrink(c)
