"""Preview helper: put the approved concept and a render side by side (concept left, render right), same height.

  python tools/blender/run.py art/scripts/m3_compare.py --no-save -- <concept.jpg> <render.png> <out.png>
"""
import sys

import bpy
import numpy as np

a, b, out = sys.argv[sys.argv.index("--") + 1:][:3]


def load(path):
    im = bpy.data.images.load(path)
    w, h = im.size
    px = np.array(im.pixels[:], dtype=np.float32).reshape(h, w, 4)
    return px


def fit(px, h):
    H, W = px.shape[:2]
    w = int(round(W * h / H))
    ys = (np.arange(h) * H / h).astype(int)
    xs = (np.arange(w) * W / w).astype(int)
    return px[ys][:, xs]


A, Bm = load(a), load(b)
h = 768
A, Bm = fit(A, h), fit(Bm, h)
gap = np.ones((h, 8, 4), dtype=np.float32)
comb = np.concatenate([A, gap, Bm], axis=1)
im = bpy.data.images.new("cmp", comb.shape[1], h, alpha=False)
im.pixels = comb.ravel().tolist()
im.filepath_raw = out
im.file_format = "PNG"
im.save()
print("STUDIO: wrote", out)
