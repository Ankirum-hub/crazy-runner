"""Writes the QR code that FBI scans on the 3DS. Usage: python make_qr.py <url> <out.png>
QR version 5, level M (up to 84 characters), standard library only."""
import struct
import sys
import zlib

SIZE, DATA_LEN, BLOCKS, EC_LEN = 37, 86, 2, 24

EXP, LOG = [0] * 512, [0] * 256
_x = 1
for _i in range(255):
    EXP[_i] = _x
    LOG[_x] = _i
    _x = _x << 1 ^ (0x11D if _x & 0x80 else 0)
for _i in range(255, 512):
    EXP[_i] = EXP[_i - 255]


def error_codes(data):
    gen = [1]
    for i in range(EC_LEN):  # multiply by (x + 2^i)
        nxt = gen + [0]
        for j, g in enumerate(gen):
            if g:
                nxt[j + 1] ^= EXP[LOG[g] + i]
        gen = nxt
    rem = list(data) + [0] * EC_LEN
    for i in range(len(data)):
        f = rem[i]
        if f:
            for j, g in enumerate(gen):
                rem[i + j] ^= EXP[LOG[g] + LOG[f]]
    return rem[-EC_LEN:]


def codewords(text):
    raw = text.encode("ascii")
    if len(raw) > 84:
        raise SystemExit("URL too long: %d characters, 84 at most" % len(raw))
    bits = "0100" + format(len(raw), "08b") + "".join(format(b, "08b") for b in raw)
    bits += "0" * min(4, DATA_LEN * 8 - len(bits))
    bits += "0" * (-len(bits) % 8)
    data = [int(bits[i:i + 8], 2) for i in range(0, len(bits), 8)]
    pad = 0
    while len(data) < DATA_LEN:
        data.append((0xEC, 0x11)[pad % 2])
        pad += 1
    n = DATA_LEN // BLOCKS
    blocks = [data[i * n:(i + 1) * n] for i in range(BLOCKS)]
    ecs = [error_codes(b) for b in blocks]
    return [b[i] for i in range(n) for b in blocks] + [e[i] for i in range(EC_LEN) for e in ecs]


MASKS = [
    lambda r, c: (r + c) % 2 == 0,
    lambda r, c: r % 2 == 0,
    lambda r, c: c % 3 == 0,
    lambda r, c: (r + c) % 3 == 0,
    lambda r, c: (r // 2 + c // 3) % 2 == 0,
    lambda r, c: r * c % 2 + r * c % 3 == 0,
    lambda r, c: (r * c % 2 + r * c % 3) % 2 == 0,
    lambda r, c: ((r + c) % 2 + r * c % 3) % 2 == 0,
]


def format_bits(mask):
    d = 0b00 << 3 | mask  # 00 = level M
    v = d << 10
    for i in range(14, 9, -1):
        if v >> i & 1:
            v ^= 0x537 << (i - 10)
    return (d << 10 | v) ^ 0x5412


def build(words, mask):
    m = [[None] * SIZE for _ in range(SIZE)]

    def square(r0, c0, radius, dark):
        for r in range(-radius, radius + 1):
            for c in range(-radius, radius + 1):
                if 0 <= r0 + r < SIZE and 0 <= c0 + c < SIZE:
                    m[r0 + r][c0 + c] = max(abs(r), abs(c)) in dark

    for r, c in ((3, 3), (3, SIZE - 4), (SIZE - 4, 3)):
        square(r, c, 4, (0, 1, 3))
    square(30, 30, 2, (0, 2))
    for i in range(8, SIZE - 8):
        m[6][i] = m[i][6] = i % 2 == 0

    f = format_bits(mask)
    bit = lambda i: bool(f >> i & 1)
    near = [0, 1, 2, 3, 4, 5, 7, 8]
    for i in range(8):  # bits 0..7: down column 8 on top, and row 8 from the right edge
        m[near[i]][8] = bit(i)
        m[8][SIZE - 1 - i] = bit(i)
    for i in range(8, 15):  # bits 8..14: row 8 towards the left edge, and column 8 at the bottom
        m[8][near[14 - i] if i > 8 else 7] = bit(i)
        m[SIZE - 15 + i][8] = bit(i)
    m[SIZE - 8][8] = True

    stream = [w >> i & 1 for w in words for i in range(7, -1, -1)] + [0] * 7
    k, up = 0, True
    col = SIZE - 1
    while col > 0:
        if col == 6:
            col -= 1
        for r in (range(SIZE - 1, -1, -1) if up else range(SIZE)):
            for c in (col, col - 1):
                if m[r][c] is None:
                    m[r][c] = bool(stream[k]) != MASKS[mask](r, c)
                    k += 1
        up = not up
        col -= 2
    assert k == len(stream), (k, len(stream))
    return m


def penalty(m):
    total = 0
    lines = [list(r) for r in m] + [list(c) for c in zip(*m)]
    for line in lines:
        s = "".join("1" if v else "0" for v in line)
        run = 1
        for a, b in zip(s, s[1:] + "x"):
            if a == b:
                run += 1
            else:
                total += run - 2 if run >= 5 else 0
                run = 1
        total += 40 * sum(s.startswith(p, i) for i in range(SIZE) for p in ("10111010000", "00001011101"))
    total += 3 * sum(m[r][c] == m[r][c + 1] == m[r + 1][c] == m[r + 1][c + 1]
                     for r in range(SIZE - 1) for c in range(SIZE - 1))
    dark = sum(map(sum, m)) * 100 / SIZE ** 2
    return total + 10 * int(abs(dark - 50) / 5)


def write_png(path, m, scale=12, border=4):
    n = (SIZE + 2 * border) * scale
    rows = []
    for y in range(n):
        r = y // scale - border
        rows.append(b"\0" + bytes(
            0 if 0 <= r < SIZE and 0 <= x // scale - border < SIZE and m[r][x // scale - border] else 255
            for x in range(n)))

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", n, n, 8, 0, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b""))


if __name__ == "__main__":
    url, out = sys.argv[-2:]
    words = codewords(url)
    write_png(out, min((build(words, k) for k in range(8)), key=penalty))
    print("QR written:", out, "for", url)
