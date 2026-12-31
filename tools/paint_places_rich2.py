"""Richer pictures for Fuji, Hokkaido, Osaka, the inland sea, Ito and Kyoto: see paint_places_rich.py, whose tools this
uses. Every shop and company is invented."""
import random


def setup(g, r):
    globals().update({k: g[k] for k in ("cell", "windows", "kawara", "mix", "INK", "W", "WARM", "COOL")})
    globals().update({k: getattr(r, k) for k in ("needles", "crown", "limb", "broadleaf", "shrubs", "stones", "hedge_wall", "timber_gable", "boards", "pane", "shopfront", "smaller", "FIR", "OAK", "AUTUMN")})


def pine(name, tones, seed, bark=(150, 88, 76), w=112, h=112, lean=1):
    """Japanese pine: a bent trunk, flat clouds of needles"""
    R = random.Random(seed)
    c = cell(name, w, h, tones[1], 0)
    X = lambda q: w * (.5 + lean * (q - .5))
    limb(c, [(X(.44), h), (X(.38), h * .74), (X(.52), h * .52), (X(.48), h * .28)], 7, 4, bark)
    limb(c, [(X(.40), h * .72), (X(.24), h * .60)], 4, 2.4, bark); limb(c, [(X(.50), h * .55), (X(.72), h * .46)], 4, 2.4, bark)
    ink, dark, mid, lit = tones
    clouds = [(.22, .57, .17), (.76, .43, .18), (.48, .20, .20), (.28, .36, .14), (.66, .63, .12), (.66, .27, .13)]
    for x, y, r in clouds:  # flat heaps
        crown(c, [(X(x) + dx * w * r * .62, h * y + abs(dx) * 2.5, w * r * q) for dx, q in ((-1, .52), (0, .62), (1, .5))], tones, R, 2.0, 12)


def house(name, up, low, trim, kinds, R, w=112, h=72, style="plaster", door=(130, 86, 74)):
    c = cell(name, w, h, up)
    if style == "boards":
        boards(c, 0, 0, w, h, up, 5, 5)
        boards(c, 0, h / 2, w, h, low, 5, 7)
    elif style == "siding":
        boards(c, 0, 0, w, h, up, 4, 2, False); boards(c, 0, h / 2, w, h, low, 4, 3, False)
    else:
        boards(c, 0, h / 2, w, h, low, 5, 7)
    c.grad(0, 0, w, 7, mix(up, INK, .55), up, bands=3); c.rect(0, h * .47, w, h * .52, trim); c.rect(0, h * .52, w, h * .57, mix(low, INK, .4))
    pane(c, 9, 10, 36, 26, kinds[0], R); pane(c, 62, 8, 96, 30, kinds[1], R); pane(c, 8, 45, 44, 63, kinds[2], R)
    c.rect(58, 43, 76, 71, INK); c.rect(59.4, 44.4, 74.6, 71, door); c.rect(62, 48, 66, 66, (255, 220, 150)); c.rect(79, 47, 84, 53, INK); c.rect(80, 48, 83, 52, (255, 240, 190))
    pane(c, 90, 45, 104, 57, "dark", R)
    return c


def snow_foot(c, h=5):
    for k in range(int(c.w / 7) + 2):
        c.ell(k * 7, c.h, 6, h + k * 5 % 4, (206, 220, 246)); c.ell(k * 7, c.h + 1.2, 6, h + k * 5 % 4, (240, 246, 255))


