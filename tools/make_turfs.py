"""The default turfs: python -I tools/make_turfs.py [locations.txt]  ->  src/turfs_default.h

Every district with its region, perk, value (income multiplier) and turfs: name, x, y, radius, first owner, options.
Positions are places in "GTA VI Landmarks Data" (CC BY 4.0, gtadb.org and contributors), as reformatted in Kerosene's
data/locations.txt; the names are our own. Give that file to check every turf against it: near a known place, away from
police stations. Overlap, names and owners are always checked.
"""
import math
import pathlib
import sys

L, M, G, B, S = "lowtide", "manglares", "gatorroad", "bellacqua", "sangre"
# Who is in charge at the start: the two most wanted districts have an absolute boss (Downtown the Bellacqua Family, South Beach
# Sangre Azul), about a third of the others is contested, in the rest one gang has the upper hand. main() prints it.
BOSSES = {"Downtown", "South Beach"}
DISTRICTS = [
    ("Key Lento", "Leonida Keys", "smugglers", 1.0, [
        ("Home Block", -2320, -5520, 55, "player", "safe"), ("Anchor Corner", -2215, -5240, 55, L),
        ("Supermarket Row", -2035, -5350, 55, G), ("Firehouse Lane", -1985, -5205, 45, G),
        ("Gift Shop Strip", -2397, -5880, 45, M), ("Marina", -2535, -5870, 60, M, "water"),
        ("Bank Corner", -2665, -6200, 60, B), ("Wonder Whale", -2950, -6440, 55, S, "water"),
        ("Strip Mall", -3106, -6520, 50, S), ("Lockup Lane", -3257, -6557, 45, L), ("Stilt Homes", -2975, -6655, 45, L)]),
    ("Southwind", "Leonida Keys", "lookouts", 1.0, [
        ("Boatyard Row", -6380, -6290, 55, M, "water"), ("Tiki Strip", -6310, -6565, 50, M), ("Chow Corner", -6440, -6400, 45, L)]),
    ("Little Cuba", "Vice City", "veterans", 1.2, [
        ("Calle Grande", -1210, 89, 70, M), ("Riverbank Motors", -1164, -119, 55, M), ("Sunny Condos", -1144, 214, 50, L),
        ("Cafecito Corner", -1284, 394, 50, M)]),
    ("Salton", "Vice City", "quiet", 1.1, [
        ("Station Square", -1511, -239, 70, M), ("Food Mart Flats", -1558, -65, 50, M), ("Break Inn Row", -1922, 30, 55, L),
        ("Laundry Lane", -1260, -747, 55, S), ("Church Street", -1383, -990, 55, S), ("Thrift Yard", -1490, -1325, 55, L)]),
    ("Balsero", "Vice City", "garages", 1.1, [
        ("Rail Yard", -2206, 655, 60, M), ("Scrapyard", -2526, 610, 60, G), ("Casino Row", -2447, 386, 60, M),
        ("Lowrider Lane", -2244, 288, 55, M), ("River Docks", -1923, 730, 55, M, "water")]),
    ("Rockridge", "Vice City", "barracks", 1.1, [
        ("Juice Corner", -1248, 945, 70, L), ("Dollar Row", -1379, 796, 60, L), ("Ink Street", -1246, 637, 60, L),
        ("Autoshop Alley", -1101, 724, 55, G), ("Ballfield", -1606, 1038, 60, L), ("Truck Terminal", -1420, 590, 55, G)]),
    ("La Perle", "Vice City", "hospital", 1.1, [
        ("Market Street", -1057, 1292, 70, L), ("Tire Row", -1264, 1173, 60, L), ("Botanica Row", -942, 1545, 55, M),
        ("Storage Yard", -843, 1713, 55, L)]),
    ("Crosstown", "Vice City", "nightlife", 1.2, [
        ("Shunter Street", -629, 1402, 70, G), ("Gas and Pawn", -660, 1162, 60, B), ("Butcher's Row", -830, 963, 55, L)]),
    ("Stockyard", "Vice City", "builders", 1.2, [
        ("The Yards", -349, 1774, 55, G), ("Bail Bond Row", -356, 1882, 45, G), ("Plaza Mall", -411, 1640, 60, B)]),
    ("Decor District", "Vice City", "media", 1.6, [
        ("Gallery Row", -246, 2212, 60, B), ("Mural Alley", -345, 2094, 55, B), ("Espresso Walk", -178, 2068, 50, B),
        ("Velvet Point", 32, 2224, 50, S)]),
    ("Bayside", "Vice City", "oldmoney", 1.4, [
        ("Bayfront", -408, 910, 70, B), ("Crescent Homes", -399, 1304, 60, G), ("Twin Blocks", -467, 1145, 55, G),
        ("Arts Center", -586, 748, 55, B)]),
    ("Downtown", "Vice City", "oldmoney", 1.8, [
        ("Courthouse Square", -559, -196, 78, B), ("Bank Row", -470, -303, 55, B), ("Finance Street", -507, -489, 55, B),
        ("Club Block", -653, -614, 50, B), ("Gallery Steps", -851, -513, 55, B), ("Civic Plaza", -851, -116, 55, B)]),
    ("Shoreline", "Vice City", "smugglers", 1.5, [
        ("City Marina", -133, 150, 60, S, "water"), ("Rock Corner", -106, -10, 50, G), ("Dock Ring", 24, 128, 45, G, "water"),
        ("Arena Lot", -307, 451, 70, S)]),
    ("Tequesta", "Vice City", "blackmarket", 1.6, [
        ("Riverwalk", -874, -1013, 78, S), ("Tech Point", -674, -792, 60, S), ("Hotel Row", -838, -1298, 55, S),
        ("Brasserie Block", -1074, -1358, 55, S), ("Outreach Corner", -955, -1510, 55, M), ("Bridge End", -460, -1097, 50, S, "water"),
        ("Retreat Park", -352, -1302, 60, B)]),
    ("Peacock Bay", "Vice City", "media", 1.5, [
        ("Salon Row", -1197, -1747, 70, S), ("Bayview", -1102, -1600, 50, S), ("Steakhouse Point", -844, -2070, 55, B),
        ("Palm Condos", -1360, -2173, 55, S)]),
    ("Southside", "Vice City", "blackmarket", 1.0, [
        ("Southside Yard", -2022, -2055, 60, L), ("Grocer's Corner", -1680, -2092, 55, L), ("Gator Plaza", -1829, -2443, 60, L),
        ("Scrap Hill", -1946, -1930, 50, G), ("Juicy Corner", -1964, -2256, 50, L)]),
    ("South Beach", "Vice Beach", "nightlife", 1.9, [
        ("Jeweler's Point", 1745, -148, 55, S), ("Bakery Row", 1689, 441, 60, S), ("Cleaners' Lane", 1580, 606, 50, S),
        ("Pizza Block", 1748, 661, 55, S), ("Cigar Row", 1726, 868, 60, S)]),
    ("Ocean Beach", "Vice Beach", "smugglers", 2.0, [
        ("Skate Plaza", 1774, 1028, 60, B), ("Chicken Corner", 1724, 1171, 50, S), ("Steak Street", 1597, 1310, 60, B),
        ("Corner Gallery", 1798, 1353, 60, B), ("Art Deco Row", 1954, 1283, 50, B, "water")]),
    ("Washington Beach", "Vice Beach", "quiet", 1.8, [
        ("Atlantic Suites", 1842, 1764, 60, B), ("Azure Court", 1764, 2161, 55, B), ("Crimson Court", 1622, 2511, 55, S),
        ("North Shore", 1492, 2633, 50, S)]),
    ("Belville", "Leonida", "veterans", 1.2, [
        ("Main Street", -1288, 2894, 60, S), ("Bookshop Row", -1520, 2779, 55, S), ("Motel Corner", -1104, 2888, 50, G),
        ("Highway Gas", -772, 2841, 50, G), ("Mansion Hill", -1422, 3366, 55, B)]),
    ("Hamlet", "Leonida", "barracks", 1.0, [
        ("Welcome Plaza", -2224, -3264, 60, G), ("Old Grocery", -2596, -3174, 60, M), ("Burger Lot", -2550, -3365, 55, M),
        ("Dead Pumps", -3275, -2936, 55, G), ("Speedway", -3097, -3362, 60, G), ("Church Road", -2856, -3208, 50, M)]),
    ("Watson Bay", "Leonida", "lookouts", 1.1, [
        ("Emporium Row", -4891, -3407, 60, M), ("Raw Bar Dock", -5154, -3198, 55, M, "water"), ("Pearl Walk", -5006, -3285, 50, M),
        ("Molly's Bend", -5254, -2951, 55, L), ("Seafood Row", -4717, -3380, 55, M, "water"), ("Ice Cream Stop", -4088, -2424, 50, G)]),
    ("Capri", "Leonida", "oldmoney", 1.6, [
        ("Beacon Circle", -6878, 272, 60, B), ("Wine Row", -6865, 14, 60, B), ("Barber's Corner", -6676, -125, 55, B),
        ("Stillwater", -6655, 281, 50, S), ("Credit Row", -6883, 461, 50, B), ("Breakwater", -6933, -298, 55, M, "water")]),
    ("Port Gellhorn", "Leonida", "garages", 1.0, [
        ("Glassworks", -6326, 4159, 55, G), ("Tattoo Row", -6373, 3577, 50, G), ("Motel Strip", -6866, 3958, 55, G),
        ("Oyster Shack", -6696, 3773, 55, L, "water"), ("Smokestack", -6345, 3366, 55, G), ("Juice Stand", -6605, 3593, 50, L),
        ("Roadhouse", -6263, 3892, 50, G)]),
    ("Ambrosia", "Leonida", "builders", 1.0, [
        ("Stadium Lot", -2735, 4694, 70, G), ("Raceway", -2978, 4645, 60, G), ("Rodeo", -3156, 4368, 60, G),
        ("Motel Court", -2782, 4526, 50, G), ("Cannery", -2720, 4205, 50, M), ("Sugar Mill", -3016, 3347, 60, M)]),
    ("Waning Sands", "Leonida", "hospital", 0.9, [
        ("Gas Stop", -304, 4202, 55, G), ("Dead Mall", -334, 4052, 55, G), ("Resort Lot", -502, 4868, 60, S),
        ("Timber Lot", 449, 4195, 50, S), ("Dirt Airstrip", -817, 4360, 60, M)]),
    ("Millport", "Leonida", "builders", 0.9, [
        ("Old Mill Square", -1103, 6481, 60, G), ("River Port", -788, 6949, 60, M, "water"), ("Ranch Gate", -1465, 6522, 55, G),
        ("Logging Camp", -764, 6512, 55, G), ("Rail Stop", -756, 6196, 50, G)]),
    ("Grayson", "Leonida", "garages", 0.9, [
        ("Pump Stop", -5757, 6618, 45, G), ("Stone Hill", -5706, 6789, 50, G), ("Guest House", -5604, 6865, 50, M)]),
]


