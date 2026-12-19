"""What stands on every turf, and what that makes it: python -I tools/profile_turfs.py landmarks.json [map.json]
    -> tools/turf_profiles.py (read by make_turfs.py), and with map.json also the data of the turf map.

landmarks.json is map/data/6 of "GTA VI Landmarks Data" (CC BY 4.0, https://map.gtadb.org, gtadb.org and contributors). Every
place within a turf's radius is sorted by what it is (its tags and words in its name), and from that the turf gets:
  type    what kind of street it is: strip, nightlife, port, yard, motor, front or homes
  shops   businesses that pay for protection (a pawn shop, jeweller, loan shop or bank counts twice), at most 12
  fits    the rackets that fit its buildings: only those can be opened there
  has     fence (a fence of the game does business there), police (a station within 200 m), op:<racket> (a criminal
          operation of the game is there: that racket earns half again as much), and what made the fits
  stars   1-5, its potential next to all other turfs: protection, its best racket, the district's value and the extras
  about   what is there, in our own words (never the game's names)
It also writes src/spots_default.h: where on every turf its businesses and buildings stand (what they are, in our kinds, and x, y),
for the icons of the businesses that pay you, your people at their doors and the right building for a racket.
The places' own names only go into map.json, for the turf map. Change a turf by hand in OVERRIDE below and run it again.
"""
import json
import math
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import make_turfs  # noqa: E402

# kind: (words in the name, tags of the game's functions, how we say it)
KINDS = {
    "police": (r"police|sheriff|prison|jail|courthouse|highway patrol", {"#police", "#jail"}, "police station"),
    "fire": (r"fire (dept|department|rescue|station)", set(), "fire station"),
    "fence": (r"^fence$|donnie's auto", {"@brian", "@tyrone", "@yasmani", "@moses", "@randy", "@wyman", "fence"}, "a fence's place"),
    "pawn": (r"pawn|cash for gold|we buy gold", {"#pawn"}, "pawn shop"),
    "jewels": (r"jewel|diamond|vangelico|watches|aiongold", {"#jewels", "#diamonds"}, "jeweller"),
    "loans": (r"loan|payday|check cash|cash advance|quick buck|fast cash", {"#loans"}, "loan shop"),
    "bank": (r"\bbank\b|fleeca|credit union|lombank|shorefront", {"#bank"}, "bank"),
    "carwash": (r"car ?wash|park n glow", {"#carwash"}, "car wash"),
    "laundry": (r"laund|dry clean|cleaners", set(), "dry cleaner"),
    "salon": (r"salon|barber|beauty|nail|\bspa\b|tattoo|\bink\b|hair|cosmetic|dermatolog|massage|cutz", {"#hair", "#tattoos"}, "salon"),
    "eatery": (r"restaurant|cafe|café|diner|grill|bistro|pizza|burger|taco|\bdeli\b|bakery|kitchen|seafood|\brib\b|steak|chicken|sushi|bbq|food|snapper|trawler|shrimp|waffle|juice|coffee",
               {"#food", "#fastfood", "#streetfood", "#deli"}, "place to eat"),
    "hotel": (r"hotel|motel|\binn\b|suites|lodge|resort|cabins|aparthotel", set(), "hotel"),
    "bar": (r"\bbar\b|tavern|\bpub\b|saloon|lounge|tiki|brewery|taproom|rusty anchor|mutineer|manatee's rest|medusa", {"#bar"}, "bar"),
    "club": (r"night ?club|strip ?club|gentlemen|cabaret|private club|nine1nine|club capri|shore club|beach club|wiener club|oomph", {"#nightclub", "#stripclub"}, "club"),
    "liquor": (r"liquor|wine|spirits|beer|three sheets", {"#liquor"}, "liquor store"),
    "store": (r"24/?7|mini.?mart|supermarket|grocery|market|convenience|food store|bodega|\bmart\b|smoke shop|vape|cigar|cash & carry|traders",
              {"#convenience"}, "corner store"),
    "gas": (r"gas station|gas mart|\bgas\b|fuel|xero|arrow gas|pump", {"#gas"}, "gas station"),
    "shop": (r"shop|store|boutique|outlet|emporium|trader|gift|souvenir|threads|wear\b|fashion|shoes|flip flop|sneaker|thrift|mall|candy",
             {"#souvenirs", "#shoes", "#clothing"}, "shop"),
    "electronics": (r"electronic|phone|gadget|computer|camera|audio|sound|software|tech", {"#electronics"}, "electronics shop"),
    "gym": (r"\bgym\b|fitness|boxing|martial", {"#gym"}, "gym"),
    "clinic": (r"clinic|hospital|health|medical|pharmac|\bvet\b|veterinar|dermatolog|re:nu", {"#pharmacy", "#hospital"}, "clinic"),
    "garage": (r"\bauto\b|motors|body ?shop|garage(?! .*parking)|tow|salvage|junk|scrap|tire|mechanic|dealership|customs|speedshop|motorcycle|repair",
               {"#modshop", "#paynspray"}, "garage"),
    "guns": (r"ammu|\bgun|firearm|ammo|weapons", {"#guns"}, "gun shop"),
    "dock": (r"marina|boat|\bdock|\bpier\b|harbou?r|wharf|charter|yacht|shipyard|shipping|ship\b|\bport\b", set(), "marina"),
    "airstrip": (r"airfield|airstrip|airport|hangar", set(), "airstrip"),
    "warehouse": (r"warehouse|storage|lockup|lock-up|supply|depot|industrial|factory|\bmill\b|engineer|contracting|construction|excavation|propane|distribution|\byard\b|tanks|paper company|import",
                  set(), "warehouse"),
    "farm": (r"farm|ranch|rv park|trailer|orchard|barn|nursery|shacks", set(), "trailer park"),
    "gamble": (r"casino|arcade|bowling|bingo|poker|race ?track|speedway|raceway|arena|stadium|(?<!air)field\b", {"#racetrack"}, "betting spot"),
    "church": (r"church|chapel|temple|community cent|soup kitchen", set(), "church"),
    "home": (r"house|residence|apartment|condo|homes|towers?\b|condominium", {"#safehouse"}, "homes"),
    "radio": (r"radar|antenna|radio|cell tower", set(), "old mast"),
}
PAYING = {"pawn", "jewels", "loans", "bank", "carwash", "laundry", "salon", "eatery", "hotel", "bar", "club", "liquor", "store", "gas", "shop",
          "electronics", "gym", "clinic", "garage", "guns", "dock", "airstrip", "warehouse", "farm", "gamble"}
