// ARCHIVED 2026-12-18: src/roots.h as it was with the supply lines (0.8.0-dev, never released). Replaced by the trade.
// See README.md here. Not built: nothing includes this file.
// What a turf becomes when you hold on to it, and what your turfs make together. All of it runs by itself.
// Roots: every minute a turf is yours it gets more attached to you, in six steps (kRoots in data.h): more income, a runner who
// brings you its money, and people who look out for it.
// Supply lines (kLines): three rackets that feed each other, wherever they are. The weakest of the three sets the pace.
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

// ---- Supply lines -----------------------------------------------------------------------------------------------------------
struct LineState {
    bool open = false;
    float minutes = 0.f;  // running, all in all; every minute it stands still takes three
    int peak = 0;         // the step whose street cred was paid
    double earned = 0;
    bool ran = false;
};
LineState g_lines[kLineCount];
double g_linePot = 0;  // made, and on its way to you

struct LineNow {
    float crates[3] = {}, flow = 0.f, rate = 0.f;  // crates a minute, $ a minute
    int weak = 0, best[3] = {-1, -1, -1};          // the stage that sets the pace; the strongest turf of each
    bool together = false;                             // all of it in one district
};
// What a racket on this turf does for a line: a service's level; a money racket's size, as far as it's filled.
float crateRate(const Turf& t, const RacketSlot& s) {
    if (s.kind < 0 || s.level <= 0 || s.shut > 0) return 0.f;
    if (!kRackets[s.kind].money) return float(s.level);
    return float(s.level) * std::min(1.f, float(unitsPlaced(t, s.kind)) / float(kRoom[s.level]));
}
int lineStep(const LineState& l) {
    int s = 0;
    for (int i = 0; i < kLineSteps; ++i)
        if (l.minutes >= kLineStep[i].from) s = i;
    return s;
}
float lineCap() { return has(node::LongHaul) ? 10.f : 4.f; }
LineNow lineNow(int line) {
    LineNow n;
    const SupplyLine& l = kLines[line];
    std::map<int, unsigned> here;  // district: which of the three are there
    float top[3] = {};
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        const Turf& t = g_turfs[i];
        if (!mine(t) || underAttack(int(i))) continue;
        for (const RacketSlot& s : t.rackets)
            for (int k = 0; k < 3; ++k) {
                if (s.kind != l.stage[k]) continue;
                const float c = crateRate(t, s);
                if (c <= 0.f) continue;
                n.crates[k] += c;
                if (t.district >= 0) n.together = (here[t.district] |= 1u << k) == 7u || n.together;
                if (c > top[k]) top[k] = c, n.best[k] = int(i);
            }
    }
    for (int k = 1; k < 3; ++k)
        if (n.crates[k] < n.crates[n.weak]) n.weak = k;
    n.flow = std::min(n.crates[n.weak], lineCap());
    n.rate = n.flow * l.worth * g_eco.racketShare * (1.f + kLineStep[lineStep(g_lines[line])].bonus + (n.together ? kLineNear : 0.f));
    return n;
}
bool lineRuns(int line) { return g_lines[line].open && has(node::SupplyLines); }
float linesRate() {
    float v = 0.f;
    for (int i = 0; i < kLineCount; ++i)
        if (lineRuns(i)) v += lineNow(i).rate;
    return v;
}
void saveRoots();
void openLine(int line) {
    const SupplyLine& l = kLines[line];
    const LineNow n = lineNow(line);
    if (g_lines[line].open) return;
    if (n.flow <= 0.f) return notifyf("%s still needs a running %s.", l.name, lowerFirst(kRackets[l.stage[n.weak]].name).c_str());
    if (!pay(l.cost, "supply line")) return;
    g_lines[line] = LineState{};
    g_lines[line].open = g_lines[line].ran = true;
    notifyf("%s is running: %s. About %s a minute, by itself.", l.name, l.text, money(double(n.rate)).c_str());
    banner(upper(l.name), l.text);
    saveRoots();
}
void linesMinute() {
    for (Turf& t : g_turfs) t.lineLure = 0.f;
    if (!has(node::SupplyLines)) return;
    for (int i = 0; i < kLineCount; ++i) {
        LineState& s = g_lines[i];
        if (!s.open) continue;
        const SupplyLine& l = kLines[i];
        const LineNow n = lineNow(i);
        g_rootsDirty = true;
        const bool runs = n.flow > 0.f;
        if (runs != s.ran) {
            s.ran = runs;
            if (runs) notifyf("%s is running again.", l.name);
            else notifyf("%s stands still: no %s.", l.name, lowerFirst(kRackets[l.stage[n.weak]].name).c_str());
            logf("line %s: %s", l.key, runs ? "runs" : "stopped");
        }
        if (!runs) {
            s.minutes = std::max(0.f, s.minutes - 3.f);
            continue;
        }
        g_linePot += double(n.rate), s.earned += double(n.rate);
        const int before = lineStep(s);
        s.minutes += 1.f;
        if (const int after = lineStep(s); after > before) {
            int cred = 0;
            for (; s.peak < after; ++s.peak) cred += kLineStep[s.peak + 1].cred;
            cred = addCred(cred, "supply line");
            notifyf("%s: %s. It makes %d%% more now.%s", l.name, kLineStep[after].name, int(kLineStep[after].bonus * 100.f + 0.5f),
                    cred ? (" +" + std::to_string(cred) + " street cred.").c_str() : "");
        }
        for (int k = 0; k < 3; ++k) {  // the trade draws eyes: heat, and rivals who know where it goes through
            Turf& t = g_turfs[size_t(n.best[k])];
            addHeat(t.district, kLineHeat * n.flow * g_eco.heatShare);
            t.lineLure += n.rate / 3.f;
        }
    }
}
// The lines a racket is part of, for its text in the menu.
std::string linesWith(int kind) {
    std::string s;
    for (const SupplyLine& l : kLines)
        for (int k : l.stage)
            if (k == kind) s += (s.empty() ? "" : ", ") + std::string(l.name);
    return s;
}

