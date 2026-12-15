// Calling a car with backup during a fight, and having a car brought round for yourself. Part of turfwar.cpp (included
// inside its namespace, after the crew).
#pragma once

// ---- Backup -------------------------------------------------------------------------------------------------------
// People from your reserve come (the best first), hired guns fill the other seats. They drive up on a road near you,
// get out, fight whoever you fight, and go home when it's over. No road: they come running.
struct Backup {
    enum Stage { Making, Coming, Here, Leaving } stage = Making;
    int id = 0;
    bool local = false;  // people from the neighbourhood, not a car you called (boss.h)
    struct Ally {
        Ped ped;
        int rid = -1;  // in the roster, or a hired gun
        int blip = 0;
        bool down = false;
    };
    std::vector<int> rids;  // who was asked, before they are there
    std::vector<Ally> people;
    Vehicle car;
    int carBlip = 0;
    Drive drive;
    Vector3 goal{};
    uint64_t stageAt = 0, stillSince = 0, nextOrders = 0, quietSince = 0;
};
std::vector<Backup> g_backups;
int g_nextBackup = 1;
uint64_t g_backupReady[2] = {};  // when each of the two cars can be called again
constexpr int kHiredGun = 150, kBackupCall = 200;

Backup* backupById(int bid) {
    for (Backup& b : g_backups)
        if (b.id == bid) return &b;
    return nullptr;
}
bool inBackup(int rid) {
    for (const Backup& b : g_backups) {
        if (std::find(b.rids.begin(), b.rids.end(), rid) != b.rids.end()) return true;
        for (const Backup::Ally& a : b.people)
            if (a.rid == rid && !a.down) return true;
    }
    return false;
}
void backupPeds(std::vector<Ped>& out) {  // up and out of the car
    for (const Backup& b : g_backups)
        if (b.stage == Backup::Here)
            for (const Backup::Ally& a : b.people)
                if (!a.down && exists(a.ped)) out.push_back(a.ped);
}
void dropFromBackup(int rid) {  // kicked out of the gang, or posted elsewhere
    for (Backup& b : g_backups) {
        b.rids.erase(std::remove(b.rids.begin(), b.rids.end(), rid), b.rids.end());
        for (size_t i = b.people.size(); i-- > 0;)
            if (b.people[i].rid == rid) {
                removeBlip(b.people[i].blip);
                if (!b.people[i].down) deleteEntity(b.people[i].ped);
                b.people.erase(b.people.begin() + long(i));
            }
    }
}
// Who of them hit VICTIM: that one gets the kill. 0: nobody, -1: a hired gun, else the recruit's id.
int backupKiller(const Ped& victim) {
    for (const Backup& b : g_backups)
        for (const Backup::Ally& a : b.people)
            if (!a.down && exists(a.ped) && ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(victim, a.ped, TRUE, FALSE)) return a.rid > 0 ? a.rid : -1;
    return 0;
}
void backupWarXp(int xp) {
    for (const Backup& b : g_backups)
        for (const Backup::Ally& a : b.people)
            if (!a.down)
                if (Recruit* r = recruitById(a.rid)) ++r->wars, addXp(*r, xp);
}

int backupSeats() { return has(node::FullCar) ? 4 : 2; }
std::vector<int> backupCrew() {  // who would come from your reserve
    std::vector<const Recruit*> home;
    for (const Recruit& r : g_roster)
        if (r.post == "reserve" && r.hospital == 0 && !isLive(r.id) && !inBackup(r.id)) home.push_back(&r);
    std::sort(home.begin(), home.end(), [](const Recruit* a, const Recruit* b) { return a->tier * 100 + a->level > b->tier * 100 + b->level; });
    std::vector<int> out;
    for (const Recruit* r : home)
        if (int(out.size()) < backupSeats()) out.push_back(r->id);
    return out;
}
int backupPrice() {
    if (perkPower(perk::Garages) > 0.f) return 0;
    return kBackupCall + kHiredGun * (has(node::ArmouredCar) ? 2 : 1) * (backupSeats() - int(backupCrew().size()));
}
int backupCar() {  // a car that can be called now, or -1
    for (int i = 0; i < (has(node::SecondCar) ? 2 : 1); ++i)
        if (now() >= g_backupReady[i]) return i;
    return -1;
}
int backupWait() {  // seconds until one can
    uint64_t first = g_backupReady[0];
    if (has(node::SecondCar)) first = std::min(first, g_backupReady[1]);
    return first > now() ? int((first - now()) / 1000) + 1 : 0;
}
bool fightHere() {  // a fight that backup can come to
    if (g_war.on) return true;
    if (g_attack.phase != Attack::Live) return false;
    return dist2d(coords(me()), g_turfs[size_t(g_attack.turf)].center) < 350.f;
}

