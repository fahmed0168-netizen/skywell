from PIL import Image
im = Image.open('/tmp/skyshots/climb-08.png')
w, h = im.size
crop = im.crop((0, h - 60, 700, h)).resize((1400, 120), Image.NEAREST)
crop.save('/downloads/crop_bottom.png')
print(crop.size)
