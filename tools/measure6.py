import numpy as np
from PIL import Image
import glob

files = sorted(glob.glob('/tmp/wk/frames/j*.png'))
F = [np.asarray(Image.open(f).convert('RGB')).astype(np.int16) for f in files]
H, W = F[0].shape[:2]

# exact character box read off the grid overlay of frame 40: x 155-196, y 281-317
tmpl = F[40][281:318, 155:197]
TH, TW = tmpl.shape[:2]
print('template %dx%d from frame 40 at (155,281)' % (TW, TH))

def match(img, prev=None, win=75):
    if prev is None:
        y0, y1, x0, x1 = 0, H - TH, 0, W - TW
    else:
        y0 = max(0, prev[0] - win); y1 = min(H - TH, prev[0] + win)
        x0 = max(0, prev[1] - win); x1 = min(W - TW, prev[1] + win)
    sub = img[y0:y1 + TH, x0:x1 + TW]
    # vectorised SSD over a 1px grid
    best = None; bd = 1e18
    for y in range(0, sub.shape[0] - TH + 1):
        band = sub[y:y + TH]
        diff = np.abs(band[:, :, None, :] - tmpl[None, :, :, :]).sum(axis=(1, 3)) if False else None
        # cheaper: sliding window sum of abs diff via cumulative trick per row
        d = np.abs(band[None, :, :] if False else 0)
    # straightforward loop (frames are small)
    for y in range(0, sub.shape[0] - TH + 1):
        for x in range(0, sub.shape[1] - TW + 1, 1):
            dd = np.abs(sub[y:y + TH, x:x + TW] - tmpl).sum()
            if dd < bd:
                bd = dd; best = (y0 + y, x0 + x)
    return best, bd

pos = None
rows = []
for i, img in enumerate(F):
    if i == 40:
        p, d = (281, 155), 0
    else:
        p, d = match(img, pos)
    pos = p
    rows.append((i, p[0], p[1], int(d)))
    print('%3d  ytop %4d  ybot %4d  ymid %6.1f  xmid %6.1f  score %8d' % (i, p[0], p[0] + TH, p[0] + TH / 2.0, p[1] + TW / 2.0, d))
np.save('/tmp/wk/track.npy', np.array(rows))