def fuji(old):
    old()
    R = random.Random(141)
    pine("PINE", ((16, 24, 46), (28, 56, 62), (52, 96, 84), (124, 160, 108)), 6)
    broadleaf("MAPLE", AUTUMN, 21, 96, 110)
    shrubs("SHRUB", 7, OAK, ((250, 150, 190), (250, 236, 246), (226, 90, 140)), .5)
    timber_gable("GABLE", (214, 200, 184), (92, 62, 64)); hedge_wall("WALL", (116, 110, 124), OAK, 14)
    c = cell("RYOKAN", 144, 88, (206, 186, 168))  # inn by the lake, every room lit
    for r in range(3):
        y = r * 29.3
        c.rect(0, y, 144, y + 5, (92, 60, 62)); c.grad(0, y + 5, 144, y + 10, (150, 132, 130), (206, 186, 168), bands=2)
        for k in range(5):
            pane(c, 5 + k * 28.6, y + 8, 25 + k * 28.6, y + 22, R.choice(("warm", "blind", "warm", "dark")), R)
        c.rect(0, y + 20, 144, y + 21.6, (120, 78, 72)); c.rect(0, y + 27.6, 144, y + 29.3, (120, 78, 72))
        for k in range(36):
            c.rect(k * 4, y + 21, k * 4 + 1.2, y + 28, (120, 78, 72))
    house("HOUSE", (222, 210, 194), (108, 78, 74), (76, 54, 60), ("warm", "dark", "warm"), R)
    house("PENSION", (240, 236, 230), (96, 120, 168), (70, 88, 140), ("warm", "warm", "blind"), R, door=(196, 70, 60))
    c = cell("HOTO", 128, 52, (122, 86, 76))  # noodle inn on the road to the mountain
    boards(c, 0, 0, 128, 52, (112, 78, 72), 5, 6); c.rect(16, 2, 112, 19, INK); c.rect(17.4, 3.4, 110.6, 17.6, (240, 226, 196)); c.text("名物 ほうとう", 64, 10.5, 12, (120, 34, 40), fit=84, bold=.016)
    for k in range(4):
        x = 6 + k * 30
        c.rect(x, 23, x + 25, 50, INK); c.rect(x + 1.2, 24.2, x + 23.8, 50, (255, 216, 138)); c.rect(x + 1.2, 24.2, x + 23.8, 30, (255, 240, 196))
        for q in range(1, 5):
            c.rect(x + q * 5, 24, x + q * 5 + .9, 50, (140, 92, 76))
        c.rect(x, 37, x + 25, 38, (140, 92, 76))
    c = cell("TENT", 64, 48, (255, 190, 90)); c.grad(0, 0, 64, 48, (250, 150, 70), (255, 226, 140), bands=5)
    c.poly([(32, 8), (18, 48), (46, 48)], (120, 60, 60)); c.poly([(32, 13), (21, 48), (43, 48)], (255, 246, 200)); c.ell(32, 38, 6, 8, (150, 84, 74)); c.ell(32, 28, 3.6, 4, (150, 84, 74))
    c = cell("SWAN", 64, 64, (246, 246, 252), 0)  # pedal boat
    c.poly([(4, 40), (60, 40), (54, 60), (12, 60)], INK); c.poly([(6, 42), (58, 42), (52.6, 58), (13.6, 58)], (240, 242, 250)); c.poly([(9, 50), (55.4, 50), (52.6, 58), (13.6, 58)], (184, 192, 222))
    for dx, k in ((2, INK), (0, (246, 246, 252))):
        c.line(14, 44, 10, 26, 7 + dx, k); c.line(10, 26, 17, 13, 6 + dx, k); c.ell(18, 11, 6 + dx / 2, 5 + dx / 2, k)
    c.poly([(22, 9), (30, 13), (22, 15)], (250, 160, 50)); c.ell(19.5, 9.6, 1.2, 1.2, INK); c.rect(27, 22, 57, 26, INK); c.rect(28, 23, 56, 25, (232, 80, 90)); c.rect(29, 26, 31, 42, INK); c.rect(53, 26, 55, 42, INK)


SNOWY_FIR = ((22, 32, 62), (40, 64, 94), (128, 154, 188), (240, 246, 255))
SNOWY_BUSH = ((30, 38, 70), (120, 140, 184), (200, 214, 240), (250, 252, 255))


