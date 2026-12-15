// Building out a turf, done from its menu while you stand on it: rackets, security, the stash, base pieces you put down
// where you like, and what you can do there. Part of turfwar.cpp (included inside its namespace, after the roster).
#pragma once

void leaveTurfCar(Turf& t);  // cars.h
int carBill(int which);
bool g_baseDirty = false;  // the objects in the world changed: base.tmp is written again

// ---- Kept in TurfWar\builds.txt -----------------------------------------------------------------------------------
int g_nextPiece = 1;
int racketCount(const Turf& t) {
    int n = 0;
    for (const RacketSlot& s : t.rackets) n += s.kind >= 0;
    return n;
}
struct Ghost {  // see "The ghost" below
    int kind = -1, fails = 0, alpha = -1;
    float turn = 0.f;
    Object obj;
    Vector3 pos{}, restAt{};
    bool making = false, ok = false, rests = false;
    std::string why;
    uint64_t since = 0;
    uint32_t gen = 0;
} g_ghost;
int g_moving = 0, g_movingTurf = -1;  // the id of the piece you are moving

void saveBuilds() {
    const std::wstring path = g_dataDir + L"\\builds.txt", tmp = path + L".tmp";
    FILE* f = _wfopen(tmp.c_str(), L"wb");
    if (!f) return logf("builds.txt not saved");
    fprintf(f, "# Vice Wars: what is built on each turf. turf | security | stash | racket level, ...\n"
               "# and under it its base pieces and equipment: + kind | x | y | z | heading (radians); equipment not put down: * kind | how many;\n"
               "# its car: = model | x | y | z | heading | seconds until it's back | $ to pay then\n");
    for (const Turf& t : g_turfs) {
        if (!t.security && !t.vault && !racketCount(t) && t.pieces.empty() && t.car.kind < 0) continue;
        std::string r;
        for (const RacketSlot& s : t.rackets)
            if (s.kind >= 0) r += (r.empty() ? "" : ", ") + std::string(kRackets[s.kind].key) + " " + std::to_string(s.level);
        fprintf(f, "%s | %d | %d | %s\n", t.name.c_str(), t.security, t.vault, r.c_str());
        for (const Piece& p : t.pieces)
            fprintf(f, "+ %s | %.2f | %.2f | %.2f | %.3f\n", pieceKey(p.kind), p.pos.x, p.pos.y, p.pos.z, p.heading);
        for (const auto& s : t.stored)
            if (s.second > 0) fprintf(f, "* %s | %d\n", kUnits[s.first].key, s.second);
        if (const TurfCar& c = t.car; c.kind >= 0)
            fprintf(f, "= %s | %.2f | %.2f | %.2f | %.3f | %.0f | %d\n", carKey(c.kind).c_str(), c.pos.x, c.pos.y, c.pos.z, c.heading, std::ceil(c.wait), c.bill);
    }
    const bool ok = ferror(f) == 0;
    if (fclose(f) != 0 || !ok || !MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) logf("builds.txt not saved");
}
void loadBuilds() {
    Turf* t = nullptr;
    int turfs = 0, pieces = 0;
    for (const std::string& l : readLines(g_dataDir + L"\\builds.txt")) {
        if (l[0] == '*') {
            const auto f = split(l.substr(1), '|');
            for (int i = 0; t && f.size() >= 2 && i < kUnitCount; ++i)
                if (f[0] == kUnits[i].key) t->stored[i] = std::clamp(atoi(f[1].c_str()), 0, 99);
            continue;
        }
        if (l[0] == '=') {
            const auto f = split(l.substr(1), '|');
            if (!t || f.size() < 7) continue;
            for (int i = 0; i < kCarCount; ++i)
                if (f[0] == carKey(i)) t->car.kind = i;
            t->car.pos = vec(float(atof(f[1].c_str())), float(atof(f[2].c_str())), float(atof(f[3].c_str())));
            t->car.heading = float(atof(f[4].c_str()));
            t->car.wait = std::clamp(float(atof(f[5].c_str())), 0.f, kCarWrecked);
            t->car.bill = std::max(0, atoi(f[6].c_str()));
            continue;
        }
        if (l[0] == '+') {
            const auto f = split(l.substr(1), '|');
            if (!t || f.size() < 5) continue;
            Piece p;
            p.kind = -1;
            for (int i = 0; i < kPieceCount; ++i)
                if (f[0] == kPieces[i].key) p.kind = i;
            for (int i = 0; i < racket::Count; ++i)
                if (f[0] == kRackets[i].key) p.kind = kRacketPiece + i;
            for (int i = 0; i < perk::Count; ++i)
                if (f[0] == kLandmarks[i].key) p.kind = kLandmarkPiece + i;
            for (int i = 0; i < kUnitCount; ++i)
                if (f[0] == kUnits[i].key) p.kind = kUnitPiece + i;
            if (p.kind < 0) continue;
            p.id = g_nextPiece++;
            p.pos = vec(float(atof(f[1].c_str())), float(atof(f[2].c_str())), float(atof(f[3].c_str())));
            p.heading = float(atof(f[4].c_str()));
            t->pieces.push_back(p), ++pieces;
            continue;
        }
        const auto f = split(l, '|');
        t = nullptr;
        for (Turf& x : g_turfs)
            if (x.name == f[0] && !x.safe) t = &x;
        if (!t || f.size() < 4) {
            t = nullptr;
            continue;
        }
        ++turfs;
        t->security = std::clamp(atoi(f[1].c_str()), 0, kSecurityCount - 1);
        t->vault = std::clamp(atoi(f[2].c_str()), 0, kVaultCount - 1);
        size_t slot = 0;
        for (const std::string& r : splitTrim(f[3], ',')) {
            const auto kv = splitTrim(r, ' ');
            for (int i = 0; i < racket::Count && slot < 2 && kv.size() == 2; ++i)
                if (kv[0] == kRackets[i].key) {
                    t->rackets[slot].kind = i;
                    t->rackets[slot].level = std::clamp(atoi(kv[1].c_str()), 1, kRacketLevels);
                    ++slot;
                    break;
                }
        }
    }
    // From before the equipment: the one thing that stood there becomes the first piece of it, and the levels are paid out in
    // pieces to put down.
    for (Turf& x : g_turfs)
        for (Piece& p : x.pieces) {
            if (p.kind < kRacketPiece || p.kind >= kLandmarkPiece || !kRackets[p.kind - kRacketPiece].money) continue;
            const int kind = p.kind - kRacketPiece;
            p.kind = kUnitPiece + unitOf(kind, 1);
            for (const RacketSlot& s : x.rackets)
                if (s.kind == kind) x.stored[unitOf(kind, s.level > 1 ? 2 : 1)] += kRoom[s.level] - 1;
            logf("builds: the %s in %s is now one with equipment", kRackets[kind].key, x.name.c_str());
        }
    if (turfs) logf("builds: %d turfs, %d base pieces", turfs, pieces);
}

