// A car brought round when you need one, and the car a turf keeps for you. Part of turfwar.cpp (included inside its
// namespace, after the backup cars). The cars themselves and their prices: kCars in data.h.
#pragma once

int carDiscount(int price);  // specialists.h: a mechanic who walks with you
int ridePrice(int which) { return ownCar(which) ? 0 : carDiscount(kCars[which].call); }
std::string rideTag(int which) { return ownCar(which) ? "yours, free" : money(ridePrice(which)); }
int carPrice(int which) { return std::max(10, int(std::lround(float(kCars[which].price) * g_eco.priceShare / 10.f)) * 10); }
int carBill(int which) { return carDiscount(int(std::lround(float(carPrice(which)) * kCarBill))); }

// Worker fiber only. Null when it can't be had; SMALL when that is because it has fewer than four seats.
Vehicle makeCar(int which, const Vector3& pos, float face, bool* small) {
    const CarInfo& k = kCars[which];
    *small = false;
    const uint64_t key = modelKey(k.model);
    if (!loadModel(key, 4000)) logf("car %s not loaded in time, trying anyway", k.model);
    Vehicle car;
    const bool made = spawnVehicle(key, vec(pos.x, pos.y, pos.z), face, &car) && car.valid();
    vh::invoke<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, key);
    if (!made) {
        logf("car %s refused", k.model);
        return Vehicle{};
    }
    const int others = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(car), doors = VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS(car);
    logf("car %s: room for %d besides you, %d doors", k.model, others, doors);
    if (others == 1 || others == 2) {
        *small = true;
        g_smallCars.insert(which);
        deleteEntity(car);
        return Vehicle{};
    }
    vh::invoke<void>(id::SET_ENTITY_VISIBLE, car, TRUE);
    vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, car, TRUE, TRUE);
    if (k.group == Armoured) {
        VEHICLE::SET_VEHICLE_STRONG(car, TRUE);
        VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(car, FALSE);
    }
    g_crewCars.push_back(car);
    paintOurs(car);
    return car;
}
Vehicle carYouUse() { return PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE) ? PED::GET_VEHICLE_PED_IS_USING(me(), FALSE) : Vehicle{}; }

// ---- A ride: once, anywhere -------------------------------------------------------------------------------------------
Vehicle g_ride;
int g_rideBlip = 0;
bool g_rideComing = false;
uint64_t g_rideAt = 0;  // when the next one can be had
const char* g_rideOwn = nullptr;  // the one out there is a car of yours
void callRide(int which) {
    const CarInfo& r = kCars[which];
    const node::Id need = kCarNeed[r.group];
    if (!has(need)) return notifyf("%s: first %s on the unlock board, under Cars.", r.name, kNodes[need].name);
    if (g_rideComing) return;
    if (now() < g_rideAt) return notifyf("The last one just left. Give it %d s.", int((g_rideAt - now()) / 1000) + 1);
    if (isDead(me()) || PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE)) return notifyf("You have a car already.");
    const int price = ridePrice(which);
    if (!pay(price, "ride")) return;
    g_rideComing = true;
    post([which, price] {
        g_rideComing = false;
        auto failed = [price](const char* why, const char* say) {
            logf("ride: %s", why);
            addCash(price, "ride refund");
            notifyf("%s", say);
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
        if (!found) return failed("no road", "They can't get a car to you here. Walk to a road and try again.");
        bool small = false;
        const Vehicle car = makeCar(which, vec(pos.x, pos.y, pos.z + 1.f), face, &small);
        if (!car.valid()) return failed(kCars[which].model, small ? "That one has no room for your crew. Your money's back, pick another." : "They couldn't get that one. Your money's back.");
        removeBlip(g_rideBlip);
        if (g_ride.valid()) g_oldCars.push_back(g_ride);  // the one before: gone once you're well away
        g_ride = car, g_rideOwn = ownCar(which) ? kCars[which].name : nullptr;
        g_rideBlip = addPedBlip(car, "blip_style_companion");
        g_rideAt = now() + 3 * 60000;
        logf("ride: %s at %.0f m", kCars[which].model, dist2d(coords(car), at));
        notifyf("Your %s is parked %.0f m away: see the map.", kCars[which].name, dist2d(coords(car), at));
    });
}
void rideTick() {
    if (g_rideBlip && (!exists(g_ride) || PED::GET_VEHICLE_PED_IS_USING(me(), FALSE) == g_ride)) removeBlip(g_rideBlip);
    if (g_ride.valid() && exists(g_ride) && isDead(g_ride)) {  // free, but not to be thrown away
        if (g_rideOwn) g_rideAt = now() + 6 * 60000, notifyf("Your %s is a wreck. They need 6 minutes to get you another.", g_rideOwn);
        g_oldCars.push_back(g_ride), removeBlip(g_rideBlip), g_ride = Vehicle{};
    }
    if (g_ride.valid() && exists(g_ride) && dist2d(coords(g_ride), coords(me())) > 400.f) {  // left behind
        g_oldCars.push_back(g_ride);
        removeBlip(g_rideBlip);
        g_ride = Vehicle{};
    }
    for (size_t i = g_crewCars.size(); i-- > 0;)
        if (!exists(g_crewCars[i])) g_crewCars.erase(g_crewCars.begin() + long(i));
}

