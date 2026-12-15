"""Draws what tests/sim.cpp "look" wrote: python tests/draw_shot.py <folder with shot-*.tsv>  ->  shot-*.png (needs Pillow).

The overlay's font is taken to be Segoe UI; sizes are those measured on a screenshot of the game.
"""
import pathlib
import sys
from PIL import Image, ImageDraw, ImageFont

W, H = 1920, 1080
for tsv in sorted(pathlib.Path(sys.argv[1]).glob("shot-*.tsv")):
    img = Image.new("RGBA", (W, H), (120, 140, 150, 255))
    for line in tsv.read_text(encoding="utf-8", errors="replace").splitlines():
        f = line.split("\t")
        layer = Image.new("RGBA", (W, H))
        d = ImageDraw.Draw(layer)
        rgba = tuple(bytes.fromhex(f[5]))
        if f[0] == "R":
            x, y, w, h = map(float, f[1:5])
            if w <= 0 or h <= 0:
                continue
            d.rectangle([round(x * W), round(y * H), round((x + w) * W) - 1, round((y + h) * H) - 1], fill=rgba)
        else:
            x, y, size = map(float, f[1:4])
            font = ImageFont.truetype("segoeui.ttf", round(size * H))
            d.text((x * W, y * H), f[6], font=font, fill=rgba, anchor="lmr"[int(f[4])] + "a")
        img = Image.alpha_composite(img, layer)
    img.convert("RGB").save(tsv.with_suffix(".png"))
    print(tsv.with_suffix(".png"))