// N random pieces of equipment of this racket are gone.
int dropEquipment(Turf& t, int kind, int n) {
    int gone = 0;
    for (; gone < n; ++gone) {
        std::vector<size_t> have;
        for (size_t i = 0; i < t.pieces.size(); ++i)
            if (isUnit(t.pieces[i].kind) && kUnits[t.pieces[i].kind - kUnitPiece].racket == kind && !t.pieces[i].held) have.push_back(i);
        if (have.empty()) break;
        const size_t i = have[size_t(irand(int(have.size())))];
        deleteEntity(t.pieces[i].obj);
        t.pieces.erase(t.pieces.begin() + long(i));
    }
    if (gone) g_baseDirty = true;
    return gone;
}
// A drive-by nobody stopped: they carry off some of the equipment. A quarter, less with better security and hidden rooms, and
// never the last piece.
void robEquipment(Turf& t, const std::string& who) {
    for (const RacketSlot& s : t.rackets) {
        if (s.kind < 0 || !kRackets[s.kind].money) continue;
        const int have = unitsPlaced(t, s.kind);
        const float share = (0.25f - 0.05f * float(t.security)) * (has(node::HiddenRooms) ? 0.5f : 1.f);
        const int gone = dropEquipment(t, s.kind, std::min(have - 1, int(std::ceil(float(have) * share))));
        if (gone <= 0) continue;
        notifyf("%s carried off %d of the %d pieces of equipment of your %s in %s.", who.c_str(), gone, have, lowerFirst(kRackets[s.kind].name).c_str(), t.name.c_str());
        logf("equipment lost in %s: %d of %d", t.name.c_str(), gone, have);
        saveBuilds();
    }
}

// A turf you lost: what you built there is damaged, not gone. Win it back and the rest is yours again.
void wreckTurf(Turf& t) {
    for (RacketSlot& s : t.rackets) {
        if (s.kind < 0) continue;
        const int kind = s.kind;
        if (kRackets[kind].money) {  // a size smaller, and a third of the equipment gone
            s.level = std::max(1, s.level - 1);
            const int have = unitsPlaced(t, kind);
            dropEquipment(t, kind, std::max((have + 2) / 3, have - kRoom[s.level]));
            s.clock = 0.f, s.shut = 0, s.waiting = false;
        } else if (--s.level <= 0) {
            s = RacketSlot{};
            for (size_t i = t.pieces.size(); i-- > 0;)
                if (t.pieces[i].kind == kRacketPiece + kind) deleteEntity(t.pieces[i].obj), t.pieces.erase(t.pieces.begin() + long(i));
        } else {
            s.clock = 0.f, s.shut = 0, s.waiting = false;
        }
    }
    t.security = std::max(0, t.security - 1);
    if (t.car.kind >= 0) {  // what's left of the car: to be repaired when the turf is yours again
        leaveTurfCar(t);
        t.car.wait = kCarWrecked, t.car.bill = carBill(t.car.kind), t.car.told = false;
    }
    g_baseDirty = true;
    saveBuilds();
}

// ---- Base pieces in the world: there while you are near -----------------------------------------------------------
// Objects outlive a reload of the plugin, like blips: their ids go into base.tmp, for the next load to remove.
void saveBaseList() {
    if (!g_baseDirty) return;
    g_baseDirty = false;
    if (FILE* f = _wfopen((g_dataDir + L"\\base.tmp").c_str(), L"w")) {
        fprintf(f, "%lu\n", GetCurrentProcessId());
        for (const Turf& t : g_turfs)
            for (const Piece& p : t.pieces)
                if (p.obj.valid()) fprintf(f, "%llu %llu\n", (unsigned long long)p.obj.a, (unsigned long long)p.obj.b);
        for (const Turf& t : g_turfs)
            if (t.car.veh.valid()) fprintf(f, "%llu %llu\n", (unsigned long long)t.car.veh.a, (unsigned long long)t.car.veh.b);
        if (g_ghost.obj.valid()) fprintf(f, "%llu %llu\n", (unsigned long long)g_ghost.obj.a, (unsigned long long)g_ghost.obj.b);
        fclose(f);
    }
}
void removeStaleBase() {
    FILE* f = _wfopen((g_dataDir + L"\\base.tmp").c_str(), L"r");
    if (!f) return;
    unsigned long pid = 0;
    int removed = 0;
    if (fscanf(f, "%lu", &pid) == 1 && pid == GetCurrentProcessId()) {
        unsigned long long a = 0, b = 0;
        while (fscanf(f, "%llu %llu", &a, &b) == 2) {
            Entity e;
            e.a = a, e.b = b;
            if (!exists(e) || PED::GET_VEHICLE_PED_IS_USING(me(), FALSE) == e) continue;
            if (ENTITY::IS_ENTITY_AN_OBJECT(e) || ENTITY::IS_ENTITY_A_VEHICLE(e)) removed += deleteEntity(e);
        }
    }
    fclose(f);
    if (removed) logf("removed %d base pieces left by the previous load", removed);
}

