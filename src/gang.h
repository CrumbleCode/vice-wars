// What your gang is known by: its tag, the cars it drives, its paint, and the repair bay that puts it all right again. Part of
// turfwar.cpp, before the backup cars. The menu pages for it are in gang_pages.h.
#pragma once

void say(const Ped& p, const std::string& text, int ms);  // boss.h
bool calm();
void closeMenu();

// ---- Name and tag ---------------------------------------------------------------------------------------------------
void saveIdentity() {
    const std::wstring ini = g_dir + L"\\TurfWar.ini";
    WritePrivateProfileStringW(L"player", L"name", widen(g_cfg.playerGang).c_str(), ini.c_str());
    WritePrivateProfileStringW(L"player", L"tag", widen(g_cfg.tag).c_str(), ini.c_str());
    WritePrivateProfileStringW(L"player", L"paint", widen(kPaints[g_cfg.paint].key).c_str(), ini.c_str());
}
std::string gangTag() {  // what you chose, or the first letters of the name
    if (!g_cfg.tag.empty()) return g_cfg.tag;
    std::string out;
    bool start = true;
    for (char c : g_cfg.playerGang) {
        if (start && std::isalnum(static_cast<unsigned char>(c)) && out.size() < 3) out += char(std::toupper(static_cast<unsigned char>(c)));
        start = c == ' ' || c == '-';
    }
    return out.empty() ? "VW" : out;
}
std::string gangNameIdea() {
    static const char* const first[] = {"Neon", "Vice", "Southside", "Midnight", "Coral", "Saltwater", "Sunset", "Golden", "Broken", "Velvet", "Hurricane", "Palm", "Electric", "Low Sun"};
    static const char* const second[] = {"Kings", "Saints", "Gators", "Wolves", "Syndicate", "Ghosts", "Union", "Herons", "Family", "Sharks", "Outfit", "Rollers", "Vipers", "Social Club"};
    return std::string(pick(first)) + " " + pick(second);
}
uint32_t gangColour() {  // for what we draw ourselves; the paint too dark to read becomes turquoise
    const PaintColour& p = kPaints[g_cfg.paint];
    if (g_cfg.paint == 0 || p.r + p.g + p.b < 240) return 0x22E5D4FF;
    return uint32_t(p.r) << 24 | uint32_t(p.g) << 16 | uint32_t(p.b) << 8 | 0xFF;
}

