"""More pictures for the places of the south and of the Pacific coast (paint_places_south.py, paint_places_bay.py), painted
after theirs on the same pages: house fronts, rows of shops, trees, plants, and one thing found nowhere else in each place.
A picture with the name of an old one takes its place. Every shop and company is invented."""
import math, random
import paint_places_rich as rich
from paint import INK, mix, CELLS

W, NIGHT = (255, 255, 255), (34, 34, 66)
SUBTROPIC = ((14, 28, 46), (28, 82, 72), (58, 128, 84), (150, 190, 98))
ASHEN = ((30, 28, 44), (62, 76, 72), (100, 114, 92), (164, 170, 134))
PINE = ((16, 24, 46), (30, 66, 66), (58, 104, 84), (128, 164, 104))


def cell(*a, **k):
    return rich.cell(*a, **k)


def home(name, up, low, trim, kinds, seed, wood=False, size=(96, 62)):
    """front of a house, two floors. Its windows are where GLOW["HOME"] of place_models_rich.py lights them"""
    R = random.Random(seed)
    c = cell(name, 112, 72, up)
    if wood:
        rich.boards(c, 0, 0, 112, 36, up, 5, seed); c.rect(0, 36, 112, 72, low); rich.boards(c, 0, 58, 112, 72, mix(low, INK, .45), 5, seed + 1)
    else:
        c.rect(0, 36, 112, 72, low); rich.stones(c, 0, 63, 112, 72, (142, 136, 148), R, 6)
    c.grad(0, 0, 112, 7, mix(up, INK, .55), up, bands=3); c.rect(0, 34, 112, 37.5, trim); c.rect(0, 37.5, 112, 41, mix(low, INK, .35))
    rich.pane(c, 9, 10, 36, 27, kinds[0], R); rich.pane(c, 62, 8, 96, 31, kinds[1], R); rich.pane(c, 8, 45, 44, 63, kinds[2], R)
    c.rect(58, 43, 76, 71, INK); c.rect(59.4, 44.4, 74.6, 71, mix(trim, (190, 120, 90), .45)); c.rect(62, 48, 72, 62, (255, 220, 150)); c.rect(66.5, 48, 67.5, 62, trim); c.rect(62, 54.5, 72, 55.5, trim)
    c.rect(79, 47, 84, 53, INK); c.rect(80, 48, 83, 52, (255, 240, 190)); c.rect(90, 45, 104, 58, INK); c.rect(91.2, 46.2, 102.8, 56.8, NIGHT)
    c.rect(0, 0, 3, 72, trim); c.rect(109, 0, 112, 72, trim)
    rich.smaller(**{name: size})


def shops(names, seed, size=(208, 58)):
    """row of four shops, each with a flat above it: (name, wall, colour of the sign, shows its goods)"""
    R = random.Random(seed)
    c = cell("SHOPS", 256, 72)
    lit = (("warm", "dark"), ("tv", "blind"), ("dark", "warm"), ("cool", "warm"))
    for k, (name, wall, col, goods) in enumerate(names):
        rich.shopfront(c, k * 64, 64, 72, wall, col, name, R, goods, lit[k])
    rich.smaller(SHOPS=size)


def tree(name, tones, seed, size=(72, 84)):
    rich.broadleaf(name, tones, seed, 88, 104); rich.smaller(**{name: size})


def shrub(greens, seed, flowers, reeds=.4):
    rich.shrubs("SHRUB", seed, greens, flowers, reeds); rich.smaller(SHRUB=(112, 34))


def gable(wall, wood):
    rich.timber_gable("GABLE", wall, wood, True, 72, 36)


def pine(name="PINE", size=(80, 70)):
    """black pine bent by the wind of the sea"""
    R = random.Random(77)
    c = cell(name, 104, 90, PINE[1], 0)
    rich.limb(c, [(40, 90), (36, 66), (48, 46), (62, 26)], 8, 4); rich.limb(c, [(38, 64), (18, 50)], 4, 2.4); rich.limb(c, [(50, 46), (82, 44)], 4, 2.4)
    rich.crown(c, [(18, 46, 13), (32, 40, 12), (82, 40, 15), (68, 44, 11), (60, 20, 15), (76, 22, 12), (46, 24, 11)], PINE, R, 2.2, 18)
    rich.smaller(**{name: size})