Piece* findPiece(size_t turf, int pieceId) {
    if (turf >= g_turfs.size()) return nullptr;
    for (Piece& p : g_turfs[turf].pieces)
        if (p.id == pieceId) return &p;
    return nullptr;
}
// How far you are from a piece's sides, seen from above; 0 inside it.
float pieceGap(const Piece& p, const Vector3& at) {
    const Box b = pieceBox(p.kind);
    const float dx = at.x - p.pos.x, dy = at.y - p.pos.y, c = std::cos(p.heading), s = std::sin(p.heading);
    const float x = dx * c + dy * s, y = dy * c - dx * s;  // in its own directions
    return std::hypot(std::max({b.x0 - x, 0.f, x - b.x1}), std::max({b.y0 - y, 0.f, y - b.y1}));
}
bool g_pieceJob = false;
void spawnPiece(size_t turf, int pieceId) {
    Piece* pc = findPiece(turf, pieceId);
    if (!pc || g_pieceJob) return;
    g_pieceJob = pc->making = true;
    post([turf, pieceId] {
        g_pieceJob = false;
        Piece* p = findPiece(turf, pieceId);
        if (!p) return;
        const std::string model = pieceModel(p->kind);
        const uint64_t key = modelKey(model);
        const Vector3 pos = p->pos;
        if (!loadModel(key, 3000)) logf("piece %s not loaded in time, trying anyway", model.c_str());
        Object o;
        const bool made = spawnObject(key, pos, &o) && o.valid();
        vh::invoke<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, key);
        p = findPiece(turf, pieceId);  // taken away meanwhile?
        if (!p || !mine(g_turfs[turf])) {
            if (made) deleteEntity(o);
            if (p) p->making = false;
            return;
        }
        p->making = false;
        if (!made) {
            ++p->fails;
            return logf("piece %s refused (%d times)", model.c_str(), p->fails);
        }
        // You walked into its spot meanwhile (a container closed round you, test 040), or took it up again: later.
        if (p->held || (p->fresh && pieceGap(*p, coords(me())) < 0.4f)) return void(deleteEntity(o));
        p->fresh = false;
        vh::invoke<void>(id::SET_ENTITY_VISIBLE, o, TRUE);
        vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, o, TRUE, TRUE);
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(o, pos, FALSE, FALSE, FALSE, 0.f);
        ENTITY::SET_ENTITY_HEADING(o, p->heading);
        ENTITY::FREEZE_ENTITY_POSITION(o, TRUE);
        p->obj = o;
        g_baseDirty = true;
        const Vector3 got = coords(o);
        logf("piece %s at %.1f, %.1f, %.1f (asked %.1f, %.1f, %.1f), heading %.2f (asked %.2f)", model.c_str(), got.x, got.y, got.z,
             pos.x, pos.y, pos.z, heading(o), p->heading);
    });
}

// Four times a second: the pieces of the turfs near you, one at a time; gone again when you are well away or lost the turf.
void baseTick() {
    static uint64_t next = 0;
    if (now() < next) return;
    next = now() + 250;
    const Vector3 at = coords(me());
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        Turf& t = g_turfs[i];
        if (t.pieces.empty()) continue;
        const float d = dist2d(at, t.center);
        const bool show = mine(t) && d < t.radius + 160.f, hide = !mine(t) || d > t.radius + 220.f;
        for (Piece& p : t.pieces) {
            if (p.obj.valid() && !exists(p.obj)) p.obj = Object{}, p.again = now() + 8000, g_baseDirty = true;  // the game took it, or a car broke it
            if (hide && p.obj.valid()) deleteEntity(p.obj), p.obj = Object{}, g_baseDirty = true;
            if (hide) p.fails = 0;
            if (show && now() >= p.again && !p.obj.valid() && !p.making && !p.held && !g_pieceJob && p.fails < 3 && !(p.fresh && pieceGap(p, at) < 0.6f))
                spawnPiece(i, p.id);
        }
    }
    saveBaseList();
}

