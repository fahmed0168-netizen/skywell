import numpy as np
from PIL import Image
import glob, os, sys

files = sorted(glob.glob('/tmp/wk/frames/j*.png'))
F = [np.asarray(Image.open(f).convert('RGB')).astype(np.int16) for f in files]
H, W = F[0].shape[:2]
print('frames', len(F), 'size', W, H)

# --- template: the monkey, cropped by hand from frame 11 after looking at the montage ---
t0 = F[10]
ty0, ty1, tx0, tx1 = 283, 330, 205, 258
tmpl = t0[ty0:ty1, tx0:tx1]
TH, TW = tmpl.shape[:2]
print('template', TW, TH)

def find_char(img, prev=None):
    # search a window around the previous position, else the whole frame
    if prev is None:
        ys, xs = 0, 0
        y1, x1 = H - TH, W - TW
    else:
        ys = max(0, prev[0] - 90); xs = max(0, prev[1] - 90)
        y1 = min(H - TH, prev[0] + 90); x1 = min(W - TW, prev[1] + 90)
    best = None; bestd = 1e18
    sub = img[ys:y1 + TH, xs:x1 + TW]
    for y in range(0, sub.shape[0] - TH, 2):
        for x in range(0, sub.shape[1] - TW, 2):
            d = np.abs(sub[y:y + TH, x:x + TW] - tmpl).sum()
            if d < bestd:
                bestd = d; best = (ys + y, xs + x)
    # refine at full resolution around the coarse hit
    cy, cx = best
    for y in range(max(0, cy - 3), min(H - TH, cy + 4)):
        for x in range(max(0, cx - 3), min(W - TW, cx + 4)):
            d = np.abs(img[y:y + TH, x:x + TW] - tmpl).sum()
            if d < bestd:
                bestd = d; best = (y, x)
    return best, bestd

# --- the 10 m dashed markers: rows with a run of near-black dashes across the width ---
def marker_rows(img):
    dark = (img.sum(axis=2) < 200)
    counts = dark.sum(axis=1)
    rows = [y for y in range(H) if counts[y] > 45]
    groups = []
    for y in rows:
        if groups and y - groups[-1][-1] <= 2:
            groups[-1].append(y)
        else:
            groups.append([y])
    return [int(np.mean(g)) for g in groups if len(g) <= 6]

pos = None
rows = []
for i, img in enumerate(F):
    p, d = find_char(img, pos)
    pos = p
    rows.append((i, p[0], p[1], d, marker_rows(img)))

print('frame  charY charX  score  markers')
for r in rows:
    print('%3d  %5d %5d  %6d  %s' % (r[0], r[1], r[2], r[3], r[4]))
np.save('/tmp/wk/char_track.npy', np.array([[r[0], r[1], r[2]] for r in rows]))
