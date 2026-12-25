"""The clothes Hinata can wear instead of her school uniform. Called at the end of driver.build(), which lends its helpers.

Each outfit makes three models: GIRL_<NAME> (standing, without head and right arm), GIRL_<NAME>_ARM (her raised right arm,
origin at the shoulder) and GIRL_<NAME>_SEAT (at the wheel, very light). Head, hair and eyelids are shared: see driver.py."""
import math

COLOURS = dict(
    vest=((170, 168, 166), 0), vest_dark=((92, 92, 104), 0), blouse=((246, 246, 250), 0), scarf=((44, 164, 172), 0), scarf_dark=((26, 118, 130), 0),
    pump=((40, 36, 48), 1), strap=((52, 104, 190), 0), badge=((250, 250, 252), 0), badge_blue=((70, 130, 214), 0))


def build(model, C, h):
    """h: the helpers and shapes of driver.build"""
    C.update(COLOURS)
    rings, slab, on, front, lift, BODY = h.rings, h.slab, h.on, h.front, h.lift, h.JACKET
    F = (0, 0, 1)

    # --- shared parts -----------------------------------------------------------------------------
    LEFT = [(-.105, 1.262, -.002), (-.142, 1.236, 0), (-.166, 1.16, -.004), (-.190, 1.05, -.008), (-.208, .90, .028), (-.213, .845, .046)]
    RIGHT = [(-.048, .004, -.002), (-.012, -.020, 0), (.020, -.080, .014), (.082, -.178, .045), (.126, -.055, .110), (.140, .010, .128)]

    def left_arm(m, mat, r, cuff):
        n0 = len(m.v)
        m.tube(LEFT, r, mat, 10, .024)
        m.tube([(-.2115, .862, .040), (-.217, .832, .050)], r[-1] + .003, cuff, 10, .014)
        h.hand(m, *h.LEFT_HAND)
        lift(m, n0, .75)

    def right_arm(name, mat, r, cuff):
        a = model(name)
        a.tube(RIGHT, r, mat, 10, .024)
        a.tube([(.1375, -.008, .123), (.143, .022, .132)], r[-1] + .003, cuff, 10, .014)
        h.hand(a, *h.RIGHT_HAND)
        lift(a, 0, .75)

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
