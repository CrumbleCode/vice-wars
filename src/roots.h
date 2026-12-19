// What a turf becomes when you hold on to it, and what your turfs make together. All of it runs by itself.
// Roots: every minute a turf is yours it gets more attached to you, in six steps (kRoots in data.h): more income, a runner who
// brings you its money, and people who look out for it.
// The trade: what your grow houses, labs, presses and docks make sells on your own strips and in your nightlife for more;
// the rest goes to wholesale, better through a fence (g_trade, district.h).
// Part of turfwar.cpp, after the ranks and the boss. Saved in roots.txt. Balanced in design/economy_sim.py.
#pragma once

// ---- Roots ----------------------------------------------------------------------------------------------------------------
bool g_rootsDirty = false;
float rootPace(const Turf& t, bool there) {  // minutes of roots for every minute you hold it
    return 1.f + (there ? 1.f : 0.f) + (guardsPosted(t.name) > 0 ? 0.25f : 0.f) + (t.tagged ? 0.25f : 0.f) + (comfortPieces(t) >= 3 ? 0.25f : 0.f);
}
void addRoots(Turf& t, float minutes) {
    if (t.safe) return;
    const int before = rootStep(t);
    t.roots = std::clamp(t.roots + minutes, 0.f, 6000.f);
    g_rootsDirty = true;
    const int after = rootStep(t);
    if (after < before) return notifyf("%s is drifting away from you: %s now.", t.name.c_str(), kRoots[after].name);
    if (after == before || !mine(t)) return;
    const RootStep& s = kRoots[after];
    int cred = 0;
    for (; t.rootPeak < after; ++t.rootPeak) cred += kRoots[t.rootPeak + 1].cred;  // once for every step, also when you lose it and come back
    cred = addCred(cred, "roots");
    notifyf("%s: %s. %s%s", t.name.c_str(), s.name, s.news, cred ? (" +" + std::to_string(cred) + " street cred.").c_str() : "");
    if (after >= 3) banner(upper(s.name), t.name + ": " + s.news);
    logf("roots: %s is now %s (%.0f min)", t.name.c_str(), s.name, t.roots);
}
void rootsHeld(Turf& t, bool fought) { ++t.defended, addRoots(t, fought ? 15.f : 5.f); }
void rootsLost(Turf& t) { t.roots *= 0.5f, g_rootsDirty = true; }  // it remembers you: half is still there when you win it back
void countEarned(Turf& t, double v) { t.earned += v, g_rootsDirty = true; }

// Every 5 minutes the money comes to you. A turf with roots has a runner, who keeps a share that gets smaller; the bagman does
// the round of every turf, for a tenth (nothing in districts you run). Whoever is cheapest goes.
float carriedCut(const Turf& t) {  // the share you don't see; below 0: nobody goes there
    if (t.safe) return 0.f;  // you live there
    float cut = rootStep(t) > 0 ? kRoots[rootStep(t)].cut : -1.f;
    if (has(node::Bagman)) {
        const District* d = districtOf(t);
        const float bag = d && d->boss ? 0.f : 0.1f;
        cut = cut < 0.f ? bag : std::min(cut, bag);
    }
    return cut;
}

// ---- The trade ---------------------------------------------------------------------------------------------------------------
// What you make and where it sells, now. HEAT: once a minute, where it sells draws heat and rivals.
void tradeUpdate(bool heat = false) {
    Trade n;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        Turf& t = g_turfs[i];
        t.streetLure = 0.f;
        if (!mine(t) || underAttack(int(i))) continue;
        for (const RacketSlot& s : t.rackets)
            if (s.kind >= 0 && productRacket(s.kind)) n.made += racketRate(t, s, true, false);
        n.room += streetRoom(t);
        n.fence = n.fence || t.fence;
    }
    n.sold = std::min(n.made, n.room);
    n.share = n.made > 0.f ? n.sold / n.made : 0.f;
    g_trade = n;
    if (n.sold <= 0.f) return;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        Turf& t = g_turfs[i];
        const float room = streetRoom(t);
        if (room <= 0.f || underAttack(int(i))) continue;
        const float here = room * n.sold / n.room;  // every corner sells its share
        t.streetLure = 0.5f * here;
        if (heat) addHeat(t.district, kStreetHeat * here * g_eco.heatShare * (t.hot ? 1.5f : 1.f));
    }
}
// What the trade adds, $ a minute: on top of what the product makes.
float tradeRate() { return (g_trade.made > 0.f ? g_trade.made : 0.f) * tradeBonus(); }