// Puts them beside the road or the street when there's no car to be had. Worker fiber.
bool backupPed(int bid, int rid, const Vector3& pos, float face, Ped* out) {
    const Recruit* r = rid > 0 ? recruitById(rid) : nullptr;
    const std::string model = r ? r->model : lookModel(g_look);
    if (!makePed(model, pos, face, out)) return false;
    r = rid > 0 ? recruitById(rid) : nullptr;  // the roster may have changed meanwhile
    if (!backupById(bid) || (rid > 0 && (!r || r->post != "reserve"))) {
        deleteEntity(*out);
        return false;
    }
    applyRecruit(*out, r ? *r : muscleStats(has(node::ArmouredCar) ? 2 : 1));
    hardenCrew(*out, r && r->trait == Hothead);
    PED::SET_PED_FLEE_ATTRIBUTES(*out, 0, FALSE);
    makeOurs(*out, false);  // not in your ped group: its follow task would pull them out of the fight
    return true;
}
void makeBackup(int bid, int slot, int price) {
    post([bid, slot, price] {
        Backup* b = backupById(bid);
        if (!b) return;
        std::vector<int> who = b->rids;
        while (int(who.size()) < backupSeats()) who.push_back(-1);
        std::vector<Backup::Ally> people;
        Vehicle car;
        Vector3 via{};
        auto clear = [&] {
            for (Backup::Ally& a : people) deleteEntity(a.ped);
            people.clear();
            deleteEntity(car);
            car = Vehicle{};
        };
        for (int tries = 0; tries < 3 && people.empty(); ++tries) {
            Turf here;  // the same search as for a drive-by, around you
            here.name = "you";
            here.center = coords(me()), here.radius = 30.f;
            Vector3 from, out;
            float face = 0.f;
            if (!carRoute(here, &from, &face, &via, &out)) {
                jobWait(400);
                continue;
            }
            const std::string model = has(node::ArmouredCar) ? "granger3600lx" : "tailgater2";
            const uint64_t key = modelKey(model);
            if (!loadModel(key, 4000)) logf("car %s not loaded in time, trying anyway", model.c_str());
            const bool made = spawnVehicle(key, vec(from.x, from.y, from.z + 1.f), face, &car) && car.valid();
            vh::invoke<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, key);
            if (!made) {
                logf("backup: no car (%s)", model.c_str());
                car = Vehicle{};
                continue;
            }
            vh::invoke<void>(id::SET_ENTITY_VISIBLE, car, TRUE);
            vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, car, TRUE, TRUE);
            if (has(node::ArmouredCar)) VEHICLE::SET_VEHICLE_STRONG(car, TRUE);
            for (int rid : who) {
                Backup::Ally a;
                a.rid = rid;
                if (!backupPed(bid, rid, vec(from.x + 3.f + float(people.size()), from.y + 3.f, from.z + 0.5f), face, &a.ped)) continue;
                const int seat = int(people.size()) - 1;  // -1: the driver
                PED::SET_PED_INTO_VEHICLE(a.ped, car, seat);
                jobWait(50);
                if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(car, seat) != a.ped) {
                    logf("backup: seat %d of %s not taken", seat, model.c_str());
                    deleteEntity(a.ped);
                    if (people.empty()) break;
                    continue;
                }
                people.push_back(a);
            }
            if (people.empty()) clear();
        }
        const bool driving = !people.empty();
        if (!driving) {  // no road, or no car: on foot, from round the corner
            Turf here;
            here.center = coords(me()), here.radius = 60.f;
            for (int rid : who) {
                Vector3 pos;
                if (!defenderSpot(here, here.center, &pos)) continue;
                Backup::Ally a;
                a.rid = rid;
                if (backupPed(bid, rid, pos, headingTo(pos, here.center), &a.ped)) people.push_back(a);
            }
        }
        b = backupById(bid);
        for (size_t i = people.size(); i-- > 0;) {  // kicked out or posted elsewhere while the others were being made
            const Recruit* r = people[i].rid > 0 ? recruitById(people[i].rid) : nullptr;
            if (people[i].rid <= 0 || (r && r->post == "reserve")) continue;
            deleteEntity(people[i].ped);
            people.erase(people.begin() + long(i));
        }
        if (!b || people.empty()) {
            clear();
            if (!b) return;
            for (size_t i = 0; i < g_backups.size(); ++i)
                if (g_backups[i].id == bid) {
                    g_backups.erase(g_backups.begin() + long(i));
                    break;
                }
            addCash(price, "backup refund");
            g_backupReady[slot] = now() + 20000;
            return notifyf("Backup can't get to you here. Try again further on.");
        }
        b->people = people;
        b->rids.clear();
        b->car = car;
        b->goal = via;
        b->stageAt = b->stillSince = now();
        if (car.valid()) g_crewCars.push_back(car);
        if (driving) {
            b->stage = Backup::Coming;
            VEHICLE::SET_VEHICLE_ENGINE_ON(car, TRUE, TRUE, FALSE);
            PED::SET_DRIVER_ABILITY(people[0].ped, 1.f);
            PED::SET_DRIVER_AGGRESSIVENESS(people[0].ped, 0.8f);
            b->carBlip = addPedBlip(car, "blip_style_companion");
            driveTo(people[0].ped, car, via, 22.f, b->drive);
        } else {
            b->stage = Backup::Here;
            for (Backup::Ally& a : b->people) a.blip = addPedBlip(a.ped, "blip_style_companion");
        }
        logf("backup %d: %zu people %s, %.0f m from you", bid, people.size(), driving ? "in a car" : "on foot", dist2d(coords(people[0].ped), coords(me())));
        notifyf(driving ? "Backup is on the way: %zu in the car." : "No road to you: %zu of them come on foot.", people.size());
    });
}
void callBackup() {
    if (!has(node::BackupCar)) return notifyf("Backup car: first on the unlock board, under Cars.");
    if (isDead(me()) || !fightHere()) return notifyf("Backup only comes to a fight.");
    const int slot = backupCar();
    if (slot < 0) return notifyf("They can be here again in %d:%02d.", backupWait() / 60, backupWait() % 60);
    const int price = backupPrice();
    if (g_bank.cash < price) return notifyf("Backup costs %s now: hired guns fill the empty seats. You have %s.", money(price).c_str(), money(g_bank.cash).c_str());
    Backup b;
    b.id = g_nextBackup++;
    b.rids = backupCrew();
    b.stageAt = now();
    if (price) addCash(-price, "backup");
    float minutes = has(node::QuickResponse) ? 6.f : 10.f;
    if (perkPower(perk::Garages) > 0.f) minutes *= 0.75f;
    g_backupReady[slot] = now() + uint64_t(minutes * 60000.f);
    logf("backup %d called: %zu from reserve, %d seats, $%d", b.id, b.rids.size(), backupSeats(), price);
    notifyf("You make the call. Hold on!");
    g_backups.push_back(b);
    makeBackup(b.id, slot, price);
}

