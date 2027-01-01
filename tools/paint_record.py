"""Cuts the face of Hinata shown when the best score is beaten (src/core/record_view.h) out of art/record.jpg: a square of it,
made smaller, nothing drawn over it. art/record.jpg was made for this game with ChatGPT.
Usage: python3 tools/paint_record.py [new picture]     Needs pillow. Another picture needs another CUT.
Makes src/gen/record_face.png and its .t3s list for the console."""
import os, sys
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
at = lambda *p: os.path.join(ROOT, *p)
CUT = (40, 60, 1000, 1020)  # left, top, right, bottom in a picture of 1122 x 1402
if len(sys.argv) > 1: Image.open(sys.argv[1]).convert("RGB").save(at("art/record.jpg"), quality=93, subsampling=0)
Image.open(at("art/record.jpg")).convert("RGB").crop(CUT).resize((512, 512), Image.LANCZOS).save(at("src/gen/record_face.png"), optimize=True)
open(at("src/platform/n3ds/gfx/record_face.t3s"), "w").write("-f etc1 -q high -m triangle ../../../gen/record_face.png\n")
