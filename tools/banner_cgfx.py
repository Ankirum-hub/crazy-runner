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
from cgfx.shared import StringTable
from cgfx.sobj import BillboardMode, BoneFlag

src, dst = sys.argv[1:3] if len(sys.argv) > 2 else (os.path.join(ROOT, "build", "banner3d.glb"), os.path.join(ROOT, "build", "banner.cgfx"))
plain_txob = pycgfx.swizzler.to_txob


def to_txob(im):
    alpha = {v for v, n in enumerate(im.getchannel("A").histogram()) if n} if im.mode == "RGBA" else {255}
    return plain_txob(im, TextureFormat.RGB565 if alpha == {255} else TextureFormat.RGBA5551 if alpha == {0, 255} else TextureFormat.RGBA4)


pycgfx.swizzler.to_txob = to_txob
cgfx = pycgfx.convert_gltf(gltflib.GLTF.load(src, load_file_resources=True))
model = cgfx.data.models["COMMON"]
# pycgfx sorts the bones (see-through ones last) but keeps the search tree of the old order, so the console cannot find them by name
model.skeleton.bones.dict.regenerate()
for name in model.materials:
    for stage in model.materials[name].fragment_shader.texture_combiners[1:3]:
        stage.src_rgb, stage.src_alpha, stage.combine_rgb, stage.combine_alpha = 0xFFF, 0xFFF, 0, 0  # hand on the stage before
# the HOME menu turns every 3D banner around; the back of this one is empty, so it keeps facing the player
for name in model.skeleton.bones:
    bone = model.skeleton.bones[name]
    bone.billboard_mode = BillboardMode.ScreenViewpoint
    bone.flags = BoneFlag.IsNeedRendering | BoneFlag.IsLocalMatrixCalculate | BoneFlag.IsWorldMatrixCalculate
for shape in model.shapes.data.contents:
    for a in shape.vertex_attributes.data.contents:
        if a.usage == VertexAttributeUsage.Color and a.format_type == DataType.UByte:
            a.scale = 1 / 255


# The HOME menu of a real console freezes when a texture does not start at a multiple of 128 bytes in the file (pycgfx issue 2);
# pycgfx itself only aligns to 16, so the file is laid out here.
class Aligned(StringTable):
    @staticmethod
    def correct(b):
        return b + b"\0" * (-len(b) % 128)

    def prepare(self, offset):
        self.offset, self.padding = offset, 0
        return offset + self.total


strings, imag = StringTable(), Aligned()
offset = strings.prepare(cgfx.prepare(0, strings, imag))
gap = -(offset + 8) % 128
strings.padding += gap
strings.total += gap
offset += gap
cgfx.data.section_size = offset - cgfx.data.offset
cgfx.header.nr_blocks = 2
cgfx.header.file_size = imag.prepare(offset + 8)
data = cgfx.write(strings, imag) + strings.write()
assert len(data) == offset
data += b"IMAG" + imag.size().to_bytes(4, "little") + imag.write()
assert len(data) == cgfx.header.file_size
for t in cgfx.data.textures.data.contents if hasattr(cgfx.data.textures, "data") else [cgfx.data.textures[n] for n in cgfx.data.textures]:
    at = imag.get(t.pixel_based_image.data)
    assert at % 128 == 0 and data[at:at + 64] == t.pixel_based_image.data[:64], (t.name, at)
    print("TEXTURE", t.name, "%dx%d" % (t.width, t.height), "at", at)
if len(data) > 0x80000:
    sys.exit("the banner is too large for the HOME menu: %d bytes, 524288 at most" % len(data))
open(dst, "wb").write(data)
print("OK", dst, len(data), "bytes of 524288")
