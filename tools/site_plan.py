"""The floor plan behind the turf map on the website: python -I tools/site_plan.py  ->  docs/map/plan.json

An abstract map in the mod's own style, drawn from data we may use: the land is grown from the places in
docs/map/world.json (gtadb.org, CC BY 4.0) and the Key Lento outline in docs/map/keys.png; every turf becomes an
area (the part of the land nearer to it than to any other turf, up to a reach) instead of a circle, and every
district the land its turfs cover. Nothing here comes from the game's own map.

tools/site_map.py runs this at its end, so one command keeps the site's map the map in the game.
"""
import array
import sys
import json
import math
import pathlib

from PIL import Image, ImageDraw, ImageFilter

root = pathlib.Path(__file__).resolve().parent.parent
mapdir = root / "docs" / "map"
sys.setrecursionlimit(1 << 16)
C = 10  # world units per cell
REACH = 150  # how far past its own radius a turf's area may reach


def chain(edges):
    """Directed unit edges on the cell lattice -> closed loops of points."""
    out = {}
    for a, b in edges:
        out.setdefault(a, []).append(b)
    loops = []
    while out:
        start = next(iter(out))
        loop, at = [start], start
        while True:
            nxt = out[at].pop()
            if not out[at]:
                del out[at]
            if nxt == start:
                break
            loop.append(nxt)
            at = nxt
            if at not in out:  # should not happen on a closed boundary
                break
        loops.append(loop)
    return loops


def boundary(inside, x0, y0, x1, y1):
    """Edges around the cells (x, y) in [x0, x1) x [y0, y1) for which inside(x, y) holds; clockwise on screen."""
    edges = []
    for y in range(y0, y1):
        for x in range(x0, x1):
            if not inside(x, y):
                continue
            if not inside(x, y - 1):
                edges.append(((x, y), (x + 1, y)))
            if not inside(x + 1, y):
                edges.append(((x + 1, y), (x + 1, y + 1)))
            if not inside(x, y + 1):
                edges.append(((x + 1, y + 1), (x, y + 1)))
            if not inside(x - 1, y):
                edges.append(((x, y + 1), (x, y)))
    return chain(edges)


def area(p):
    return abs(sum(p[i][0] * p[i - 1][1] - p[i - 1][0] * p[i][1] for i in range(len(p)))) / 2


def rdp(p, eps):
    if len(p) < 3:
        return p
    a, b = p[0], p[-1]
    dx, dy = b[0] - a[0], b[1] - a[1]
    n = math.hypot(dx, dy) or 1e-9
    best, bi = -1, 0
    for i in range(1, len(p) - 1):
        d = abs(dy * (p[i][0] - a[0]) - dx * (p[i][1] - a[1])) / n
        if d > best:
            best, bi = d, i
    if best <= eps:
        return [a, b]
    return rdp(p[:bi + 1], eps)[:-1] + rdp(p[bi:], eps)


def corners(loop):
    """Drop the points in the middle of straight runs."""
    n = len(loop)
    return [loop[i] for i in range(n)
            if (loop[i][0] - loop[i - 1][0], loop[i][1] - loop[i - 1][1]) != (loop[(i + 1) % n][0] - loop[i][0], loop[(i + 1) % n][1] - loop[i][1])]


def simplify(loop, eps):
    loop = corners(loop)
    if len(loop) < 4:
        return loop
    # split the ring at its two farthest-apart corners so RDP has fixed ends
    i = max(range(len(loop)), key=lambda k: (loop[k][0] - loop[0][0]) ** 2 + (loop[k][1] - loop[0][1]) ** 2)
    return rdp(loop[:i + 1], eps)[:-1] + rdp(loop[i:] + [loop[0]], eps)[:-1]


def smooth(p):
    """A closed loop as a smooth path: through the middles of the sides, with the corners as control points."""
    if len(p) < 3:
        return ""
    mid = lambda a, b: ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)  # noqa: E731
    out = "M" + PT(mid(p[-1], p[0]))
    for i in range(len(p)):
        out += "Q" + PT(p[i]) + " " + PT(mid(p[i], p[(i + 1) % len(p)]))
    return out + "Z"


PT = None