def hokkaido(old):
    old()
    R = random.Random(161)
    c = cell("FIR", 72, 136, SNOWY_FIR[1], 0); needles(c, 36, 136, 134, 54, SNOWY_FIR, R, 9, .42)
    c = cell("FIR2", 56, 128, SNOWY_FIR[1], 0); needles(c, 28, 128, 126, 38, ((22, 32, 62), (48, 72, 104), (96, 126, 162), (222, 234, 252)), R, 9, .5, .1)
    shrubs("SHRUB", 9, SNOWY_BUSH, (), .35)
    c = cell("GABLE", 96, 48, (150, 52, 54)); boards(c, 0, 0, 96, 48, (158, 54, 54), 6, 3); c.rect(40, 16, 56, 34, (240, 240, 246)); c.rect(42, 18, 54, 32, (255, 216, 130)); c.rect(47, 18, 49, 32, (240, 240, 246))
    c = cell("GABLE_B", 64, 40, (170, 186, 206)); boards(c, 0, 0, 64, 40, (160, 176, 200), 4, 4, False); c.ell(32, 24, 6, 6, (240, 240, 246)); c.ell(32, 24, 4.4, 4.4, (255, 216, 130))
    snow_foot(house("HOUSE", (206, 168, 96), (176, 130, 84), (240, 240, 246), ("warm", "warm", "blind"), R, style="siding"))
    snow_foot(house("HOUSE_B", (120, 152, 186), (96, 122, 160), (240, 240, 246), ("blind", "warm", "warm"), R, style="siding", door=(180, 60, 56)))
    c = cell("BARN", 96, 80, (170, 58, 56)); boards(c, 0, 0, 96, 80, (168, 54, 54), 6, 8)
    c.rect(28, 34, 68, 80, INK); c.rect(29.4, 35.4, 66.6, 80, (244, 244, 250)); c.rect(33, 39, 63, 80, (255, 206, 122)); c.rect(33, 39, 63, 47, (255, 236, 180))
    c.ell(42, 73, 6, 9, (120, 70, 66)); c.ell(55, 74, 6, 8, (120, 70, 66)); c.ell(40, 64, 4, 3.4, (120, 70, 66)); c.ell(57, 65.5, 4, 3.4, (120, 70, 66))  # cows
    c.rect(33, 66, 63, 67.6, (150, 90, 74)); c.rect(33, 73, 63, 74.6, (150, 90, 74)); c.rect(22, 34, 28, 80, (244, 244, 250)); c.rect(68, 34, 74, 80, (244, 244, 250)); c.line(22, 36, 28, 78, 1.6, (150, 48, 50)); c.line(74, 36, 68, 78, 1.6, (150, 48, 50))
    c.rect(37, 9, 59, 27, INK); c.rect(38.4, 10.4, 57.6, 25.6, (244, 244, 250)); c.rect(40, 12, 56, 24, WARM); c.rect(47.4, 12, 48.6, 24, (244, 244, 250))
    for x in (6, 80):
        pane(c, x, 48, x + 11, 60, "warm", R)
    snow_foot(c, 4)
    c = cell("RAMEN", 112, 56, (150, 60, 52)); boards(c, 0, 0, 112, 56, (112, 74, 72), 5, 6)
    c.rect(3, 2, 109, 21, INK); c.rect(4.4, 3.4, 107.6, 19.6, (212, 42, 44)); c.text("味噌ラーメン 熊吉", 56, 11.5, 11.5, (255, 240, 200), fit=98, bold=.018); c.rect(5, 24, 107, 50, INK); c.rect(6.4, 25.4, 105.6, 50, (255, 212, 126)); c.rect(6.4, 25.4, 105.6, 32, (255, 242, 200))
    for x in (17, 30, 62, 78, 92):
        c.ell(x, 40, 3.8, 4.2, (124, 70, 70)); c.rect(x - 5.4, 44, x + 5.4, 50, (124, 70, 70))
    for k in range(5):
        c.rect(38 + k * 3.8, 24, 41.4 + k * 3.8, 36, (40, 62, 130))
    snow_foot(c, 4)
    c = cell("SNOWMAN", 48, 64, W, 0)
    c.ell(24, 46, 17, 17, INK); c.ell(24, 46, 15.4, 15.4, (206, 220, 246)); c.ell(21.6, 43.6, 12.4, 12.4, (246, 250, 255)); c.ell(24, 22, 12, 11.6, INK); c.ell(24, 22, 10.6, 10.2, (206, 220, 246)); c.ell(22.4, 20.4, 8.6, 8.2, (246, 250, 255))
    c.rect(13, 29, 35, 34, INK); c.rect(14, 30, 34, 33, (214, 50, 54)); c.rect(28, 31, 34, 43, INK); c.rect(29, 32, 33, 42, (214, 50, 54)); c.ell(20, 20, 1.5, 1.9, INK); c.ell(28, 20, 1.5, 1.9, INK); c.poly([(24, 22), (31, 24.6), (24, 25)], (250, 140, 50))
    c.rect(14, 8, 34, 13, INK); c.rect(17, 1, 31, 10, INK); c.rect(18, 2, 30, 8, (60, 80, 150)); c.line(8, 42, 1, 32, 2, (90, 62, 70)); c.line(40, 42, 47, 31, 2, (90, 62, 70))
    c = cell("FENCE", 96, 32, W, 0)
    for k in range(5):
        x = 4 + k * 22
        c.rect(x - 1.2, 3, x + 5.2, 32, INK); c.rect(x, 4, x + 4, 32, (122, 88, 86)); c.ell(x + 2, 4, 4.4, 3, W)
    for y in (11, 21):
        c.rect(0, y - 1, 96, y + 4.4, INK); c.rect(0, y, 96, y + 3.2, (140, 102, 94)); c.rect(0, y - 1.6, 96, y + .6, (240, 246, 255))


