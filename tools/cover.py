"""Make the cover images: python tools/cover.py <screenshot> <stacked logo.png>

assets/cover.jpg   1280x720 (16:9), first image in aVIary
assets/social.jpg  1280x640 (2:1), GitHub's social preview (Settings > General > Social preview)

The crops keep the game's HUD out of the picture; the logo sits centred above the car, on a darker sky.
"""
import pathlib
import sys

from PIL import Image, ImageChops, ImageEnhance, ImageFilter

ASSETS = pathlib.Path(__file__).resolve().parent.parent / "assets"
# name, size, crop in the screenshot, logo height and top (share of the image), where the dark top ends
COVERS = (
    ("cover.jpg", (1280, 720), (278, 67, 1278, 629), 0.57, 0.02, 0.45),
    ("social.jpg", (1280, 640), (278, 112, 1280, 613), 0.54, 0.025, 0.42),
)
# video compression left dark squares in this shot: covered with the same surface next to them (box, x shift)
PATCHES = (((987, 379, 1045, 405), -107), ((1083, 395, 1157, 420), -135), ((1083, 332, 1156, 374), -71),
           ((1164, 330, 1240, 386), -152))

source = Image.open(sys.argv[1]).convert("RGB")
for box, dx in PATCHES:
    w, h = box[2] - box[0], box[3] - box[1]
    patch = source.crop((box[0] + dx, box[1], box[2] + dx, box[3]))
    soft = Image.new("L", (w, h), 0)
    soft.paste(255, (3, 3, w - 3, h - 3))
    source.paste(patch, box[:2], soft.filter(ImageFilter.GaussianBlur(1.5)))

mark = Image.open(sys.argv[2]).convert("RGBA")
mark = mark.crop(mark.getchannel("A").point(lambda a: 255 if a > 60 else 0).getbbox())

for name, (W, H), crop, height, top, dark in COVERS:
    shot = ImageEnhance.Color(source.crop(crop).resize((W, H), Image.LANCZOS)).enhance(1.12)
    fade = Image.new("L", (1, H))
    for row in range(H):
        fade.putpixel((0, row), int(255 * min(1.0, max(0.0, (row / H - dark) / 0.2))))
    img = Image.composite(shot, ImageEnhance.Brightness(shot).enhance(0.55), fade.resize((W, H)))

    lh = int(H * height)
    logo = mark.resize((mark.width * lh // mark.height, lh), Image.LANCZOS)
    x, y = (W - logo.width) // 2, int(H * top)
    shadow = Image.new("L", (W, H), 0)
    shadow.paste(logo.getchannel("A"), (x, y + 8))
    shadow = ImageChops.multiply(shadow.filter(ImageFilter.GaussianBlur(18)), Image.new("L", (W, H), 215))
    img.paste((10, 6, 22), (0, 0), shadow)
    img.paste(logo, (x, y), logo)
    img.save(ASSETS / name, quality=92)
    print(name, img.size, "logo", logo.size, (ASSETS / name).stat().st_size // 1024, "KB")