void backupTick() {
    const uint64_t t = now();
    const Ped m = me();
    const Vector3 at = coords(m);
    for (size_t bi = g_backups.size(); bi-- > 0;) {
        Backup& b = g_backups[bi];
        if (b.stage == Backup::Making) continue;
        // who went down
        for (Backup::Ally& a : b.people) {
            if (a.down || (exists(a.ped) && !isKilled(a.ped))) continue;
            a.down = true;
            removeBlip(a.blip);
            if (!exists(a.ped)) continue;  // the game took it away: no harm done
            g_bodies.push_back({a.ped, t + 15000});
            if (Recruit* r = recruitById(a.rid)) {
                const int bill = toHospital(*r);
                notifyf("%s came to help and went down: hospital, %s.", r->name.c_str(), money(bill).c_str());
                saveRoster();
            }
        }
        int up = 0;
        for (const Backup::Ally& a : b.people) up += !a.down;
        if (!fightHere()) {
            if (!b.quietSince) b.quietSince = t;
        } else {
            b.quietSince = 0;
        }
        const bool over = b.quietSince && t - b.quietSince > 6000;

        if (b.people.empty()) {  // all sent home or kicked out
            removeBlip(b.carBlip);
            if (exists(b.car)) g_oldCars.push_back(b.car);
            g_backups.erase(g_backups.begin() + long(bi));
            continue;
        }
        if (b.stage == Backup::Coming) {
            const bool there = exists(b.car);
            const Vector3 cp = there ? coords(b.car) : at;
            if (there && ENTITY::GET_ENTITY_SPEED(b.car) > 1.5f) b.stillSince = t;
            const Ped driver = b.people[0].ped;
            const char* why = nullptr;
            if (!there) why = "no car any more";
            else if (b.people[0].down) why = "the driver is down";
            else if (dist2d(cp, at) < 24.f || dist2d(cp, b.goal) < 12.f) why = "arrived";
            else if (t - b.stillSince > (b.drive.going ? 7000u : 17000u)) why = "stuck";
            else if (t - b.stageAt > 60000) why = "taking too long";
            else if (over) why = "the fight is over";
            if (!why) {
                keepDriving("backup", b.drive, driver, b.car, b.goal, 22.f);
                continue;
            }
            logf("backup %d: out of the car, %s, %.0f m from you", b.id, why, dist2d(cp, at));
            removeBlip(b.carBlip);
            if (there) {
                if (b.drive.way > 0) vh::invoke<void>(0xBA00E44BE991C666ull, b.car, FALSE);  // _SET_AUTOPILOT_ACTIVE
                g_oldCars.push_back(b.car);
            }
            for (Backup::Ally& a : b.people) {
                if (a.down) continue;
                TASK::TASK_LEAVE_ANY_VEHICLE(a.ped, 0, 0);
                a.blip = addPedBlip(a.ped, "blip_style_companion");
            }
            b.stage = Backup::Here;
            b.stageAt = t;
            b.nextOrders = t + 2000;  // out first, then fight
            if (!over && up > 0) notifyf("Backup is here!");
            continue;
        }

        if (b.stage == Backup::Here) {
            if (up == 0 || over) {
                b.stage = Backup::Leaving;
                b.stageAt = t;
                if (up > 0) notifyf(b.local ? "The neighbours go back inside." : "Your backup heads home.");
                for (Backup::Ally& a : b.people) {
                    removeBlip(a.blip);
                    if (a.down || !exists(a.ped)) continue;
                    TASK::CLEAR_PED_TASKS(a.ped, FALSE, FALSE);
                    TASK::TASK_WANDER_STANDARD(a.ped, 10.f, 10);
                }
                continue;
            }
            if (t < b.nextOrders) continue;
            b.nextOrders = t + 1000;
            for (Backup::Ally& a : b.people) {
                if (a.down || !exists(a.ped)) continue;
                if (PED::IS_PED_IN_ANY_VEHICLE(a.ped, FALSE, FALSE, FALSE)) {  // still in it
                    TASK::TASK_LEAVE_ANY_VEHICLE(a.ped, 0, 0);
                    continue;
                }
                if (vh::invoke<bool>(id::IS_PED_IN_COMBAT, a.ped, m)) {  // a stray shot of yours: no hard feelings
                    TASK::CLEAR_PED_TASKS(a.ped, FALSE, FALSE);
                    PED::_REMOVE_TARGET(a.ped, m);
                    ENTITY::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(a.ped);
                    makeOurs(a.ped, false);
                }
                const Vector3 pos = coords(a.ped);
                const Ped foe = nearestFoe(pos);
                if (foe.valid()) orderFight(a.ped, foe);
                else if (dist2d(pos, at) > 12.f && t / 1000 % 4 == 0) TASK::TASK_GO_TO_ENTITY(a.ped, m, 8000, 6.f, 3.f);
            }
            continue;
        }

        // Leaving: gone when you don't see them any more, or after a while.
        bool left = false;
        for (Backup::Ally& a : b.people) {
            if (a.down || !exists(a.ped)) continue;
            const Vector3 pos = coords(a.ped);
            const bool seen = CAM::IS_SPHERE_VISIBLE(vec(pos.x, pos.y, pos.z + 1.f), 1.f);
            if (dist2d(pos, at) > 80.f || (!seen && t - b.stageAt > 5000) || t - b.stageAt > 60000) deleteEntity(a.ped);
            else left = true;
        }
        if (!left) {
            for (Backup::Ally& a : b.people) removeBlip(a.blip);
            g_backups.erase(g_backups.begin() + long(bi));
        }
    }
}