// ---- Once a minute ---------------------------------------------------------------------------------------------------------
bool g_runnerDue = false;  // a runner does the round of a turf near you (spots.h)
void bagmanMinute() {  // the round: every 5 minutes
    static int minutes = 0;
    if (++minutes < 5) return;
    minutes = 0;
    g_runnerDue = true;
    const double books = 1.0 + double(kBooks[specSkill(spec::Books)]);
    double got = 0;
    int stops = 0;
    for (Turf& t : g_turfs) {
        if (!mine(t) || underAttack(int(&t - g_turfs.data()))) continue;
        const float cut = carriedCut(t);
        if (cut < 0.f) continue;
        double here = double(std::floor(t.stash)) * books;
        t.stash -= std::floor(t.stash);
        for (RacketSlot& s : t.rackets)
            if (s.kind == racket::Dock && s.waiting) s.waiting = false, s.clock = 0.f, here += 12.0 * double(racketRate(t, s, true));
        here = std::floor(here * (1.0 - double(cut)));
        if (here < 1) continue;
        got += here, ++stops;
        countEarned(t, here);
    }
    if (got >= 1) addCash(got, has(node::Bagman) ? "bagman" : "runners");
    if (got >= 25) notifyf("+%s brought to you from %d %s.", money(got).c_str(), stops, stops == 1 ? "turf" : "turfs");
}
void saveRoots();
void rootsMinute(int here) {
    for (size_t i = 0; i < g_turfs.size(); ++i)
        if (Turf& t = g_turfs[i]; mine(t) && !t.safe && !underAttack(int(i))) addRoots(t, rootPace(t, int(i) == here));
    tradeUpdate(true);
    if (g_rootsDirty) saveRoots();
}

// ---- Saved -----------------------------------------------------------------------------------------------------------------
void saveRoots() {
    g_rootsDirty = false;
    const std::wstring path = g_dataDir + L"\\roots.txt", tmp = path + L".tmp";
    FILE* f = _wfopen(tmp.c_str(), L"wb");
    if (!f) return logf("roots.txt not saved");
    fprintf(f, "# Vice Wars: how long each turf has been yours. turf | minutes | highest step paid | $ brought in | attacks held\n");
    for (const Turf& t : g_turfs)
        if (!t.safe && (t.roots > 0.f || t.rootPeak || mine(t)))
            fprintf(f, "%s | %.1f | %d | %.0f | %d\n", t.name.c_str(), t.roots, t.rootPeak, t.earned, t.defended);
    const bool ok = ferror(f) == 0;
    if (fclose(f) != 0 || !ok || !MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) logf("roots.txt not saved");
}
void loadRoots() {
    const bool first = GetFileAttributesW((g_dataDir + L"\\roots.txt").c_str()) == INVALID_FILE_ATTRIBUTES;
    if (first) {  // from before this: what you hold by now counts as an hour
        for (Turf& t : g_turfs)
            if (mine(t) && !t.safe) t.roots = kRoots[2].from, t.rootPeak = 2;
        g_rootsDirty = true;
        return tradeUpdate();
    }
    auto number = [](const std::string& s, double top) {
        const double v = atof(s.c_str());
        return std::isfinite(v) ? std::clamp(v, 0.0, top) : 0.0;
    };
    for (const std::string& l : readLines(g_dataDir + L"\\roots.txt")) {
        const auto f = splitTrim(l, '|');  // lines of 0.8's supply lines ("> ...", "pot | ...") are left behind
        if (l[0] != '>' && f.size() >= 5)
            for (Turf& t : g_turfs)
                if (t.name == f[0] || t.name == newName(f[0])) {
                    t.roots = float(number(f[1], 6000)), t.rootPeak = int(number(f[2], kRootSteps - 1));
                    t.earned = number(f[3], 1e12), t.defended = int(number(f[4], 1e6));
                }
    }
    tradeUpdate();
}
