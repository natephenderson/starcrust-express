"""Put a concept image next to its render (T-107 previews).
  python tools/blender/run.py art/scripts/T107_compose.py --no-save -- <out.png> <concept.png> <x0,y0,x1,y1 or full> <render.png> [<render2.png>]
Crop box is in top-left pixel coordinates. Output height 720.
"""
import sys

import bpy
import numpy as np

a = sys.argv[sys.argv.index("--") + 1:]
out, concept, box, renders = a[0], a[1], a[2], a[3:]
H = 720


def load(path):
    im = bpy.data.images.load(path)
    w, h = im.size
    arr = np.array(im.pixels[:], dtype=np.float32).reshape(h, w, 4)[::-1]   # top-down
    return arr


def fit(arr):
    h, w = arr.shape[:2]
    nw = int(round(w * H / h))
    im = bpy.data.images.new("t", nw, H, alpha=True)
    src = bpy.data.images.new("s", w, h, alpha=True)
    src.pixels = arr[::-1].ravel()
    src.scale(nw, H)
    res = np.array(src.pixels[:], dtype=np.float32).reshape(H, nw, 4)[::-1]
    return res


c = load(concept)
if box != "full":
    x0, y0, x1, y1 = [int(v) for v in box.split(",")]
    c = c[y0:y1, x0:x1]
parts = [fit(c)] + [fit(load(r)) for r in renders]
sheet = np.concatenate(parts, axis=1)
img = bpy.data.images.new("out", sheet.shape[1], H, alpha=True)
img.pixels = sheet[::-1].ravel()
img.filepath_raw = out
img.file_format = "PNG"
img.save()
print("STUDIO: wrote", out)
