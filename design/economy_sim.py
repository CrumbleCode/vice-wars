"""Turf War economy simulation (v2): fast start, then a tapering curve; an unlock board instead of a fixed route.

Run: python -I design/economy_sim.py
A bot plays in real minutes: it takes turfs, defends some, collects income and spends cred on the board (it picks a
random affordable node, so every run takes another route: the board has no fixed order). It prints one run and the
spread over 300 runs: unlocks in the first 30 minutes, when each rank comes, the longest stretch without anything new.
The mod will read the same numbers from economy.ini.
"""
import random
import statistics

# Ranks by lifetime cred (never spent): many early, wide apart later. name, lifetime cred, crew size
RANKS = [("Nobody", 0, 2), ("Hustler", 25, 3), ("Corner Crew", 70, 3), ("Street Gang", 160, 4), ("Set", 350, 5),
         ("Outfit", 700, 5), ("Syndicate", 1300, 6), ("Crime Family", 2300, 7), ("Established Power", 4000, 7)]

# The unlock board: (branch, name, cred, rank needed, $). Nodes in a branch need the one before it in that branch;
# branches are independent, so the order across branches is the player's.
BOARD = [
    ("Crew", "Soldier tier", 30, 1, 0), ("Crew", "Enforcer tier", 160, 3, 0), ("Crew", "Veteran tier", 600, 5, 0),
    ("Crew", "Specialist: medic", 300, 4, 0), ("Crew", "Specialist: heavy gunner", 900, 6, 0),
    ("Arsenal", "SMGs", 20, 0, 400), ("Arsenal", "Shotguns", 80, 2, 700), ("Arsenal", "Rifles", 300, 4, 1500),
    ("Arsenal", "Body armour", 450, 5, 2000), ("Arsenal", "Heavy weapons", 1000, 6, 4000),
    ("Rides", "Street car", 40, 1, 2000), ("Rides", "Gang SUV", 200, 3, 7000), ("Rides", "Armored van", 800, 6, 20000),
    ("Turf", "Fronts (+income)", 50, 1, 0), ("Turf", "Guards", 120, 2, 0), ("Turf", "Runner (auto-collect)", 400, 4, 0),
    ("Turf", "Fortify (guard level 2)", 700, 5, 0),
    ("Style", "Gang colours", 10, 0, 0), ("Style", "Gang outfits", 60, 1, 1000), ("Style", "Tags on your turfs", 150, 3, 0),
    ("Style", "Custom car paint", 250, 4, 3000),
]

T = dict(
    start_cash=1500,
    tiers=[("Rookie", 300, 2, 30), ("Soldier", 1000, 5, 45), ("Enforcer", 3500, 12, 60), ("Veteran", 9000, 25, 75)],
    turf_income=15, stash_minutes=40, front_bonus=0.6, front_cost=2000, guard_cost=1200, guard_wage=3,
    # war cred: big for the first wars (a fast start), then the base. "first_bonus" per war, fading over 8 wars
    war_cred=20, war_cred_per_def=1, first_bonus=[30, 25, 20, 15, 12, 10, 8, 5],
    defend_cred=12, kill_cred=1, war_cash=100,
    side_job_cred=8, side_job_cash=400, side_jobs_per_hour=3,    # other ways to earn: jobs, drug corners...
    defenders_base=5, defenders_per_turf_held=0.45,
    counter_per_turf_per_hour=0.35, you_respond=0.5, total_turfs=60,
)


