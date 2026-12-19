// Hits: a gang with bad blood (standing under 40) now and then sends a car after you while you drive. It comes up from
// behind, tries to run you off the road, and the ones in it shoot from the windows; stop, or wreck them, and they get out to
// finish it on foot. How many and how tough grows with your rank. Win (all of them down) and it pays, in cash and street
// cred; get away (450 m for 20 s) and that's that. Never two at once, never during an attack or a war, at least 25 minutes
// apart, and the same gang not again within 45. On Key Lento the two strongest gangs send nobody.
// Driving after you: three ways to ask the game, as for the drive-bys (none seen in this game yet, 2026-12-19): its chase
// task, its "ram" vehicle mission (GTA V's mission 2), and driving to where you are, asked again every 1.5 s. A way that
// doesn't move the car within 8 s is dropped for the next, and the log says which one works.
// Part of turfwar.cpp, after robbery.h.
#pragma once

namespace hit {

constexpr int kBadBlood = 40;                 // standing under this: they may send one
constexpr uint64_t kGap = 25 * 60000;         // between two hits
constexpr uint64_t kSameGang = 45 * 60000;    // the same gang again
constexpr uint64_t kGiveUp = 5 * 60000;       // a chase that goes on this long: they give up
constexpr int kWays = 3;
const char* const kWayNames[kWays] = {"chase task", "ram mission", "driving to you"};
float (*g_roll)() = [] { return frand(0.f, 1.f); };  // the tests have their own

struct Hit {
    enum Stage { None, Coming, Tail, Fight } stage = None;
    std::string gang;
    Vehicle car;
    std::vector<Ped> people;
    std::vector<int> dots;
    int carBlip = 0, size = 0;
    std::vector<bool> down;  // seen dead (not just gone: a load takes them too)
    int way = 0, tried = 0;
    bool works = false;
    Drive drive;
    Vector3 wayFrom{};
    uint64_t at = 0, wayAt = 0, orderAt = 0, farSince = 0, stillSince = 0, fightAt = 0;
};
Hit g_hit;
uint64_t g_next = 0;                          // no hit before then
std::map<std::string, uint64_t> g_gangNext;   // that gang: not before then
int g_wayFound = -1;                          // the way that moved a car, once one did
Vector3 g_trail[16]{};                        // where you were, the last 4 s
int g_trailAt = 0;
bool g_trailFull = false;

bool going() { return g_hit.stage != Hit::None; }
bool onFoot() { return g_hit.stage == Hit::Fight; }
// For your crew (turfwar.cpp, nearestFoe): the nearest of them still up, while they chase you or fight.
Ped nearest(const Vector3& at, float within) {
    Ped best;
    if (g_hit.stage != Hit::Tail && g_hit.stage != Hit::Fight) return best;
    float bd = within;
    for (const Ped& p : g_hit.people) {
        if (!exists(p) || isKilled(p)) continue;
        const float d = dist2d(at, coords(p));
        if (d < bd) bd = d, best = p;
    }
    return best;
}
int crewSize() {  // how many come: two at the start, four from rank 4
    const int r = rankIndex();
    return r >= 4 ? 4 : r >= 2 ? 3 : 2;
}
int cashFor(int size) { return (250 + 150 * rankIndex()) * size / 2; }
int credFor(int size) { return 3 + 2 * size; }

bool driving() {
    const Ped p = me();
    if (!PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) return false;
    const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(p, FALSE);
    return exists(v) && VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1) == p;
}

bool holdsTurfs(const std::string& gang) {
    for (const Turf& t : g_turfs)
        if (t.owner == gang) return true;
    return false;
}
// Who would send one now: a gang with bad blood, the worse the likelier. FORCE (the menu's test): the one that likes you least.
const Gang* sender(const Vector3& at, bool force) {
    std::vector<const Gang*> can;
    std::vector<float> w;
    const Gang* worst = nullptr;
    for (const Gang& g : g_gangs) {
        if (!holdsTurfs(g.id) || (strongGang(g.id) && onStarterIsland(at))) continue;
        if (!worst || standing(g.id) < standing(worst->id)) worst = &g;
        const int s = standing(g.id);
        if (s >= kBadBlood || now() < g_gangNext[g.id]) continue;
        can.push_back(&g), w.push_back(float(kBadBlood - s));
    }
    if (force) return worst;
    if (can.empty()) return nullptr;
    float sum = 0.f;
    for (float x : w) sum += x;
    float r = g_roll() * sum;
    for (size_t i = 0; i < can.size(); ++i)
        if ((r -= w[i]) <= 0.f) return can[i];
    return can.back();
}
// The chance a minute that one of them sends a car: 2% with standing just under 40, 8% at 0.
float chance() {
    int worst = 100;
    const Vector3 at = coords(me());
    for (const Gang& g : g_gangs)
        if (holdsTurfs(g.id) && !(strongGang(g.id) && onStarterIsland(at)) && now() >= g_gangNext[g.id]) worst = std::min(worst, standing(g.id));
    if (worst >= kBadBlood) return 0.f;
    return 0.02f + 0.06f * float(kBadBlood - worst) / float(kBadBlood);
}