DOUBLE = {"pawn", "jewels", "loans", "bank", "gamble"}
TYPES = {  # type: kinds that make it, with weight
    "strip": {"store": 1.2, "gas": 1.2, "liquor": 1.2, "shop": .8, "eatery": .6, "pawn": 1, "electronics": .8, "jewels": .8, "loans": 1},
    "nightlife": {"bar": 1.3, "club": 2, "hotel": 1, "gamble": 1.5},
    "port": {"dock": 2, "airstrip": 3},
    "yard": {"warehouse": 1.8, "farm": 2},
    "motor": {"garage": 1.8, "guns": .8},
    "front": {"laundry": 2, "carwash": 2, "bank": 1.6, "salon": .7},
    "homes": {"home": .6, "church": .8, "radio": 1},
}
TYPE_NAME = {"strip": "Shopping strip", "nightlife": "Nightlife", "port": "Smuggler's port", "yard": "Yard", "motor": "Motor row", "front": "Front street", "homes": "Homes"}
# racket: the kinds of places it fits (or a type)
FITS = {
    "insurance": lambda k, ty, sh: sh >= 2,
    "foodtruck": lambda k, ty, sh: bool(k & {"eatery", "church"}) or ty == "homes",
    "radio": lambda k, ty, sh: bool(k & {"radio", "electronics"}) or ty == "homes",
    "bingo": lambda k, ty, sh: bool(k & {"bar", "club", "gamble", "church"}),
    "dock": lambda k, ty, sh: bool(k & {"dock", "airstrip"}),
    "grow": lambda k, ty, sh: bool(k & {"farm", "home"}) or ty in ("yard", "homes"),
    "lab": lambda k, ty, sh: bool(k & {"farm", "warehouse"}),
    "chop": lambda k, ty, sh: "garage" in k,
    "workshop": lambda k, ty, sh: bool(k & {"guns", "pawn"}) or (ty == "yard" and "garage" in k),
    "clinic": lambda k, ty, sh: "clinic" in k,
    "fight": lambda k, ty, sh: bool(k & {"gym", "warehouse"}),
    "press": lambda k, ty, sh: bool(k & {"warehouse", "electronics"}) and sh >= 2,
    "crypto": lambda k, ty, sh: bool(k & {"electronics", "bank"}),
    "backroom": lambda k, ty, sh: bool(k & {"bar", "club", "hotel"}),
    "laundromat": lambda k, ty, sh: bool(k & {"laundry", "carwash", "bank"}),
}
RACKET_WORTH = {"press": 2.5, "backroom": 2.1, "crypto": 2.1, "lab": 1.75, "dock": 1.2, "grow": 1, "bingo": 1.2, "chop": .8, "laundromat": 1.6,
                "fight": .6, "insurance": .6, "clinic": .4, "workshop": .4, "foodtruck": .4, "radio": .3}