// ---- The cars of the gang -------------------------------------------------------------------------------------------
// Up to three of kCars, in order. The first comes when you call for a car and brings your backup; the second drives the second one.
constexpr size_t kGangCars = 3;
std::vector<int> g_gangCars;
// Made yours for good, once, for street cred: brought round for free ever after. Dearer cars take more; a won war is some 30.
std::set<std::string> g_ownCars;  // carKey
bool ownCar(int c) { return g_ownCars.count(carKey(c)) > 0; }
int ownCred(int c) { return std::max(30, (kCars[c].call + 12) / 25 * 5); }
void saveGangCars() {
    std::string v;
    for (int c : g_gangCars) v += (v.empty() ? "" : ",") + carKey(c);
    WritePrivateProfileStringW(L"cars", L"gang", widen(v).c_str(), (g_dataDir + L"\\save.ini").c_str());
    v.clear();
    for (const std::string& k : g_ownCars) v += (v.empty() ? "" : ",") + k;
    WritePrivateProfileStringW(L"cars", L"own", widen(v).c_str(), (g_dataDir + L"\\save.ini").c_str());
}
void loadGangCars() {
    g_gangCars.clear(), g_ownCars.clear();
    for (const std::string& k : splitTrim(iniString(g_dataDir + L"\\save.ini", L"cars", L"own", ""), ','))
        if (!k.empty()) g_ownCars.insert(k);
    for (const std::string& k : splitTrim(iniString(g_dataDir + L"\\save.ini", L"cars", L"gang", ""), ','))
        for (int i = 0; i < kCarCount; ++i)
            if (k == carKey(i) && g_gangCars.size() < kGangCars && std::find(g_gangCars.begin(), g_gangCars.end(), i) == g_gangCars.end()) g_gangCars.push_back(i);
}
// Models that turned out to have no room for a crew, for as long as the game runs: not offered again.
std::set<int> g_smallCars;
bool canHave(int car) { return has(kCarNeed[kCars[car].group]) && !g_smallCars.count(car); }
int gangCar(size_t nth = 0) {  // -1: none chosen
    std::vector<int> there;
    for (int c : g_gangCars)
        if (canHave(c)) there.push_back(c);
    return there.empty() ? -1 : there[std::min(nth, there.size() - 1)];
}
void pickGangCar(int car) {  // Enter: added; again: it becomes the first; on the first: out
    const auto at = std::find(g_gangCars.begin(), g_gangCars.end(), car);
    if (at == g_gangCars.end()) {
        if (g_gangCars.size() >= kGangCars) return notifyf("Three is enough. Take one off the list first: Enter on the first one.");
        g_gangCars.push_back(car);
        notifyf(g_gangCars.size() == 1 ? "The %s is your gang's car now: for rides, and for your backup." : "The %s is one of your gang's cars.", kCars[car].name);
    } else if (at != g_gangCars.begin()) {
        g_gangCars.erase(at);
        g_gangCars.insert(g_gangCars.begin(), car);
        notifyf("The %s is the first choice now.", kCars[car].name);
    } else {
        g_gangCars.erase(at);
        notifyf("The %s is off the list.", kCars[car].name);
    }
    saveGangCars();
}
void makeCarOurs(int c) {
    const int cred = ownCred(c);
    if (ownCar(c) || !canHave(c)) return;
    if (g_bank.cred < cred) return notifyf("The %s takes %d street cred. You have %d.", kCars[c].name, cred, g_bank.cred);
    g_bank.cred -= cred;
    g_ownCars.insert(carKey(c));
    saveGangCars();
    saveBank(0);
    logf("own car: %s for %d cred", kCars[c].model, cred);
    notifyf("The %s is yours for good. It comes for free from now on.", kCars[c].name);
}
void paintOurs(const Vehicle& car) { paint::order(car, g_cfg.paint); }
bool inGangColours() { return g_cfg.paint > 0 && paint::inColours(); }

// ---- The repair bay ---------------------------------------------------------------------------------------------------
const Piece* bayOf(const Turf& t) {
    for (const Piece& p : t.pieces)
        if (p.kind == kBayPiece) return &p;
    return nullptr;
}
bool needsWork(const Vehicle& v) {
    if (VEHICLE::GET_VEHICLE_ENGINE_HEALTH(v) < 990.f || VEHICLE::GET_VEHICLE_BODY_HEALTH(v) < 990.f) return true;
    for (int w = 0; w < 8; ++w)
        if (VEHICLE::IS_VEHICLE_TYRE_BURST(v, w, FALSE)) return true;
    return false;
}
void makeAsNew(const Vehicle& v) {
    VEHICLE::SET_VEHICLE_FIXED(v);
    VEHICLE::SET_VEHICLE_ENGINE_HEALTH(v, 1000.f);
    VEHICLE::SET_VEHICLE_BODY_HEALTH(v, 1000.f);
    for (int w = 0; w < 8; ++w) VEHICLE::SET_VEHICLE_TYRE_FIXED(v, w);
    VEHICLE::SET_VEHICLE_DIRT_LEVEL(v, 0.f);
}
Vehicle yourCar() { return PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE) ? PED::GET_VEHICLE_PED_IS_USING(me(), FALSE) : Vehicle{}; }
bool byTheBay(const Turf& t, const Vehicle& v) {  // beside it: some seven metres from the middle of the car
    const Piece* bay = mine(t) ? bayOf(t) : nullptr;
    return bay && !bay->held && v.valid() && exists(v) && dist2d(coords(v), bay->pos) < 7.f && std::fabs(coords(v).z - bay->pos.z) < 4.f;
}
void bayTick(int here) {  // four times a second, so no need to stop
    static uint64_t again = 0;
    if (here < 0 || now() < again) return;
    const Vehicle v = yourCar();
    if (!byTheBay(g_turfs[size_t(here)], v) || isDead(v) || !needsWork(v)) return;
    logf("repair bay: engine %.0f, body %.0f", VEHICLE::GET_VEHICLE_ENGINE_HEALTH(v), VEHICLE::GET_VEHICLE_BODY_HEALTH(v));
    makeAsNew(v);
    const bool fight = !calm();
    again = now() + (fight ? 45000 : 3000);  // not a shield in a fight
    notifyf(fight ? "Patched up in no time. They need 45 seconds before the next one." : "Good as new.");
}