# ---- Shikoku ---------------------------------------------------------------------------------------------------
def shikoku():
    R = random.Random(2101)
    c = cell("CEDAR", 80, 144, rich.FIR[1], 0); rich.needles(c, 40, 144, 142, 58, rich.FIR, R, 10); rich.smaller(CEDAR=(64, 116))
    tree("TREE", rich.OAK, 2102); pine()
    home("HOME", (136, 102, 90), (222, 208, 188), (72, 52, 60), ("blind", "warm", "warm"), 2103, True)
    gable((216, 204, 190), (84, 60, 66)); shrub(rich.OAK, 2104, ((250, 214, 110), (236, 110, 96), W))
    rich.hedge_wall("WALL", (146, 144, 156), rich.OAK, 2105, 112, 36)
    shops((("湯のまち", (206, 188, 170), (44, 70, 128), True), ("坊っちゃん団子", (170, 140, 126), (150, 54, 60), True), ("みかん屋", (222, 206, 182), (222, 126, 40), True), ("今治タオル", (160, 170, 186), (54, 116, 130), True)), 2106)
    c = cell("WHIRL", 96, 96, (30, 118, 128), 0)  # one of the whirlpools of the strait, turned by the game
    for r, col in ((47, (60, 156, 156)), (42, (28, 116, 128)), (30, (22, 96, 114)), (17, (16, 72, 96)), (8, (10, 46, 72))):
        c.ell(48, 48, r, r, col)
    for arm in range(5):
        for k in range(46):
            t = k / 45
            a, r = arm * 1.2566 + t * 4.4, 6 + 40 * t
            c.ell(48 + r * math.cos(a), 48 + r * math.sin(a), 1.2 + 2.5 * t, .9 + 1.7 * t, mix((130, 212, 208), W, t), .95, a + 1.6)
    for k in range(80):
        a, r = R.random() * 6.283, R.uniform(37, 46)
        c.ell(48 + r * math.cos(a), 48 + r * math.sin(a), R.uniform(1, 3), 1.2, (226, 250, 246), .9, a + 1.6)


