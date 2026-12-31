"""Pictures of the rest areas (rest_models.py), called at the end of paint_cars.draw(). Every brand is invented."""
from paint import cell, INK

W, BLUE, Y = (240, 246, 250), (24, 74, 168), (255, 214, 72)


def draw():
    c = cell("REST_SIGN", 176, 112, BLUE)  # the blue board before a parking area
    c.frame(3, 3, 173, 109, 2.4, W)
    c.rect(13, 15, 73, 75, W); c.rect(17, 19, 69, 71, BLUE); c.text("P", 44, 45, 42, W, bold=.03)
    c.text("休憩所", 123, 32, 27, W, bold=.02, fit=88)
    c.text("PARKING", 123, 60, 16, Y, bold=.01, fit=88)
    # a cup, a bowl, a pump: what can be found there
    c.poly([(26, 82), (42, 82), (39.5, 100), (28.5, 100)], W); c.rect(24.5, 80, 43.5, 83, W); c.rect(28, 88, 40, 93, BLUE)
    c.poly([(60, 88), (86, 88), (80, 100), (66, 100)], W); c.line(74, 86, 88, 77, 2, W); c.line(69, 86, 82, 76, 2, W)
    c.rect(104, 80, 118, 101, W); c.rect(106.5, 82.5, 115.5, 88, BLUE); c.line(118, 86, 123, 89, 2, W); c.line(123, 89, 123, 98, 2, W)
    c.poly([(150, 101), (160, 101), (160, 88), (149, 78.5), (153, 74.5), (136, 74.5), (136, 91.5), (141, 87), (150, 93)], Y)  # leaves on the left
    c = cell("REST_GORE", 72, 54, BLUE)
    c.frame(2, 2, 70, 52, 2, W); c.text("P", 49, 27, 32, W, bold=.03); c.poly([(22, 42), (31, 42), (31, 28), (20.5, 18.5), (25, 14), (8, 14), (8, 31), (12.5, 26.5), (22, 34)], Y)

    c = cell("REST_VEND", 144, 88, (30, 28, 52))  # three machines side by side, lit from inside
    for k, (body, top, name, cans) in enumerate((((214, 44, 52), (255, 246, 226), "KISSA", ((120, 70, 44), (236, 222, 196), (60, 40, 40))),
                                                  ((42, 104, 210), (232, 246, 255), "FUJIYA", ((80, 200, 240), (250, 250, 250), (60, 170, 90))),
                                                  ((244, 244, 246), (255, 240, 250), "MATCHA", ((90, 170, 80), (250, 210, 80), (236, 100, 60))))):
        x = 48 * k + 1
        c.rect(x, 1, x + 46, 87, body)
        c.rect(x + 3, 4, x + 43, 13, INK); c.text(name, x + 23, 8.5, 7.5, (255, 240, 200), bold=.02, fit=36)
        c.rect(x + 3, 15, x + 43, 57, top)  # the lit window
        for r in range(3):
            for q in range(6):
                u, v = x + 5 + q * 6.2, 17 + r * 13.4
                c.rect(u, v, u + 4.6, v + 9, cans[(q + r * 2 + k) % 3]); c.rect(u, v + 3, u + 4.6, v + 5, W)
            c.rect(x + 3, 27 + r * 13.4, x + 43, 28.6 + r * 13.4, (255, 90, 80) if r else (90, 150, 255))
        c.rect(x + 34, 60, x + 42, 70, INK); c.rect(x + 35.5, 61.5, x + 40.5, 64, (120, 255, 170))
        c.rect(x + 5, 72, x + 41, 82, INK); c.rect(x + 7, 74, x + 39, 77, (70, 70, 96))

    c = cell("REST_SHOP", 224, 72, (44, 40, 72))  # the small restaurant, windows lit
    c.rect(0, 0, 224, 17, (196, 52, 46)); c.rect(0, 15, 224, 17, (255, 214, 120))
    c.text("お食事・売店", 62, 8, 12, W, bold=.02, fit=100); c.text("REST HOUSE 24H", 166, 8, 9, (255, 226, 150), bold=.02, fit=92)
    for k in range(7):
        x = 4 + k * 31.4
        door = k == 3
        c.grad(x, 22, x + 28, 72 if door else 60, (255, 240, 196), (255, 206, 132), bands=4)
        c.rect(x + 13.3, 22, x + 14.7, 72 if door else 60, INK)
        if door:
            for q in range(4):
                c.rect(x + q * 7 + .4, 22, x + q * 7 + 6.6, 33, (40, 70, 150))  # the curtain over the door
            c.text("めん", x + 14, 28, 8, W, bold=.02)
        else:
            c.ell(x + 7 + k % 3 * 3, 48, 2.6, 2.6, (90, 62, 76)); c.rect(x + 4 + k % 3 * 3, 50.5, x + 10 + k % 3 * 3, 60, (90, 62, 76))
            c.rect(x, 53, x + 28, 54.4, (150, 96, 74))
        c.frame(x, 22, x + 28, 72 if door else 60, 1.2, INK)
    c.rect(0, 62, 98, 72, (92, 88, 120)); c.rect(127, 62, 224, 72, (92, 88, 120))

    c = cell("REST_CAN", 64, 40, (58, 34, 30))  # wraps half of a coffee can
    c.rect(0, 0, 64, 5, (232, 190, 96)); c.rect(0, 35, 64, 40, (232, 190, 96))
    c.ell(32, 20, 13, 13, (244, 228, 196)); c.ell(32, 20, 11, 11, (120, 62, 36))
    c.text("珈琲", 32, 20, 11, (255, 244, 220), bold=.03, fit=19)
    c = cell("REST_CAT", 48, 40, (250, 248, 244))  # its face
    for s in (-1, 1):
        for k in range(9):  # eyes closed with joy
            a = -4.6 + k * 1.15
            c.ell(24 + s * 10.5 + a, 17 + a * a * .16, 1.25, 1.25, INK)
        for k in (-1, 0, 1):
            c.line(24 + s * 13, 25 + k * 1.6, 24 + s * 22, 25 + k * 3.8, .9, (120, 110, 130))
        c.ell(24 + s * 15, 24.5, 3.2, 2.2, (255, 176, 176))
    c.poly([(21.6, 21), (26.4, 21), (24, 24)], (236, 110, 120))
    for s in (-1, 1):
        c.line(24, 24, 24 + s * 1.6, 26.4, 1.2, INK); c.line(24 + s * 1.6, 26.4, 24 + s * 3.6, 26.4, 1.2, INK); c.line(24 + s * 3.6, 26.4, 24 + s * 5, 24.6, 1.2, INK)
    c = cell("REST_KOBAN", 32, 48, (255, 196, 40))  # the gold coin it holds: "ten million ryo"
    c.frame(2, 2, 30, 46, 1.4, (190, 120, 20)); c.text("千", 16, 13, 13, (120, 60, 16), bold=.03); c.text("万", 16, 25, 13, (120, 60, 16), bold=.03); c.text("両", 16, 37, 13, (120, 60, 16), bold=.03)
