// Somebody in the street who opens fire on you, with no gang and no badge (the owner of the car you just took): your crew
// takes them on. Part of turfwar.cpp (included inside its namespace).
//
// Only who shoots at you or your crew, or hurt one of you with a weapon in hand. A punch, a scream or somebody else's fight
// is left alone. The police are law.h's, and a war, a raid or a drive-by comes first. They are fought like a rival's men
// (nearestFoe), which needs no hostile groups: the defenders are in the game's own groups too.
#pragma once

namespace trouble {
constexpr float kNear = 60.f;        // further off they're let go
constexpr uint64_t kCalm = 20000;    // no sign of a fight for this long: over
struct Foe {
    Ped ped;
    uint64_t seen = 0;  // the last time they shot at you
};
std::vector<Foe> g_foes;
std::vector<Ped> g_around;    // who is near you, looked up once a second
std::vector<Ped> g_fired;     // who of them fired since the last tick
std::vector<Ped> g_hurtOnce;  // the game remembers who hurt you: each counts once

bool on() { return !g_foes.empty(); }
Ped nearest(const Vector3& at, float within) {
    Ped best;
    float bd = within;
    for (const Foe& f : g_foes) {
        if (!exists(f.ped) || isKilled(f.ped)) continue;
        const float d = dist2d(at, coords(f.ped));
        if (d < bd) bd = d, best = f.ped;
    }
    return best;
}
bool known(const std::vector<Ped>& list, const Ped& p) { return std::find(list.begin(), list.end(), p) != list.end(); }
bool facing(const Ped& p, const Vector3& at) {  // within 15 degrees
    const float off = headingTo(coords(p), at) - heading(p);
    return std::cos(off) > 0.966f;
}
void sign(const Ped& p, const char* how) {
    for (Foe& f : g_foes)
        if (f.ped == p) return void(f.seen = now());
    logf("trouble: somebody %s, %.0f m away: your crew takes them on", how, dist2d(coords(p), coords(me())));
    g_foes.push_back({p, now()});
}
void frameTick() {  // every frame: a shot lasts only a few
    for (const Ped& p : g_around)
        if (!known(g_fired, p) && exists(p) && PED::IS_PED_SHOOTING(p)) g_fired.push_back(p);
}
void tick() {  // every 250 ms
    std::vector<Ped> fired;
    fired.swap(g_fired);
    const Ped m = me();
    if (isDead(m) || g_crew.empty() || g_war.on || g_attack.phase == Attack::Live || hit::going()) {
        g_foes.clear(), g_around.clear();
        return;
    }
    std::vector<Ped> us{m};
    for (const CrewMember& c : g_crew)
        if (c.deadAt == 0 && exists(c.ped)) us.push_back(c.ped);
    static uint64_t next = 0;
    const bool look = now() >= next;
    if (look) {
        next = now() + 1000;
        g_around.clear();
        const Hash side = PED::GET_PED_RELATIONSHIP_GROUP_HASH(m);
        for (const Ped& p : passersBy(kNear, true, true)) {
            if (known(us, p) || known(g_sentries, p)) continue;  // a rival's lookouts start a war when there's trouble
            const Hash group = PED::GET_PED_RELATIONSHIP_GROUP_HASH(p);
            if (group == law::kPolice || (side && group == side)) continue;
            g_around.push_back(p);
        }
        g_hurtOnce.erase(std::remove_if(g_hurtOnce.begin(), g_hurtOnce.end(), [](const Ped& p) { return !exists(p); }), g_hurtOnce.end());
    }
    for (const Ped& p : g_around) {
        if (!exists(p) || isKilled(p)) continue;
        const bool shooting = known(fired, p);
        if (!shooting && !look) continue;
        if (!WEAPON::IS_PED_ARMED(p, 7)) continue;
        bool atUs = false, hurt = false;
        for (const Ped& u : us) {
            if (shooting) atUs = atUs || facing(p, coords(u)) || vh::invoke<bool>(id::IS_PED_IN_COMBAT, p, u);
            if (look) hurt = hurt || ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(u, p, FALSE, FALSE);
        }
        if (atUs) sign(p, "shoots at you");
        if (hurt && !known(g_hurtOnce, p)) g_hurtOnce.push_back(p), sign(p, "hurt one of you");
    }
    if (!on()) return;
    const Vector3 here = coords(m);
    g_foes.erase(std::remove_if(g_foes.begin(), g_foes.end(), [&here](const Foe& f) {
        return !exists(f.ped) || isKilled(f.ped) || dist2d(coords(f.ped), here) > kNear || now() - f.seen > kCalm;
    }), g_foes.end());
    if (!on()) logf("trouble: over: your crew is back with you");
}
}  // namespace trouble