# ---- Fukuoka -----------------------------------------------------------------------------------------------------
def fukuoka():
    R = random.Random(2201)
    home("HOME", (96, 74, 82), (120, 88, 84), (54, 42, 56), ("blind", "warm", "warm"), 2202, True); gable((226, 216, 200), (70, 52, 62))
    shops((("ラーメン横丁", (150, 120, 140), (206, 44, 48), False), ("博多人形", (206, 192, 186), (40, 92, 150), True), ("明太子 福太", (180, 160, 164), (226, 74, 70), True), ("カラオケ 777", (110, 104, 150), (150, 60, 170), False)), 2203)
    shrub(rich.OAK, 2204, ((255, 150, 190), W))
    c = cell("WILLOW", 88, 104, rich.OAK[1], 0)  # willow of the quay
    rich.limb(c, [(44, 104), (42, 70), (48, 34)], 8, 4); rich.limb(c, [(43, 66), (22, 34)], 4, 2.4); rich.limb(c, [(45, 56), (68, 32)], 4, 2.4)
    rich.crown(c, [(22, 26, 15), (66, 26, 15), (44, 17, 17), (34, 32, 12), (56, 34, 12)], rich.OAK, R, 2.2, 14)
    for grow, sh in ((1.5, 0), (0, 1)):
        q = random.Random(5)
        for k in range(34):
            x, l = 6 + k * 2.3, q.uniform(36, 60)
            y = 22 + abs(x - 44) * .18
            c.line(x, y, x + q.uniform(-3, 3), y + l, 2.4 + grow * 1.5, q.choice(rich.OAK[1:]) if sh else INK, 1, .8 + grow)
    rich.smaller(WILLOW=(72, 84))
    c = cell("MALL", 128, 72, (206, 96, 78))  # shopping town built round its canal: terraces, plants, shop windows
    for r in range(4):
        y = r * 18
        c.rect(0, y, 128, y + 18, ((214, 106, 82), (232, 168, 104), (196, 84, 80), (238, 190, 130))[r]); c.rect(0, y + 5, 128, y + 15, INK)
        for k in range(10):
            col = R.choice(((255, 222, 150), (255, 206, 120), (196, 236, 244), (255, 190, 200)))
            c.rect(1 + k * 12.8, y + 6, 12.6 + k * 12.8, y + 14.4, col); c.rect(1 + k * 12.8, y + 11, 12.6 + k * 12.8, y + 14.4, mix(col, (170, 80, 90), .4))
        c.rect(0, y + 15, 128, y + 18, (246, 226, 200))
        for k in range(26):
            c.ell(R.random() * 128, y + 15.4, 2.8, 1.8, R.choice(rich.OAK[1:]))
    c = cell("BOAT", 128, 44, W, 0)  # roofed pleasure boat, lanterns along the eaves
    c.poly([(1, 27), (127, 25), (117, 42), (12, 42)], INK); c.poly([(4, 28.6), (124, 26.8), (115.6, 40.6), (13, 40.6)], (118, 74, 70)); c.poly([(4, 28.6), (124, 26.8), (123, 30), (5.6, 31.6)], (206, 150, 100))
    c.rect(18, 10, 108, 29, INK); c.rect(19.4, 11.4, 106.6, 28, (255, 220, 144))
    for k in range(9):
        c.rect(19.4 + k * 10.9, 11.4, 20.8 + k * 10.9, 28, (110, 70, 72))
        if k in (1, 2, 4, 6, 7): c.ell(25.6 + k * 10.9, 21, 2.7, 3, (110, 60, 70)); c.rect(22.4 + k * 10.9, 23.6, 28.8 + k * 10.9, 28, (110, 60, 70))
    c.poly([(12, 11), (20, 2), (106, 2), (114, 11)], INK); c.poly([(15, 9.8), (21, 3.4), (105, 3.4), (111, 9.8)], (70, 78, 118))
    for k in range(11):
        c.ell(18 + k * 9, 14, 3.4, 4, INK); c.ell(18 + k * 9, 14, 2.5, 3.1, (240, 66, 50)); c.ell(17.4 + k * 9, 13.4, 1.1, 1.8, (255, 190, 120))
    c = cell("RUNNERS", 112, 48, W, 0)  # the men who carry the float, in happi coats
    for row, y in ((0, 6), (1, 11)):
        for k in range(8):
            x = 9 + k * 13.4 + row * 3 - 2; lean = 3
            c.line(x, y + 22, x - 6 + 5 * (k & 1), y + 36, 5.4, INK); c.line(x, y + 22, x + 6 - 4 * (k & 1), y + 35, 5.4, INK); c.line(x, y + 22, x - 6 + 5 * (k & 1), y + 35, 3, (244, 208, 178)); c.line(x, y + 22, x + 6 - 4 * (k & 1), y + 34, 3, (226, 184, 160))
            c.poly([(x - 6, y + 9), (x + 6, y + 9), (x + 5, y + 25), (x - 6, y + 25)], INK); c.poly([(x - 4.8, y + 10), (x + 4.8, y + 10), (x + 4, y + 24), (x - 4.8, y + 24)], ((236, 236, 244), (50, 84, 160))[(k + row) & 1]); c.rect(x - 5, y + 18, x + 4.6, y + 20, (206, 50, 54))
            c.ell(x + lean, y + 5, 4.6, 5, INK); c.ell(x + lean, y + 5, 3.5, 3.9, (246, 212, 182)); c.rect(x + lean - 4, y + 1.4, x + lean + 4, y + 4, (250, 250, 252))


