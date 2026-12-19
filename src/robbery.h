// Holding up the game's own shops (the 24/7s, the gas stations): it counts in the turf war, both ways.
// - You rob one on a rival's turf: that turf has two defenders fewer and no lookouts for 15 minutes; street cred by its
//   stars; they think less of you.
// - A rival robs one of your businesses now and then (about once an hour, while you're elsewhere): that turf loses half an
//   hour of roots and earns a quarter less for 20 minutes, unless somebody of yours guards it there.
// How a hold-up is seen (not seen in the game yet, 2026-12-19): the game says a robbery site is within 30 m of you, and your
// cash goes up by $20 or more while you're armed or wanted. One per shop every 15 minutes.
// The game's robbery-site natives: rage.tools (ragetools/vi-natives on GitHub, "medium"); the wallet: ViceHook 0.14 moneyGet.
// Part of turfwar.cpp, after shopkeep.h.
#pragma once

namespace rob {

constexpr float kRootsLost = 30.f;                                 // minutes of roots a hold-up costs a turf
constexpr uint64_t kDownFor = 20 * 60000, kScaredFor = 15 * 60000;  // earning a quarter less; fewer defenders, no lookouts
int64_t (*g_wallet)() = wallet;                                     // the tests have their own
uint32_t (*g_siteNear)(const Vector3&) = [](const Vector3& at) { return vh::invoke<uint32_t>(kNearestRobberySite, at, 30.f, FALSE, FALSE); };
float (*g_roll)() = [] { return frand(0.f, 1.f); };
std::map<uint32_t, uint64_t> g_done;  // site: not again before then

// What one of your turfs loses when a rival holds up a business there. (A rival's turf has no roots or income of its own in
// Vice Wars: there it costs them defenders.)
void hit(Turf& t) {
    t.robbedUntil = now() + kDownFor;
    t.roots = std::max(0.f, t.roots - kRootsLost);
    g_rootsDirty = true;
}

// You held one up.
void robbed(uint32_t site, int ti, int64_t took) {
    g_done[site] = now() + 15 * 60000;
    if (ti < 0) return logf("hold-up: site %08X, $%lld, on no turf", site, static_cast<long long>(took));
    Turf& t = g_turfs[size_t(ti)];
    logf("hold-up: site %08X on %s ($%lld)", site, t.name.c_str(), static_cast<long long>(took));
    if (mine(t) || t.safe) return;
    const Gang* g = gangById(t.owner);
    t.scaredUntil = std::max(t.scaredUntil, now() + kScaredFor);
    const int cred = addCred(3 + std::clamp(t.stars, 0, 5), "held up a rival's shop");
    if (g) changeStanding(g->id, -2, "held up one of their shops");
    // Their lookouts out front see it and come for you: the war for this turf, two defenders fewer (turfwar.cpp, sentries).
    if (g_sentryTurf == ti && std::any_of(g_sentries.begin(), g_sentries.end(), [&](const Ped& s) { return exists(s) && !isKilled(s) && dist2d(coords(s), coords(me())) < 80.f; })) {
        g_sentryAlarm = true;
        logf("hold-up: their lookouts saw it");
        return (void)notifyf("+%d street cred. But %s's lookouts saw it!", cred, g ? g->name.c_str() : "their");
    }
    notifyf("You hit %s where it hurts: %s has two defenders fewer and no lookouts for 15 minutes. +%d street cred.",
            g ? g->name.c_str() : "them", t.name.c_str(), cred);
}

void tick() {
    static uint64_t next = 0;
    static int64_t before = -1;
    if (now() < next) return;
    next = now() + 500;
    const int64_t cash = g_wallet();
    if (cash < 0) return;
    const int64_t was = before;
    before = cash;
    if (was < 0 || cash - was < 20) return;
    const Ped p = me();
    const Vector3 at = coords(p);
    const uint32_t site = g_siteNear(at);
    if (!site || now() < g_done[site]) return;
    if (!WEAPON::IS_PED_ARMED(p, 6) && PLAYER::GET_PLAYER_WANTED_LEVEL(p) == 0) return;  // 6: guns of every kind
    robbed(site, turfAt(at), cash - was);
}

// Once a minute: now and then a rival hits one of your businesses.
void minute(int here) {
    if (g_war.on || g_attack.phase != Attack::None || g_roll() > 1.f / 60.f) return;
    std::vector<int> can;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        const Turf& t = g_turfs[i];
        if (!mine(t) || t.safe || int(i) == here || now() < t.robbedUntil) continue;
        for (const Spot& s : t.spots)
            if (s.paying) {
                can.push_back(int(i));
                break;
            }
    }
    if (can.empty()) return;
    Turf& t = g_turfs[size_t(can[size_t(g_roll() * float(can.size())) % can.size()])];
    const Turf* by = nullptr;  // the nearest rival
    for (const Turf& o : g_turfs)
        if (!mine(o) && !o.safe && gangById(o.owner) && (!by || dist2d(o.center, t.center) < dist2d(by->center, t.center))) by = &o;
    const Gang* g = by ? gangById(by->owner) : nullptr;
    if (!g) return;
    const Spot* s = nullptr;
    for (const Spot& o : t.spots)
        if (o.paying && (!s || g_roll() < 0.5f)) s = &o;
    const std::string what = s ? spotWords(mainKind(*s)) : "a shop";
    if (guardsPosted(t.name) > 0) {
        logf("hold-up: %s tried %s on %s; the guards ran them off", g->name.c_str(), what.c_str(), t.name.c_str());
        return notifyf("%s tried to hold up the %s on %s. Your people there ran them off.", g->name.c_str(), what.c_str(), t.name.c_str());
    }
    hit(t);
    logf("hold-up: %s robbed %s on %s", g->name.c_str(), what.c_str(), t.name.c_str());
    notifyf("%s held up the %s on %s. It earns a quarter less for 20 minutes, and people there trust you a little less. Somebody "
            "guarding it would have stopped them.",
            g->name.c_str(), what.c_str(), t.name.c_str());
}

}  // namespace rob
