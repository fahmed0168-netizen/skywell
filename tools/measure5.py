import numpy as np
from PIL import Image
import glob
from collections import deque

files = sorted(glob.glob('/tmp/wk/frames/j*.png'))
F = [np.asarray(Image.open(f).convert('RGB')).astype(np.int16) for f in files]
H, W = F[0].shape[:2]

def blobs(img, thr=95, minpx=120):
    dark = (img[:, :, 0] < thr) & (img[:, :, 1] < thr) & (img[:, :, 2] < thr)
    dark[:30, :] = False
    seen = np.zeros((H, W), bool)
    out = []
    for y in range(30, H):
        for x in range(W):
            if dark[y, x] and not seen[y, x]:
                q = deque([(y, x)]); seen[y, x] = True; n = 0
                y0 = y1 = y; x0 = x1 = x
                while q:
                    cy, cx = q.popleft(); n += 1
                    if cy < y0: y0 = cy
                    if cy > y1: y1 = cy
                    if cx < x0: x0 = cx
                    if cx > x1: x1 = cx
                    for dy in (-1, 0, 1):
                        for dx in (-1, 0, 1):
                            ny, nx = cy + dy, cx + dx
                            if 0 <= ny < H and 0 <= nx < W and dark[ny, nx] and not seen[ny, nx]:
                                seen[ny, nx] = True; q.append((ny, nx))
                if n >= minpx:
                    out.append((n, y0, y1, x0, x1))
    return out

print('frame  ytop ybot  h   x0  x1  px')
prev = None
rows = []
for i, img in enumerate(F):
    cs = [c for c in blobs(img) if 18 <= c[4] - c[3] + 1 <= 60 and 25 <= c[2] - c[1] + 1 <= 90]
    if prev is not None:
        cs.sort(key=lambda c: abs(c[1] - prev))
    else:
        cs.sort(key=lambda c: -c[0])
    if cs:
        c = cs[0]; prev = c[1]
        rows.append((i, c[1], c[2], c[4] - c[3] + 1, c[0]))
        print('%3d  %4d %4d %3d  %3d %3d %4d' % (i, c[1], c[2], c[2] - c[1] + 1, c[3], c[4], c[0]))
    else:
        print('%3d   ----' % i)
np.save('/tmp/wk/track.npy', np.array(rows))