# ---- Nagasaki ----------------------------------------------------------------------------------------------------
def nagasaki():
    R = random.Random(2301)
    home("HOME", (206, 194, 186), (170, 152, 152), (86, 68, 82), ("warm", "blind", "warm"), 2302, size=(88, 56)); gable((206, 194, 186), (96, 76, 86))
    shops((("江山飯店", (206, 170, 150), (200, 40, 46), False), ("ちゃんぽん", (190, 150, 140), (30, 116, 92), False), ("カステラ 金月", (226, 206, 170), (206, 146, 40), True), ("角煮まん", (180, 130, 130), (176, 40, 60), True)), 2303, (192, 54))
    tree("TREE", rich.OAK, 2304, (64, 76)); shrub(rich.OAK, 2305, ((130, 150, 240), (170, 130, 230), (236, 150, 210)), .2)  # hydrangeas
    c = cell("CRANE", 120, 100, W, 0)  # the giant hammerhead crane of the shipyard
    def bar(x0, y0, x1, y1, w=2.6, col=(120, 176, 178)):
        c.line(x0, y0, x1, y1, w + 2, INK); c.line(x0, y0, x1, y1, w, col)
    for a, b in ((44, 52), (76, 68)):
        bar(a, 100, b, 32, 3.4)
    for k in range(4):
        y = 98 - k * 17
        l, r = 44 + k * 2, 76 - k * 2
        bar(l, y, r - 2, y - 17, 1.6); bar(r, y, l + 2, y - 17, 1.6); bar(l + 2, y - 17, r - 2, y - 17, 2)
    bar(3, 30, 117, 30, 3); bar(3, 30, 26, 16, 2); bar(26, 16, 92, 16, 2.4); bar(92, 16, 117, 30, 2)
    for k in range(9):
        bar(8 + k * 12, 30, 14 + k * 12, 17, 1.3); bar(14 + k * 12, 17, 20 + k * 12, 30, 1.3)
    c.rect(4, 29, 24, 42, INK); c.rect(5.4, 30.4, 22.6, 40.6, (96, 104, 134)); c.rect(52, 5, 70, 17, INK); c.rect(53.4, 6.4, 68.6, 16, (206, 214, 222)); c.rect(55, 8, 67, 12, (255, 220, 140)); bar(104, 30, 104, 58, .8, (190, 200, 214)); c.ell(104, 60, 2.6, 3, INK)
    for x in (4, 60, 116): c.ell(x, 14 if x != 60 else 3, 2.4, 2.4, (255, 80, 70))
    rich.smaller(CRANE=(92, 78))
    c = cell("FLOAT", 24, 32, W, 0)  # paper lantern set on the water
    c.rect(4, 3, 20, 26, INK); c.rect(5.4, 4.4, 18.6, 24.6, (255, 190, 96)); c.ell(12, 16, 5.6, 7.6, (255, 240, 180)); c.rect(5.4, 4.4, 6.8, 24.6, (190, 90, 60)); c.rect(17.2, 4.4, 18.6, 24.6, (190, 90, 60)); c.rect(11.4, 4.4, 12.6, 24.6, (230, 140, 80)); c.rect(1, 25, 23, 30, INK); c.rect(2, 26, 22, 29, (134, 92, 82))