// ---- The ghost: what you are about to put down, see-through, where it will stand --------------------------------------------
// It goes with you while its row in the menu is selected; Left and Right turn it (ghostTick in pages.h).
// Where a piece of this kind goes: its nearest side 1.3 m ahead of you and its middle straight ahead, on the ground and
// inside the turf. False: not here, and why.
bool spotAhead(const Turf& t, int kind, float turn, Vector3* pos, float* face, std::string* why) {
    const Ped m = me();
    const Vector3 at = coords(m);
    const float f = heading(m), h = f + turn + (pieceAcross(kind) ? 1.5707963f : 0.f);
    const Box b = pieceBox(kind);
    const float fx = -std::sin(f), fy = std::cos(f), rx = std::cos(h), ry = std::sin(h);  // your way; its right-hand side
    auto world = [&](float x, float y) { return std::pair<float, float>(x * rx - y * ry, x * ry + y * rx); };
    float nearSide = 1e9f;
    for (const float x : {b.x0, b.x1})
        for (const float y : {b.y0, b.y1}) {
            const auto w = world(x, y);
            nearSide = std::min(nearSide, w.first * fx + w.second * fy);
        }
    const auto mid = world((b.x0 + b.x1) / 2.f, (b.y0 + b.y1) / 2.f);
    const float ahead = 1.3f - nearSide, aside = mid.first * fy - mid.second * fx;  // its middle, to your right
    const Vector3 p = vec(at.x + fx * ahead - fy * aside, at.y + fy * ahead + fx * aside, at.z);
    *pos = p, *face = h;
    if (PED::IS_PED_IN_ANY_VEHICLE(m, FALSE, FALSE, FALSE)) return *why = "Get out of the car first", false;
    const float cx = p.x + mid.first, cy = p.y + mid.second;
    float z;
    if (!groundZ(cx, cy, at.z + 1.f, &z) || std::fabs(z - at.z) > 2.5f) return *why = "No flat ground there", false;
    // On a slope a long one goes by its lowest end: better a bit in the ground than floating.
    const bool lengthways = b.y1 - b.y0 > b.x1 - b.x0;
    for (const float e : {-0.42f, 0.42f}) {
        if (isCar(kind)) break;  // it stands on its wheels
        const auto w = lengthways ? world(0.f, (b.y1 - b.y0) * e) : world((b.x1 - b.x0) * e, 0.f);
        float ez;
        if (groundZ(cx + w.first, cy + w.second, at.z + 1.f, &ez) && ez < z && z - ez < 0.8f) z = ez;
    }
    pos->z = z - b.z;
    if (dist2d(vec(cx, cy, 0.f), t.center) > t.radius) return *why = "Outside " + t.name, false;
    return true;
}
void endGhost() {
    if (g_ghost.obj.valid()) deleteEntity(g_ghost.obj), g_baseDirty = true;
    const uint32_t gen = g_ghost.gen + 1;
    g_ghost = Ghost{};
    g_ghost.gen = gen;  // one still being made sees that it is too late
}
void makeGhost() {
    g_ghost.making = true;
    const uint32_t gen = g_ghost.gen;
    const int kind = g_ghost.kind;
    post([gen, kind] {
        if (gen != g_ghost.gen) return;
        const uint64_t key = modelKey(pieceModel(kind));
        loadModel(key, 3000);
        Object o;
        const Vector3 pos = g_ghost.pos;
        const bool made = gen == g_ghost.gen && (isCar(kind) ? spawnVehicle(key, pos, 0.f, &o) : spawnObject(key, pos, &o)) && o.valid();
        vh::invoke<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, key);
        if (gen != g_ghost.gen) {
            if (made) deleteEntity(o);
            return;
        }
        g_ghost.making = false;
        if (!made) return void(++g_ghost.fails);
        ENTITY::SET_ENTITY_COLLISION(o, FALSE, FALSE, FALSE);  // a preview the way IMZMapEditor makes one (MIT)
        ENTITY::FREEZE_ENTITY_POSITION(o, TRUE);
        vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, o, TRUE, TRUE);
        g_ghost.obj = o, g_ghost.alpha = -1;
        g_baseDirty = true;
    });
}
// The spot for something you pay for now: where its ghost stands.
bool takeSpot(const Turf& t, int kind, Vector3* pos, float* face) {
    std::string why;
    if (spotAhead(t, kind, g_ghost.kind == kind ? g_ghost.turn : 0.f, pos, face, &why)) return true;
    notifyf("%s.", why.c_str());
    return false;
}
void restGhost(const Vector3& at) { g_ghost.rests = true, g_ghost.restAt = at; }  // not through the one just put down

void putPiece(Turf& t, int kind, const Vector3& pos, float face) {
    Piece p;
    p.id = g_nextPiece++;
    p.kind = kind, p.pos = pos, p.heading = face, p.fresh = true;
    t.pieces.push_back(p);
}
int piecesPlaced(const Turf& t) {  // yours, without what belongs to the rackets
    int n = 0;
    for (const Piece& p : t.pieces) n += p.kind < kRacketPiece;
    return n;
}

// ---- Buying -------------------------------------------------------------------------------------------------------
// Building takes standing on the turf, with nobody shooting at it.
bool canBuild(const Turf& t) {
    if (!mine(t) || t.safe || isDead(me())) return false;
    if (dist2d(coords(me()), t.center) > t.radius) return notifyf("You have to be in %s for that.", t.name.c_str()), false;
    if (g_war.on || underAttack(int(&t - g_turfs.data()))) return notifyf("Not while they're shooting."), false;
    return true;
}
bool pay(int price, const char* what) {
    if (g_bank.cash < price) return notifyf("That costs %s; you have %s.", money(price).c_str(), money(g_bank.cash).c_str()), false;
    addCash(-price, what);
    return true;
}

