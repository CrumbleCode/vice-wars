# ARCHIVED 2026-12-18: design/economy_sim.py with the supply lines (flags --old, --planner). See README.md here.
"""Pacing of Vice Wars 0.6: bots play the campaign with the numbers the mod uses.   python -I design/economy_sim.py [runs]

The tables here are copies of those in src/turfwar.cpp (kRackets, kNodes, kSecurity, kVaults, kTiers) and of the default
economy.ini: change both. A bot goes from war to war, spends cred on the board in an order of its own, builds on the turf it
stands on and answers some of the attacks. Times are played minutes.
"""
import math
import random
import statistics as st
import sys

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
    "lines": (45, None), "haul": (240, "lines"), "bagman": (150, "dirty"), "hidden": (160, "room3"), "big": (200, "chem"), "room4": (220, "room3"), "gear4": (280, "gear3"), "slot2": (400, "big"),
    "room5": (420, "room4"), "gear5": (480, "gear4"),
    "grease": (35, None), "doors": (60, None), "service3": (70, None), "training": (90, "grease"), "clean": (150, "doors"), "service4": (190, "service3"), "service5": (380, "service4"),
    "threads": (15, None), "colours": (25, None), "word": (60, "threads"), "hangout": (50, "threads"), "party": (80, "hangout"),
    "press": (150, "word"), "feared": (220, "press"), "legend": (600, "feared"),
    "streetmedic": (25, None), "cornerdealer": (30, None), "spotter": (40, None), "gearhead": (50, None),
    "guncollector": (80, "cornerdealer"), "cookedbooks": (100, "spotter"), "coach": (110, "streetmedic"),
    "smoothtalker": (140, "cookedbooks"), "armysurplus": (220, "guncollector"), "fireworks": (320, "armysurplus")}
DISTRICTS = [(10, 1.0), (3, 1.0), (4, 1.2), (6, 1.1), (5, 1.1), (6, 1.1), (4, 1.1), (3, 1.2), (3, 1.2), (4, 1.6), (4, 1.4), (6, 1.8),
             (4, 1.5), (7, 1.6), (4, 1.5), (5, 1.0), (5, 1.9), (5, 2.0), (4, 1.8), (5, 1.2), (6, 1.0), (6, 1.1), (6, 1.6),
             (7, 1.0), (6, 1.0), (5, 0.9), (5, 0.9), (3, 0.9)]
# 0.8: roots, how long a turf has been yours (minutes, its own income times this, its rackets times this, street cred the first time)
ROOTS = [(0, 1, 1, 0), (15, 1.2, 1.01, 1), (60, 1.4, 1.03, 1), (150, 1.65, 1.05, 2), (300, 1.95, 1.07, 3), (600, 2.3, 1.10, 5)]
# supply lines: three rackets that feed each other ("r" service, "m" money), and $ a minute for every crate
LINES = {"green": (("m", "grow"), ("r", "food"), ("m", "bingo"), 10, 800), "muscle": (("r", "fight"), ("r", "clinic"), ("r", "insurance"), 12, 2000),
         "iron": (("r", "chop"), ("r", "workshop"), ("m", "dock"), 18, 4000), "white": (("m", "dock"), ("m", "lab"), ("m", "backroom"), 26, 8000),
         "ghost": (("m", "crypto"), ("r", "radio"), ("r", "laundromat"), 32, 12000), "paper": (("m", "press"), ("m", "bingo"), ("r", "laundromat"), 40, 18000)}
LINE_STEPS = [(0, 0, 0), (30, .15, 5), (120, .30, 10), (300, .50, 20)]  # minutes without a break, on top, street cred the first time
SHORT = .25  # all three in one district
LINE_HEAT = .03  # a minute for every crate, in the district of each of its three turfs
NEW, PLANNER = "--old" not in sys.argv, "--planner" in sys.argv  # the planner builds its turfs for the lines
TIERS = [("soldiers", 900, 4), ("enforcers", 2500, 7), ("hitters", 6000, 12), ("mademen", 15000, 20)]


def rank(life): return max(i for i, (c, _) in enumerate(RANKS) if life >= c)