def osaka(old):
    old()
    R = random.Random(171)
    c = cell("MANSION", 128, 160, (96, 76, 100))  # flats over the canal: stairs, washing, air conditioners
    for r in range(10):
        y = r * 16
        c.rect(0, y, 128, y + 16, (88, 70, 98)); c.rect(0, y, 128, y + 2, (52, 42, 76))
        for k in range(5):
            pane(c, 4 + k * 25.4, y + 3.6, 17 + k * 25.4, y + 11, R.choice(("warm", "blind", "tv", "cool", "dark", "dark")), R)
        c.rect(0, y + 10.6, 128, y + 16, (120, 98, 124)); c.rect(0, y + 10.6, 128, y + 11.8, (176, 150, 172))
        for k in range(7):
            x = R.uniform(0, 118)
            c.rect(x, y + 9, x + R.uniform(5, 10), y + 14.4, R.choice(((214, 200, 214), (190, 90, 100), (90, 120, 180), (220, 180, 110), (72, 60, 92))))
    c = cell("GLASS", 96, 160, (30, 40, 86))  # office tower with a few floors still at work
    for r in range(20):
        busy = R.random() < .4
        for k in range(8):
            on = busy and R.random() < .85 or R.random() < .1
            c.rect(k * 12 + .8, r * 8 + 1, k * 12 + 11.2, r * 8 + 7, (R.choice(((196, 232, 250), (255, 226, 160)))) if on else mix((36, 50, 104), (70, 90, 160), R.random() * .5))
    for k in range(3):
        c.poly([(20 + k * 34, 0), (34 + k * 34, 0), (4 + k * 34, 160), (-10 + k * 34, 160)], (120, 150, 220), .16)
    c = cell("GAMES", 112, 128, (40, 20, 84))  # amusement arcade
    for k in range(8):
        c.poly([(56, 70), (k * 16 - 6, 0), (k * 16 + 4, 0)], (90, 40, 150))
    c.text("GAME", 56, 20, 24, (255, 240, 90), fit=92, bold=.03, outline=(2, (230, 40, 110))); c.rect(6, 38, 106, 58, INK); c.rect(7.6, 39.6, 104.4, 56.4, (40, 200, 230)); c.text("ゲームセンター", 56, 48, 12, (20, 24, 70), fit=88, bold=.02)
    for r in range(2):
        for k in range(4):
            x, y = 8 + k * 25, 64 + r * 22
            c.rect(x, y, x + 21, y + 17, INK); c.rect(x + 1.4, y + 1.4, x + 19.6, y + 15.6, R.choice(((250, 90, 150), (90, 220, 250), (255, 206, 90), (150, 120, 250))))
            c.ell(x + 10.5, y + 8.5, 4.4, 4.4, W, .85); c.ell(x + 9, y + 8, .9, 1.2, INK); c.ell(x + 12, y + 8, .9, 1.2, INK)
    c.rect(4, 108, 108, 126, (255, 240, 200))
    for k in range(9):
        c.rect(6 + k * 11.6, 112, 13 + k * 11.6, 126, R.choice(((60, 60, 130), (190, 50, 110), (40, 130, 160))))
    c = cell("SAUNA", 112, 48, (250, 120, 40)); c.rect(0, 0, 112, 48, INK); c.rect(2, 2, 110, 46, (30, 46, 120)); c.text("カプセル&サウナ", 56, 14, 11, (255, 236, 120), fit=100, bold=.018); c.text("極楽", 56, 33, 18, (255, 120, 90), bold=.02)
    c = cell("CLAW", 64, 32, (226, 54, 44)); c.rect(0, 0, 64, 32, INK); c.rect(2, 2, 62, 30, (255, 236, 200)); c.text("かに天国", 32, 16, 15, (206, 32, 36), fit=54, bold=.02)


