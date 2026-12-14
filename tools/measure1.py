import numpy as np
from PIL import Image
import glob, os

files = sorted(glob.glob('/tmp/wk/frames/j*.png'))
print(len(files), 'frames')

# montage of three frames so I can find the character and its colours
pick = [files[10], files[40], files[70]]
ims = [Image.open(f).convert('RGB') for f in pick]
w, h = ims[0].size
sheet = Image.new('RGB', (w * 3, h))
for i, im in enumerate(ims):
    sheet.paste(im, (i * w, 0))
sheet = sheet.resize((w * 3, h), Image.NEAREST)
sheet.save('/downloads/clip_montage.png')
print('montage', sheet.size)

# a first guess at the character mask: the monkey is brown/tan, which nothing else in the
# jungle scene is (foliage green, sky orange, pegs orange-red, rails black)
def mask(im):
    a = np.asarray(im).astype(np.int16)
    r, g, b = a[:, :, 0], a[:, :, 1], a[:, :, 2]
    brown = (r > 110) & (r < 200) & (g > 60) & (g < 140) & (b < 110) & (r - b > 45) & (r - g > 30)
    return brown

for f in files[:3] + files[60:63]:
    im = Image.open(f).convert('RGB')
    m = mask(im)
    ys, xs = np.nonzero(m)
    print(os.path.basename(f), 'pixels', len(xs), 'bbox', (xs.min(), ys.min(), xs.max(), ys.max()) if len(xs) else None)