# ---- Kagoshima ---------------------------------------------------------------------------------------------------
def kagoshima():
    R = random.Random(2401)
    home("HOME", (190, 178, 170), (130, 108, 104), (72, 58, 68), ("blind", "warm", "warm"), 2402, size=(88, 56)); gable((206, 196, 186), (82, 64, 70))
    shops((("黒豚とんかつ", (186, 170, 160), (40, 36, 54), False), ("しろくま氷", (206, 214, 226), (50, 130, 190), False), ("さつま揚げ", (214, 194, 170), (196, 70, 50), True), ("大島紬", (150, 130, 146), (92, 50, 110), True)), 2403, (192, 54))
    tree("TREE", ASHEN, 2404, (64, 76)); shrub(ASHEN, 2405, ((232, 90, 84), (250, 214, 110)), .6)
    c = cell("WALL", 128, 48, ASHEN[1])  # stone wall of the warriors' quarter, tea hedge clipped in waves
    for x in range(0, 129):
        top = 7 + 5 * math.sin(x * 2 * math.pi / 64)
        c.rect(x, 0, x + 1, top, mix(SUBTROPIC[1], INK, .35)); c.rect(x, top - 1, x + 1, top + 2, SUBTROPIC[3])
    for k in range(260):
        x = R.random() * 128; top = 7 + 5 * math.sin(x * 2 * math.pi / 64); y = R.uniform(top + 3, 25)
        c.ell(x, y, 2.3, 1.4, R.choice(SUBTROPIC[1:3] if y > top + 7 else SUBTROPIC[2:]), 1, R.random() * 3)
    c.rect(0, 25, 128, 27, INK); rich.stones(c, 0, 26, 128, 48, (128, 122, 130), R, 7); rich.smaller(WALL=(112, 42))
    c = cell("SAND", 112, 44, (92, 84, 98))  # bathers buried in hot sand under a row of parasols
    c.grad(0, 0, 112, 44, (150, 112, 100), (76, 68, 86), bands=4); c.rect(0, 0, 112, 5, (110, 70, 70))
    for k in range(6):
        x = 10 + k * 18.6
        c.ell(x, 35, 8.6, 5, INK); c.ell(x, 34.6, 7.6, 4.2, (112, 100, 110)); c.ell(x, 25.4, 4.6, 4.8, INK); c.ell(x, 25.6, 3.6, 3.8, (246, 208, 178)); c.ell(x, 22.8, 4.2, 2.6, W); c.rect(x - 2, 25.4, x - .7, 26, INK); c.rect(x + .7, 25.4, x + 2, 26, INK)
        c.line(x + 8, 40, x + 8, 9, 1.4, INK); c.poly([(x, 14), (x + 8, 5), (x + 16, 14)], INK); c.poly([(x + 1.6, 13), (x + 8, 6.2), (x + 14.4, 13)], ((226, 76, 66), (246, 196, 84))[k & 1]); c.poly([(x + 6, 13), (x + 8, 6.2), (x + 10, 13)], W)


# ---- Okinawa -----------------------------------------------------------------------------------------------------
def okinawa():
    R = random.Random(2501)
    shops((("泡盛 龍宮", (226, 206, 190), (196, 60, 50), True), ("A&K STEAK", (190, 210, 214), (30, 60, 130), False), ("三線の店", (240, 220, 180), (30, 140, 140), True), ("BLUE ICE", (246, 200, 200), (60, 150, 220), False)), 2502)
    c = cell("CUBE", 112, 72, (214, 208, 206))  # concrete house of the island, screen of pierced blocks
    c.grad(0, 0, 112, 72, (190, 186, 196), (224, 216, 208), bands=4); c.rect(0, 34, 112, 38, (170, 166, 180))
    rich.pane(c, 9, 10, 36, 27, "warm", R); rich.pane(c, 62, 8, 96, 31, "cool", R); rich.pane(c, 8, 45, 44, 63, "warm", R)
    c.rect(56, 42, 106, 72, INK)
    for r in range(4):
        for k in range(7):
            x, y = 57 + k * 7, 43 + r * 7.2
            c.rect(x, y, x + 6.2, y + 6.4, (240, 232, 222)); c.ell(x + 3.1, y + 3.2, 2, 2.1, (255, 206, 130) if (k + r) % 3 else NIGHT)
    for k in range(9): c.ell(R.uniform(0, 112), R.uniform(0, 34), R.uniform(2, 5), 5, (176, 170, 182), .4)
    rich.smaller(CUBE=(92, 60))
    c = cell("GUSUKU", 128, 56, (206, 198, 186)); rich.stones(c, 0, 0, 128, 56, (206, 198, 188), R, 8)  # limestone rampart
    for k in range(30): c.ell(R.random() * 128, R.choice((R.uniform(0, 8), R.uniform(46, 56))), R.uniform(2, 6), 2, R.choice(SUBTROPIC[1:3]), .85)
    c.rect(0, 0, 128, 3, (238, 230, 216))
    c = cell("BANYAN", 120, 96, SUBTROPIC[1], 0)  # old banyan and its hanging roots
    for x, l in ((60, 9), (48, 6), (72, 6), (36, 3.4), (86, 3.4), (28, 2), (96, 2)):
        rich.limb(c, [(x + (x - 60) * .06, 96), (x, 66), (60 + (x - 60) * .7, 44)], l, l * .8, (124, 98, 96))
    rich.crown(c, [(20, 42, 17), (100, 42, 17), (40, 34, 20), (80, 34, 20), (60, 24, 22), (30, 22, 14), (90, 22, 14)], SUBTROPIC, R, 2.6, 24)
    for k in range(18):
        x = 10 + k * 5.9; c.line(x, 48, x + R.uniform(-1, 1), R.uniform(56, 82), 1.5, (96, 74, 82), 1, .6)
    rich.smaller(BANYAN=(96, 76)); shrub(SUBTROPIC, 2503, ((240, 60, 80), (255, 120, 150), (255, 214, 90)), .2)  # hibiscus


