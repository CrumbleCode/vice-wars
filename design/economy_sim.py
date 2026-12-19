"""Pacing of Vice Wars 0.6: bots play the campaign with the numbers the mod uses.   python -I design/economy_sim.py [runs]

The tables here are copies of those in src/turfwar.cpp (kRackets, kNodes, kSecurity, kVaults, kTiers) and of the default
economy.ini: change both. A bot goes from war to war, spends cred on the board in an order of its own, builds on the turf it
stands on and answers some of the attacks. Times are played minutes.
"""
import math
import pathlib
import random
import statistics as st
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "tools"))
import make_turfs  # noqa: E402  the map, and what stands on every turf
import turf_profiles  # noqa: E402

RANKS = [(0, 2), (40, 3), (130, 3), (300, 4), (600, 5), (1200, 5), (2300, 6), (4500, 7), (9000, 7)]
WAR_CRED, PER_DEF, KILL, LIEUT = 15, 1, 1, 5
FIRST = [25, 20, 15, 10, 5]
LOOT, INCOME, START = 70, 12, 1500
LEVEL_INCOME, LEVEL_COST, LEVEL_NEED = [0, 1, 1.8, 2.8, 4, 5.5], [1, 2, 4, 7, 12], [None, None, "service3", "service4", "service5"]
ROOM_COST, ROOM, ROOM_NEED = [1, 1.5, 3, 6, 12], [0, 4, 6, 8, 11, 14], [None, None, "room3", "room4", "room5"]
UNITS, GEAR_NEED = [(200, 3), (450, 4.5), (1000, 6.5), (2100, 9), (4400, 12)], [None, "gear2", "gear3", "gear4", "gear5"]
# the money rackets: (board node, price, price of equipment, income of it (average, with its twist), heat a minute for each piece)
MONEY = {"bingo": (None, 500, .85, .85, .008), "dock": (None, 800, 1, 1.19, .016), "grow": ("dirty", 700, 1, 1, .02), "lab": ("chem", 1800, 1.7, 1.75, .04),
         "press": ("big", 4000, 2.6, 2.5, .05), "crypto": ("big", 3500, 2.2, 2.1, .004), "backroom": ("rollers", 2500, 2, 2.1, .02)}
# name: (board node, price, $ a minute (average), heat a minute)
RACKETS = {"insurance": (None, 500, 8, .02), "food": (None, 700, 5, -.06), "radio": (None, 1000, 3, .03), "chop": ("grease", 1800, 10, .08),
           "workshop": ("doors", 2200, 4, .05), "clinic": ("doors", 2000, 5, 0), "fight": ("training", 1600, 9, .06), "laundromat": ("clean", 6000, 12, -.15)}
SECURITY, VAULT = [(800, None), (2500, "fortify"), (7000, "stronghold")], [700, 3000]
BOARD = {  # name: (cred, needs)
    "soldiers": (30, None), "medic": (60, None), "bootcamp": (90, "soldiers"), "enforcers": (120, "soldiers"),
    "bigger": (150, "medic"), "hitters": (260, "enforcers"), "oldheads": (220, "bootcamp"), "mademen": (500, "hitters"),
    "streetguns": (20, None), "lightvest": (30, None), "close": (70, "streetguns"), "plate": (110, "lightvest"),
    "bulk": (120, "close"), "heavy": (150, "close"), "heavyplate": (260, "plate"), "military": (280, "heavy"),
    "backup": (25, None), "ride": (40, None), "garage": (60, "ride"), "trucks": (90, "ride"), "fullcar": (90, "backup"), "quick": (100, "backup"), "muscle": (140, "ride"),
    "armoured": (180, "fullcar"), "tank": (250, "muscle"), "second": (350, "quick"),
    "checkpoint": (20, None), "barricades": (40, "checkpoint"), "fortify": (50, "barricades"), "fixer": (180, "fortify"),
    "stronghold": (240, "fortify"), "kingpin": (500, "fixer"),
    "gear2": (40, None), "dirty": (50, None), "room3": (80, "gear2"), "chem": (90, "dirty"), "gear3": (130, "gear2"), "rollers": (140, "gear2"),
    "corners": (45, None), "wholesale": (240, "corners"), "bagman": (150, "dirty"), "hidden": (160, "room3"), "big": (200, "chem"), "room4": (220, "room3"), "gear4": (280, "gear3"), "slot2": (400, "big"),
    "room5": (420, "room4"), "gear5": (480, "gear4"),
    "grease": (35, None), "doors": (60, None), "service3": (70, None), "training": (90, "grease"), "clean": (150, "doors"), "service4": (190, "service3"), "service5": (380, "service4"),
    "threads": (15, None), "colours": (25, None), "word": (60, "threads"), "hangout": (50, "threads"), "party": (80, "hangout"),
    "press": (150, "word"), "feared": (220, "press"), "legend": (600, "feared"),
    "streetmedic": (25, None), "cornerdealer": (30, None), "spotter": (40, None), "gearhead": (50, None),
    "guncollector": (80, "cornerdealer"), "cookedbooks": (100, "spotter"), "coach": (110, "streetmedic"),
    "smoothtalker": (140, "cookedbooks"), "armysurplus": (220, "guncollector"), "fireworks": (320, "armysurplus")}
