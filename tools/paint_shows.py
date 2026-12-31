"""Pictures of the giant dekotora and of the biker gang (show_models.py). The atlas is full: they go on the page of the
player's cars, cars.png; paint.paint_all() calls draw(atlas, page)."""
import math
from paint import cell, mix, INK
from paint_traffic import cat, PINK, CYAN, GOLD, W

NIGHT, PLUM, RED = (34, 16, 74), (120, 26, 104), (226, 40, 52)


def lamps(c, y, x0, x1, step, r=2.6, cols=(PINK, CYAN, GOLD, (150, 255, 150))):
    for k in range(int((x1 - x0) / step)):
        x, col = x0 + (k + .5) * step, cols[k % len(cols)]
        c.ell(x, y, r * 1.25, r * 1.25, mix(col, INK, .35)); c.ell(x, y, r, r, col); c.ell(x - r * .25, y - r * .3, r * .4, r * .4, W)


def edges(c, w, h):
    """neon tubes along the top and the bottom only: the boxes stand end to end"""
    for y, col in ((0, INK), (2, PINK), (h - 4.4, CYAN), (h - 1.6, INK)):
        c.rect(0, y, w, y + 1.9, col)


def draw(atlas, page):
    for k in ("TAIL_TRUCK", "WHEEL_TRUCK"):
        page[k] = atlas[k]
    # the wave, the moon and the cat
    c = cell("BOSS_SIDE_A", 256, 52)
    c.grad(0, 0, 256, 52, NIGHT, (206, 48, 130), bands=6)
    c.ell(196, 24, 18, 18, (255, 226, 140)); cat(c, 196, 26, 10, (60, 24, 96), (255, 226, 140))
    for k in range(13):
        x, h = 8 + k * 21, 7 + 5 * (k % 3)
        c.ell(x, 52, 15, h + 8, (22, 52, 130)); c.ell(x, 53, 13, h + 4, (40, 120, 196)); c.ell(x + 3, 54, 10, h - 1, (22, 52, 130))
        for q in range(3):
            c.ell(x - 8 + q * 5, 44 - h * .55 + abs(q - 1) * 2, 2.1, 2.1, (240, 246, 255))
    c.text("月猫丸", 84, 21, 24, (255, 244, 220), fit=110, bold=.012, outline=(2, (120, 16, 80)))
    edges(c, 256, 52)
    # Fuji, the cherry blossom and the motto
    c = cell("BOSS_SIDE_B", 256, 52)
    c.grad(0, 0, 256, 52, (22, 26, 92), (250, 120, 90), bands=6)
    c.poly([(8, 52), (62, 9), (76, 9), (130, 52)], (44, 48, 122)); c.poly([(48, 20), (62, 9), (76, 9), (90, 20), (82, 25), (76, 19), (69, 26), (62, 19), (56, 25)], W)
    for k in range(22):
        x, y = (k * 47 + 13) % 256, 7 + (k * 29) % 39
        for q in range(5):
            a = q * 1.2566 + k
            c.ell(x + 2.3 * math.cos(a), y + 2.3 * math.sin(a), 1.9, 1.9, (255, 176, 212))
        c.ell(x, y, 1.1, 1.1, GOLD)
    c.text("天下御免", 186, 27, 25, GOLD, fit=118, bold=0, outline=(2, (92, 14, 44)))
    edges(c, 256, 52)
    # the roof: two lanes of dark deck plates between rows of lamps
    c = cell("BOSS_ROOF", 96, 128, (70, 40, 116))
    for x in (12, 53):
        c.rect(x, 0, x + 31, 128, (52, 30, 92))
        for k in range(4):
            y = 26 + k * 32
            c.poly([(x + 5, y), (x + 15.5, y - 11), (x + 26, y), (x + 26, y + 7), (x + 15.5, y - 4), (x + 5, y + 7)], (178, 74, 164))
    for y in range(0, 128, 32):
        c.rect(0, y, 96, y + 1.2, (36, 18, 66))
    for x in (5, 48, 91):
        c.rect(x - 4, 0, x + 4, 128, INK)
        for k in range(8):
            col = (GOLD, PINK, CYAN)[(k + (x == 48)) % 3]
            c.ell(x, 8 + k * 16, 3, 3, col); c.ell(x - .8, 7.2 + k * 16, 1.1, 1.1, W)
    # the way up
    c = cell("BOSS_RAMP", 128, 96)
    c.grad(0, 0, 128, 96, (150, 30, 120), (64, 24, 116), bands=5)
    for k in range(4):
        y = 14 + k * 26
        for x in (34, 94):
            c.poly([(x - 24, y + 12), (x, y - 8), (x + 24, y + 12), (x + 24, y + 22), (x, y + 2), (x - 24, y + 22)], GOLD if k % 2 else (255, 240, 196))
    for x in (0, 60, 120):
        c.rect(x, 0, x + 8, 96, INK)
        for k in range(8):
            col = (CYAN, PINK, GOLD)[k % 3]; c.ell(x + 4, 6 + k * 12, 2.8, 2.8, col)
    # the arch over the ramp, and the one behind the cab
    c = cell("BOSS_SIGN", 256, 60, INK)
    c.grad(3, 3, 253, 57, (120, 14, 52), (226, 40, 60), bands=4)
    lamps(c, 7, 4, 252, 9.9); lamps(c, 53, 4, 252, 9.9)
    c.text("DEKOTORA", 128, 30, 25, (255, 246, 214), fit=164, bold=.025, outline=(2, INK))
    for x in (24, 232):
        c.ell(x, 30, 14.5, 14.5, GOLD); cat(c, x, 31.5, 9.5, (60, 24, 96), GOLD)
    c = cell("BOSS_POST", 24, 128, INK)  # tall lamp boxes: "no comments, please"
    c.grad(2, 2, 22, 126, GOLD, (255, 120, 70), bands=4); c.vtext("御意見無用", 12, 5, 123, 17, (92, 14, 60), bold=.012)
    c = cell("BOSS_DECK", 128, 24, INK)
    c.grad(0, 2, 128, 22, (24, 84, 160), (90, 214, 226), bands=4); lamps(c, 4.6, 0, 128, 8, 2.2); lamps(c, 19.4, 0, 128, 8, 2.2)
    c.text("月 月 月 月", 64, 12, 9, W, fit=104, bold=.012)
    c = cell("LANTERNS", 96, 36, (0, 0, 0), 0)
    for x in (17, 48, 79):
        c.ell(x, 18, 15.5, 17, INK); c.ell(x, 18, 14, 15.6, (250, 84, 44)); c.ell(x, 18, 9, 15.6, (255, 142, 60)); c.ell(x, 16, 4.6, 12, (255, 206, 110))
        for k in range(5):
            c.rect(x - 13, 6 + k * 5.6, x + 13, 6.7 + k * 5.6, (150, 30, 30), .6)
        c.rect(x - 7, 1, x + 7, 4, INK); c.rect(x - 7, 32, x + 7, 35, INK); c.text("祭", x, 18, 13, (70, 14, 30), bold=.012)
    # the gang: the moon cats
    c = cell("GANG_FLAG", 96, 60, (250, 246, 236))
    c.rect(0, 0, 96, 5, (96, 40, 160)); c.rect(0, 55, 96, 60, (96, 40, 160))
    c.ell(26, 30, 19, 19, (96, 40, 160)); cat(c, 26, 32, 12, GOLD, (96, 40, 160))
    c.text("月猫", 68, 22, 20, (60, 20, 90), fit=42, bold=.015); c.text("連合", 68, 43, 15, RED, fit=36, bold=.015)
    c = cell("GANG_COAT", 48, 48, (246, 242, 250))
    c.rect(0, 40, 48, 48, (206, 200, 224)); c.vtext("月猫", 24, 1, 32, 15, (96, 40, 160), bold=.012); c.rect(3, 34, 45, 37, RED)
