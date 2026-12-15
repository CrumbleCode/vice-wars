"""Make the README cover: python tools/cover.py <screenshot> <stacked logo.png>  ->  assets/cover.jpg (1280x860).

The crop keeps the game's HUD out of the picture; the logo sits centred above the car, on a darker sky.
"""
import pathlib
import sys

from PIL import Image, ImageChops, ImageEnhance, ImageFilter

W, H = 1280, 860
CROP = (278, 18, 1188, 629)  # between the minimap, the panel and the wanted stars

shot = Image.open(sys.argv[1]).convert("RGB").crop(CROP).resize((W, H), Image.LANCZOS)

# video compression left dark squares in this shot: cover them with the same surface next to them (box, x shift)
for box, dx in (((998, 508, 1078, 544), -150), ((1132, 530, 1236, 566), -190), ((1132, 442, 1234, 500), -100),
                ((1246, 442, 1280, 476), -215)):
    w, h = box[2] - box[0], box[3] - box[1]
    patch = shot.crop((box[0] + dx, box[1], box[2] + dx, box[3]))
    soft = Image.new("L", (w, h), 0)
    soft.paste(255, (4, 4, w if box[2] >= W else w - 4, h - 4))
    shot.paste(patch, box[:2], soft.filter(ImageFilter.GaussianBlur(2)))
shot = ImageEnhance.Color(shot).enhance(1.12)

# darker at the top, behind the logo; the car below stays bright
fade = Image.new("L", (1, H))
for row in range(H):
    fade.putpixel((0, row), int(255 * min(1.0, max(0.0, (row / H - 0.45) / 0.2))))
img = Image.composite(shot, ImageEnhance.Brightness(shot).enhance(0.55), fade.resize((W, H)))

logo = Image.open(sys.argv[2]).convert("RGBA")
solid = logo.getchannel("A").point(lambda a: 255 if a > 60 else 0)
logo = logo.crop(solid.getbbox())
lh = int(H * 0.60)
logo = logo.resize((logo.width * lh // logo.height, lh), Image.LANCZOS)
x, y = (W - logo.width) // 2, int(H * 0.02)

shadow = Image.new("L", (W, H), 0)
shadow.paste(logo.getchannel("A"), (x, y + 8))
shadow = ImageChops.multiply(shadow.filter(ImageFilter.GaussianBlur(18)), Image.new("L", (W, H), 215))
img.paste((10, 6, 22), (0, 0), shadow)
img.paste(logo, (x, y), logo)

out = pathlib.Path(__file__).resolve().parent.parent / "assets" / "cover.jpg"
img.save(out, quality=92)
print(out, img.size, "logo", logo.size)