def seaside(R, tones=None):
    timber_gable("GABLE", (222, 212, 200), (92, 72, 84)); hedge_wall("WALL", (156, 146, 150), tones or OAK, 17)


def sea(old):
    old()
    R = random.Random(181)
    pine("PINE", ((16, 24, 46), (26, 58, 64), (50, 100, 88), (124, 168, 112)), 8, (112, 84, 90), lean=-1); seaside(R)
    shrubs("SHRUB", 11, OAK, ((250, 170, 60), (250, 240, 246)), .4); broadleaf("TREE", OAK, 23, 88, 104)
    c = cell("ORANGE", 96, 88, OAK[1], 0); limb(c, [(48, 88), (47, 60), (52, 40)], 6, 4)
    crown(c, [(26, 40, 19), (70, 40, 19), (48, 48, 18), (48, 24, 20)], OAK, R, 2.2, 22)
    for k in range(26):
        x, y = R.uniform(12, 84), R.uniform(14, 58)
        c.ell(x, y, 3.3, 3.1, INK); c.ell(x, y, 2.4, 2.2, (250, 146, 40)); c.ell(x - .7, y - .7, .8, .7, (255, 224, 150))
    house("HOUSE", (224, 216, 206), (66, 58, 80), (92, 84, 104), ("warm", "dark", "warm"), R)
    house("HOUSE_B", (198, 176, 160), (156, 150, 164), (92, 72, 84), ("blind", "warm", "tv"), R, door=(60, 90, 130))
    c = cell("STORE", 128, 56, (120, 150, 170))  # fishmonger of the harbour
    boards(c, 0, 0, 128, 56, (92, 112, 140), 5, 3, False); c.rect(4, 2, 124, 17, INK); c.rect(5.4, 3.4, 122.6, 15.6, (36, 84, 150)); c.text("鮮魚 瀬戸内水産", 64, 9.5, 9.5, W, fit=104, bold=.014); c.rect(5, 20, 123, 54, INK); c.rect(6.4, 21.4, 121.6, 52.6, (255, 228, 158)); c.rect(6.4, 21.4, 121.6, 27, (255, 248, 220))
    for k in range(6):
        x = 9 + k * 19
        c.rect(x, 40, x + 16, 50, (90, 140, 190)); c.rect(x + 1, 39, x + 15, 42, W)
        for q in range(3):
            c.ell(x + 3.4 + q * 4.6, 40, 2.4, 1.3, R.choice(((230, 110, 100), (150, 170, 200), (210, 190, 180))))
        c.ell(x + 8, 27, 3, 4, (255, 180, 90))
    c = cell("SHED", 128, 48, (150, 156, 176))  # warehouse of corrugated iron
    boards(c, 0, 0, 128, 48, (140, 124, 128), 3, 2); c.rect(40, 14, 88, 48, INK); c.rect(41.4, 15.4, 86.6, 48, (255, 208, 122)); c.rect(46, 30, 62, 48, (130, 90, 80)); c.rect(66, 36, 80, 48, (110, 80, 84)); c.text("尾道倉庫 三", 64, 7.5, 8, (240, 238, 240), fit=70, bold=.012)
    for x in (12, 104):
        pane(c, x, 12, x + 12, 20, "cool", R)
    c = cell("FERRY", 160, 40, (240, 242, 250))
    c.rect(0, 0, 160, 40, (232, 236, 246)); c.rect(0, 26, 160, 40, (34, 74, 140)); c.rect(0, 24, 160, 26, (230, 70, 60))
    for r in range(2):
        for k in range(16):
            c.rect(6 + k * 9.6, 3 + r * 10, 12 + k * 9.6, 9 + r * 10, WARM if R.random() < .85 else (60, 70, 110))
    c.text("しまなみ FERRY", 80, 33, 8, W, fit=80, bold=.014)