// What to expect of it, for the message. The den and the dock have no steady income.
std::string racketEarns(const Turf& t, int kind) {
    if (kind == racket::Bingo || kind == racket::Dock) {
        for (const RacketSlot& s : t.rackets)
            if (s.kind == kind) return "It makes about " + money(racketRate(t, s, true)) + " a minute.";
    }
    return "The turf now makes " + money(turfRate(t)) + " a minute.";
}
// What a turf is for: 0 nothing yet, 1 money, 2 services.
int turfSort(const Turf& t) {
    for (const RacketSlot& s : t.rackets)
        if (s.kind >= 0) return kRackets[s.kind].money ? 1 : 2;
    return 0;
}
int racketGhost(int kind) { return kRackets[kind].money ? kUnitPiece + unitOf(kind, 1) : kRacketPiece + kind; }
void openRacket(size_t ti, int kind) {
    Turf& t = g_turfs[ti];
    const Racket& r = kRackets[kind];
    if (!canBuild(t)) return;
    if (!has(r.need)) return notifyf("%s first needs %s on the unlock board.", r.name, kNodes[r.need].name);
    if (kind == racket::Dock && !t.water) return notifyf("No water here for a dock.");
    const int sort = turfSort(t);
    if (sort && sort != (r.money ? 1 : 2))
        return notifyf("%s is for %s. Close what is there first if you want something else.", t.name.c_str(), sort == 1 ? "making money" : "services");
    RacketSlot* free = nullptr;
    for (int i = 0; i < racketSlots(); ++i) {
        if (t.rackets[i].kind == kind) return notifyf("%s already has one.", t.name.c_str());
        if (t.rackets[i].kind < 0 && !free) free = &t.rackets[i];
    }
    if (!free) return notifyf("No room for another racket in %s.", t.name.c_str());
    Vector3 pos;
    float face;
    if (!takeSpot(t, racketGhost(kind), &pos, &face)) return;
    const int price = racketPrice(t, kind, 1);
    if (!pay(price, r.key)) return;
    *free = RacketSlot{};
    free->kind = kind, free->level = 1;
    putPiece(t, racketGhost(kind), pos, face);  // a money racket: its first piece of equipment, in the price
    saveBuilds();
    addHeat(t.district, 2.f);
    if (r.money)
        notifyf("%s is open in %s, with its first %s. There is room for %d more.", r.name, t.name.c_str(), lowerFirst(kUnits[unitOf(kind, 1)].name).c_str(), kRoom[1] - 1);
    else
        notifyf("%s is open in %s. %s", r.name, t.name.c_str(), racketEarns(t, kind).c_str());
    if (const District* d = districtOf(t); kind == racket::DrugLab && d && d->heat >= kLabHeat)
        notifyf("Careful: %s is hot (%.0f). From %.0f on a lab can blow up. Cool it down.", d->name.c_str(), d->heat, kLabHeat);
}
node::Id levelNeed(int kind, int toLevel) { return (kRackets[kind].money ? kRoomNeed : kLevelNeed)[std::clamp(toLevel, 1, kRacketLevels) - 1]; }
void upgradeRacket(size_t ti, int slot) {
    Turf& t = g_turfs[ti];
    RacketSlot& s = t.rackets[slot];
    if (s.kind < 0 || s.level >= kRacketLevels || !canBuild(t)) return;
    const Racket& r = kRackets[s.kind];
    const node::Id need = levelNeed(s.kind, s.level + 1);
    if (!has(need)) return notifyf("That first needs %s on the unlock board.", kNodes[need].name);
    if (!pay(racketPrice(t, s.kind, s.level + 1), r.key)) return;
    ++s.level;
    saveBuilds();
    addHeat(t.district, 2.f);
    if (r.money) notifyf("%s in %s is now %s: room for %d pieces of equipment.", r.name, t.name.c_str(), kRoomName[s.level], kRoom[s.level]);
    else notifyf("%s in %s is now level %d. %s", r.name, t.name.c_str(), s.level, racketEarns(t, s.kind).c_str());
}
float thinSide(int kind) {
    const Box b = pieceBox(kind);
    return std::min(b.x1 - b.x0, b.y1 - b.y0);
}
void buyUnit(size_t ti, int slot, int unit) {
    Turf& t = g_turfs[ti];
    const RacketSlot& s = t.rackets[slot];
    const UnitInfo& u = kUnits[unit];
    if (s.kind != u.racket || !canBuild(t)) return;
    const auto own = t.stored.find(unit);
    const bool free = own != t.stored.end() && own->second > 0;
    if (!free && !has(kGearNeed[u.tier - 1])) return notifyf("%s first needs %s on the unlock board.", u.name, kNodes[kGearNeed[u.tier - 1]].name);
    if (unitsPlaced(t, s.kind) >= kRoom[s.level]) return notifyf("It's full: room for %d. %s", kRoom[s.level], s.level < kRacketLevels ? "Make it bigger first." : "Take something away first.");
    Vector3 pos;
    float face;
    if (!takeSpot(t, kUnitPiece + unit, &pos, &face)) return;
    for (const Piece& p : t.pieces)
        if (isUnit(p.kind) && dist2d(p.pos, pos) < 0.6f * std::min(thinSide(p.kind), thinSide(kUnitPiece + unit))) return notifyf("There's something there already. Step aside a bit.");
    if (free) --own->second;
    else if (!pay(unitPrice(t, unit), u.key)) return;
    putPiece(t, kUnitPiece + unit, pos, face);
    restGhost(pos);
    addHeat(t.district, 0.5f);
    saveBuilds();
}
int nearestUnit(const Turf& t, int kind) {  // this racket's equipment nearest you, within 3 m
    const Vector3 at = coords(me());
    int best = -1;
    float bd = 3.f;
    for (size_t i = 0; i < t.pieces.size(); ++i) {
        if (!isUnit(t.pieces[i].kind) || kUnits[t.pieces[i].kind - kUnitPiece].racket != kind) continue;
        const float d = pieceGap(t.pieces[i], at);
        if (d < bd) bd = d, best = int(i);
    }
    return best;
}
void sellUnit(size_t ti, int slot) {
    Turf& t = g_turfs[ti];
    if (t.rackets[slot].kind < 0 || !canBuild(t)) return;
    const int i = nearestUnit(t, t.rackets[slot].kind);
    if (i < 0) return notifyf("None of its equipment within 3 m of you.");
    const int unit = t.pieces[size_t(i)].kind - kUnitPiece, back = unitPrice(t, unit) / 2;
    deleteEntity(t.pieces[size_t(i)].obj);
    t.pieces.erase(t.pieces.begin() + i);
    g_baseDirty = true;
    addCash(back, "equipment sold");
    saveBuilds();
    notifyf("%s sold: %s back.", kUnits[unit].name, money(back).c_str());
}
int closingPays(const Turf& t, int slot) {
    const RacketSlot& s = t.rackets[slot];
    if (s.kind < 0) return 0;
    const Racket& r = kRackets[s.kind];
    float paid = 0.f, gear = 0.f;
    for (int l = 0; l < s.level; ++l) paid += float(r.cost) * (r.money ? kRoomCost[l] : kLevelCost[l]);
    for (const Piece& p : t.pieces)
        if (isUnit(p.kind) && kUnits[p.kind - kUnitPiece].racket == s.kind) gear += float(kUnits[p.kind - kUnitPiece].cost);
    return buildPrice(t, paid * 0.3f + gear * 0.5f);
}
void closeRacket(size_t ti, int slot) {
    Turf& t = g_turfs[ti];
    RacketSlot& s = t.rackets[slot];
    if (s.kind < 0 || !canBuild(t)) return;
    const int kind = s.kind, back = closingPays(t, slot);
    s = RacketSlot{};
    for (size_t i = t.pieces.size(); i-- > 0;) {
        const int k = t.pieces[i].kind;
        if (k == kRacketPiece + kind || (isUnit(k) && kUnits[k - kUnitPiece].racket == kind))
            deleteEntity(t.pieces[i].obj), t.pieces.erase(t.pieces.begin() + long(i)), g_baseDirty = true;
    }
    for (int u = 0; u < kUnitCount; ++u)
        if (kUnits[u].racket == kind) t.stored.erase(u);
    addCash(back, "racket sold");
    saveBuilds();
    notifyf("%s in %s is closed. You got %s for the stuff.", kRackets[kind].name, t.name.c_str(), money(back).c_str());
}
void buySecurity(size_t ti) {
    Turf& t = g_turfs[ti];
    if (t.security + 1 >= kSecurityCount || !canBuild(t)) return;
    const SecurityLevel& l = kSecurity[t.security + 1];
    if (!has(l.need)) return notifyf("%s first needs %s on the unlock board.", l.name, kNodes[l.need].name);
    if (!pay(buildPrice(t, float(l.cost)), "security")) return;
    ++t.security;
    saveBuilds();
    notifyf("%s: %s. %s", t.name.c_str(), l.name, l.text);
}
void buyVault(size_t ti) {
    Turf& t = g_turfs[ti];
    if (t.vault + 1 >= kVaultCount || !canBuild(t)) return;
    const VaultLevel& l = kVaults[t.vault + 1];
    if (!pay(buildPrice(t, float(l.cost)), "stash")) return;
    ++t.vault;
    saveBuilds();
    notifyf("%s: %s. %s", t.name.c_str(), l.name, l.text);
}
void buyPiece(size_t ti, int kind) {
    Turf& t = g_turfs[ti];
    const PieceInfo& k = kPieces[kind];
    if (!canBuild(t)) return;
    if (!has(k.need)) return notifyf("%s first needs %s on the unlock board.", k.name, kNodes[k.need].name);
    if (piecesPlaced(t) >= kSecurity[t.security].pieces)
        return notifyf("%s has no room for more than %d pieces. Better security makes room.", t.name.c_str(), kSecurity[t.security].pieces);
    Vector3 pos;
    float face;
    if (!takeSpot(t, kind, &pos, &face)) return;
    if (!pay(buildPrice(t, float(k.cost)), k.key)) return;
    putPiece(t, kind, pos, face);
    restGhost(pos);
    saveBuilds();
}
int nearestPiece(const Turf& t, bool all = false) {  // the base piece nearest you, within 3 m; ALL: rackets and landmarks too
    const Vector3 at = coords(me());
    int best = -1;
    float bd = 3.f;
    for (size_t i = 0; i < t.pieces.size(); ++i) {
        const float d = all || isPiece(t.pieces[i].kind) ? pieceGap(t.pieces[i], at) : bd;
        if (d < bd) bd = d, best = int(i);
    }
    return best;
}
// Moving one: it is taken up and its ghost goes with you until you put it down, or call it off.
void startMoving(size_t ti) {
    Turf& t = g_turfs[ti];
    if (g_moving || !canBuild(t)) return;
    const int i = nearestPiece(t, true);
    if (i < 0) return notifyf("Nothing of yours within 3 m of you.");
    Piece& p = t.pieces[size_t(i)];
    if (p.making) return;
    if (p.obj.valid()) deleteEntity(p.obj);
    p.obj = Object{}, p.held = true;
    g_moving = p.id, g_movingTurf = int(ti);
    g_baseDirty = true;
}
void stopMoving(bool here) {
    Piece* p = g_moving ? findPiece(size_t(g_movingTurf), g_moving) : nullptr;
    if (p && here) {
        const Turf& t = g_turfs[size_t(g_movingTurf)];
        Vector3 pos;
        float face;
        if (!canBuild(t) || !takeSpot(t, p->kind, &pos, &face)) return;
        p->pos = pos, p->heading = face;
        restGhost(pos);
    }
    if (p) p->held = false, p->fresh = true, p->fails = 0;
    g_moving = 0, g_movingTurf = -1;
    if (p && here) saveBuilds();
}
void sellPiece(size_t ti) {
    Turf& t = g_turfs[ti];
    if (!canBuild(t)) return;
    const int i = nearestPiece(t);
    if (i < 0) return notifyf("No base piece within 3 m of you.");
    const int kind = t.pieces[size_t(i)].kind, back = buildPrice(t, float(kPieces[kind].cost) * 0.5f);
    deleteEntity(t.pieces[size_t(i)].obj);
    t.pieces.erase(t.pieces.begin() + i);
    g_baseDirty = true;
    addCash(back, "piece sold");
    saveBuilds();
    notifyf("%s taken away: %s back.", kPieces[kind].name, money(back).c_str());
}