// Where the car starts: a road 110-170 m behind you (the way you came), not in view if it can be helped.
bool startSpot(Vector3* from, float* face) {
    const Vector3 at = coords(me());
    const Vector3 back = g_trailFull ? g_trail[g_trailAt] : at;  // 4 s ago
    float dx = back.x - at.x, dy = back.y - at.y;
    const float len = std::hypot(dx, dy);
    const bool moving = len > 8.f;
    if (moving) dx /= len, dy /= len;
    for (int tries = 0; tries < 24; ++tries) {
        const float a = moving ? frand(-0.7f, 0.7f) : frand(0.f, 6.2831853f), r = frand(110.f, 170.f);
        const float ux = moving ? dx * std::cos(a) - dy * std::sin(a) : -std::sin(a), uy = moving ? dx * std::sin(a) + dy * std::cos(a) : std::cos(a);
        Vector3 p;
        float h;
        if (!roadNode(vec(at.x + ux * r, at.y + uy * r, at.z), &p, &h)) continue;
        const float gap = dist2d(p, at);
        if (gap < 80.f || gap > 230.f) continue;
        if (tries < 14 && CAM::IS_SPHERE_VISIBLE(vec(p.x, p.y, p.z + 1.f), 2.f)) continue;
        *from = p;
        *face = headingTo(p, at);
        return true;
    }
    return false;
}

void order() {
    Hit& h = g_hit;
    if (h.people.empty() || !exists(h.car)) return;
    const Ped d = h.people[0];
    h.orderAt = now();
    if (h.way == 0) {
        TASK::TASK_VEHICLE_CHASE(d, me(), 0);
        TASK::SET_TASK_VEHICLE_CHASE_IDEAL_PURSUIT_DISTANCE(d, 0.f);
    } else if (h.way == 1) {
        TASK::TASK_VEHICLE_MISSION_PED_TARGET(d, h.car, me(), 2, 40.f, Hash(kDriveFast), 0.f, 0.f, TRUE);  // 2: ram
    } else {
        driveTo(d, h.car, coords(me()), 38.f, h.drive);
    }
}
void newWay(int way) {
    Hit& h = g_hit;
    h.way = way, h.wayAt = h.stillSince = now(), h.wayFrom = coords(h.car), h.works = false;
    h.drive = Drive{};
    order();
}

void start(const Gang& g, bool force);
// Once a minute: now and then a gang with bad blood sends a car.
void minute() {
    if (going() || g_war.on || g_attack.phase != Attack::None || now() < g_next || !driving()) return;
    if (g_roll() >= chance()) return;
    if (const Gang* g = sender(coords(me()), false)) start(*g, false);
}