// ---- Tags on the walls --------------------------------------------------------------------------------------------------
// One on every turf. On theirs it's an insult: fewer people stand up for a turf that wears your name, until they paint over it. On
// yours it says who to pay. A whole district under your name is worth something once.
constexpr int kSprayCan = 25, kTagCred = 3;
constexpr float kTagLife = 30 * 60.f, kTagIncome = 0.05f;
struct Spraying {
    int turf = -1;
    uint64_t since = 0;
    Vector3 at{}, wall{};
} g_spray;
std::set<std::string> g_taggedDistricts;  // paid out
void saveTags() {
    if (FILE* f = _wfopen((g_dataDir + L"\\tags.txt").c_str(), L"w")) {
        fprintf(f, "# Vice Wars: your tags. turf | x | y | z | seconds until they paint over it (0: it stays)\n# district = where every turf had one\n");
        for (const std::string& d : g_taggedDistricts) fprintf(f, "district | %s\n", d.c_str());
        for (const Turf& t : g_turfs)
            if (t.tagged) fprintf(f, "%s | %.2f | %.2f | %.2f | %.0f\n", t.name.c_str(), t.tagAt.x, t.tagAt.y, t.tagAt.z, std::ceil(t.tagLeft));
        fclose(f);
    }
}
void loadTags() {
    for (int i = 0; i < kPaintCount; ++i)
        if (g_cfg.paintKey == kPaints[i].key) g_cfg.paint = i;
    g_taggedDistricts.clear();
    for (const std::string& l : readLines(g_dataDir + L"\\tags.txt")) {
        const auto f = splitTrim(l, '|');
        if (f.size() == 2 && f[0] == "district") g_taggedDistricts.insert(f[1]);
        if (f.size() < 5) continue;
        for (Turf& t : g_turfs)
            if (t.name == f[0]) {
                t.tagged = true;
                t.tagAt = vec(float(atof(f[1].c_str())), float(atof(f[2].c_str())), float(atof(f[3].c_str())));
                t.tagLeft = std::clamp(float(atof(f[4].c_str())), 0.f, kTagLife);
                if (t.owner != kPlayerId && t.tagLeft <= 0.f) t.tagLeft = 60.f;
            }
    }
}
int tagsIn(int district) {
    int n = 0;
    for (const Turf& t : g_turfs) n += t.district == district && t.tagged;
    return n;
}
void startTag(int turf) {
    Turf& t = g_turfs[size_t(turf)];
    if (g_spray.turf >= 0) return;
    if (!calm()) return notifyf("Not the moment for art.");
    if (isDead(me()) || PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE)) return notifyf("On foot, with a wall in front of you.");
    if (t.tagged) return notifyf("%s already wears your tag.", t.name.c_str());
    if (!pay(kSprayCan, "spray can")) return;
    const float h = heading(me());
    g_spray.turf = turf, g_spray.since = now(), g_spray.at = coords(me());
    g_spray.wall = vec(g_spray.at.x - std::sin(h) * 0.9f, g_spray.at.y + std::cos(h) * 0.9f, g_spray.at.z + 0.6f);
    TASK::TASK_START_SCENARIO_IN_PLACE_HASH(me(), 0x435A0DA1u, -1, TRUE, 0, -1.f, FALSE);  // wiping a window: close enough (Kerosene's list, MIT)
    closeMenu();
    logf("tag: started in %s", t.name.c_str());
}
constexpr uint64_t kSprayMs = 5000;
void dropTag(Turf& t) { t.tagged = false, t.tagLeft = 0.f; }
void tagTick(float dt) {  // four times a second
    bool changed = false;
    for (Turf& t : g_turfs) {
        if (!t.tagged) continue;
        if (t.owner == kPlayerId) {
            if (t.tagLeft > 0.f) t.tagLeft = 0.f, changed = true;
            continue;
        }
        if (t.tagLeft <= 0.f) t.tagLeft = kTagLife, changed = true;  // it was yours, and isn't any more
        t.tagLeft -= dt;
        if (t.tagLeft > 0.f) continue;
        dropTag(t), changed = true;
        notifyf("%s painted over your tag in %s.", ownerName(t.owner).c_str(), t.name.c_str());
    }
    static uint64_t nextSave = 0;
    if (changed || now() >= nextSave) nextSave = now() + 60000, saveTags();

    if (g_spray.turf < 0) return;
    Turf& t = g_turfs[size_t(g_spray.turf)];
    const bool stay = !isDead(me()) && calm() && dist2d(coords(me()), g_spray.at) < 1.5f;
    if (stay && now() - g_spray.since < kSprayMs) return;
    const Vector3 wall = g_spray.wall;
    const int turf = g_spray.turf;
    g_spray = Spraying{};
    if (!isDead(me())) TASK::CLEAR_PED_TASKS(me(), FALSE, FALSE);
    if (!stay) return notifyf("Half a tag is no tag.");
    t.tagged = true, t.tagAt = wall, t.tagLeft = t.owner == kPlayerId ? 0.f : kTagLife;
    const District* d = districtOf(t);
    if (t.owner == kPlayerId) {
        notifyf("%s on the wall. Now everybody in %s knows who to pay: it earns 5%% more.", gangTag().c_str(), t.name.c_str());
    } else {
        const int cred = addCred(kTagCred, "tag");
        notifyf("%s on their wall: +%d cred. Fewer of them will stand up for %s, until they paint over it.", gangTag().c_str(), cred, t.name.c_str());
        changeStanding(t.owner, -3, "your tag on their wall");
    }
    if (d && d->turfs >= 3 && tagsIn(t.district) == d->turfs && g_taggedDistricts.insert(d->name).second) {
        const int cred = addCred(6 * d->turfs, "district tagged");
        notifyf("Every turf in %s wears your name. They'll talk about this for years: +%d cred.", d->name.c_str(), cred);
    }
    saveTags();
    if (t.owner == kPlayerId || g_sentryTurf != turf) return;
    for (const Ped& s : g_sentries)  // did anybody see you?
        if (exists(s) && !isKilled(s) && dist2d(coords(s), wall) < 25.f && frand(0.f, 1.f) < 0.35f) {
            notifyf("Somebody saw you do it!");
            return startWar(turf, true);
        }
}
int withTag(const Turf& t, int force) { return t.tagged ? std::max(1, int(std::lround(float(force) * 0.85f))) : force; }

