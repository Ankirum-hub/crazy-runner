"""Pictures of the toll gate and of the road block (street_models.py), called at the end of paint_cars.draw()."""
from paint import cell, INK

WHITE, GREEN, RED = (246, 246, 240), (0, 112, 78), (214, 40, 44)


def draw():
    c = cell("TOLL_NAME", 128, 24, GREEN)  # the green of the expressways
    c.frame(1, 1, 127, 23, 1, WHITE)
    c.text("料金所", 38, 12, 15, WHITE, bold=.02, fit=56)
    c.text("TOLL GATE", 95, 12, 9.5, WHITE, bold=.03, fit=52)
    c = cell("TOLL_OPEN", 48, 28, (0, 140, 88))
    c.frame(1, 1, 47, 27, 1, WHITE)
    c.text("一般", 24, 9.5, 11, WHITE, bold=.03, fit=40)
    c.poly([(16, 17), (32, 17), (24, 24.5)], WHITE)
    c = cell("TOLL_FAST", 48, 28, (108, 40, 196))
    c.frame(1, 1, 47, 27, 1, (255, 224, 70))
    c.text("EXPRESS", 24, 9, 8, (255, 224, 70), bold=.04, fit=41)
    for x in (12, 24, 36):
        c.poly([(x - 5, 16), (x, 21), (x + 5, 16), (x + 5, 19.5), (x, 24.5), (x - 5, 19.5)], (255, 224, 70))
    c = cell("TOLL_SHUT", 48, 28, (40, 24, 34))
    c.frame(1, 1, 47, 27, 1, RED)
    c.text("閉鎖", 13, 14, 10, (255, 120, 110), bold=.03, fit=21)
    c.line(28, 6, 42, 22, 3.4, (255, 60, 52)); c.line(42, 6, 28, 22, 3.4, (255, 60, 52))
    c = cell("BUS_SIDE", 96, 40, (92, 112, 140))  # riot bus: wire mesh over the windows, one white band
    c.rect(0, 27, 96, 30, WHITE); c.rect(0, 36, 96, 40, (44, 48, 70))
    for k in range(5):
        x = 5 + k * 18
        c.rect(x, 7, x + 15, 20, INK); c.rect(x + 1, 8, x + 14, 19, (120, 160, 176))
        for q in range(1, 5):
            c.line(x + q * 3, 8, x + q * 3, 19, .7, INK)
        c.line(x + 1, 13.5, x + 14, 13.5, .7, INK)
    c.text("POLICE", 48, 24, 5.4, INK, bold=.04, fit=30)
    c = cell("BUS_REAR", 40, 44, (92, 112, 140))
    c.rect(0, 40, 40, 44, (44, 48, 70)); c.rect(0, 30, 40, 33, WHITE)
    c.rect(6, 6, 34, 18, INK); c.rect(7, 7, 33, 17, (120, 160, 176))
    for q in range(1, 9):
        c.line(7 + q * 2.9, 7, 7 + q * 2.9, 17, .7, INK)
    c.line(7, 12, 33, 12, .7, INK)
    c.text("警備中", 20, 24, 8.6, WHITE, bold=.03, fit=28)
    for x in (2, 32):
        c.rect(x, 34, x + 6, 38, RED)
    c.rect(14, 34, 26, 39, WHITE); c.text("88-10", 20, 36.6, 4, (24, 96, 62), bold=.03, fit=10)
    c = cell("WHEEL_RIOT", 32, 32, (30, 28, 46))
    c.ell(16, 16, 9, 9, INK); c.ell(16, 16, 8, 8, (150, 156, 176)); c.ell(16, 16, 4.6, 4.6, (92, 98, 122)); c.ell(16, 16, 2, 2, INK)