def main():
    turfs = json.loads((mapdir / "turfs.json").read_text(encoding="utf-8"))
    world = json.loads((mapdir / "world.json").read_text(encoding="utf-8"))
    dots, keys = world["dots"], world["keys"]
    xs = [p[0] for p in dots] + [t["x"] for t in turfs]
    ys = [p[1] for p in dots] + [t["y"] for t in turfs]
    X0, Y1 = min(xs) - 500, max(ys) + 500
    W, H = int((max(xs) + 500 - X0) / C), int((Y1 - (min(ys) - 500)) / C)
    cx = lambda x: (x - X0) / C  # noqa: E731
    cy = lambda y: (Y1 - y) / C  # noqa: E731
    global PT
    PT = lambda p: f"{round(X0 + p[0] * C)} {round(p[1] * C - Y1)}"  # noqa: E731  cell -> svg (x, -y)

    # the land: the places, grown and smoothed, the turfs, and Key Lento as drawn by hand
    im = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(im)
    for x, y in dots:
        r = 15
        d.ellipse((cx(x) - r, cy(y) - r, cx(x) + r, cy(y) + r), fill=255)
    for t in turfs:
        if not t["water"]:
            r = (t["r"] + 70) / C
            d.ellipse((cx(t["x"]) - r, cy(t["y"]) - r, cx(t["x"]) + r, cy(t["y"]) + r), fill=255)
    im = im.filter(ImageFilter.GaussianBlur(18)).point(lambda v: 255 if v > 70 else 0)
    ImageDraw.floodfill(im, (0, 0), 128)  # the sea is what the edge reaches: lakes in the land are land
    im = im.point(lambda v: 0 if v == 128 else 255)
    k = Image.open(mapdir / "keys.png").convert("RGBA")
    kw, kh = k.size
    sx, sy = (keys["x1"] - keys["x0"]) / kw, (keys["y1"] - keys["y0"]) / kh
    kp = k.load()
    d = ImageDraw.Draw(im)
    d.rectangle((cx(keys["x0"]), cy(keys["y1"]), cx(keys["x1"]), cy(keys["y0"])), fill=0)  # Key Lento: the drawn outline
    for j in range(kh):
        for i in range(kw):
            px = kp[i, j]
            if px[3] and px[:3] != (28, 58, 92):
                x, y = keys["x0"] + i * sx, keys["y1"] - j * sy
                d.rectangle((cx(x), cy(y), cx(x + sx), cy(y - sy)), fill=255)
    im = im.filter(ImageFilter.GaussianBlur(3)).point(lambda v: 255 if v > 127 else 0)
    land = im.tobytes()
    on = lambda x, y: 0 <= x < W and 0 <= y < H and land[y * W + x] > 0  # noqa: E731

    loops = [l for l in boundary(on, 0, 0, W, H) if area(l) > 900]  # no crumbs of islands
    land_d = "".join(smooth(simplify(l, 1.0)) for l in loops)

    # every turf an area: the cells nearer to it (less its radius) than to any other, within its reach
    owner = array.array("h", [-1]) * (W * H)
    score = array.array("f", [1e9]) * (W * H)
    dist = array.array("h", [-1]) * (W * H)  # the same, a district wide: who is nearest, out to 260 past the radius
    dscore = array.array("f", [1e9]) * (W * H)
    names = sorted({t["district"] for t in turfs})
    for i, t in enumerate(turfs):
        tx, ty, r = cx(t["x"]), cy(t["y"]), t["r"] / C
        far = r + 260 / C
        for y in range(max(0, int(ty - far)), min(H, int(ty + far) + 1)):
            for x in range(max(0, int(tx - far)), min(W, int(tx + far) + 1)):
                dd = math.hypot(x + .5 - tx, y + .5 - ty)
                if dd > far:
                    continue
                n = y * W + x
                wet = not land[n]
                if wet and not (t["water"] and dd <= r + 2):
                    continue
                s = dd - r
                if s < dscore[n]:
                    dscore[n], dist[n] = s, names.index(t["district"])
                if dd <= r + REACH / C and s < score[n]:
                    score[n], owner[n] = s, i
    areas = []
    for i, t in enumerate(turfs):
        tx, ty = int(cx(t["x"])), int(cy(t["y"]))
        span = int(t["r"] / C + REACH / C) + 2
        inside = lambda x, y, i=i: 0 <= x < W and 0 <= y < H and owner[y * W + x] == i  # noqa: E731
        ls = [l for l in boundary(inside, tx - span, ty - span, tx + span + 1, ty + span + 1) if area(l) > 6]
        areas.append("".join(smooth(simplify(l, 0.8)) for l in ls))

    districts = []
    for k_, name in enumerate(names):
        mine = [t for t in turfs if t["district"] == name]
        bx0 = int(min(cx(t["x"]) for t in mine) - 40)
        bx1 = int(max(cx(t["x"]) for t in mine) + 41)
        by0 = int(min(cy(t["y"]) for t in mine) - 40)
        by1 = int(max(cy(t["y"]) for t in mine) + 41)
        inside = lambda x, y, k_=k_: 0 <= x < W and 0 <= y < H and dist[y * W + x] == k_  # noqa: E731
        ls = [l for l in boundary(inside, bx0, by0, bx1, by1) if area(l) > 60]
        districts.append({
            "name": name, "region": mine[0]["region"], "starter": mine[0]["starter"],
            "x": round(sum(t["x"] for t in mine) / len(mine)), "y": round(max(t["y"] + t["r"] for t in mine) + REACH + 40),  # above it
            "d": "".join(smooth(simplify(l, 1.6)) for l in ls)})

    out = {"land": land_d, "turfs": areas, "districts": districts,
           "bounds": [round(X0), round(-Y1), W * C, H * C]}
    (mapdir / "plan.json").write_text(json.dumps(out, separators=(",", ":")), encoding="utf-8")
    print(f"plan.json: land {len(loops)} pieces, {len(areas)} turf areas, {len(districts)} districts,"
          f" {len(json.dumps(out)) // 1024} KB")


if __name__ == "__main__":
    main()