def play(rng, hours=45):
    t = cash = 0.0
    cash, cred, life, wars = START - 600, 0, 0, 0
    wage, tier, board, turfs, marks = 4, 0, set(), [], {}
    plan = list(BOARD)
    rng.shuffle(plan)
    if PLANNER: plan = ["lines", "dirty", "grease", "doors"] + [n for n in plan if n not in ("lines", "dirty", "grease", "doors")]
    favourite = rng.sample(list(RACKETS), len(RACKETS))
    golden = rng.sample(list(MONEY), len(MONEY))
    targets = [(d, v) for d, (n, v) in enumerate(DISTRICTS) for _ in range(n)]
    heat, bosses, flow, earned, built, lost = {}, 0, 0.0, 0.0, 0.0, 0
    curve = {}

    def mark(k):
        marks.setdefault(k, t)

    def makes(x):  # the money rackets of a turf
        v = 0.0
        for k, (size, units) in x["m"].items():
            v += sum(UNITS[u][1] for u in units) * MONEY[k][3] * x["v"] * (1 + (.15 if k == "lab" else .1) * max(0, len(set(units)) - 1))
        return v

    def income():
        s, n = 0.0, {}
        for x in turfs: n[x["d"]] = n.get(x["d"], 0) + 1
        for x in turfs:
            all_ = DISTRICTS[x["d"]][0]
            r = INCOME * x["v"] * (1.25 if n[x["d"]] == all_ else 1.1 if 2 * n[x["d"]] >= all_ else 1)
            _, own, racks, _ = next(s for s in reversed(ROOTS) if x["age"] >= s[0]) if NEW else ROOTS[0]
            bare, r = r * own, 0
            for k, l in x["r"].items():
                r += RACKETS[k][2] * LEVEL_INCOME[l] * x["v"]
            r = bare + (r + makes(x)) * racks
            s += r * (0.8 if heat.get(x["d"], 0) >= 80 else 1)
        return s

    def strength(x, stage):  # crates a minute: a service's level; a money racket's size, as far as it is filled
        sort, k = stage
        if k not in x[sort]: return 0
        return x["r"][k] if sort == "r" else x["m"][k][0] * min(1, len(x["m"][k][1]) / ROOM[x["m"][k][0]])

    def lines():
        total = 0.0
        if not NEW or "lines" not in board: return 0.0
        for k, (a, b, c, worth, price) in LINES.items():
            flow_ = min(10 if "haul" in board else 4, *(sum(strength(x, s) for x in turfs) for s in (a, b, c)))
            if flow_ <= 0:
                age[k] = max(0, age.get(k, 0) - 3)
                continue
            if k not in opened:
                if cash < price * 1.2: continue
                opened.add(k)
                setup[0] += price
            for s in (a, b, c):
                best = max(turfs, key=lambda x: strength(x, s))
                heat[best["d"]] = heat.get(best["d"], 0) + LINE_HEAT * flow_
            before = age.get(k, 0)
            age[k] = before + 1
            for i, (m, _, got) in enumerate(LINE_STEPS):
                if got and before < m <= age[k] and (k, i) not in paid: paid.add((k, i)); gain[0] += got
            near = any(all(any(strength(x, s) for x in turfs if x["d"] == d) for s in (a, b, c)) for d in {x["d"] for x in turfs})
            total += flow_ * worth * (1 + next(b_ for m, b_, _ in reversed(LINE_STEPS) if age[k] >= m) + (SHORT if near else 0))
            mark("line " + k)
        return total
    age, paid, gain, linecash, rootcred, opened, setup = {}, set(), [0], [0.0], [0], set(), [0]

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
            missing = [s for l in LINES.values() for s in l[:3] if not any(strength(y, s) for y in turfs)] if PLANNER and "lines" in board else []
            empty = not x["r"] and not x["m"]
            if empty and missing:  # an empty turf goes to what a line still lacks
                able = [s for s in missing if not {**MONEY, **RACKETS}[s[1]][0] or {**MONEY, **RACKETS}[s[1]][0] in board]
                if able: x["gold"], x["want"] = able[0][0] == "m", able[0][1]
            slots = 2 if "slot2" in board else 1
            if x["gold"]:
                for k in sorted(golden, key=lambda k: k != x.get("want")):
                    node, price, dear, _, _ = MONEY[k]
                    if node and node not in board: continue
                    if k == "dock" and not x["water"]: continue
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
            i = income()
            extra = lines()
            linecash[0] = extra
            cash, setup[0] = cash - setup[0], 0
            flow = i + extra
            cash += i * .85 + extra - wage  # some of it never collected; the lines pay by themselves
            earned += i * .85 + extra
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
                lure = (sum(makes(x) for x in turfs) + linecash[0]) * (.5 if "hidden" in board else 1)
                p = min(.22, .02 + .04 * min(1, lure / 600) + .03 + .002 * min(20, len(turfs)) + .08 * top / 100 + .01 * min(4, bosses))
                if rng.random() < p:
                    minutes.next = t + 7
                    attacks[0] += 1
                    x = rng.choices(turfs, [1 + heat.get(y["d"], 0) / 25 + min(8, makes(y) * (.5 if "hidden" in board else 1) / 20) for y in turfs])[0]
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
                            targets.insert(0, (x["d"], x["v"]))
                            lost += 1
            if int(t) % 60 == 0: curve[int(t) // 60] = (len(turfs), life, cred, cash, flow, len(board), built, linecash[0], rootcred[0])
    minutes.next = 10
    attacks, wrecks = [0], []
    while t < hours * 60 and targets:
        d, v = targets[0] if rng.random() < .8 else rng.choice(targets[:8])
        n = round(min(27, 8 + min(1, wars / 10) * rng.choice([0, 4, 6, 12, 17])))
        minutes(4 + .3 * n + rng.uniform(2, 5))
        if rng.random() > .85: continue
        targets.remove((d, v))
        old = next((x for x in wrecks if x["d"] == d), None)  # won back: what is left there is yours again
        if old: wrecks.remove(old)
        turfs.append(old or dict(d=d, v=v, r={}, m={}, s=0, age=0, peak=0, gold=rng.random() < .6, water=rng.random() < .3))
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
            "whole crew mademen", "1 districts", "3 districts", "10 districts", "20 districts", "everything"] + ["line " + k for k in LINES]
    for k in want:
        v = [m[k] / 60 for m, _, _, _ in all_ if k in m]
        if v: print(f"  {k:22} {st.median(v):5.1f} h   (10-90 %: {st.quantiles(v, n=10)[0]:.1f}-{st.quantiles(v, n=10)[-1]:.1f})  {100 * len(v) // runs}%" if len(v) > 1 else k)
    print("  hour  turfs  lifetime  unspent cred    cash   $/min  nodes  $ built     lines  root cred")
    for h in (1, 2, 3, 5, 8, 12, 16, 20, 25, 30, 40):
        c = [x[h] for _, x, _, _ in all_ if h in x]
        if c: print(f"  {h:4}" + "".join(f"{st.median(z[i] for z in c):10.0f}" for i in range(9)))
    print(f"  attacks per hour {st.mean(a / (max(c) if c else 1) for _, c, a, _ in all_):.1f}, turfs lost {st.mean(l for _, _, _, l in all_):.0f}")


if __name__ == "__main__":
    main()