// ---- A ride ---------------------------------------------------------------------------------------------------------
struct Ride {
    const char *name, *model;
    node::Id need;
    int price;
    const char* text;
};
const Ride kRides[] = {
    {"Crew car", "tailgater2", node::CrewRide, 150, "Four doors, room for the crew."},
    {"Muscle car", "dominator", node::MuscleCar, 400, "Two doors and too much engine."},
    {"Armoured SUV", "granger3600lx", node::ArmouredRide, 900, "Takes a beating. Room for the crew."},
};
constexpr int kRideCount = int(sizeof(kRides) / sizeof(kRides[0]));
int ridePrice(int which);  // specialists.h
Vehicle g_ride;
int g_rideBlip = 0;
bool g_rideComing = false;
uint64_t g_rideAt = 0;  // when the next one can be had
void callRide(int which) {
    const Ride& r = kRides[which];
    if (!has(r.need)) return notifyf("%s: first on the unlock board, under Cars.", r.name);
    if (g_rideComing) return;
    if (now() < g_rideAt) return notifyf("The last one just left. Give it %d s.", int((g_rideAt - now()) / 1000) + 1);
    if (isDead(me()) || PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE)) return notifyf("You have a car already.");
    const int price = ridePrice(which);
    if (!pay(price, "ride")) return;
    g_rideComing = true;
    post([which, price] {
        const Ride& rd = kRides[which];
        g_rideComing = false;
        auto failed = [price](const char* why) {
            logf("ride: %s", why);
            addCash(price, "ride refund");
            notifyf("They can't get a car to you here. Walk to a road and try again.");
        };
        // The road nearest a spot some way off, not on top of you.
        const Vector3 at = coords(me());
        Vector3 pos{};
        float face = 0.f;
        bool found = false;
        for (int i = 0; i < 24 && !found; ++i) {
            const float a = frand(0.f, 6.2831853f), d = i < 12 ? 20.f : 45.f;
            if (!roadNode(vec(at.x - std::sin(a) * d, at.y + std::cos(a) * d, at.z), &pos, &face)) continue;
            const float gap = dist2d(pos, at);
            found = gap > 7.f && gap < 110.f && std::fabs(pos.z - at.z) < 12.f;
        }
        if (!found) return failed("no road");
        const uint64_t key = modelKey(rd.model);
        if (!loadModel(key, 4000)) logf("car %s not loaded in time, trying anyway", rd.model);
        Vehicle car;
        const bool made = spawnVehicle(key, vec(pos.x, pos.y, pos.z + 1.f), face, &car) && car.valid();
        vh::invoke<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, key);
        if (!made) return failed(rd.model);
        vh::invoke<void>(id::SET_ENTITY_VISIBLE, car, TRUE);
        vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, car, TRUE, TRUE);
        if (rd.need == node::ArmouredRide) {
            VEHICLE::SET_VEHICLE_STRONG(car, TRUE);
            VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(car, FALSE);
        }
        removeBlip(g_rideBlip);
        if (g_ride.valid()) g_oldCars.push_back(g_ride);  // the one before: gone once you're well away
        g_ride = car;
        g_crewCars.push_back(car);
        g_rideBlip = addPedBlip(car, "blip_style_companion");
        g_rideAt = now() + 3 * 60000;
        logf("ride: %s at %.0f m", rd.model, dist2d(coords(car), at));
        notifyf("Your %s is parked %.0f m away: see the map.", rd.name, dist2d(coords(car), at));
    });
}
void rideTick() {
    if (g_rideBlip && (!exists(g_ride) || PED::GET_VEHICLE_PED_IS_USING(me(), FALSE) == g_ride)) removeBlip(g_rideBlip);
    if (g_ride.valid() && exists(g_ride) && dist2d(coords(g_ride), coords(me())) > 400.f) {  // left behind
        g_oldCars.push_back(g_ride);
        removeBlip(g_rideBlip);
        g_ride = Vehicle{};
    }
    for (size_t i = g_crewCars.size(); i-- > 0;)
        if (!exists(g_crewCars[i])) g_crewCars.erase(g_crewCars.begin() + long(i));
}
