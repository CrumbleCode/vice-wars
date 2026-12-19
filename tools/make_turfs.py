"""The default turfs: python -I tools/make_turfs.py [locations.txt]  ->  src/turfs_default.h

Every district with its region, perk, value (income multiplier) and turfs: name, x, y, radius, first owner, options.
Positions are places in "GTA VI Landmarks Data" (CC BY 4.0, gtadb.org and contributors), as reformatted in Kerosene's
data/locations.txt; the names are our own. Give that file to check every turf against it: near a known place, away from
police stations. Overlap, names and owners are always checked.
"""
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
try:
    import turf_profiles  # tools/profile_turfs.py writes it
except ImportError:
    turf_profiles = type("none", (), {"PROFILES": {}})

L, M, G, B, S = "lowtide", "manglares", "gatorroad", "bellacqua", "sangre"
# Who is in charge at the start: the two most wanted districts have an absolute boss (Downtown the Bellacqua Family, South Beach
# Sangre Azul), about a third of the others is contested, in the rest one gang has the upper hand. main() prints it.
BOSSES = {"Downtown", "South Beach"}
# Key Lento, where you start, is where you learn the game: the two strongest gangs (the Bellacqua Family and Sangre Azul)
# hold nothing there, and the mod keeps them from taking or sending anything there (the "starter" districts).
STARTER = {"Upper Lento", "Lento Sound", "Lento Town", "Lower Lento"}
DISTRICTS = [
    ("Upper Lento", "Leonida Keys", "lookouts", 1.0, [
        ("Home Block", -2320, -5520, 55, "player", "safe"),
        ("Arrow Stop", -2150, -5235, 50, L), ("Rusty Anchor", -2258, -5285, 45, L), ("Firehouse Lane", -1990, -5205, 45, G),
        ("Supermarket Row", -2008, -5345, 50, L), ("Tourist Row", -2112, -5415, 55, L), ("Manatee Bend", -1895, -5470, 55, G),
        ("North Strip", -2150, -5530, 45, L)]),
    ("Lento Sound", "Leonida Keys", "smugglers", 1.0, [
        ("Propane Yard", -2230, -5675, 55, M), ("Charter Dock", -2050, -5705, 55, M, "water"), ("Getaway Deli", -2150, -5750, 45, L),
        ("Tiki Point", -2465, -5655, 45, L), ("Mutineer Bay", -2540, -5740, 50, M, "water"), ("Boat Works", -2530, -5860, 60, M, "water"),
        ("Gift Shop Strip", -2395, -5878, 50, L)]),
    ("Lento Town", "Leonida Keys", "oldmoney", 1.1, [
        ("Three Sheets", -2480, -5995, 45, M), ("Excavation Yard", -2530, -6095, 50, M), ("Bank Corner", -2680, -6130, 50, G),
        ("Pawn & Auto", -2620, -6235, 45, G), ("Mini-Mart", -2815, -6305, 50, L), ("Trawler Row", -2690, -6330, 40, M),
        ("Crastenburg", -2752, -6400, 40, G), ("Wonder Whale", -2942, -6400, 55, M, "water")]),
    ("Lower Lento", "Leonida Keys", "garages", 1.0, [
        ("Contractor Row", -2945, -6525, 45, G), ("One Stop", -3110, -6505, 35, L), ("Cousin Carlo's", -3060, -6600, 45, G),
        ("Lockup Lane", -3245, -6545, 40, L), ("La Medusa", -3318, -6610, 40, M, "water"), ("Beauty Row", -3215, -6710, 55, M),
        ("Stilt Homes", -2975, -6655, 45, L)]),
    ("Grassrivers", "Mariana County", "quiet", 0.9, [
        ("Flamingo Marina", -2600, -4655, 50, M, "water"), ("Visitor Center", -2675, -4755, 45, G), ("Southpoint Airfield", -2776, -4421, 70, G),
        ("Sunrise RV Park", -3495, -4487, 70, G), ("Cottonmouth Shacks", -3480, -4788, 60, G, "water"), ("Old Radar", -2635, -4169, 50, L)]),
    ("Southwind", "Leonida Keys", "lookouts", 1.0, [
        ("Boatyard Row", -6380, -6290, 55, M, "water"), ("Tiki Strip", -6310, -6565, 50, M), ("Food Mart Stop", -6386, -6403, 45, L),
        ("Sherwin Yard", -6373, -6703, 50, M, "water")]),
    ("Little Cuba", "Vice City", "veterans", 1.2, [
        ("Calle Grande", -1210, 89, 70, M), ("Riverbank Motors", -1164, -119, 55, M), ("Fast Cash Corner", -1170, 225, 50, L),
        ("Cafecito Corner", -1290, 440, 50, M)]),
    ("Salton", "Vice City", "quiet", 1.1, [
        ("Food Mart Flats", -1558, -65, 50, M), ("Glow Wash", -1789, -90, 50, L), ("Car Wash Row", -1995, 199, 50, L),
        ("Shipyard", -1511, 155, 55, M, "water"), ("Export Yard", -1214, -483, 55, S), ("Laundry Lane", -1260, -747, 55, S),
        ("Church Street", -1383, -990, 55, S)]),
    ("Balsero", "Vice City", "garages", 1.1, [
        ("Flea Market", -2770, 735, 60, G), ("Scrapyard", -2526, 610, 60, G), ("Casino Row", -2447, 386, 60, M),
        ("Lowrider Lane", -2244, 288, 55, M), ("Customs Corner", -1640, 405, 50, M), ("Rail Yard", -1790, 716, 55, M),
        ("River Docks", -1923, 730, 55, M, "water"), ("Swap Meet", -2619, 839, 45, G)]),
    ("Rockridge", "Vice City", "barracks", 1.1, [
        ("Juice Corner", -1248, 945, 70, L), ("Dollar Row", -1379, 796, 60, L), ("Ink Street", -1215, 665, 60, L),
        ("Autoshop Alley", -1101, 724, 55, G), ("Ballfield", -1606, 1038, 60, L), ("Truck Terminal", -1420, 590, 55, G, "water"),
        ("Pharmacy Row", -1165, 1108, 45, L), ("Shipping Co", -1532, 730, 50, G, "water")]),
    ("La Perle", "Vice City", "hospital", 1.1, [
        ("Market Street", -1057, 1292, 70, L), ("Tire Row", -1264, 1173, 60, L), ("Botanica Row", -942, 1545, 55, M),
        ("Storage Yard", -843, 1713, 55, L, "water"), ("Body Shop Row", -965, 1135, 50, L), ("Quick Buck Corner", -623, 1650, 45, M),
        ("Car Wash Stop", -591, 1887, 45, M), ("Lucky Lot", -826, 1415, 45, L)]),
    ("Crosstown", "Vice City", "nightlife", 1.2, [
        ("Shunter Street", -629, 1402, 70, G), ("Gas and Pawn", -660, 1162, 60, B), ("Butcher's Row", -840, 963, 55, L),
        ("Food Center", -761, 661, 50, G)]),
    ("Stockyard", "Vice City", "builders", 1.2, [
        ("The Yards", -334, 1757, 55, G), ("Bail Bond Row", -356, 1882, 45, G), ("Plaza Mall", -411, 1640, 60, B),
        ("Speedshop", -241, 1954, 50, G)]),
    ("Decor District", "Vice City", "media", 1.6, [
        ("Gallery Row", -246, 2212, 60, B), ("Mural Alley", -345, 2094, 55, B), ("Espresso Walk", -178, 2068, 50, B),
        ("Velvet Point", 32, 2224, 50, S)]),
    ("Bayside", "Vice City", "oldmoney", 1.4, [
        ("Bayfront", -310, 846, 60, B), ("Crescent Homes", -399, 1304, 60, G), ("Shore Club", -390, 1067, 50, G),
        ("Arts Center", -479, 693, 55, B)]),
    ("Downtown", "Vice City", "oldmoney", 1.8, [
        ("Courthouse Square", -559, -196, 70, B), ("Bank Row", -470, -303, 50, B), ("Finance Street", -507, -489, 55, B),
        ("Club Block", -679, 483, 50, B), ("Mall Corner", -779, -267, 55, B), ("Civic Plaza", -870, 91, 55, B)]),
    ("Shoreline", "Vice City", "smugglers", 1.5, [
        ("City Marina", -133, 150, 60, S, "water"), ("Rock Corner", -106, -10, 50, G), ("Dock Ring", 24, 128, 45, G, "water"),
        ("Arena Lot", -307, 451, 70, S)]),
    ("Tequesta", "Vice City", "blackmarket", 1.6, [
        ("Riverwalk", -874, -1013, 78, S), ("Tides Hotel", -467, -825, 55, S), ("Gun Shop Row", -1175, -1200, 55, S),
        ("Brasserie Block", -1060, -1320, 55, S), ("Motel Row", -1153, -928, 50, M), ("Retreat Park", -352, -1302, 60, B),
        ("East Bar", -867, -1426, 50, M)]),
    ("Peacock Bay", "Vice City", "media", 1.5, [
        ("Salon Row", -1197, -1747, 70, S), ("Bistro Corner", -1279, -1629, 45, S), ("Rooftop Row", -1263, -1965, 50, B),
        ("Bay Marina", -923, -2357, 55, S, "water")]),
    ("Southside", "Vice City", "blackmarket", 1.0, [
        ("Car Wash Corner", -1693, -2174, 55, L), ("Grocer's Corner", -1707, -1800, 50, L), ("Gator Plaza", -1829, -2443, 60, L),
        ("Scrap Hill", -1946, -1930, 50, G), ("Liquor Lot", -1982, -2170, 45, L), ("Dealer Row", -1987, -2339, 45, G),
        ("Autoplex", -1606, -1874, 45, G)]),
    ("South Beach", "Vice Beach", "nightlife", 1.9, [
        ("Jeweler's Point", 1745, -148, 55, S), ("Bakery Row", 1689, 441, 60, S), ("Cleaners' Lane", 1580, 606, 50, S),
        ("Seafood Corner", 1629, 89, 55, S), ("Super Mart Row", 1822, 480, 50, S), ("Manatee Motel", 1813, 56, 45, S),
        ("Cigar Row", 1726, 868, 60, S)]),
    ("Ocean Beach", "Vice Beach", "smugglers", 2.0, [
        ("Skate Plaza", 1774, 1028, 60, B), ("Chicken Corner", 1724, 1171, 50, S), ("Steak Street", 1597, 1310, 60, B),
        ("Corner Gallery", 1798, 1353, 60, B), ("Hotel Strip", 1940, 840, 50, S), ("Eden Grove", 1975, 1085, 45, B)]),
    ("Washington Beach", "Vice Beach", "quiet", 1.8, [
        ("Fitness Club", 1916, 1606, 60, B), ("Beach Club", 2084, 1370, 45, S), ("Fence Corner", 1792, 1592, 50, S),
        ("Diamond Row", 1504, 1778, 55, B), ("Gallery Island", 1529, 2078, 55, S), ("North Shore", 1492, 2633, 50, S)]),
    ("Belville", "Leonida", "veterans", 1.2, [
        ("Main Street", -1288, 2894, 60, S), ("Wine Warehouse", -1391, 2727, 50, S), ("Paper Mill", -1014, 2946, 50, G),
        ("Highway Gas", -772, 2841, 50, G), ("Private Airfield", -1573, 3339, 60, B)]),
    ("Hamlet", "Leonida", "barracks", 1.0, [
        ("Welcome Plaza", -2224, -3264, 60, G), ("Old Grocery", -2596, -3174, 60, M), ("Burger Lot", -2550, -3365, 55, M),
        ("Pawn Row", -2539, -3640, 55, G), ("Traders Corner", -2582, -3049, 45, G), ("Boxing Gym", -2721, -3390, 45, M),
        ("Speedway", -3097, -3362, 60, G)]),
    ("Watson Bay", "Leonida", "lookouts", 1.1, [
        ("Emporium Row", -4915, -3430, 60, M), ("Raw Bar Dock", -5154, -3198, 55, M), ("Pearl Walk", -5006, -3285, 50, M),
        ("Logan's Boatyard", -5238, -3050, 55, L, "water"), ("Captain's Pier", -5234, -3424, 50, M, "water"),
        ("Paradise RV Park", -4095, -3085, 60, G)]),
    ("Capri", "Leonida", "oldmoney", 1.6, [
        ("Beacon Circle", -6878, 272, 60, B), ("Wine Row", -6865, 14, 60, B), ("Barber's Corner", -6690, -125, 55, B),
        ("Stillwater", -6655, 281, 50, S), ("Credit Row", -6883, 461, 50, B), ("Xero Corner", -6535, -194, 50, M)]),
    ("Port Gellhorn", "Leonida", "garages", 1.0, [
        ("Marine Repair", -6606, 3023, 55, G, "water"), ("Tattoo Row", -6373, 3577, 50, G), ("Import Yard", -6499, 3557, 45, L),
        ("Old Pier", -6622, 3431, 55, L, "water"), ("Smokestack", -6345, 3366, 55, G), ("Builders' Yard", -6203, 4452, 50, G),
        ("Wild Hog Airfield", -7335, 3252, 70, L)]),
    ("Ambrosia", "Leonida", "builders", 1.0, [
        ("Main Drag", -2762, 4337, 55, G), ("Raceway", -2978, 4645, 60, G), ("Gun Supply", -3284, 4242, 55, G),
        ("Motel Court", -2782, 4526, 50, G), ("Tank Farm", -2939, 3785, 60, M), ("O'Malley Marina", -2314, 3905, 55, M, "water"),
        ("Lakeside Motel", -1967, 3850, 55, G)]),
    ("Waning Sands", "Leonida", "hospital", 0.9, [
        ("Gas Stop", -304, 4202, 55, G), ("Evergreen Mall", -139, 3969, 55, G), ("Galaxy Mall", -480, 4790, 60, S),
        ("Coral Wharf", 351, 3470, 55, S, "water"), ("Dirt Airstrip", -817, 4360, 60, M)]),
    ("Millport", "Leonida", "builders", 0.9, [
        ("Old Mill Square", -1103, 6481, 60, G), ("River Port", -788, 6949, 60, M, "water"), ("Ranch Gate", -1465, 6522, 55, G)]),
    ("Grayson", "Leonida", "garages", 0.9, [
        ("Pump Stop", -5757, 6618, 45, G), ("Stone Hill", -5706, 6789, 50, G), ("Bike Works", -5519, 6951, 50, M)]),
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
        if d in STARTER and any(t[4] in (B, S) for t in turfs): bad.append(f"{d}: a strong gang on Key Lento")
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
    profiles = turf_profiles.PROFILES
    for s in ("# Vice Wars turfs. format 7 (0.8.0)",
              "# [district | region | perk | value | starter]: the turfs under it belong to that district. Hold them all (three at least,",
              "# safe ones don't count) and you run it: more income, its perk for your whole gang, and rivals who want it back.",
              "# Perks: smugglers, barracks, blackmarket, nightlife, oldmoney, media, garages, hospital, quiet, lookouts, builders,",
              "# veterans. Value: how well its turfs earn (1.0 = the income in economy.ini). starter: where you learn the game; the two",
              "# strongest gangs (most defenders in gangs.txt) hold nothing there, take nothing there and send nobody after you there.",
              "# Turfs, one per line:   name | x, y | radius in metres | gang id of its first owner | options",
              "# Options, separated by |: safe (never attacked or fought over, earns a third, can't be built out), water (room for a",
              "# smuggler's dock), in=<district> (for a turf elsewhere in this file). Under [nearest]: the nearest turf's district.",
              "# What stands there, from the real places on it: type= strip, nightlife, port, yard, motor, front or homes; shops= businesses",
              "# that pay for protection (0-12); fits= the rackets that can open there (left out: all); has= fence (a fence does business",
              "# there), police (a station near), op:<racket> (a criminal operation of the game: that racket earns half again as much);",
              "# stars= its potential, 1-5; about= what is there, for the menu.",
              "# Owner \"player\" is a turf of yours. The menu's \"Add turf here\" appends one where you stand.",
              "# Who owns a turf now is kept in save.ini (the menu's \"Reset all turfs\" goes back to this file)."):
        add(s)
    for d, region, perk, value, turfs in DISTRICTS:
        add(f"[{d} | {region} | {perk} | {value}" + (" | starter]" if d in STARTER else "]"))
        for t in turfs:
            p = profiles.get(t[0])
            extra = [] if not p or "safe" in t[5:] else [f"type={p['type']}", f"shops={p['shops']}", "fits=" + ",".join(p["fits"])] + \
                ([("has=" + ",".join(p["has"]))] if p["has"] else []) + [f"stars={p['stars']}", f"about={p['about']}"]
            add(" | ".join([t[0], f"{t[1]}, {t[2]}", str(t[3]), t[4], *t[5:], *extra]))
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
