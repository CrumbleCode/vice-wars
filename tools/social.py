"""Make GitHub's social preview: python tools/social.py <stacked logo.png>  ->  assets/social.png (1280x640)

An invented street map at night with turf circles in the mod's colours, the logo exactly in the middle. Everything
that matters stays inside GitHub's safe area (80 px from every edge). Upload it at Settings > General > Social preview.
"""
import pathlib
import random
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

W, H, SAFE, S = 1280, 640, 80, 2  # S: drawn at twice the size, for smooth edges
TURQUOISE, PINK = (34, 229, 212), (255, 46, 136)
rnd = random.Random(7)

# the map: city blocks on a big square, then turned and cut to size
side = 1800 * S
city = Image.new("RGB", (side, side), (13, 10, 30))
d = ImageDraw.Draw(city)


def cuts(lo, hi):
    out, at, n = [], 0, 0
    while at < side:
        size = rnd.randint(lo, hi) * S
        out.append((at, at + size))
        n += 1
        at += size + (20 if n % 4 == 0 else 9) * S  # every fourth street is an avenue
    return out


for x0, x1 in cuts(70, 120):
    for y0, y1 in cuts(44, 76):
        base = rnd.choice(((30, 23, 62), (34, 26, 70), (27, 21, 56)))
        if rnd.random() < 0.07:
            base = (22, 52, 62)  # a park
        d.rounded_rectangle((x0, y0, x1, y1), 4 * S, fill=base)
        if base[1] < 40:  # buildings
            for _ in range(rnd.randint(2, 5)):
                bx, by = rnd.randint(x0 + 6 * S, x1 - 26 * S), rnd.randint(y0 + 6 * S, y1 - 20 * S)
                d.rectangle((bx, by, bx + rnd.randint(12, 22) * S, by + rnd.randint(9, 15) * S),
                            fill=tuple(c + 11 for c in base))
city = city.rotate(17, Image.BICUBIC)
left, top = (side - W * S) // 2, (side - H * S) // 2
img = city.crop((left, top, left + W * S, top + H * S))

# the turfs
for x, y, r, colour in ((150, 150, 105, TURQUOISE), (95, 450, 92, PINK), (330, 585, 80, TURQUOISE),
                        (1125, 120, 98, PINK), (1180, 400, 108, TURQUOISE), (940, 590, 84, PINK), (600, 25, 76, PINK)):
    box = [c * S for c in (x - r, y - r, x + r, y + r)]
    glow = Image.new("L", img.size, 0)
    ImageDraw.Draw(glow).ellipse(box, outline=255, width=9 * S)
    glow = glow.filter(ImageFilter.GaussianBlur(11 * S))
    fill = Image.new("L", img.size, 0)
    ImageDraw.Draw(fill).ellipse(box, fill=78, outline=235, width=3 * S)
    img.paste(colour, (0, 0), ImageChops.lighter(fill, glow.point(lambda a: a * 7 // 10)))
img = img.resize((W, H), Image.LANCZOS)

# the logo: as big as the safe area allows with some air, centred on what you see of it
logo = Image.open(sys.argv[1]).convert("RGBA")
logo = logo.crop(logo.getchannel("A").point(lambda a: 255 if a > 60 else 0).getbbox())
lh = H - 2 * SAFE - 30
logo = logo.resize((logo.width * lh // logo.height, lh), Image.LANCZOS)
x, y = (W - logo.width) // 2, (H - lh) // 2
for blur, strength in ((70, 235), (14, 200)):  # a wide dark pool, then a tight shadow
    dark = Image.new("L", (W, H), 0)
    dark.paste(logo.getchannel("A"), (x, y))
    if blur > 20:
        dark = dark.filter(ImageFilter.MaxFilter(41))
    dark = dark.filter(ImageFilter.GaussianBlur(blur))
    img.paste((9, 6, 22), (0, 0), dark.point(lambda a, k=strength: a * k // 255))
img.paste(logo, (x, y), logo)

out = pathlib.Path(__file__).resolve().parent.parent / "assets" / "social.png"
img.save(out, optimize=True)
print(img.size, "logo", (x, y, x + logo.width, y + lh), out.stat().st_size // 1024, "KB")