# ---- Yokohama ----------------------------------------------------------------------------------------------------
def yokohama():
    rich.smaller(SHIP=(144, 100), PAVE=(104, 104), WHEEL=(160, 176), BLOCK=(72, 128))
    shops((("萬珍閣", (206, 160, 140), (196, 36, 44), False), ("北京ダック", (180, 130, 130), (30, 112, 90), True), ("占い 龍", (150, 120, 150), (120, 40, 110), False), ("甘栗 東光", (226, 196, 150), (210, 140, 40), True)), 2602, (176, 50))
    home("HOME", (232, 228, 216), (226, 220, 206), (70, 112, 104), ("warm", "warm", "warm"), 2603, size=(80, 52)); gable((232, 228, 216), (70, 112, 104))
    shrub(rich.OAK, 2604, ((240, 90, 110), (255, 214, 224), (250, 206, 96)), .2)  # roses
    gold = ((58, 34, 44), (158, 102, 52), (218, 158, 62), (252, 216, 112))
    rich.broadleaf("GINKGO", gold, 2605, 88, 116); rich.smaller(GINKGO=(76, 100))
    c = cell("CABIN", 32, 32, W, 0)  # cable car over the harbour
    c.rect(15, 0, 17, 6, INK); c.poly([(4, 5), (28, 5), (31, 12), (30, 28), (25, 31), (7, 31), (2, 28), (1, 12)], INK); c.poly([(5, 6.6), (27, 6.6), (29.4, 12), (28.4, 27), (24.4, 29.4), (7.6, 29.4), (3.6, 27), (2.6, 12)], (60, 150, 200)); c.rect(4, 11, 28, 21, (255, 236, 176)); c.rect(15.2, 11, 16.8, 21, INK)
    for x in (10, 22): c.ell(x, 17, 2.4, 2.6, (110, 70, 90)); c.rect(x - 3, 19, x + 3, 21, (110, 70, 90))