def check(places):
    bad, seen, every = [], set(), []
    for d, _, _, value, turfs in DISTRICTS:
        if sum(1 for t in turfs if t[4] != "player") < 3: bad.append(f"{d}: fewer than 3 turfs to take")
        for t in turfs:
            name, x, y, r, owner = t[:5]
            if name in seen: bad.append(f"{name}: twice")
            if "|" in name or "=" in name or "]" in name: bad.append(f"{name}: a character the files use")
            seen.add(name)
            for o in every:
                gap = math.hypot(x - o[1], y - o[2]) - r - o[3]
                if gap < 0: bad.append(f"{name} overlaps {o[0]} by {-gap:.0f} m")
            every.append(t)
            if places:
                near = min(math.hypot(x - p[0], y - p[1]) for p in places)
                if near > 60: bad.append(f"{name}: {near:.0f} m from any known place")
                for p in places:
                    if any(w in p[2].lower() for w in ("police", "sheriff", "prison")) and math.hypot(x - p[0], y - p[1]) < 85:
                        bad.append(f"{name}: next to {p[2]}")
        if (power(turfs)[0] == "boss") != (d in BOSSES): bad.append(f"{d}: {power(turfs)}")
    return bad, every


def power(turfs):
    count = {}
    for t in turfs:
        if "safe" not in t[5:]: count[t[4]] = count.get(t[4], 0) + 1
    top = max(count.values())
    who = [o for o in count if count[o] == top]
    return "boss" if len(count) == 1 else "contested" if len(who) > 1 else "upper hand", " and ".join(who), f"{top}/{sum(count.values())}"


