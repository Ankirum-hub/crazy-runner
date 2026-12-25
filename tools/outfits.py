"""The clothes Hinata can wear instead of her school uniform. Called at the end of driver.build(), which lends its helpers.

Each outfit makes three models: GIRL_<NAME> (standing, without head and right arm), GIRL_<NAME>_ARM (her raised right arm,
origin at the shoulder) and GIRL_<NAME>_SEAT (at the wheel, very light). Head, hair and eyelids are shared: see driver.py.
GIRL_<NAME>_HAT, if any, is worn on the head: same origin and size as the heads, for both of them."""
import math

COLOURS = dict(
    vest=((170, 168, 166), 0), vest_dark=((92, 92, 104), 0), blouse=((246, 246, 250), 0), scarf=((44, 164, 172), 0), scarf_dark=((26, 118, 130), 0),
    pump=((40, 36, 48), 1), strap=((52, 104, 190), 0), badge=((250, 250, 252), 0), badge_blue=((70, 130, 214), 0),
    violet=((104, 62, 176), 0), violet_dark=((62, 36, 112), 0), teal=((38, 190, 184), 0), white2=((242, 242, 248), 0), jeans=((92, 122, 172), 0),
    jeans_light=((132, 160, 204), 0), glove=((34, 32, 42), 0), sole=((236, 236, 240), 0), pink=((240, 84, 150), 0), steel=((190, 198, 214), 1),
    maid=((44, 42, 58), 0), apron=((250, 250, 252), 0), lace=((222, 222, 238), 0), wine=((150, 28, 50), 0),
    kimono=((255, 200, 206), 0), kimono_edge=((226, 116, 150), 0), petal=((236, 92, 134), 0), hakama=((122, 34, 66), 0), hakama_dark=((86, 20, 46), 0), cream=((250, 242, 222), 0), boot=((92, 52, 34), 1))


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
        m.tube([(-.2115, .862, .040), (-.217, .832, .050)], r[-1] + .003, cuff, 10, .014)
        h.hand(m, *h.LEFT_HAND, palm)
        lift(m, n0, .75)

    def right_arm(name, mat, r, cuff, palm="skin"):
        a = model(name)
        a.tube(RIGHT, r, mat, 10, .024)
        a.tube([(.1375, -.008, .123), (.143, .022, .132)], r[-1] + .003, cuff, 10, .014)
        h.hand(a, *h.RIGHT_HAND, palm)
        lift(a, 0, .75)
        return a

    def neck(m, n, dy=0):
        rings(m, [(1.27 + dy, .044, .042, -.004), (1.33 + dy, .040, .040, -.002), (1.40 + dy, .042, .042, .006)], "skin", n, 0)

    def seated(name, top, sleeve, lap):
        """the light body at the wheel; returns the model for a few more details"""
        q = model(name)
        rings(q, [(y - .80, a, b, c) for y, a, b, c in (BODY[k] for k in (0, 2, 4, 5, 7))], top, 8, .026, 60)
        neck(q, 5, -.80)
        for s in (-1, 1):
            q.tube([(s * .072, .085, -.02), (s * .085, .100, .40)], [.092, .070], lap, 5, .022)
            q.tube([(s * .125, .448, 0), (s * .185, .275, .13), (s * .140, .300, .34)], [.042, .042, .036], sleeve, 5, .022)
            q.box(*sorted((s * .112, s * .160)), .275, .335, .335, .390, "skin", .014)
        q.tube([(.150 * math.cos(k * math.pi / 4), .290 + .140 * math.sin(k * math.pi / 4), .375 - .06 * math.sin(k * math.pi / 4)) for k in range(9)], .012, "black", 3, 0)
        return q

    # --- office lady: vest and straight skirt, white blouse, scarf, black tights, low pumps ------------
    b = model("GIRL_OFFICE")
    SLEEVE = [.028, .046, .049, .043, .040, .043]
    rings(b, BODY[3:], "blouse", 18, .024, 60)
    VEST = [(.850, .163, .119, 0), (.93, .143, .106, 0), (1.03, .119, .091, .002), (1.12, .134, .104, .006), (1.19, .139, .105, .006), (1.235, .128, .094, .002)]
    rings(b, VEST, "vest", 18, .026, 60)
    neck(b, 10)
    V = [(1.238, .062), (1.20, .052), (1.16, .036), (1.12, .018), (1.085, .001)]   # the blouse in the opening of the vest, and its dark edge
    for (y0, w0), (y1, w1) in zip(V, V[1:]):
        for s in (-1, 1):
            b.panel(on(VEST, [(0, y0), (s * w0, y0), (s * w1, y1), (0, y1)], .007), "blouse", F)
            b.panel(on(VEST, [(s * w0, y0), (s * (w0 + .011), y0), (s * (w1 + .011), y1), (s * w1, y1)], .009), "vest_dark", F)
    for s in (-1, 1):                 # collar, scarf, pockets
        slab(b, [(s * .004, 1.292, .058), (s * .040, 1.268, .062), (s * .060, 1.318, .030), (s * .040, 1.334, .034)], .008, "blouse", .014)
        slab(b, on(VEST, [(s * .050, .950), (s * .112, .950), (s * .114, .934), (s * .050, .934)], .006), .006, "vest_dark", .008)
    n0 = len(b.v)
    for s in (-1, 1):
        slab(b, [(s * .006, 1.288, .078), (s * .040, 1.312, .072), (s * .064, 1.284, .070), (s * .044, 1.252, .080), (s * .006, 1.270, .082)], .016, "scarf", .014)
        slab(b, [(s * .003, 1.272, .080), (s * .020, 1.268, .080), (s * .044, 1.196, .108), (s * .012, 1.182, .112)], .008, "scarf_dark", .012)
    b.box(-.012, .012, 1.262, 1.296, .072, .094, "scarf", .012)
    lift(b, n0, .5)
    for y in (1.050, .995, .940):
        b.cyl("z", 0, y, front(VEST, 0, y) + .004, .010, .005, "vest_dark", 8, .008)
    slab(b, on(VEST, [(-.096, 1.172), (-.052, 1.172), (-.052, 1.142), (-.096, 1.142)], .010), .006, "badge", .008)   # name badge
    b.panel(on(VEST, [(-.096, 1.172), (-.052, 1.172), (-.052, 1.163), (-.096, 1.163)], .012), "badge_blue", F)
    b.panel(on(VEST, [(-.088, 1.155), (-.062, 1.155), (-.062, 1.151), (-.088, 1.151)], .012), "vest_dark", F)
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
    left_arm(b, "blouse", SLEEVE, "blouse")
    right_arm("GIRL_OFFICE_ARM", "blouse", SLEEVE, "blouse")
    seated("GIRL_OFFICE_SEAT", "vest", "blouse", "vest")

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

    # --- hakama: pale pink kimono with petals, plum hakama tied high, laced boots, as for a graduation ---------------
    b = model("GIRL_HAKAMA")
    KIMONO = [(.96, .124, .096, 0), (1.03, .121, .093, .002), (1.12, .133, .103, .006), (1.19, .139, .105, .006), (1.25, .138, .088, 0), (1.285, .102, .068, -.006), (1.31, .066, .052, -.010)]
    HAKAMA = [(.170, .222, .180, 0), (.40, .204, .164, 0), (.66, .176, .142, 0), (.88, .146, .112, 0), (1.03, .127, .099, .002)]
    rings(b, KIMONO, "kimono", 16, .024, 60)
    rings(b, HAKAMA, "hakama", 28, .026, 20, .09)
    rings(b, [(.985, .134, .106, .002), (1.045, .131, .104, .002)], "hakama_dark", 16, .016, 60)                      # belt, and its knot
    n0 = len(b.v)
    for s in (-1, 1):
        slab(b, [(s * .004, 1.030, .122), (s * .050, 1.046, .118), (s * .052, 1.000, .120), (s * .004, 1.008, .124)], .012, "hakama_dark", .014)
        slab(b, [(s * .002, 1.010, .118), (s * .018, 1.010, .118), (s * .034, .800, .146), (s * .010, .790, .150)], .008, "hakama_dark", .012)
    neck(b, 10)
    # crossed collars: white under, pink over; her left side lies on top
    for s, d, y in ((1, .013, 0), (-1, .018, 0)):
        L = [(-s * .046, 1.302), (-s * .036, 1.278), (-s * .022, 1.255), (-s * .006, 1.232), (s * .008, 1.205), (s * .020, 1.165), (s * .030, 1.11), (s * .038, 1.045)]
        for (x0, y0), (x1, y1) in zip(L, L[1:]):
            for mat, o, w in (("cream", .000, .012), ("kimono_edge", .012, .022)):
                b.panel(on(KIMONO, [(x0 - s * o, y0), (x0 - s * (o + w), y0), (x1 - s * (o + w), y1), (x1 - s * o, y1)], d), mat, F)
        if s == 1:
            b.panel(on(KIMONO, [(-.040, 1.300), (.040, 1.300), (.006, 1.238), (-.006, 1.238)], .010), "skin", F)
    b.tube([(-.058, 1.296, .046), (-.066, 1.318, -.010), (-.040, 1.332, -.062), (.040, 1.332, -.062), (.066, 1.318, -.010), (.058, 1.296, .046)], .014, "kimono_edge", 5, .012)

    def petals(m, P, to):
        """five-petal flowers lying on the cloth; P: centre, radius"""
        for (x, y, z), r in P:
            for j in range(5):
                a = 2 * math.pi * j / 5
                u, v = (0, 1) if abs(to[0]) > .5 else (1, 0)
                q = [(0, 0), (r * .62 * math.cos(a - .5), r * .62 * math.sin(a - .5)), (r * math.cos(a), r * math.sin(a)), (r * .62 * math.cos(a + .5), r * .62 * math.sin(a + .5))]
                m.panel([(x + c * u, y + e, z + c * v) for c, e in q], "petal", to)

    def wide_sleeve(m, P, n0):
        """hanging sleeve: P = outline (x, y, z) from the shoulder along the top, then back along the hem"""
        slab(m, P, .050, "kimono", .022)
    n0 = len(b.v)
    b.tube(LEFT[:4], [.030, .052, .052, .048], "kimono", 8, .022)
    pts = []
    for (x, y, z), w, a in (((-.176, 1.12, -.004), .048, .058), ((-.196, 1.00, 0), .046, .098), ((-.222, .860, .030), .044, .150)):
        pts += [(x - w * .62, y, z + .052), (x + w * .62, y, z + .052), (x + w * .62, y - a * .55, z - a), (x - w * .62, y - a * .55, z - a)]
    b.part(pts, [(k * 4 + q, k * 4 + (q + 1) % 4, k * 4 + 4 + (q + 1) % 4, k * 4 + 4 + q) for k in range(2) for q in range(4)] + [(0, 1, 2, 3), (8, 9, 10, 11)], "kimono", .024, 0, 50)
    b.tube([(-.2155, .870, .046), (-.217, .832, .050)], .030, "cream", 8, .012)
    h.hand(b, *h.LEFT_HAND)
    lift(b, n0, .75)
    petals(b, [((-.2475, .955, -.030), .026), ((-.2520, .850, -.060), .022), ((-.226, 1.075, .006), .018)], (-1, 0, 0))
    petals(b, [((.078, 1.150, front(KIMONO, .078, 1.150) + .012), .026), ((-.084, 1.105, front(KIMONO, .084, 1.105) + .010), .015)], F)
    petals(b, [((-.120, .330, front(HAKAMA, .120, .330) + .012), .042), ((-.075, .250, front(HAKAMA, .075, .250) + .012), .030), ((-.140, .235, front(HAKAMA, .140, .235) + .012), .018)], F)
    for s, fz in ((-1, .020), (1, -.012)):     # laced boots
        x = s * .070
        rings(b, [(.045, .034, .040, -.008 + fz), (.12, .037, .042, -.010 + fz), (.26, .046, .048, -.010 + fz)], "boot", 8, .020, 70, 0, x)
        f = [(-.050, .032, 0, .070), (.0, .036, 0, .078), (.055, .040, 0, .060), (.115, .039, 0, .044), (.152, .024, 0, .032)]
        b.part([(x + q * w, y, z + fz) for z, w, y0, y1 in f for q, y in ((-1, y0), (1, y0), (.72, y1), (-.72, y1))], h.SHOE_FACES, "boot", .020, 0, 40)
    a = model("GIRL_HAKAMA_ARM")
    a.tube(RIGHT, [.030, .052, .052, .046, .036, .034], "kimono", 8, .022)
    pts = []
    for (x, y, z), d in (((.030, -.095, .016), .06), ((.086, -.185, .046), .17), ((.142, -.020, .124), .20)):   # the sleeve hangs from the raised forearm
        pts += [(x - .010, y + .030, z + .034), (x + .040, y + .026, z + .020), (x + .036, y - d, z - .020), (x - .006, y - d, z + .006)]
    a.part(pts, [(k * 4 + q, k * 4 + (q + 1) % 4, k * 4 + 4 + (q + 1) % 4, k * 4 + 4 + q) for k in range(2) for q in range(4)] + [(0, 1, 2, 3), (8, 9, 10, 11)], "kimono", .024, 0, 50)
    a.tube([(.1385, -.002, .125), (.143, .022, .132)], .030, "cream", 8, .012)
    h.hand(a, *h.RIGHT_HAND)
    lift(a, 0, .75)
    c = model("GIRL_HAKAMA_HAT")      # big ribbon at the back of the head
    for s in (-1, 1):
        slab(c, [(s * .012, .335, -.215), (s * .120, .405, -.222), (s * .215, .385, -.185), (s * .220, .290, -.185), (s * .120, .265, -.225), (s * .012, .305, -.215)], .034, "hakama", .022)
        slab(c, [(s * .006, .315, -.222), (s * .050, .310, -.226), (s * .105, .110, -.236), (s * .060, .085, -.240)], .012, "hakama_dark", .018)
    c.box(-.026, .026, .285, .355, -.262, -.212, "hakama_dark", .018)
    lift(c, 0, .7); h.shrink(c)
    q = seated("GIRL_HAKAMA_SEAT", "kimono", "kimono", "hakama")
    rings(q, [(.045, .170, .128, 0), (.150, .142, .110, 0), (.225, .130, .102, .002)], "hakama", 8, .020, 60)