def ito(old):
    old()
    R = random.Random(191)
    seaside(R, ((16, 28, 44), (30, 78, 68), (62, 122, 80), (150, 186, 100)))
    shrubs("SHRUB", 13, ((16, 28, 44), (30, 78, 68), (62, 122, 80), (150, 186, 100)), ((250, 80, 110), (255, 190, 70), (255, 240, 240)), .25)
    broadleaf("TREE", ((16, 28, 44), (30, 78, 68), (62, 122, 80), (150, 186, 100)), 29, 80, 94)
    c = cell("HOTEL", 128, 160, (150, 142, 168))  # seaside hotel of the bubble years, by night
    for r in range(8):
        y = r * 20
        c.rect(0, y, 128, y + 20, (146, 138, 166)); c.rect(0, y, 128, y + 2, (96, 90, 124))
        for k in range(5):
            x = 3 + k * 25.4
            pane(c, x + 1, y + 4.6, x + 19, y + 14, R.choice(("warm", "warm", "blind", "warm", "dark", "cool")), R)
        c.rect(0, y + 13.6, 128, y + 20, (190, 182, 204)); c.rect(0, y + 13.6, 128, y + 15, (240, 234, 240)); c.rect(0, y + 18.6, 128, y + 20, (120, 112, 144))
    for k in range(6):
        c.rect(k * 25.4 - 1.4, 0, k * 25.4 + 1.4, 160, (176, 168, 192))
    c = cell("LOBBY", 128, 36, (255, 226, 160)); c.grad(0, 0, 128, 36, (255, 244, 206), (246, 190, 120), bands=4); c.rect(0, 0, 128, 4, (150, 70, 66))
    for k in range(6):
        c.rect(k * 25, 0, k * 25 + 2.6, 36, (110, 84, 96)); c.ell(k * 25 + 13, 9, 3.6, 2.4, W); c.rect(k * 25 + 12.6, 3, k * 25 + 13.4, 8, (150, 100, 80))
    for x in (12, 40, 47, 88, 112):
        c.ell(x, 20, 2.8, 3.2, (140, 84, 80)); c.rect(x - 3.4, 23, x + 3.4, 36, (140, 84, 80))
    c = cell("RYOKAN", 144, 88, (196, 164, 142))
    for r in range(3):
        y = r * 29.3
        c.rect(0, y, 144, y + 5, (84, 52, 54))
        for k in range(5):
            x = 4 + k * 28.6
            c.rect(x, y + 6, x + 23, y + 24, INK); on = R.random() < .85
            c.rect(x + 1.2, y + 7.2, x + 21.8, y + 23, (255, 212, 130) if on else (44, 40, 72)); c.rect(x + 1.2, y + 7.2, x + 21.8, y + 11, (255, 238, 190) if on else (60, 58, 96))
            for q in range(1, 5):
                c.rect(x + q * 4.6, y + 7, x + q * 4.6 + .9, y + 23, (130, 80, 68))
            c.rect(x, y + 14, x + 23, y + 15, (130, 80, 68))
        for k in range(40):
            c.rect(k * 3.6, y + 21, k * 3.6 + 1.1, y + 28, (110, 64, 60))
        c.rect(0, y + 20, 144, y + 21.4, (150, 92, 78))
    c = cell("SHOPS", 192, 72)
    for k, a in enumerate((((214, 196, 178), (200, 60, 52), "温泉まんじゅう", True, ("warm", "blind")), ((178, 186, 200), (36, 96, 150), "干物 いず屋", True, ("dark", "warm")), ((206, 176, 160), (226, 130, 40), "射的・ゲーム", False, ("tv", "warm")))):
        shopfront(c, k * 64, 64, 72, a[0], a[1], a[2], R, a[3], a[4])
    smaller(TERRACE=(96, 96), WAVES=(112, 112), YUZU=(96, 72), CAPY=(56, 56), FUR=(48, 48), FISH=(80, 40), YU=(48, 48), RYOKAN=(128, 78), HOTEL=(112, 140))