# 0.8: the real map. Every turf: (district, value, type, shops, the rackets that fit, fence, the game's operation, water, stars)
FIT = {"foodtruck": "food", "grow": "grow"}
TURFS = []
for di, (dname, region, perk, value, turfs) in enumerate(make_turfs.DISTRICTS):
    for t in turfs:
        if "safe" in t[5:]: continue
        p = turf_profiles.PROFILES[t[0]]
        op = next((h[3:] for h in p["has"] if h.startswith("op:")), None)
        TURFS.append(dict(d=di, v=value, type=p["type"], shops=p["shops"], fits={FIT.get(k, k) for k in p["fits"]}, fence="fence" in p["has"],
                          op=FIT.get(op, op), water="water" in t[5:], stars=p["stars"], hot="police" in p["has"]))
DISTRICTS = [(sum(1 for t in TURFS if t["d"] == i), d[3]) for i, d in enumerate(make_turfs.DISTRICTS)]
# 0.8: roots, how long a turf has been yours (minutes, its own income times this, its rackets times this, street cred the first time)
ROOTS = [(0, 1, 1, 0), (15, 1.2, 1.01, 1), (60, 1.4, 1.03, 1), (150, 1.65, 1.05, 2), (300, 1.95, 1.07, 3), (600, 2.3, 1.10, 5)]
# the trade: product (grow, lab, press, dock) sells on your strips and in your nightlife for more; the rest goes wholesale
PRODUCT = {"grow", "lab", "press", "dock"}
STREET_ROOM, STREET_PRICE, FENCE_PRICE, STREET_HEAT, OP_BONUS = 3, .5, .3, .002, .5
NEW = "--old" not in sys.argv  # --old: 0.7, without roots, the trade and what stands on the turfs
TIERS = [("soldiers", 900, 4), ("enforcers", 2500, 7), ("hitters", 6000, 12), ("mademen", 15000, 20)]


def rank(life): return max(i for i, (c, _) in enumerate(RANKS) if life >= c)