void start(const Gang& gang, bool force) {
    g_hit = Hit{};
    g_hit.stage = Hit::Coming;
    g_hit.gang = gang.id;
    g_hit.size = crewSize();
    g_hit.at = now();
    g_next = now() + kGap;
    logf("hit: %s sends %d after you%s (standing %d)", gang.name.c_str(), g_hit.size, force ? ", a test" : "", standing(gang.id));
    post([] {
        const Gang* g = gangById(g_hit.gang);
        if (g_hit.stage != Hit::Coming || !g) return void(g_hit = Hit{});
        Vector3 from;
        float face = 0.f;
        if (!startSpot(&from, &face)) {
            logf("hit: no road behind you, called off");
            return void(g_hit = Hit{});
        }
        const std::string model = g->cars.empty() ? "primo" : g->cars[size_t(irand(int(g->cars.size())))];
        const uint64_t key = modelKey(model);
        if (!loadModel(key, 4000)) logf("hit: car %s not loaded in time, trying anyway", model.c_str());
        Vehicle car;
        const bool made = spawnVehicle(key, vec(from.x, from.y, from.z + 1.f), face, &car) && car.valid();
        vh::invoke<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, key);
        if (!made) {
            logf("hit: car %s refused, called off", model.c_str());
            return void(g_hit = Hit{});
        }
        vh::invoke<void>(id::SET_ENTITY_VISIBLE, car, TRUE);
        vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, car, TRUE, TRUE);
        const int rank = rankIndex(), health = 200 + 40 * std::min(rank, 6), accuracy = std::min(55, 25 + 5 * rank);
        std::vector<Ped> people;
        for (int i = 0; i < g_hit.size; ++i) {
            Ped p;
            if (!makePed(g->models[size_t(irand(int(g->models.size())))], vec(from.x + 3.f + float(i), from.y + 3.f, from.z + 0.5f), face, &p)) {
                if (i == 0) break;
                continue;
            }
            setupDefender(p, *g, false);
            TASK::CLEAR_PED_TASKS(p, FALSE, FALSE);
            ENTITY::SET_ENTITY_MAX_HEALTH(p, health);  // tougher as you go up: a vest's worth from rank 3 on
            ENTITY::SET_ENTITY_HEALTH(p, health, Entity{}, FALSE, FALSE);
            PED::SET_PED_ACCURACY(p, accuracy);
            const uint32_t w = windowWeapon(*g);
            if (giveWeapon(p, w)) vh::invoke<void>(id::SET_CURRENT_PED_WEAPON, p, w, TRUE, 0, FALSE, FALSE, 0);
            PED::SET_PED_COMBAT_ATTRIBUTES(p, ca::DoDrivebys, TRUE);
            PED::SET_PED_COMBAT_ATTRIBUTES(p, ca::UseVehicle, TRUE);
            PED::SET_PED_COMBAT_ATTRIBUTES(p, ca::LeaveVehicles, FALSE);
            const int seat = int(people.size()) - 1;
            PED::SET_PED_INTO_VEHICLE(p, car, seat);
            jobWait(50);
            if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(car, seat) != p) {
                deleteEntity(p);
                if (i == 0) break;
                continue;
            }
            if (i > 0) WEAPON::SET_CURRENT_PED_VEHICLE_WEAPON(p, w);
            people.push_back(p);
        }
        if (people.size() < 2 || g_hit.stage != Hit::Coming) {
            for (const Ped& p : people) deleteEntity(p);
            deleteEntity(car);
            logf("hit: nobody in the car, called off");
            return void(g_hit = Hit{});
        }
        VEHICLE::SET_VEHICLE_ENGINE_ON(car, TRUE, TRUE, FALSE);
        PED::SET_DRIVER_ABILITY(people[0], 1.f);
        PED::SET_DRIVER_AGGRESSIVENESS(people[0], 1.f);
        g_hit.car = car;
        g_hit.people = people;
        g_hit.dots.assign(people.size(), 0);
        g_hit.down.assign(people.size(), false);
        g_hit.size = int(people.size());
        g_hit.carBlip = addPedBlip(car);
        g_hit.stage = Hit::Tail;
        g_hit.stillSince = now();
        newWay(g_wayFound >= 0 ? g_wayFound : 0);
        notifyf("%s put a price on your head: a car of theirs is on your tail, %d of them. Lose them, or take them out!", g->name.c_str(),
                g_hit.size);
        logf("hit: %s with %zu, %.0f m from you", model.c_str(), people.size(), dist2d(from, coords(me())));
    });
}

int alive() {
    int n = 0;
    for (size_t i = 0; i < g_hit.people.size(); ++i) {
        const Ped p = g_hit.people[i];
        if (!exists(p)) continue;
        if (isKilled(p)) g_hit.down[i] = true;
        else ++n;
    }
    return n;
}
int downCount() {
    int n = 0;
    for (bool d : g_hit.down) n += d;
    return n;
}

// It's over. WON: all of them down.
void end(const char* why, bool won) {
    Hit& h = g_hit;
    const Gang* g = gangById(h.gang);
    removeBlip(h.carBlip);
    for (int& d : h.dots) removeBlip(d);
    for (const Ped& p : h.people) {
        stopCarShooting(p);
        if (!exists(p)) continue;
        if (isKilled(p)) g_bodies.push_back({p, now() + 20000});
        else deleteEntity(p);
    }
    if (exists(h.car)) g_oldCars.push_back(h.car);
    g_gangNext[h.gang] = now() + kSameGang;
    logf("hit: over, %s", why);
    if (won) {
        const int cash = cashFor(h.size);
        addCash(cash, "beat a hit");
        const int cred = addCred(credFor(h.size), "beat a hit");
        notifyf("The hit %s sent is done for. +%s and +%d street cred: word gets around.", g ? g->name.c_str() : "they", money(cash).c_str(), cred);
    } else if (!strcmp(why, "lost them")) {
        notifyf("You lost them. %s will try again some other time.", g ? g->name.c_str() : "They");
    } else if (!strcmp(why, "gave up")) {
        notifyf("%s's car gave up on you.", g ? g->name.c_str() : "Their");
    }
    h = Hit{};
}

