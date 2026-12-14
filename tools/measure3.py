import numpy as np
from PIL import Image
import glob

files = sorted(glob.glob('/tmp/wk/frames/j*.png'))
F = [np.asarray(Image.open(f).convert('RGB')).astype(np.int16) for f in files]
H, W = F[0].shape[:2]

def char_center(img):
    r, g, b = img[:, :, 0], img[:, :, 1], img[:, :, 2]
    # the monkey's tan fur: a narrow band nothing else in the scene shares
    m = (r > 150) & (r < 210) & (g > 105) & (g < 145) & (b > 60) & (b < 115) & (r - b > 55)
    ys, xs = np.nonzero(m)
    if len(xs) < 25:
        return None
    # largest cluster by median filtering: keep pixels near the median of the biggest blob
    med_y, med_x = np.median(ys), np.median(xs)
    keep = (np.abs(ys - med_y) < 45) & (np.abs(xs - med_x) < 45)
    ys, xs = ys[keep], xs[keep]
    if len(xs) < 20:
        return None
    return float(np.mean(ys)), float(np.mean(xs)), len(xs)

def marker_rows(img):
    dark = (img.sum(axis=2) < 240)
    counts = dark.sum(axis=1)
    rows = [y for y in range(H) if counts[y] > 60]
    groups = []
    for y in rows:
        if groups and y - groups[-1][-1] <= 2:
            groups[-1].append(y)
        else:
            groups.append([y])
    return [float(np.mean(g)) for g in groups if len(g) <= 8]

track = []
marks = []
for i, img in enumerate(F):
    c = char_center(img)
    track.append(c)
    marks.append(marker_rows(img))

# px per metre: consecutive dashed markers are exactly 10 m apart in the world
gaps = []
for rows in marks:
    for a, b in zip(rows, rows[1:]):
        d = b - a
        if 40 < d < 400:
            gaps.append(d)
gaps = np.array(gaps)
print('marker gaps (px) : median %.1f  mean %.1f  n=%d' % (np.median(gaps), gaps.mean(), len(gaps)))
print('=> pixels per metre: %.2f  (10 m = %.1f px)' % (np.median(gaps) / 10.0, np.median(gaps)))

print('\nframe  charY  charX  npx   markers')
for i, (c, m) in enumerate(zip(track, marks)):
    if c:
        print('%3d  %6.1f %6.1f %4d  %s' % (i, c[0], c[1], c[2], ['%.0f' % x for x in m]))
    else:
        print('%3d   ----            %s' % (i, ['%.0f' % x for x in m]))