def kyoto(old):
    old()
    R = random.Random(195)
    timber_gable("GABLE", (206, 188, 164), (72, 50, 54)); shrubs("SHRUB", 15, ((36, 20, 40), (120, 40, 54), (190, 70, 56), (246, 150, 80)), ((255, 206, 96),), .3)
    hedge = ((16, 24, 44), (34, 66, 60), (64, 104, 74), (130, 160, 96))
    c = cell("WALL", 128, 40, (214, 186, 146))  # earthen wall of a temple: five white lines, a roof of tiles
    c.rect(0, 0, 128, 11, (60, 64, 92))
    for k in range(17):
        c.rect(k * 8, 0, k * 8 + 2.4, 11, (104, 110, 142)); c.ell(k * 8 + 1.2, 11, 2.8, 2.2, (92, 96, 128))
    c.rect(0, 11.6, 128, 15, (90, 70, 78))
    for k in range(4):
        c.rect(0, 18 + k * 4.6, 128, 19.6 + k * 4.6, (250, 242, 226))
    stones(c, 0, 34, 128, 40, (140, 134, 148), R, 5)
    c = cell("GOLD", 128, 40, (250, 190, 60))  # one floor of the golden pavilion
    c.grad(0, 0, 128, 40, (214, 140, 40), (255, 214, 96), bands=4); c.rect(0, 0, 128, 3, (150, 90, 40)); c.rect(0, 30, 128, 32, (150, 90, 40)); c.rect(0, 37, 128, 40, (150, 90, 40))
    for k in range(5):
        x = k * 31
        c.rect(x, 0, x + 4, 40, (190, 120, 40)); c.rect(x, 0, x + 1.4, 40, (255, 236, 150))
        if k < 4:
            c.rect(x + 8, 7, x + 27, 28, (150, 90, 40)); c.rect(x + 9.4, 8.4, x + 25.6, 28, (255, 240, 176))
            for q in range(1, 5):
                c.rect(x + 9 + q * 3.4, 8, x + 9.9 + q * 3.4, 28, (190, 120, 40))
    for k in range(43):
        c.rect(k * 3, 32, k * 3 + 1, 37, (190, 120, 40))
    c = cell("GATE", 128, 64, (190, 60, 48))  # upper floor and posts of a great gate
    c.rect(0, 0, 128, 64, (110, 38, 42)); c.rect(0, 0, 128, 9, (178, 52, 44)); c.rect(0, 24, 128, 30, (178, 52, 44))
    for k in range(16):
        c.rect(k * 8 + 2, 2, k * 8 + 5.6, 7, (246, 200, 96) if k & 1 else (60, 116, 100))
    for k in range(5):
        c.rect(k * 31 - 1, 0, k * 31 + 5, 64, (200, 62, 48)); c.rect(k * 31 - 1, 0, k * 31 + .8, 64, (244, 124, 88))
        if k < 4:
            c.rect(k * 31 + 8, 11, k * 31 + 27, 23, (255, 206, 120))
            for q in range(5):
                c.rect(k * 31 + 9 + q * 4, 11, k * 31 + 10.8 + q * 4, 23, (120, 50, 46))
    for k in (0, 3):
        c.rect(k * 31 + 7, 34, k * 31 + 29, 64, (90, 34, 40)); c.ell(k * 31 + 18, 48, 7, 11, (206, 90, 60)); c.ell(k * 31 + 18, 40, 4, 4.4, (236, 150, 100))
    c.rect(37, 32, 91, 64, (48, 26, 40)); c.rect(40, 44, 88, 64, (255, 196, 112)); c.rect(63, 32, 65, 64, (120, 50, 46))
    c = cell("BAMBOO", 112, 112, (90, 130, 90), 0)
    for k in range(13):
        x, lean, top = 8 + k * 7.6 + R.uniform(-2, 2), R.uniform(-5, 5), R.uniform(0, 20)
        g = R.choice(((104, 150, 96), (82, 128, 90), (132, 172, 102)))
        c.line(x, 112, x + lean, top, 4.2, INK, 1, 2); c.line(x, 112, x + lean, top, 2.8, g, 1, 1); c.line(x - .7, 112, x + lean - .4, top, .9, mix(g, W, .45), 1, .3)
        for r in range(9):
            y = 112 - r * 12.4
            c.rect(x + lean * r / 9 - 1.8, y, x + lean * r / 9 + 1.8, y + 1.1, (206, 220, 160))
        for r in range(26):
            t, a = R.uniform(.5, 1), R.uniform(-9, 9)
            px, py = x + lean * t, 112 - (112 - top) * t
            c.line(px, py, px + a, py + R.uniform(1, 7), 2.8, R.choice(((56, 98, 78), (92, 142, 92), (146, 182, 106))), 1, .3)
    c = cell("PARASOL", 64, 48, (206, 44, 48), 0)  # red parasol over a bench of a tea house
    c.line(32, 6, 32, 48, 3.6, INK); c.line(32, 6, 32, 48, 2, (120, 84, 80)); c.poly([(1, 21), (14, 9), (32, 3), (50, 9), (63, 21)], INK); c.poly([(3.4, 20), (15, 10.4), (32, 4.6), (49, 10.4), (60.6, 20)], (214, 46, 50))
    for x in (16, 32, 48):
        c.line(32, 4.6, x, 20, .8, (130, 26, 40))
    c.rect(6, 34, 58, 40, INK); c.rect(7, 35, 57, 39, (220, 56, 58)); c.rect(10, 40, 13, 48, INK); c.rect(51, 40, 54, 48, INK); c.ell(20, 33, 3, 2.4, (90, 120, 90)); c.ell(44, 33, 3.6, 1.8, (240, 230, 210))
    pine("PINE", hedge, 12, w=96, h=96)
    smaller(TREES=(256, 72), GRAVEL=(112, 112), PAVING=(112, 112), MOSS=(112, 112))


PAINT = dict(FUJI=fuji, HOKKAIDO=hokkaido, OSAKA=osaka, SEA=sea, ITO=ito, KYOTO=kyoto)
