# build/banner3d.glb -> build/banner.cgfx, with pycgfx (https://github.com/skyfloogle/pycgfx, MIT), which must be in the folder PYCGFX.
#   python tools/banner_cgfx.py [in.glb out.cgfx]
# pycgfx lights every material; here the light is already in the vertex colours, so its lamps are taken out.
import os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.environ.get("PYCGFX") or os.path.join(os.path.expanduser("~"), "CrazyRunnerTools", "pycgfx"))
sys.dont_write_bytecode = True
import gltflib
import main as pycgfx
from cgfx.primitives import VertexAttributeUsage, DataType
from cgfx.txob import TextureFormat

src, dst = sys.argv[1:3] if len(sys.argv) > 2 else (os.path.join(ROOT, "build", "banner3d.glb"), os.path.join(ROOT, "build", "banner.cgfx"))
plain_txob = pycgfx.swizzler.to_txob


def to_txob(im):
    alpha = {v for v, n in enumerate(im.getchannel("A").histogram()) if n} if im.mode == "RGBA" else {255}
    return plain_txob(im, TextureFormat.RGB565 if alpha == {255} else TextureFormat.RGBA5551 if alpha == {0, 255} else TextureFormat.RGBA4)


pycgfx.swizzler.to_txob = to_txob
cgfx = pycgfx.convert_gltf(gltflib.GLTF.load(src, load_file_resources=True))
model = cgfx.data.models["COMMON"]
for name in model.materials:
    for stage in model.materials[name].fragment_shader.texture_combiners[1:3]:
        stage.src_rgb, stage.src_alpha, stage.combine_rgb, stage.combine_alpha = 0xFFF, 0xFFF, 0, 0  # hand on the stage before
for shape in model.shapes.data.contents:
    for a in shape.vertex_attributes.data.contents:
        if a.usage == VertexAttributeUsage.Color and a.format_type == DataType.UByte:
            a.scale = 1 / 255
data = pycgfx.write(cgfx)
if len(data) > 0x80000:
    sys.exit("the banner is too large for the HOME menu: %d bytes, 524288 at most" % len(data))
open(dst, "wb").write(data)
print("OK", dst, len(data), "bytes of 524288")