// ---- Things to do on a turf ---------------------------------------------------------------------------------------
uint64_t g_partyAt = 0;  // when you can throw the next one
int partyPrice(const Turf& t) { return buildPrice(t, 1500.f); }
void throwParty(size_t ti) {
    Turf& t = g_turfs[ti];
    if (!canBuild(t)) return;
    if (now() < g_partyAt) return notifyf("People are still sleeping off the last one. Try again in %d min.", int((g_partyAt - now()) / 60000) + 1);
    if (!pay(partyPrice(t), "party")) return;
    g_partyAt = now() + 20 * 60000;
    addHeat(t.district, -25.f);
    addRespect(t.district, 8.f, "party");
    const int cred = addCred(8 + 2 * comfortPieces(t), "party");
    notifyf("The whole block turned up in %s: +%d street cred, and the district cools down.", t.name.c_str(), cred);
}

// The chop shop: the car you drove in, for parts. Not one of the crew's own, nor one the game needs.
std::vector<Vehicle> g_crewCars;  // rides and backup cars: not for sale
std::map<std::string, uint64_t> g_chopAt;  // turf name -> when its chop shop has room again
bool g_chopping = false;
void chopCar(size_t ti) {
    Turf& t = g_turfs[ti];
    if (g_chopping || !canBuild(t)) return;
    const Ped m = me();
    if (!PED::IS_PED_IN_ANY_VEHICLE(m, FALSE, FALSE, FALSE)) return notifyf("Drive a car in here first.");
    const Vehicle car = PED::GET_VEHICLE_PED_IS_USING(m, FALSE);
    if (!exists(car) || VEHICLE::GET_PED_IN_VEHICLE_SEAT(car, -1) != m) return notifyf("You have to be at the wheel.");
    if (now() < g_chopAt[t.name]) return notifyf("They're still busy with the last one: %d min.", int((g_chopAt[t.name] - now()) / 60000) + 1);
    const bool ours = std::find(g_crewCars.begin(), g_crewCars.end(), car) != g_crewCars.end();
    const bool theirs = std::find(g_oldCars.begin(), g_oldCars.end(), car) != g_oldCars.end();  // left by a drive-by: fair game
    if (ours) return notifyf("That's one of your own. They won't touch it.");
    if (!theirs && ENTITY::IS_ENTITY_A_MISSION_ENTITY(car)) return notifyf("They won't touch that one: somebody would miss it.");
    int level = 1;
    for (const RacketSlot& s : t.rackets)
        if (s.kind == racket::ChopShop) level = s.level;
    const float top = VEHICLE::GET_VEHICLE_ESTIMATED_MAX_SPEED(car);  // m/s
    const float speed = std::isfinite(top) && top > 10.f && top < 150.f ? top : 38.f;
    const int worth = int(std::clamp(250.f + (speed - 30.f) * 14.f, 250.f, 600.f) * (1.f + 0.25f * float(level - 1)) / 10.f) * 10;
    logf("chop shop: top speed reads %.1f, worth $%d", top, worth);
    g_chopping = true;
    const std::string name = t.name;
    const int district = t.district;
    notifyf("Step out, they'll take it from here.");
    post([car, worth, name, district] {
        auto inside = [&car] {
            if (PED::IS_PED_IN_VEHICLE(me(), car, FALSE, FALSE, FALSE)) return true;
            for (const CrewMember& c : g_crew)
                if (c.deadAt == 0 && exists(c.ped) && PED::IS_PED_IN_VEHICLE(c.ped, car, FALSE, FALSE, FALSE)) return true;
            return false;
        };
        TASK::TASK_LEAVE_ANY_VEHICLE(me(), 0, 0);
        for (int i = 0; i < 40 && exists(car) && inside(); ++i) jobWait(200);
        jobWait(600);
        g_chopping = false;
        if (!exists(car) || isDead(me())) return;
        if (inside()) return notifyf("You have to get out of it first.");
        if (!deleteEntity(car)) return notifyf("They couldn't take that one.");
        g_oldCars.erase(std::remove(g_oldCars.begin(), g_oldCars.end(), car), g_oldCars.end());
        g_chopAt[name] = now() + 4 * 60000;
        addCash(worth, "chopped car");
        addHeat(district, 3.f);
        notifyf("Nothing left but the radio: +%s.", money(worth).c_str());
    });
}