// ---- The car of a turf -----------------------------------------------------------------------------------------------------
// It stands where you put it whenever you come by, and you take it where you like. Left somewhere it is back in 4 minutes, for
// free; wrecked it takes 10, and a tenth of its price. Kept in builds.txt.
bool atHome(const Turf& t, const Vehicle& car) { return dist2d(coords(car), t.center) < t.radius || dist2d(coords(car), t.car.pos) < 25.f; }

// What drives around is no longer the turf's: gone once you're well away from it.
void leaveTurfCar(Turf& t) {
    removeBlip(t.car.blip);
    if (t.car.veh.valid()) g_oldCars.push_back(t.car.veh), g_baseDirty = true;
    t.car.veh = Vehicle{};
}
// It has to come back: WRECKED or just left behind.
void sendCarBack(Turf& t, bool wrecked) {
    TurfCar& c = t.car;
    leaveTurfCar(t);
    c.wait = wrecked ? kCarWrecked : kCarLost;
    c.bill = wrecked ? carBill(c.kind) : 0;
    c.told = false;
    logf("car of %s: %s, back in %.0f s for $%d", t.name.c_str(), wrecked ? "wrecked" : "left behind", c.wait, c.bill);
}
std::string carStatus(const Turf& t) {
    const TurfCar& c = t.car;
    char b[48];
    if (c.wait > 0.f) {
        const int s = int(std::ceil(c.wait));
        snprintf(b, sizeof(b), "back in %d:%02d", s / 60, s % 60);
        return b;
    }
    if (c.bill > 0) return "waits for " + money(c.bill);
    if (c.veh.valid() && exists(c.veh) && !atHome(t, c.veh)) return "out";
    return "parked here";
}

void buyTurfCar(size_t ti, int which) {
    Turf& t = g_turfs[ti];
    const CarInfo& k = kCars[which];
    if (t.car.kind >= 0 || !canBuild(t)) return;
    for (const node::Id need : {node::Garage, kCarNeed[k.group]})
        if (!has(need)) return notifyf("%s first needs %s on the unlock board.", k.name, kNodes[need].name);
    Vector3 pos;
    float face;
    if (!takeSpot(t, kCarPiece + which, &pos, &face)) return;
    if (!pay(carPrice(which), "car")) return;
    t.car = TurfCar{};
    t.car.kind = which, t.car.pos = pos, t.car.heading = face;
    saveBuilds();
    notifyf("The %s is yours. It waits for you in %s.", k.name, t.name.c_str());
}
void moveTurfCar(size_t ti) {
    Turf& t = g_turfs[ti];
    TurfCar& c = t.car;
    if (c.kind < 0 || !canBuild(t)) return;
    Vector3 pos;
    float face;
    if (!takeSpot(t, kCarPiece + c.kind, &pos, &face)) return;
    c.pos = pos, c.heading = face, c.fails = 0, c.again = 0;
    if (c.veh.valid() && exists(c.veh) && atHome(t, c.veh)) {  // it goes along
        removeBlip(c.blip);
        deleteEntity(c.veh);
        c.veh = Vehicle{};
        g_baseDirty = true;
    }
    saveBuilds();
    notifyf("The %s is parked here from now on.", kCars[c.kind].name);
}
int carSellPrice(const Turf& t) { return t.car.kind < 0 ? 0 : std::max(0, carPrice(t.car.kind) / 2 - t.car.bill); }
void sellTurfCar(size_t ti) {
    Turf& t = g_turfs[ti];
    TurfCar& c = t.car;
    if (c.kind < 0 || !canBuild(t)) return;
    const bool there = c.veh.valid() && exists(c.veh);
    if (there && !atHome(t, c.veh)) return notifyf("Bring it back here first.");
    const int back = carSellPrice(t);
    const char* name = kCars[c.kind].name;
    if (there) removeBlip(c.blip), deleteEntity(c.veh), g_baseDirty = true;
    c = TurfCar{};
    addCash(back, "car sold");
    saveBuilds();
    notifyf("%s sold: %s.", name, money(back).c_str());
}

