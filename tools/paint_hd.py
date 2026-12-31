"""The pictures of the game three times finer, for Windows: same drawings, same layout, so the models and the *_uv.h files of
src/gen fit both. Run by "build.ps1 hd" with Blender and CR_HD=3: paint_hd.py -- <folder> <MAIN or a place>."""
import os, re, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
assert os.environ.get("CR_HD") == "3"
import paint, paint_places
out, what = sys.argv[sys.argv.index("--") + 1:][:2]
out = os.path.abspath(out)
os.makedirs(out, exist_ok=True)
if what == "MAIN":
    paint.paint_all(out)
    seen, head, prefix = paint.UVS["atlas"], "atlas_uv.h", "UV_"
    paint.save(os.path.join(out, "sky_tokyo.png"), paint_places.np.concatenate([paint_places.sky("TOKYO", t) for t in paint_places.TIMES]))
else:
    paint_places.paint_one(out, what)
    seen, head, prefix = paint.UVS[what], "places_uv.h", "UV_%s_" % what
# the layout must be the one the models were built with
text = open(os.path.join(os.path.dirname(HERE), "src", "gen", head)).read()
known = {k: tuple(map(int, v.split(","))) for k, v in re.findall(r"#define %s(\w+) ([\d, ]+)" % prefix, text) if v.count(",") == 3}
wrong = [k for k, v in known.items() if k in seen and tuple(seen[k]) != v]
assert known and not wrong, "layout differs from src/gen: run build.ps1 models first: %s" % wrong[:5]
print("HD OK", what, len(known))