void fight(const char* why) {
    Hit& h = g_hit;
    logf("hit: they get out (%s)", why);
    h.stage = Hit::Fight;
    h.fightAt = h.orderAt = now();
    h.farSince = 0;
    removeBlip(h.carBlip);
    for (size_t i = 0; i < h.people.size(); ++i) {
        const Ped p = h.people[i];
        stopCarShooting(p);
        if (!exists(p) || isKilled(p)) continue;
        PED::SET_PED_COMBAT_ATTRIBUTES(p, ca::LeaveVehicles, TRUE);
        TASK::TASK_LEAVE_ANY_VEHICLE(p, 0, 0);
        h.dots[i] = addPedBlip(p);
    }
    notifyf("They're getting out. Finish it!");
}

// Four times a second.
void tick() {
    const Vector3 at = coords(me());
    g_trail[g_trailAt] = at, g_trailAt = (g_trailAt + 1) % 16, g_trailFull = g_trailFull || g_trailAt == 0;
    Hit& h = g_hit;
    if (h.stage == Hit::None || h.stage == Hit::Coming) return;
    const uint64_t t = now();
    if (isDead(me())) return end("they got you", false);
    if (alive() == 0) return downCount() > 0 ? end("all of them down", true) : end("they're gone", false);
    if (h.stage == Hit::Tail) {
        const Ped d = h.people[0];
        const bool there = exists(h.car);
        const float gap = there ? dist2d(coords(h.car), at) : 1e9f;
        if (there && ENTITY::GET_ENTITY_SPEED(h.car) > 1.5f) h.stillSince = t;
        const bool tried = h.works || h.tried + 1 >= kWays;  // standing still counts once no other way is left
        const char* why = nullptr;
        if (!there) why = "the car is gone";
        else if (isKilled(d)) why = "the driver is down";
        else if (!VEHICLE::IS_VEHICLE_DRIVEABLE(h.car, FALSE, FALSE)) why = "wrecked";
        else if (!PED::IS_PED_IN_ANY_VEHICLE(d, FALSE, FALSE, FALSE)) why = "the driver got out";
        else if (!driving() && gap < 70.f) why = "you're on foot";
        else if (tried && t - h.stillSince > 12000 && gap < 120.f) why = "stuck";
        if (why) return fight(why);
        if (tried && t - h.stillSince > 12000) return end("gave up", false);  // stuck far off
        if (gap > 450.f) {
            if (!h.farSince) h.farSince = t;
            if (t - h.farSince > 20000) return end("lost them", false);
        } else {
            h.farSince = 0;
        }
        if (t - h.at > kGiveUp) return end("gave up", false);
        for (size_t i = 1; i < h.people.size(); ++i)
            if (gap < 55.f && exists(h.people[i]) && !isKilled(h.people[i])) shootFromCar(h.people[i], me(), true);
        // Does the way of driving work? Moved 20 m in 8 s: yes. If not, the next.
        if (!h.works) {
            if (dist2d(coords(h.car), h.wayFrom) > 20.f) {
                h.works = true;
                if (g_wayFound != h.way) logf("hit: %s works, %.1f s", kWayNames[h.way], float(t - h.wayAt) / 1000.f);
                g_wayFound = h.way;
            } else if (t - h.wayAt > 8000 && h.tried + 1 < kWays) {
                logf("hit: %s didn't move the car, trying the next", kWayNames[h.way]);
                ++h.tried;
                newWay((h.way + 1) % kWays);
            }
        }
        if (h.way == 2 && t - h.orderAt > 1500) order();  // where you are now
        return;
    }
    // On foot: keep them on you; get far enough away and it's over.
    if (t - h.orderAt > 5000) {
        h.orderAt = t;
        for (const Ped& p : h.people)
            if (exists(p) && !isKilled(p) && !PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE))
                vh::invoke<void>(id::TASK_COMBAT_PED, p, me(), 0u, 0, 0, 0);
    }
    float nearest = 1e9f;
    for (const Ped& p : h.people)
        if (exists(p) && !isKilled(p)) nearest = std::min(nearest, dist2d(coords(p), at));
    if (nearest > 300.f) {
        if (!h.farSince) h.farSince = t;
        if (t - h.farSince > 15000) return end("lost them", false);
    } else {
        h.farSince = 0;
    }
    if (t - h.fightAt > 4 * 60000) end("gave up", false);
}

// The menu's test (TurfWar.ini [debug] test_attacks=1): the gang that likes you least sends one now.
void test() {
    if (going()) return;
    if (const Gang* g = sender(coords(me()), true)) start(*g, true);
    else notifyf("No gang could send a hit here.");
}

// For a gang's page: what bad blood means.
std::string warning(const std::string& gang) {
    if (standing(gang) >= kBadBlood) return "";
    if (strongGang(gang) && onStarterIsland(coords(me()))) return "Bad blood: they may send a car after you, but not on Key Lento.";
    return "Bad blood: they may send a car after you while you drive. Beat it for cash and street cred.";
}

}  // namespace hit
