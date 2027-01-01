"""Makes docs/page/cards.webp, the ten cards of README.md in one picture, from docs/cards (made by tools/paint_cards.py).
Usage: python3 tools/paint_page.py     Needs pillow. Run it again when a card changes. The secret card stays out."""
import os
from PIL import Image, ImageDraw
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CARDS = "school office racer maid hakama idol designer princess kimono rabbit".split()
W, H, GAP, R = 310, 465, 32, 22  # about twice the size they have on the page

corners = Image.new("L", (W * 4, H * 4), 0)
ImageDraw.Draw(corners).rounded_rectangle([0, 0, W * 4 - 1, H * 4 - 1], R * 4, fill=255)
corners = corners.resize((W, H), Image.LANCZOS)
sheet = Image.new("RGBA", (5 * W + 4 * GAP, 2 * H + GAP), (0, 0, 0, 0))
for i, key in enumerate(CARDS):
    im = Image.open(os.path.join(ROOT, "docs/cards", key + ".jpg")).convert("RGB").resize((W, H), Image.LANCZOS)
    sheet.paste(im, (i % 5 * (W + GAP), i // 5 * (H + GAP)), corners)
sheet.save(os.path.join(ROOT, "docs/page/cards.webp"), quality=84, method=6)