def main():
    places = []
    if len(sys.argv) > 1:
        for line in open(sys.argv[1], encoding="utf-8"):
            if not line.startswith("#"):
                f = line.split("|")
                places.append((float(f[1]), float(f[2]), f[8]))
    bad, every = check(places)
    for b in bad: print("!!", b)
    out = ["// Written by tools/make_turfs.py: change the table there.", "#pragma once", "",
           "// Positions: places in \"GTA VI Landmarks Data\" (CC BY 4.0, gtadb.org and contributors, via Kerosene's",
           "// data/locations.txt). Approximate. The names are our own.", "const char* kDefaultTurfs ="]
    def add(s): out.append('    "' + s.replace('"', '\\"') + '\\n"')
    for s in ("# Vice Wars turfs. format 6 (0.6.0)",
              "# [district | region | perk | value]: the turfs under it belong to that district. Hold them all (three at least,",
              "# safe ones don't count) and you run it: more income, its perk for your whole gang, and rivals who want it back.",
              "# Perks: smugglers, barracks, blackmarket, nightlife, oldmoney, media, garages, hospital, quiet, lookouts, builders,",
              "# veterans. Value: how well its turfs earn (1.0 = the income in economy.ini).",
              "# Turfs, one per line:   name | x, y | radius in metres | gang id of its first owner | options",
              "# Options, separated by |: safe (never attacked or fought over, earns a third, can't be built out), water (room for a",
              "# smuggler's dock), in=<district> (for a turf elsewhere in this file). Under [nearest]: the nearest turf's district.",
              "# Owner \"player\" is a turf of yours. The menu's \"Add turf here\" appends one where you stand.",
              "# Who owns a turf now is kept in save.ini (the menu's \"Reset all turfs\" goes back to this file)."):
        add(s)
    for d, region, perk, value, turfs in DISTRICTS:
        add(f"[{d} | {region} | {perk} | {value}]")
        for t in turfs: add(" | ".join([t[0], f"{t[1]}, {t[2]}", str(t[3]), t[4], *t[5:]]))
    add("[nearest]")
    add("# Turfs of your own, below: they join the district of the nearest turf above (within 600 m).")
    out[-1] += ";"
    path = pathlib.Path(__file__).resolve().parent.parent / "src" / "turfs_default.h"
    path.write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")
    for d, *_, turfs in sorted(DISTRICTS, key=lambda d: power(d[4])): print(f"  {d:18}", *power(turfs))
    owners = {}
    for t in every: owners[t[4]] = owners.get(t[4], 0) + 1
    print(f"{len(every)} turfs in {len(DISTRICTS)} districts: {owners}; {len(bad)} problems")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