def sim(hours=14, seed=1, verbose=True):
    rnd = random.Random(seed)
    cash, cred, life = T["start_cash"], 0, 0
    crew, turfs, fronts, guards, wars = [], 1, 0, 0, 0
    owned = set()
    t, log, rank, next_war, stash, next_job = 0.0, [], 0, 2.0, 0.0, 10.0
    def rank_of(l): return max(i for i, r in enumerate(RANKS) if l >= r[1])
    def has(name): return name in owned
    def tier_top():
        return 3 if has("Veteran tier") else 2 if has("Enforcer tier") else 1 if has("Soldier tier") else 0
    def gain(c, why):
        nonlocal cred, life
        cred += c; life += c
    while t < hours * 60:
        t += 1.0
        bonus = T["front_bonus"] if has("Fronts (+income)") else 0
        income = T["turf_income"] * (turfs + fronts * bonus)
        stash = min(stash + income, income * T["stash_minutes"])
        wages = sum(T["tiers"][m][2] for m in crew) + guards * T["guard_wage"]
        cash -= wages
        if has("Runner (auto-collect)") or t % 10 < 1: cash += stash; stash = 0
        arms = sum(has(n) for n in ("SMGs", "Shotguns", "Rifles", "Heavy weapons")) + has("Body armour")
        power = 1 + sum(T["tiers"][m][3] for m in crew) / 100 * (1 + 0.12 * arms)
        if turfs > 1 and rnd.random() < T["counter_per_turf_per_hour"] / 60 * (turfs - 1):
            guarded = rnd.random() < guards / max(1, turfs)
            ok = rnd.random() < (min(0.95, 0.5 + 0.12 * power) if rnd.random() < T["you_respond"] else 0.8 if guarded else 0.15)
            if ok: gain(T["defend_cred"], "defend")
            else: turfs -= 1; fronts = min(fronts, turfs); guards = min(guards, turfs); log.append((t, "-lost a turf"))
        if t >= next_job:
            gain(T["side_job_cred"], "job"); cash += T["side_job_cash"]
            next_job = t + rnd.expovariate(T["side_jobs_per_hour"] / 60)
        if t >= next_war and turfs < T["total_turfs"]:
            d = int(T["defenders_base"] + T["defenders_per_turf_held"] * turfs)
            if rnd.random() < min(0.95, 0.5 + 0.15 * power - 0.012 * d):
                turfs += 1
                fb = T["first_bonus"][wars] if wars < len(T["first_bonus"]) else 0
                wars += 1
                gain(T["war_cred"] + fb + (T["war_cred_per_def"] + T["kill_cred"]) * d, "war")
                cash += T["war_cash"] * d
            next_war = t + rnd.uniform(6, 10)
        r = rank_of(life)
        if r != rank: rank = r; log.append((t, "rank " + RANKS[r][0]))
        # the board: a random affordable node (sandbox: no fixed route)
        avail = [n for n in BOARD if n[1] not in owned and cred >= n[2] and rank >= n[3] and cash >= n[4] + 300
                 and all(m[1] in owned for m in BOARD[:BOARD.index(n)] if m[0] == n[0])]
        if avail:
            n = rnd.choice(avail)
            cred -= n[2]; cash -= n[4]; owned.add(n[1]); log.append((t, f"unlocked {n[0]}: {n[1]}"))
        cap, best = RANKS[rank][2], tier_top()
        reserve = 10 * wages + 300
        if len(crew) < cap and cash >= T["tiers"][best][1] + reserve + T["tiers"][best][2] * 10:
            cash -= T["tiers"][best][1]; crew.append(best)
        elif crew and min(crew) < best and cash >= T["tiers"][best][1] + reserve:
            crew.remove(min(crew)); cash -= T["tiers"][best][1]; crew.append(best)
        elif has("Guards") and guards < turfs - 1 and cash >= T["guard_cost"] + reserve:
            cash -= T["guard_cost"]; guards += 1
        elif has("Fronts (+income)") and fronts < turfs and cash >= T["front_cost"] + reserve:
            cash -= T["front_cost"]; fronts += 1
        if cash < 0 and crew: crew.remove(min(crew)); log.append((t, "-crew member left (unpaid)"))
        if verbose and (int(t) in (10, 20, 30, 45) or int(t) % 60 == 0):
            names = "".join(sorted("RSEV"[m] for m in crew))
            print(f"{t/60:5.2f} h  {RANKS[rank][0]:17} turfs {turfs:2}  cash {cash:7.0f}  cred {cred:5.0f} "
                  f"(life {life:5.0f})  crew {names:7}  unlocks {len(owned):2}/{len(BOARD)}  in {income:5.0f} out {wages:4.0f}")
    if verbose:
        for e in log:
            if not e[1].startswith("-"): print(f"   {e[0]:6.0f} min  {e[1]}")
    return log


if __name__ == "__main__":
    sim()
    runs = [sim(seed=s, verbose=False) for s in range(300)]
    good = [[t for t, w in r if not w.startswith("-")] for r in runs]
    first30 = [sum(1 for t in g if t <= 30) for g in good]
    print(f"\nnew things (ranks + unlocks) in the first 30 min: median {statistics.median(first30)}, min {min(first30)}")
    for a, b in ((0, 30), (30, 60), (60, 120), (120, 240), (240, 480), (480, 840)):
        per = [sum(1 for t in g if a < t <= b) for g in good]
        print(f"  {a:3}-{b:3} min: median {statistics.median(per):4.1f} new things  ({statistics.median(per) / (b - a) * 60:4.1f} per hour)")
    gaps = []
    for g in good:
        ts = [0.0] + sorted(g)
        gaps.append(max(b - a for a, b in zip(ts, ts[1:])))
    print(f"longest stretch without anything new: median {statistics.median(gaps):.0f} min, worst {max(gaps):.0f} min")
    for i, (name, _, _) in enumerate(RANKS[1:], 1):
        at = [t for r in runs for t, w in r if w == "rank " + name]
        if at: print(f"  {name:18} median {statistics.median(at) / 60:5.2f} h  ({len(at)}/300 runs)")
    orders = {tuple(w for _, w in r if w.startswith("unlocked"))[:5] for r in runs}
    print(f"different orders of the first 5 unlocks across 300 runs: {len(orders)}")