// What happens to you on your own turf: the food cart patches everyone up, and the crate at the dock is yours.
void turfVisit(int here) {
    if (here < 0) return;
    Turf& t = g_turfs[size_t(here)];
    if (!mine(t) || t.safe) return;
    for (RacketSlot& s : t.rackets) {
        if (s.kind == racket::Dock && s.waiting) {
            s.waiting = false, s.clock = 0.f;
            const double worth = std::floor(12.0 * double(racketRate(t, s, true)));
            addCash(worth, "dock");
            notifyf("What the boat left at the dock in %s: +%s.", t.name.c_str(), money(worth).c_str());
        }
        static uint64_t nextMeal = 0;
        if (s.kind == racket::FoodTruck && now() >= nextMeal && !g_war.on && !underAttack(here) && !isDead(me())) {
            nextMeal = now() + 2000;
            const float more = 1.f + 0.5f * float(s.level - 1);
            auto feed = [more](const Ped& p) {
                if (!exists(p) || isKilled(p)) return;
                const int hp = ENTITY::GET_ENTITY_HEALTH(p), full = ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE);
                if (full > 0 && hp < full) ENTITY::SET_ENTITY_HEALTH(p, std::min(full, hp + std::max(1, int(float(full) * more / 15.f))), Entity{}, FALSE, FALSE);
            };
            feed(me());
            for (const CrewMember& c : g_crew)
                if (c.deadAt == 0) feed(c.ped);
        }
    }
}