# ---- the Wangan --------------------------------------------------------------------------------------------------
def wangan():
    R = random.Random(2701)
    c = cell("DEPOT", 128, 48, (150, 156, 180))  # warehouse of a haulier, its docks lit
    for k in range(32): c.rect(k * 4, 0, k * 4 + 1.2, 26, (128, 134, 162))
    c.rect(0, 0, 128, 3, (80, 84, 116)); c.rect(14, 5, 114, 21, INK); c.rect(15.4, 6.4, 112.6, 19.6, (250, 190, 50)); c.text("KAMOME 物流", 64, 13.2, 11, INK, fit=88, bold=.02); c.rect(0, 25, 128, 28, (250, 190, 50))
    for k in range(5):
        x = 4 + k * 25; c.rect(x, 30, x + 20, 48, INK)
        if k in (1, 4): c.rect(x + 1.4, 31.4, x + 18.6, 48, (120, 126, 150)); [c.rect(x + 1.4, 33 + q * 3, x + 18.6, 33.8 + q * 3, (92, 98, 126)) for q in range(5)]
        else: c.rect(x + 1.4, 31.4, x + 18.6, 48, (255, 224, 156)); c.rect(x + 4, 38, x + 11, 48, (190, 134, 94)); c.rect(x + 11.6, 41, x + 16, 48, (166, 112, 84))
    rich.smaller(DEPOT=(112, 42))
    c = cell("HANGAR", 128, 56, (176, 182, 206))  # hangar open on the tail of an airliner
    for k in range(26): c.rect(k * 5, 0, k * 5 + 1, 56, (152, 158, 188))
    c.rect(0, 0, 128, 13, (40, 66, 130)); c.text("TSUBAME AIR", 64, 6.8, 9.4, W, fit=92, bold=.02); c.rect(10, 16, 118, 56, INK); c.rect(12, 18, 116, 56, (255, 232, 176)); c.rect(12, 18, 116, 24, W)
    c.ell(64, 46, 15, 14, INK); c.ell(64, 46, 13.4, 12.4, (240, 242, 250)); c.poly([(60, 38), (62, 19), (66, 19), (68, 38)], INK); c.rect(62.4, 20, 65.6, 36, (226, 74, 70)); c.poly([(16, 50), (52, 42), (52, 47), (16, 53)], (150, 156, 186)); c.poly([(112, 50), (76, 42), (76, 47), (112, 53)], (150, 156, 186))
    for x in (34, 94): c.ell(x, 51, 5, 5, INK); c.ell(x, 51, 3.4, 3.4, (110, 116, 150))
    rich.smaller(HANGAR=(104, 46))
    c = cell("PIPES", 96, 64, (60, 56, 84))  # side of a refinery: pipes, ladders, lamps
    c.grad(0, 0, 96, 64, (52, 50, 82), (86, 70, 90), bands=5)
    for k in range(9):
        y, h = 3 + k * 7, R.choice((2, 3, 4)); col = R.choice(((170, 176, 198), (206, 130, 90), (126, 134, 166), (190, 180, 170))); c.rect(0, y - 1, 96, y + h + 1, INK); c.rect(0, y, 96, y + h, col); c.rect(0, y, 96, y + 1, mix(col, W, .5))
    for x in (6, 38, 70): c.rect(x - 1, 0, x + 6, 64, INK); c.rect(x, 0, x + 5, 64, (108, 112, 146)); c.rect(x, 0, x + 1.4, 64, (176, 182, 210))
    for k in range(14): x, y = R.uniform(4, 92), R.uniform(4, 60); c.ell(x, y, 3, 3, (255, 170, 90), .5); c.ell(x, y, 1.5, 1.5, (255, 244, 200))
    rich.smaller(PIPES=(80, 54))
    c = cell("CASTLE", 64, 72, (236, 190, 214))  # hotel dressed up as a castle beside the interchange
    rich.stones(c, 0, 0, 64, 72, (226, 184, 210), R, 8)
    for r in range(3):
        for k in range(4): x, y = 5 + k * 15, 6 + r * 13; c.rect(x, y + 3, x + 8, y + 10, INK); c.ell(x + 4, y + 4, 4, 4, INK); c.rect(x + 1, y + 4, x + 7, y + 9.4, ((255, 170, 200), (255, 220, 150), (170, 200, 255))[(k + r) % 3])
    c.rect(3, 46, 61, 60, INK); c.rect(4.2, 47.2, 59.8, 58.8, (190, 40, 120)); c.text("HOTEL 城", 32, 53.2, 9.4, (255, 246, 214), fit=50, bold=.02); c.rect(24, 61, 40, 72, (255, 226, 160)); rich.smaller(CASTLE=(56, 62))


# ---- Hamamatsu ---------------------------------------------------------------------------------------------------
def hamamatsu():
    home("HOME", (214, 200, 180), (184, 164, 148), (88, 66, 72), ("warm", "blind", "warm"), 2802, size=(80, 52)); gable((214, 200, 180), (98, 76, 82))
    shops((("楽器の音屋", (190, 180, 196), (40, 60, 130), True), ("餃子 浜太", (216, 196, 170), (214, 80, 50), False), ("うなぎパイ", (228, 210, 176), (190, 130, 40), True), ("BAR BLUES", (120, 110, 150), (60, 40, 100), False)), 2803, (176, 50))
    pine(size=(72, 62)); shrub(rich.OAK, 2805, ((250, 170, 70), W), .7)


PAINT = dict(SHIKOKU=shikoku, FUKUOKA=fukuoka, NAGASAKI=nagasaki, KAGOSHIMA=kagoshima, OKINAWA=okinawa, YOKOHAMA=yokohama, WANGAN=wangan, HAMAMATSU=hamamatsu)


def add(name, old):
    """paint function of a place: its own pictures, then these"""
    def paint_it():
        old(); PAINT[name]()
    return paint_it
