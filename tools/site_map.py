"""The turf map on the website: python -I tools/site_map.py  ->  docs/map/turfs.json and docs/map/plan.json

Reads the turfs as the mod ships them (src/turfs_default.h) and adds what stands on each one
(docs/map/places.json: names of real places, from gtadb.org, CC BY 4.0). Run it whenever the
turf table changes, so the map on the site is the map in the game.
"""
import json
import pathlib
import re

root = pathlib.Path(__file__).resolve().parent.parent
src = (root / "src" / "turfs_default.h").read_text(encoding="utf-8")
places = json.loads((root / "docs" / "map" / "places.json").read_text(encoding="utf-8"))

lines = [bytes(m, "utf-8").decode("unicode_escape") for m in re.findall(r'^\s*"(.*)\\n"\s*$', src, re.M)]
out, district = [], None
for line in lines:
    line = line.strip()
    if not line or line.startswith("#"):
        continue
    if line == "[nearest]":
        district = None
        continue
    if line.startswith("["):
        f = [p.strip() for p in line.strip("[]").split("|")]
        district = {"district": f[0], "region": f[1], "perk": f[2], "value": float(f[3]), "starter": "starter" in f[4:]}
        continue
    f = [p.strip() for p in line.split("|")]
    x, y = (int(v) for v in f[1].split(","))
    home = district
    if home is None:  # under [nearest]: the district of the nearest turf above, as the mod does
        home = min(out, key=lambda o: (o["x"] - x) ** 2 + (o["y"] - y) ** 2)
        home = {k: home[k] for k in ("district", "region", "perk", "value", "starter")}
    for opt in f[4:]:
        if opt.startswith("in="):
            d = next(o for o in out if o["district"] == opt[3:])
            home = {k: d[k] for k in ("district", "region", "perk", "value", "starter")}
    t = {"name": f[0], **home, "x": x, "y": y, "r": int(f[2]), "owner": f[3], "safe": False, "water": False,
         "type": "homes", "shops": 0, "fits": [], "has": [], "stars": 0, "about": ""}
    for opt in f[4:]:
        k, _, v = opt.partition("=")
        if k in ("safe", "water"):
            t[k] = True
        elif k == "shops" or k == "stars":
            t[k] = int(v)
        elif k in ("fits", "has"):
            t[k] = v.split(",")
        elif k in ("type", "about"):
            t[k] = v
    if t["safe"]:
        t["about"] = "your own street"
    p = places.get(t["name"], {})
    t["places"], t["spots"], t["police"] = p.get("places", []), p.get("spots", []), p.get("police", 9999)
    out.append(t)

(root / "docs" / "map" / "turfs.json").write_text(json.dumps(out, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")
missing = [t["name"] for t in out if t["name"] not in places]
print(f"{len(out)} turfs written", f"(no places for: {', '.join(missing)})" if missing else "")

# and the floor plan under it: every turf's area, the land, the districts
import importlib.util  # noqa: E402
spec = importlib.util.spec_from_file_location("site_plan", pathlib.Path(__file__).with_name("site_plan.py"))
plan = importlib.util.module_from_spec(spec)
spec.loader.exec_module(plan)
plan.main()
