"""Pictures of the road works (works_models.py), called at the end of paint_cars.draw()."""
from paint import cell, INK


def draw():
    c = cell("WORKS_SIGN", 48, 48, (255, 150, 40))  # "road works", with the man who digs
    c.frame(1, 1, 47, 47, 1.4, INK)
    c.text("工事中", 24, 37, 14, INK, bold=.02, fit=42)
    c.ell(27, 8, 3.4, 3.4, INK)
    c.line(26, 12, 21, 20, 5, INK); c.line(21, 20, 26, 28, 3, INK); c.line(21, 20, 17, 28, 3, INK)
    c.line(25, 13, 30, 19, 2.4, INK); c.line(22, 13, 36, 26, 1.8, INK); c.poly([(31, 28), (41, 28), (36, 21)], INK)
    c = cell("WORKS_LOW", 32, 32, (22, 20, 34))  # height limit
    c.ell(16, 16, 15.5, 15.5, (246, 246, 240)); c.ell(16, 16, 14.6, 14.6, (214, 40, 44)); c.ell(16, 16, 11, 11, (246, 246, 240))
    c.poly([(12.6, 6.6), (19.4, 6.6), (16, 10)], INK); c.poly([(12.6, 25.4), (19.4, 25.4), (16, 22)], INK)
    c.text("1.1m", 16, 16, 8.6, INK, bold=.03, fit=20)
    c = cell("HAZARD", 128, 16, (248, 196, 40))  # the same stripes as in the atlas
    for k in range(-1, 9):
        c.poly([(k * 16, 16), (k * 16 + 8, 16), (k * 16 + 16, 0), (k * 16 + 8, 0)], INK)
