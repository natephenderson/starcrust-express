"""Compose T-144 preview sheets from renders (Blender-python for image IO). Usage: -- <previews dir>"""
import os, sys
import bpy, numpy as np
d = os.path.abspath(sys.argv[sys.argv.index("--") + 1])
ref = os.path.join(os.path.dirname(os.path.dirname(d)), "..", "art", "reference", "crust_bucket")
ref = os.path.abspath(os.path.join(d, "..", "..", "..", "art", "reference", "crust_bucket"))
def load(p):
    im = bpy.data.images.load(p); w, h = im.size
    return np.array(im.pixels[:], np.float32).reshape(h, w, 4)[:, :, :3]
def fit(a, h):
    H, W = a.shape[:2]; w = int(W * h / H)
    return a[(np.arange(h) * H / h).astype(int)][:, (np.arange(w) * W / w).astype(int)]
def save(a, name):
    a = a[::1]; im = bpy.data.images.new(name, a.shape[1], a.shape[0], alpha=False)
    rgba = np.ones((a.shape[0], a.shape[1], 4), np.float32); rgba[..., :3] = a
    im.pixels.foreach_set(rgba.ravel()); im.filepath_raw = os.path.join(d, name); im.file_format = "PNG"; im.save()
def row(imgs, h=700):
    gap = np.ones((h, 10, 3), np.float32)
    out = []
    for i in imgs:
        out += [fit(i, h), gap]
    return np.concatenate(out[:-1], axis=1)
# view crops of the renders (concept framing)
for v, c in (("front34", "bucket_front34.jpg"), ("rear34", "bucket_rear34.jpg")):
    save(row([load(os.path.join(ref, c)), load(os.path.join(d, f"tex_{v}.png")), load(os.path.join(d, f"old_{v}.png"))]),
         f"compare_{v}_concept_textured_old.png")
# gameplay distance: 1:1 crop and 3x nearest-neighbour zoom of the same crop, textured vs current
def crop(a): return a[1080 - 700:1080 - 380, 700:1220]   # array rows are bottom-up
t, f = load(os.path.join(d, "tex_game.png")), load(os.path.join(d, "old_game.png"))
ct, cf = crop(t), crop(f)
z = lambda a: np.kron(a, np.ones((2, 2, 1), np.float32))
gap = np.ones((ct.shape[0] * 2, 10, 3), np.float32)
save(np.concatenate([z(cf), gap, z(ct)], axis=1), "gameplay_distance_old_vs_textured_2x.png")
save(t, "gameplay_distance_textured_1080p.png")
