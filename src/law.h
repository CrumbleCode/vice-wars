// The police, while you're wanted: your crew fights them too. Part of turfwar.cpp (included inside its namespace).
//
// The crew are in your relationship group and the police leave them be (law behaviour 0), so they used to stand by while
// the police shot at you. Now, while you have stars, the police near you are the crew's foes like a rival's men in an
// attack (nearestFoe), and your group and the police hate each other: the game's fight AI doesn't open fire on, or get
// fired on by, a group it doesn't hate. That, and the police's group, as ViceNet found them (MIT, plugin/src/vicenet.cpp,
// 2.1.43). What the two groups thought of each other is put back once you're no longer wanted.
#pragma once

namespace law {
constexpr Hash kPolice = 0xA49E591Cu;  // the police's relationship group
constexpr float kReach = 90.f;         // police further off are left alone
std::vector<Ped> g_cops;               // the police near you, while you're wanted
struct Was {
    bool on = false;
    Hash side = 0;
    int ours = 3, theirs = 3;  // what your group thought of them, and they of it
} g_was;

bool on() { return !g_cops.empty(); }
Ped nearest(const Vector3& at, float within) {
    Ped best;
    float bd = within;
    for (const Ped& p : g_cops) {
        if (!exists(p) || isKilled(p)) continue;
        const float d = dist2d(at, coords(p));
        if (d < bd) bd = d, best = p;
    }
    return best;
}
void putBack() {
    if (!g_was.on) return;
    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(g_was.ours, g_was.side, kPolice);
    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(g_was.theirs, kPolice, g_was.side);
    g_was = Was{};
}
void hate(const Ped& cop) {  // once, with the first of them
    if (g_was.on) return;
    const Ped m = me();
    const Hash side = PED::GET_PED_RELATIONSHIP_GROUP_HASH(m);
    if (!side || side == kPolice) return;
    auto sane = [](Hash r) { return int(r) >= 0 && (int(r) <= 5 || int(r) == 255) ? int(r) : 3; };
    g_was = {true, side, sane(PED::GET_RELATIONSHIP_BETWEEN_PEDS(m, cop)), sane(PED::GET_RELATIONSHIP_BETWEEN_PEDS(cop, m))};
    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(5, side, kPolice);
    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(5, kPolice, side);
}
void tick() {  // every second
    static uint64_t next = 0;
    if (now() < next) return;
    next = now() + 1000;
    const Ped m = me();
    const int stars = isDead(m) || g_war.on ? 0 : PLAYER::GET_PLAYER_WANTED_LEVEL(m);
    const bool wanted = stars > 0, was = on();
    g_cops.clear();
    // Who comes for you: from two stars on, all of them near you; at one star (a bump in traffic) only who has opened fire,
    // for the rest of it. An officer who only wants a word isn't shot at.
    static std::vector<Ped> shot;
    if (!wanted) shot.clear();
    if (wanted && !g_crew.empty())
        for (const Ped& p : passersBy(kReach, true, true)) {
            if (Hash(PED::GET_PED_RELATIONSHIP_GROUP_HASH(p)) != kPolice) continue;
            const bool fired = std::find(shot.begin(), shot.end(), p) != shot.end() || PED::IS_PED_SHOOTING(p) ||
                               vh::invoke<bool>(id::IS_PED_IN_COMBAT, p, m);
            if (fired && std::find(shot.begin(), shot.end(), p) == shot.end()) shot.push_back(p);
            if (stars >= 2 || fired) g_cops.push_back(p);
        }
    if (on()) hate(g_cops.front());
    else if (!wanted) putBack();
    if (on() && !was) logf("police: you're wanted, %zu of them near: your crew fights them", g_cops.size());
    if (!on() && was) logf("police: %s: your crew is back with you", wanted ? "none near any more" : "not wanted any more");
}
}  // namespace law
