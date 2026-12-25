"""Pictures of the rare itasha cars of the traffic, for the main atlas: ITASHA_SIDE_n (192x48), ITASHA_BONNET_n (64x64)
and ITASHA_REAR_n (64x32, rear window), n = 1, 2. The drawings come from tools/liveries/traffic.py."""
import os
import bpy
import numpy as np
from paint import cell, SS

HERE = os.path.dirname(os.path.abspath(__file__))


def paint(rear=True):
    for i in (1, 2):
        for n, w, h in (("side", 192, 48), ("bonnet", 64, 64)) + ((("rear", 64, 32),) if rear else ()):
            im = bpy.data.images.load(os.path.join(HERE, "liveries", "traffic", f"{n}_{i}.png"))
            assert tuple(im.size) == (w * SS, h * SS), im.name
            px = np.empty(w * h * SS * SS * 4, np.float32)
            im.pixels.foreach_get(px)
            bpy.data.images.remove(im)
            c = cell(f"ITASHA_{n.upper()}_{i}", w, h)
            c.px[...] = px.reshape(h * SS, w * SS, 4)[::-1]
            c.px[..., :3] *= 255