# The game's own criminal operations and its fences, where a turf of ours holds them (positions from the landmarks or as seen).
OPS = {"Three Sheets": "lab", "Sunrise RV Park": "lab", "Cottonmouth Shacks": "grow", "Tire Row": "chop", "Grocer's Corner": "workshop"}
# What the landmarks can't say: name: {field: value}. kinds: added to what was found.
OVERRIDE = {
    "Home Block": {"type": "homes"},
    "Old Radar": {"kinds": {"radio", "warehouse"}, "type": "yard"},
    "Visitor Center": {"kinds": {"eatery", "shop"}},
    "Cottonmouth Shacks": {"kinds": {"farm", "dock"}, "type": "yard"},
    "Sunrise RV Park": {"type": "yard"},
    "Southpoint Airfield": {"type": "port"},
    "Arena Lot": {"kinds": {"gamble"}, "type": "nightlife"},
    "Ballfield": {"kinds": {"gamble"}, "type": "nightlife"},
    "Stilt Homes": {"type": "homes"},
    "Church Street": {"type": "homes"},
    "Crescent Homes": {"type": "homes"},
}
ABOUT_ORDER = ["fence", "bank", "pawn", "jewels", "loans", "guns", "club", "bar", "hotel", "gamble", "liquor", "store", "gas", "dock", "airstrip", "warehouse",
               "farm", "garage", "laundry", "carwash", "clinic", "gym", "salon", "electronics", "eatery", "shop", "church", "radio", "home"]
PLURAL = {"place to eat": "places to eat", "homes": "homes", "dry cleaner": "dry cleaners", "salon": "salons", "shop": "shops", "bar": "bars",
          "garage": "garages", "warehouse": "warehouses", "hotel": "hotels", "marina": "marinas", "corner store": "corner stores"}


TAGS = {"industrial": "warehouse", "storage": "warehouse", "residential": "home", "retail": "shop", "hotel": "hotel", "marina": "dock",
        "agriculture": "farm", "restaurant": "eatery", "food": "eatery", "supermarket": "store", "convenience": "store"}


def kinds_of(name, tags):
    n, t = name.split(",")[0].strip().lower(), set(tags)
    found = {k for k, (words, tagset, _) in KINDS.items() if (t & tagset) or re.search(words, n)}
    return found or {TAGS[x] for x in t if x in TAGS}


def load(path):
    out = []
    for v in json.load(open(path, encoding="utf-8")).values():
        if not v[1] or len(v[1]) < 2: continue
        tags = v[6] or []
        if {"demolished", "closed"} & set(tags): continue
        name = (v[0] or "").split(",")[0].strip()
        kinds = kinds_of(v[0] or "", tags)
        if not name or name.startswith("?") and not kinds: continue
        out.append(dict(x=v[1][0], y=v[1][1], name=name, kinds=kinds))
    return out


def profile(t, places, value):
    name, x, y, r = t[:4]
    ov = OVERRIDE.get(name, {})
    here, seen = [], set()
    for p in places:
        if math.hypot(p["x"] - x, p["y"] - y) <= r and (p["name"], tuple(sorted(p["kinds"]))) not in seen:
            seen.add((p["name"], tuple(sorted(p["kinds"]))))
            here.append(p)
    kinds = set(ov.get("kinds", set()))
    count = {}
    for p in here:
        for k in p["kinds"]: count[k] = count.get(k, 0) + 1
        kinds |= p["kinds"]
    for k in ov.get("kinds", ()): count[k] = max(1, count.get(k, 0))
    shops = min(12, sum((2 if p["kinds"] & DOUBLE else 1) for p in here if p["kinds"] & PAYING) + len(ov.get("kinds", set()) & PAYING))
    if "water" in t[5:]: kinds.add("dock"), count.setdefault("dock", 1)
    score = {ty: sum(w * min(3, count.get(k, 0)) for k, w in ws.items()) for ty, ws in TYPES.items()}
    ty = ov.get("type") or max(score, key=lambda k: (score[k], -list(TYPES).index(k)))
    if score[ty] == 0: ty = "homes"
    fits = [k for k, f in FITS.items() if f(kinds, ty, shops)]
    if len(fits) < 2: fits += [k for k in ("insurance", "grow", "radio") if k not in fits][:2 - len(fits)]
    cops = min((math.hypot(p["x"] - x, p["y"] - y) for p in places if "police" in p["kinds"]), default=9999)
    has = []
    if "fence" in kinds: has.append("fence")
    if cops < 200: has.append("police")
    if name in OPS: has.append("op:" + OPS[name])
    best = max(RACKET_WORTH[k] for k in fits)
    pot = ((0.6 + 0.1 * shops) + 0.6 * best + (1.2 if "fence" in has else 0) + (1 if name in OPS else 0) + (.25 if "dock" in fits else 0) + (.5 if "gamble" in kinds else 0)
                   - (.3 if "police" in has else 0) + .05 * len(fits))  # the turf itself: the district's value comes on top in the game
    words = []
    for k in ABOUT_ORDER:
        n = count.get(k, 0)
        if not n or k in ("police",): continue
        w = KINDS[k][2]
        words.append(w if n == 1 else f"{'two' if n == 2 else 'three' if n == 3 else 'a row of'} {PLURAL.get(w, w + 's')}")
    about = ", ".join(words[:5]) or "quiet streets"
    if count.get("home") and words and words[0] == "homes": about = "homes"
    places_here = sorted(here, key=lambda p: ABOUT_ORDER.index(min(p["kinds"], key=ABOUT_ORDER.index)) if p["kinds"] & set(ABOUT_ORDER) else 99)
    return dict(type=ty, shops=shops, fits=fits, has=has, pot=pot, about=about, police=round(cops), spots=spots_of(here),
                places=[[p["name"], sorted(p["kinds"]), round(p["x"]), round(p["y"])] for p in places_here][:16])