void drawTagsOnWalls() {  // big, in your colour, as far as you'd read it
    const Vector3 at = coords(me());
    for (const Turf& t : g_turfs) {
        if (!t.tagged) continue;
        const float d = dist2d(at, t.tagAt);
        if (d > 30.f) continue;
        alignas(16) float sx[4] = {}, sy[4] = {};
        if (!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(t.tagAt, reinterpret_cast<Any>(sx), reinterpret_cast<Any>(sy))) continue;
        if (sx[0] < 0.f || sx[0] > 1.f || sy[0] < 0.f || sy[0] > 1.f) continue;
        const float size = std::clamp(0.35f / std::max(d, 3.f), 0.014f, 0.09f);
        const std::string tag = gangTag();
        drawText(tag.c_str(), sx[0] + size * 0.05f, sy[0] + size * 0.07f, size, 0x0D0A1AC0, 1);
        drawText(tag.c_str(), sx[0], sy[0], size, gangColour(), 1);
    }
    if (g_spray.turf >= 0) {
        const float f = std::clamp(float(now() - g_spray.since) / float(kSprayMs), 0.f, 1.f);
        drawRect(0.42f, 0.80f, 0.16f, 0.030f, 0x0D0A1AE0);
        drawRect(0.42f, 0.827f, 0.16f * f, 0.003f, gangColour());
        drawText("Spraying, don't move", 0.5f, midText(0.80f, 0.027f, 0.016f), 0.016f, 0xF5EFFFFF, 1);
    }
}