// The bagman: the stash of every turf, brought to you every 5 minutes.
void bagmanMinute() {
    static int minutes = 0;
    if (!has(node::Bagman) || ++minutes < 5) return;
    minutes = 0;
    double got = 0;
    int stops = 0;
    for (Turf& t : g_turfs) {
        if (!mine(t) || t.stash < 1.f || underAttack(int(&t - g_turfs.data()))) continue;
        const District* d = districtOf(t);
        got += double(t.stash) * (d && d->boss ? 1.0 : 0.9) * (1.0 + double(kBooks[specSkill(spec::Books)]));
        t.stash = 0.f;
        ++stops;
    }
    got = std::floor(got);
    if (got < 1) return;
    addCash(got, "bagman");
    if (got >= 25) notifyf("The bagman did his round of %d turfs: +%s.", stops, money(got).c_str());
}

// ---- Men of the turf's own (security level 2 and up) --------------------------------------------------------------
// Nameless guards who don't sit in your roster. One who goes down is replaced after 10 minutes.
std::map<std::pair<size_t, int>, uint64_t> g_muscleBack;
Recruit muscleStats(int tier) {
    Recruit r;
    r.tier = tier, r.level = 3, r.trait = SteadyHands;
    r.weapon = kTiers[tier].weapon;
    return r;
}
void muscleTick() {
    static uint64_t next = 0;
    if (now() < next) return;
    next = now() + 1000;
    if (isDead(me())) return;
    const Vector3 at = coords(me());
    for (size_t i = g_guards.size(); i-- > 0;) {
        const Guard gd = g_guards[i];
        if (gd.muscle < 0 || !gd.ped.valid()) continue;
        const Turf& t = g_turfs[gd.turf];
        const bool there = exists(gd.ped), down = there && isKilled(gd.ped);
        if (there && !down && mine(t) && gd.muscle < kSecurity[t.security].muscle && dist2d(at, t.center) < 260.f) continue;
        if (down) g_muscleBack[{gd.turf, gd.muscle}] = now() + 10 * 60000, g_bodies.push_back({gd.ped, now() + 15000});
        else if (there) deleteEntity(gd.ped);
        g_guards.erase(g_guards.begin() + long(i));
    }
    for (size_t ti = 0; ti < g_turfs.size(); ++ti) {
        const Turf& t = g_turfs[ti];
        if (!mine(t) || t.safe || !kSecurity[t.security].muscle || dist2d(at, t.center) > 200.f) continue;
        for (int n = 0; n < kSecurity[t.security].muscle; ++n) {
            bool there = false;
            for (const Guard& gd : g_guards) there = there || (gd.turf == ti && gd.muscle == n);
            const auto back = g_muscleBack.find({ti, n});
            if (there || (back != g_muscleBack.end() && now() < back->second)) continue;
            g_guards.push_back({-1, Ped{}, ti, n});
            post([ti, n] {
                auto find = [ti, n]() -> Guard* {
                    for (Guard& gd : g_guards)
                        if (gd.turf == ti && gd.muscle == n && !gd.ped.valid()) return &gd;
                    return nullptr;
                };
                auto drop = [&] {
                    for (size_t k = g_guards.size(); k-- > 0;)
                        if (g_guards[k].turf == ti && g_guards[k].muscle == n && !g_guards[k].ped.valid()) g_guards.erase(g_guards.begin() + long(k));
                };
                const Turf& tt = g_turfs[ti];
                const float a = frand(0.f, 6.2831853f), d = tt.radius * frand(0.15f, 0.6f);
                Vector3 pos = vec(tt.center.x - std::sin(a) * d, tt.center.y + std::cos(a) * d, coords(me()).z);
                if (!streetLevel(&pos, pos.z)) return drop();  // a roof or a drop: another spot in a second
                Ped p;
                if (!makePed(lookModel(g_look), pos, frand(0.f, 6.2831853f), &p)) return drop();
                Guard* gd = find();
                if (!gd || !mine(tt)) {
                    deleteEntity(p);
                    return drop();
                }
                gd->ped = p;
                applyRecruit(p, muscleStats(tt.security >= 3 ? 2 : 1));
                hardenCrew(p);
                makeOurs(p, false);
                TASK::TASK_WANDER_IN_AREA(p, tt.center, tt.radius * 0.5f, 2.f, 10.f, FALSE);
            });
        }
    }
}