SPOT_KINDS = [k for k in ABOUT_ORDER if k not in ("police", "fire")]


def spots_of(here, most=10):
    """The buildings of a turf the game can use: businesses that pay first, one of a kind within 15 m, at most MOST."""
    out = []
    for p in sorted(here, key=lambda p: (not (p["kinds"] & PAYING), min((SPOT_KINDS.index(k) for k in p["kinds"] if k in SPOT_KINDS), default=99))):
        kinds = [k for k in SPOT_KINDS if k in p["kinds"]]
        if not kinds: continue
        if any(o[0][0] == kinds[0] and math.hypot(o[1] - p["x"], o[2] - p["y"]) < 15 for o in out): continue
        out.append((kinds, round(p["x"], 1), round(p["y"], 1)))
    return out[:most]


def write_spots(out, every):
    rows = []
    for n in every:
        for kinds, x, y in out[n].get("spots", []):
            rows.append(f'    {{"{n}", "{",".join(kinds)}", {x:.1f}f, {y:.1f}f}},')
    text = ["// Written by tools/profile_turfs.py: run that, not by hand.", "#pragma once", "",
            '// Where the businesses and buildings of every turf stand: positions of places in "GTA VI Landmarks Data" (CC BY 4.0,',
            "// gtadb.org and contributors, https://map.gtadb.org), approximate; what they are in our own kinds (the first is the main one).",
            "struct SpotRow {", "    const char *turf, *kinds;", "    float x, y;", "};", "const SpotRow kSpotRows[] = {"] + rows + ["};", ""]
    path = pathlib.Path(__file__).resolve().parent.parent / "src" / "spots_default.h"
    path.write_text("\n".join(text), encoding="utf-8", newline="\n")
    return len(rows)


def main():
    places = load(sys.argv[1])
    out, every = {}, []
    for d, region, perk, value, turfs in make_turfs.DISTRICTS:
        for t in turfs:
            if "safe" in t[5:]: out[t[0]] = dict(type="homes", shops=0, fits=[], has=[], pot=0, about="your own street", police=9999, places=[])
            else: out[t[0]] = profile(t, places, value)
            every.append(t[0])
    pots = sorted(p["pot"] for p in out.values() if p["fits"])
    cut = [pots[int(len(pots) * q)] for q in (.15, .40, .70, .90)]  # 15% one star, 25% two, 30% three, 20% four, 10% five
    for p in out.values(): p["stars"] = 0 if not p["fits"] else 1 + sum(p["pot"] >= c for c in cut)
    lines = ['"""Written by tools/profile_turfs.py from "GTA VI Landmarks Data" (CC BY 4.0, https://map.gtadb.org): run that, not by hand."""',
             "PROFILES = {"]
    for n in every:
        p = out[n]
        lines.append(f"    {n!r}: dict(type={p['type']!r}, shops={p['shops']}, fits={p['fits']!r}, has={p['has']!r}, stars={p['stars']}, about={p['about']!r}),")
    lines.append("}")
    path = pathlib.Path(__file__).resolve().parent / "turf_profiles.py"
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    print(write_spots(out, every), "spots")
    if len(sys.argv) > 2:
        data = []
        for d, region, perk, value, turfs in make_turfs.DISTRICTS:
            for t in turfs:
                p = out[t[0]]
                data.append(dict(name=t[0], district=d, region=region, perk=perk, value=value, x=t[1], y=t[2], r=t[3], owner=t[4], safe="safe" in t[5:],
                                 water="water" in t[5:], spots=[[k, x, y] for k, x, y in p.get("spots", [])],
                                 **{k: p[k] for k in ("type", "shops", "fits", "has", "stars", "about", "places", "police")}))
        pathlib.Path(sys.argv[2]).write_text(json.dumps(data, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    from collections import Counter
    print(len(out), "turfs;", Counter(p["type"] for p in out.values()), Counter(p["stars"] for p in out.values()))


if __name__ == "__main__":
    main()