bool g_turfCarJob = false;
void spawnTurfCar(size_t ti) {
    g_turfCarJob = g_turfs[ti].car.making = true;
    const int kind = g_turfs[ti].car.kind;
    post([ti, kind] {
        g_turfCarJob = false;
        const Vector3 pos = g_turfs[ti].car.pos;
        const float face = g_turfs[ti].car.heading;
        bool small = false;
        Vehicle car = makeCar(kind, vec(pos.x, pos.y, pos.z + 0.4f), face, &small);  // a bit up: it drops on its wheels
        Turf& t = g_turfs[ti];
        TurfCar& c = t.car;
        c.making = false;
        if (c.kind != kind || !mine(t) || c.wait > 0.f || c.veh.valid() || dist2d(c.pos, pos) > 0.1f) {  // sold, lost or moved meanwhile
            if (car.valid()) deleteEntity(car);
            return;
        }
        if (small) {
            const int back = carPrice(kind);
            c = TurfCar{};
            addCash(back, "car refund");
            saveBuilds();
            return notifyf("The %s has no room for your crew. Your money's back, pick another.", kCars[kind].name);
        }
        if (!car.valid()) {
            ++c.fails, c.again = now() + 5000;
            return;
        }
        c.veh = car, c.fails = 0;
        c.tellsDriveable = VEHICLE::IS_VEHICLE_DRIVEABLE(car, FALSE, FALSE) != FALSE;
        g_baseDirty = true;
    });
}
void turfCarTick() {  // four times a second
    static uint64_t last = 0, nextSave = 0;
    const uint64_t t0 = now();
    const float dt = last ? std::min(float(t0 - last) / 1000.f, 1.f) : 0.f;  // a pause doesn't count
    last = t0;
    const Vector3 at = coords(me());
    const Vehicle yours = carYouUse();
    bool waiting = false, changed = false;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        Turf& t = g_turfs[i];
        TurfCar& c = t.car;
        if (c.kind < 0) continue;
        if (!mine(t)) {  // lost: it's yours again when the turf is
            if (c.veh.valid()) leaveTurfCar(t);
            continue;
        }
        const char* name = kCars[c.kind].name;
        if (c.wait > 0.f) {
            c.wait = std::max(0.f, c.wait - dt);
            waiting = true;
            if (c.wait > 0.f) continue;
        }
        if (c.bill > 0) {
            if (g_bank.cash < c.bill) {
                if (!c.told) c.told = changed = true, notifyf("The %s for %s is ready. It costs %s, as soon as you have it.", name, t.name.c_str(), money(c.bill).c_str());
                continue;
            }
            addCash(-c.bill, "car repaired");
            notifyf("The %s is back in %s, as new: -%s.", name, t.name.c_str(), money(c.bill).c_str());
            c.bill = 0, changed = true;
        }
        if (c.veh.valid() && !exists(c.veh)) {  // the game took it
            removeBlip(c.blip);
            c.veh = Vehicle{}, c.again = t0 + 5000, g_baseDirty = true;
        }
        const float away = dist2d(at, c.pos);
        if (c.veh.valid()) {
            const bool using_ = yours.valid() && yours == c.veh;
            const bool home = atHome(t, c.veh);
            if (isDead(c.veh) || (c.tellsDriveable && !VEHICLE::IS_VEHICLE_DRIVEABLE(c.veh, FALSE, FALSE))) {
                sendCarBack(t, true), changed = true;
                notifyf("The %s of %s is a wreck. They'll have it back there in %d min, for %s.", name, t.name.c_str(), int(kCarWrecked) / 60, money(c.bill).c_str());
            } else if (using_) {
                removeBlip(c.blip);
            } else if (dist2d(at, coords(c.veh)) > (home ? 220.f : 300.f)) {
                if (home) {  // out of sight; it's there again when you are
                    removeBlip(c.blip);
                    deleteEntity(c.veh);
                    c.veh = Vehicle{}, g_baseDirty = true;
                } else {
                    sendCarBack(t, false), changed = true;
                    notifyf("You left the %s of %s behind. It's back there in %d min.", name, t.name.c_str(), int(kCarLost) / 60);
                }
            } else if (!c.blip) {
                c.blip = addPedBlip(c.veh, "blip_style_companion");
            }
            continue;
        }
        if (away > 200.f) c.fails = 0;
        if (away > 120.f || c.making || g_turfCarJob || c.fails >= 3 || t0 < c.again) continue;
        Piece spot;  // not on top of you
        spot.kind = kCarPiece + c.kind, spot.pos = c.pos, spot.heading = c.heading;
        if (pieceGap(spot, at) > 0.6f) spawnTurfCar(i);
    }
    if (changed || (waiting && t0 >= nextSave)) nextSave = t0 + 60000, saveBuilds();
}