def play(rng, hours=45):
    t = cash = 0.0
    cash, cred, life, wars = START - 600, 0, 0, 0
    wage, tier, board, turfs, marks = 4, 0, set(), [], {}
    plan = list(BOARD)
    rng.shuffle(plan)
    favourite = rng.sample(list(RACKETS), len(RACKETS))
    golden = rng.sample(list(MONEY), len(MONEY))
    targets = [dict(x) for x in TURFS]
    rng.shuffle(targets)
    targets.sort(key=lambda x: x["d"])  # district by district, as a campaign goes
    heat, bosses, flow, earned, built, lost = {}, 0, 0.0, 0.0, 0.0, 0
    curve = {}

    def mark(k):
        marks.setdefault(k, t)

    def made(x, k):
        size, units = x["m"][k]
        v = sum(UNITS[u][1] for u in units) * MONEY[k][3] * x["v"] * (1 + (.15 if k == "lab" else .1) * max(0, len(set(units)) - 1))
        return v * (1 + OP_BONUS if NEW and x["op"] == k else 1)

    def makes(x, trade=True):  # the money rackets of a turf
        return sum(made(x, k) * (1 + bonus[0] if trade and k in PRODUCT else 1) for k in x["m"])

    def root_own(x): return next(s for s in reversed(ROOTS) if x["age"] >= s[0])[1] if NEW else 1

    def room(x): return STREET_ROOM * x["shops"] * x["v"] * root_own(x) * (1.5 if "corners" in board else 1) if NEW and x["type"] in ("strip", "nightlife") else 0

    def trade():  # what the trade adds to a grow house, lab, press or dock, and how much of it sells on the street
        if not NEW: return 0.0
        product = sum(made(x, k) for x in turfs for k in x["m"] if k in PRODUCT)
        street = sum(room(x) for x in turfs)
        share = min(1, street / product) if product else 0
        fence = any(x["fence"] for x in turfs)
        whole = (.5 if fence else .25) if "wholesale" in board else FENCE_PRICE if fence else 0
        bonus[0] = STREET_PRICE * share + whole * (1 - share)
        for x in turfs:
            if room(x) and street: heat[x["d"]] = heat.get(x["d"], 0) + STREET_HEAT * room(x) * min(product, street) / street
        return product * bonus[0]
    bonus = [0.0]

    def income():
        s, n = 0.0, {}
        for x in turfs: n[x["d"]] = n.get(x["d"], 0) + 1
        for x in turfs:
            all_ = DISTRICTS[x["d"]][0]
            r = INCOME * x["v"] * (1.25 if n[x["d"]] == all_ else 1.1 if 2 * n[x["d"]] >= all_ else 1) * ((.6 + .1 * x["shops"]) if NEW else 1)
            _, own, racks, _ = next(s for s in reversed(ROOTS) if x["age"] >= s[0]) if NEW else ROOTS[0]
            bare, r = r * own, 0
            for k, l in x["r"].items():
                r += RACKETS[k][2] * LEVEL_INCOME[l] * x["v"]
            r = bare + (r + makes(x)) * racks
            s += r * (0.8 if heat.get(x["d"], 0) >= 80 else 1)
        return s

    tradecash, rootcred, gain = [0.0], [0], [0]

    def count(d): return sum(x["d"] == d for x in turfs)
    def held(d): return count(d) == DISTRICTS[d][0]

    def spend():
        nonlocal cash, cred, tier, wage, built
        again = True
        while again:  # the cheapest open node of the bot's first five wishes
            again = False
            for n in [p for p in plan if p not in board][:5]:
                c, need = BOARD[n]
                while need and need not in board: n, (c, need) = need, BOARD[need]
                if n in board or cred < c: continue
                cred -= c
                board.add(n)
                again = True
                mark(f"{len(board)} nodes")
                break
        size = RANKS[rank(life)][1]
        while tier < 4 and TIERS[tier][0] in board and cash > TIERS[tier][1] * .75 * size + 500:
            cash -= TIERS[tier][1] * .75 * size
            wage = TIERS[tier][2] * size
            tier += 1
            mark("whole crew " + TIERS[tier - 1][0])
        if not turfs: return
        for x in [y for y in rng.sample(turfs, min(6, len(turfs))) for _ in range(5)]:  # on the way it passes a few of its turfs
            options = []
            slots = 2 if "slot2" in board else 1
            if x["gold"]:
                for k in sorted(golden, key=lambda k: k != x.get("want")):
                    node, price, dear, _, _ = MONEY[k]
                    if node and node not in board: continue
                    if k == "dock" and not x["water"] and "dock" not in x["fits"]: continue
                    if NEW and k not in x["fits"]: continue
                    if k not in x["m"]:
                        if len(x["m"]) < slots: options.append((price * x["v"] * (1 + .15 * min(20, sum(k in y["m"] for y in turfs))), ("open", k)))
                        continue
                    size, units = x["m"][k]
                    if len(units) < ROOM[size]:
                        best = max(u for u in range(5) if GEAR_NEED[u] is None or GEAR_NEED[u] in board)
                        for u in {best, rng.randrange(best + 1)}: options.append((UNITS[u][0] * dear * x["v"], ("unit", k, u)))
                    elif size < 5 and (ROOM_NEED[size] is None or ROOM_NEED[size] in board): options.append((price * x["v"] * ROOM_COST[size], ("size", k)))
                options = options[:3]
            else:
                for k in sorted(favourite, key=lambda k: k != x.get("want")):
                    node, price, _, _ = RACKETS[k]
                    if node and node not in board: continue
                    if NEW and k not in x["fits"]: continue
                    l = x["r"].get(k, 0)
                    if l >= 5 or (l == 0 and len(x["r"]) >= slots) or (LEVEL_NEED[l] and LEVEL_NEED[l] not in board): continue
                    same = sum(k in y["r"] for y in turfs) if l == 0 else 0
                    options.append((price * x["v"] * LEVEL_COST[l] * (1 + .15 * min(20, same)), k))
            if x["s"] < 3 and (SECURITY[x["s"]][1] is None or SECURITY[x["s"]][1] in board): options.append((SECURITY[x["s"]][0] * x["v"], "s"))
            if options:
                price, k = options[0] if rng.random() < .7 else rng.choice(options)
                if cash > price + wage * 15:
                    cash -= price
                    built += price
                    mark("first upgrade")
                    if k == "s": x["s"] += 1
                    elif k[0] == "open": x["m"][k[1]] = (1, [0])
                    elif k[0] == "size": x["m"][k[1]] = (x["m"][k[1]][0] + 1, x["m"][k[1]][1])
                    elif k[0] == "unit": x["m"][k[1]][1].append(k[2])
                    else: x["r"][k] = x["r"].get(k, 0) + 1

    def minutes(m):
        nonlocal t, cash, flow, cred, life, lost, earned
        for _ in range(int(m)):
            t += 1
            extra = trade()
            tradecash[0] = extra
            i = income()  # with the trade in it
            flow = i
            cash += i * .85 - wage  # some of it never collected
            earned += i * .85
            for x in turfs:
                before = x["age"]
                x["age"] += 1
                for m, _, _, got in ROOTS:
                    if NEW and got and before < m <= x["age"] and x["peak"] < m: x["peak"] = m; gain[0] += got; rootcred[0] += got
            cred, life, gain[0] = cred + gain[0], life + gain[0], 0
            for d in {x["d"] for x in turfs}:
                h = heat.get(d, 0) - (.8 if "fixer" in board else .5)
                h += sum(RACKETS[k][3] * (1 + .5 * (l - 1)) for x in turfs if x["d"] == d for k, l in x["r"].items())
                h += sum(MONEY[k][4] * len(u) for x in turfs if x["d"] == d for k, (_, u) in x["m"].items())
                if held(d): h = max(h + .5 + .8 / (1 + max(1, bosses)), 20)
                heat[d] = min(100, max(0, h))
            if turfs and t > minutes.next:
                top = max(heat.values(), default=0)
                lure = (sum(makes(x) for x in turfs) + .5 * tradecash[0]) * (.5 if "hidden" in board else 1)
                p = min(.22, .02 + .04 * min(1, lure / 600) + .03 + .002 * min(20, len(turfs)) + .08 * top / 100 + .01 * min(4, bosses))
                if rng.random() < p:
                    minutes.next = t + 7
                    attacks[0] += 1
                    x = rng.choices(turfs, [(1 + heat.get(y["d"], 0) / 25 + min(8, makes(y) * (.5 if "hidden" in board else 1) / 20)) *
                                            ((.5 + .25 * max(1, y["stars"])) * (.5 if y["type"] == "homes" else 1) * (.6 if y["hot"] else 1) if NEW else 1) for y in turfs])[0]
                    if rng.random() < .55 or rng.random() < .25 * x["s"]:
                        cred += 10
                        life += 10
                    else:
                        cred = max(0, cred - 10)
                        raid = rng.random() < .5
                        for k, (size, units) in x["m"].items():
                            gone = (len(units) + 2) // 3 if raid else min(len(units) - 1, math.ceil(len(units) * (.25 - .05 * x["s"])))
                            rng.shuffle(units)
                            del units[:gone]
                            x["m"][k] = (max(1, size - 1) if raid else size, units)
                        if raid:
                            x["r"] = {k: l - 1 for k, l in x["r"].items() if l > 1}
                            wrecks.append(x)
                            x["age"] /= 2
                            turfs.remove(x)
                            targets.insert(0, x)
                            lost += 1
            if int(t) % 60 == 0: curve[int(t) // 60] = (len(turfs), life, cred, cash, flow, len(board), built, tradecash[0], rootcred[0])
    minutes.next = 10
    attacks, wrecks = [0], []
    while t < hours * 60 and targets:
        goal = targets[0] if rng.random() < .8 else rng.choice(targets[:8])
        d = goal["d"]
        n = round(min(27, 8 + min(1, wars / 10) * rng.choice([0, 4, 6, 12, 17])) + (max(0, goal["stars"] - 3) if NEW else 0))
        minutes(4 + .3 * n + rng.uniform(2, 5))
        if rng.random() > .85: continue
        targets.remove(goal)
        if goal in wrecks: wrecks.remove(goal)  # won back: what is left there is yours again
        else:
            money_fits = [k for k in MONEY if k in goal["fits"] or (k == "dock" and goal["water"])] if NEW else list(MONEY)
            goal.update(r={}, m={}, s=0, age=0, peak=0, gold=bool(money_fits) and rng.random() < (.75 if NEW else .6))
        turfs.append(goal)
        got = WAR_CRED + PER_DEF * n + KILL * n + LIEUT + (FIRST[wars] if wars < len(FIRST) else 0)
        if "word" in board: got *= 1.15
        cred += int(got)
        life += int(got)
        wars += 1
        cash += LOOT * n
        heat[d] = heat.get(d, 0) + 6
        for k in range(1, rank(life) + 1): mark(f"rank {k}")
        mark(f"{wars} wars")
        b = sum(held(i) for i in range(len(DISTRICTS)))
        if b > bosses:
            cred += 10 * DISTRICTS[d][0]
            life += 10 * DISTRICTS[d][0]
            heat[d] = max(40, heat[d])
            mark(f"{b} districts")
        bosses = b
        spend()
    mark("everything" if not targets else "stopped")
    return marks, curve, attacks[0], lost


def main():
    runs = next((int(a) for a in sys.argv[1:] if a.isdigit()), 200)
    all_ = [play(random.Random(s)) for s in range(runs)]
    print(f"{runs} bots; board: {len(BOARD)} nodes, {sum(c for c, _ in BOARD.values())} cred; {sum(n for n, _ in DISTRICTS)} turfs to take")
    want = ["first upgrade", "1 wars", "3 wars", "5 wars", "10 wars", "rank 1", "rank 2", "rank 3", "rank 4", "rank 5", "rank 6", "rank 7", "rank 8", "5 nodes",
            "10 nodes", "20 nodes", "30 nodes", "40 nodes", "whole crew soldiers", "whole crew enforcers", "whole crew hitters",
            "whole crew mademen", "1 districts", "3 districts", "10 districts", "20 districts", "everything"]
    for k in want:
        v = [m[k] / 60 for m, _, _, _ in all_ if k in m]
        if v: print(f"  {k:22} {st.median(v):5.1f} h   (10-90 %: {st.quantiles(v, n=10)[0]:.1f}-{st.quantiles(v, n=10)[-1]:.1f})  {100 * len(v) // runs}%" if len(v) > 1 else k)
    print("  hour  turfs  lifetime  unspent cred    cash   $/min  nodes  $ built     trade  root cred")
    for h in (1, 2, 3, 5, 8, 12, 16, 20, 25, 30, 40):
        c = [x[h] for _, x, _, _ in all_ if h in x]
        if c: print(f"  {h:4}" + "".join(f"{st.median(z[i] for z in c):10.0f}" for i in range(9)))
    print(f"  attacks per hour {st.mean(a / (max(c) if c else 1) for _, c, a, _ in all_):.1f}, turfs lost {st.mean(l for _, _, _, l in all_):.0f}")


if __name__ == "__main__":
    main()
