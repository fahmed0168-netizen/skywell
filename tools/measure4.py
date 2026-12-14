import numpy as np
from PIL import Image
import glob, sys
from collections import deque

files = sorted(glob.glob('/tmp/wk/frames/j*.png'))
F = [np.asarray(Image.open(f).convert('RGB')).astype(np.int16) for f in files]
H, W = F[0].shape[:2]

def comps(img, thr=95, minpx=120):
    dark = (img[:, :, 0] < thr) & (img[:, :, 1] < thr) & (img[:, :, 2] < thr)
    seen = np.zeros((H, W), bool)
    out = []
    for y in range(H):
        for x in range(W):
            if dark[y, x] and not seen[y, x]:
                q = deque([(y, x)]); seen[y, x] = True; pts = []
                while q:
                    cy, cx = q.popleft(); pts.append((cy, cx))
                    for dy in (-1, 0, 1):
                        for dx in (-1, 0, 1):
                            ny, nx = cy + dy, cx + dx
                            if 0 <= ny < H and 0 <= nx < W and dark[ny, nx] and not seen[ny, nx]:
                                seen[ny, nx] = True; q.append((ny, nx))
                if len(pts) < minpx:
                    continue
                ys = [p[0] for p in pts]; xs = [p[1] for p in pts]
                bw = max(xs) - min(xs) + 1; bh = max(ys) - min(ys) + 1
                out.append((len(pts), min(ys), max(ys), min(xs), max(xs), bw, bh))
    return out

# diagnostics on one frame: what do the dashed markers look like?
img = F[20]
dark = (img.sum(axis=2) < 330)
counts = dark.sum(axis=1)
top = np.argsort(counts)[::-1][:25]
print('darkest rows in frame 20 (row, dark-pixel count):')
print(', '.join('%d:%d' % (int(y), int(counts[y])) for y in sorted(top)))
print()
for i in (10, 20, 30):
    cs = comps(F[i])
    cs = [c for c in cs if 20 <= c[5] <= 70 and 20 <= c[6] <= 70]
    cs.sort(key=lambda c: -c[0])
    print('frame %d compact dark blobs (px, y0-y1, x0-x1, w, h):' % i)
    for c in cs[:6]:
        print('   %4d  y %3d-%3d  x %3d-%3d  %2dx%2d' % c)