// ---- Once a minute ---------------------------------------------------------------------------------------------------------
void bagmanMinute() {  // the round: every 5 minutes
    static int minutes = 0;
    if (++minutes < 5) return;
    minutes = 0;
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
    const double lines = std::floor(g_linePot);
    g_linePot -= lines;
    if (got >= 1) addCash(got, has(node::Bagman) ? "bagman" : "runners");
    if (lines >= 1) addCash(lines, "supply lines");
    if (got + lines < 25) return;
    std::string s = "+" + money(got + lines) + " brought to you: ";
    if (got >= 1) s += money(got) + " from " + std::to_string(stops) + (stops == 1 ? " turf" : " turfs");
    if (lines >= 1) s += std::string(got >= 1 ? ", " : "") + money(lines) + " from your supply lines";
    notifyf("%s.", s.c_str());
}
void rootsMinute(int here) {
    for (size_t i = 0; i < g_turfs.size(); ++i)
        if (Turf& t = g_turfs[i]; mine(t) && !t.safe && !underAttack(int(i))) addRoots(t, rootPace(t, int(i) == here));
    linesMinute();
    if (g_rootsDirty) saveRoots();
}

// ---- Saved -----------------------------------------------------------------------------------------------------------------
void saveRoots() {
    g_rootsDirty = false;
    const std::wstring path = g_dataDir + L"\\roots.txt", tmp = path + L".tmp";
    FILE* f = _wfopen(tmp.c_str(), L"wb");
    if (!f) return logf("roots.txt not saved");
    fprintf(f, "# Vice Wars: how long each turf has been yours. turf | minutes | highest step paid | $ brought in | attacks held\n"
               "# supply lines: > line | minutes running | highest step paid | $ made\n# $ on its way: pot | $\n");
    for (const Turf& t : g_turfs)
        if (!t.safe && (t.roots > 0.f || t.rootPeak || mine(t)))
            fprintf(f, "%s | %.1f | %d | %.0f | %d\n", t.name.c_str(), t.roots, t.rootPeak, t.earned, t.defended);
    for (int i = 0; i < kLineCount; ++i)
        if (const LineState& l = g_lines[i]; l.open) fprintf(f, "> %s | %.0f | %d | %.0f\n", kLines[i].key, l.minutes, l.peak, l.earned);
    fprintf(f, "pot | %.0f\n", g_linePot);
    const bool ok = ferror(f) == 0;
    if (fclose(f) != 0 || !ok || !MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) logf("roots.txt not saved");
}
void loadRoots() {
    for (LineState& l : g_lines) l = LineState{};
    g_linePot = 0;
    const bool first = GetFileAttributesW((g_dataDir + L"\\roots.txt").c_str()) == INVALID_FILE_ATTRIBUTES;
    if (first) {  // from before this: what you hold by now counts as an hour
        for (Turf& t : g_turfs)
            if (mine(t) && !t.safe) t.roots = kRoots[2].from, t.rootPeak = 2;
        g_rootsDirty = true;
        return;
    }
    auto number = [](const std::string& s, double top) {
        const double v = atof(s.c_str());
        return std::isfinite(v) ? std::clamp(v, 0.0, top) : 0.0;
    };
    for (const std::string& l : readLines(g_dataDir + L"\\roots.txt")) {
        const auto f = splitTrim(l[0] == '>' ? l.substr(1) : l, '|');
        if (f.size() == 2 && f[0] == "pot") g_linePot = number(f[1], 1e6);
        if (l[0] == '>' && f.size() >= 4)
            for (int i = 0; i < kLineCount; ++i)
                if (f[0] == kLines[i].key) {
                    LineState& s = g_lines[i];
                    s.open = s.ran = true, s.minutes = float(number(f[1], 1e6)), s.earned = number(f[3], 1e12);
                    s.peak = int(number(f[2], kLineSteps - 1));
                }
        if (l[0] != '>' && f.size() >= 5)
            for (Turf& t : g_turfs)
                if (t.name == f[0]) {
                    t.roots = float(number(f[1], 6000)), t.rootPeak = int(number(f[2], kRootSteps - 1));
                    t.earned = number(f[3], 1e12), t.defended = int(number(f[4], 1e6));
                }
    }
}
