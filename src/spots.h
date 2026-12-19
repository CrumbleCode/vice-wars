// The real businesses and buildings of a turf (Turf::spots, from spots_default.h): what the game world has there, used in it.
// - The businesses that pay you have an icon on the map while you're near (only then: icons out of the minimap's reach make
//   a string of beads at its edge, see tooFarForMap).
// - Your guards and the turf's own men stand at their doors instead of somewhere on the street.
// - Every 5 minutes, when the money comes to you, a runner does the round of the businesses of a turf near you. Only to see.
// - A racket set up by the building that suits it (a lab by a warehouse, a laundromat by a dry cleaner) earns 10% more; while
//   you put one down, the building is marked.
// - [debug] shop_probe=1: what the game says about the shops that can be robbed near you, in the log, to see what is possible.
// Part of turfwar.cpp (included inside its namespace, after roots.h).

// ---- What suits what ---------------------------------------------------------------------------------------------------
constexpr float kRightGap = 40.f;    // a racket's piece this close to a building that suits it: the right building
constexpr float kShopsNear = 160.f;  // the icons of your businesses within this far of you

// The kinds of building that suit each racket (as its fits in tools/profile_turfs.py); "*": any business that pays.
const char* const kRacketSpots[racket::Count] = {
    "*",                        // street insurance
    "eatery,church",            // food cart
    "radio,electronics,home",   // pirate radio
    "bar,club,gamble,church",   // gambling den
    "dock,airstrip",            // smuggler's dock
    "farm,home,warehouse",      // grow house
    "farm,warehouse",           // drug lab
    "garage",                   // chop shop
    "guns,pawn,garage",         // gun workshop
    "clinic",                   // back-alley clinic
    "gym,warehouse",            // fight club
    "warehouse,electronics",    // money press
    "electronics,bank",         // crypto cabin
    "bar,club,hotel",           // the back room
    "laundry,carwash,bank",     // laundromat
};
// How a kind is said, in our own words.
const char* spotWords(const std::string& kind) {
    static const std::pair<const char*, const char*> kWords[] = {
        {"fence", "the fence's place"}, {"pawn", "pawn shop"},      {"jewels", "jeweller"},    {"loans", "loan shop"},     {"bank", "bank"},
        {"carwash", "car wash"},        {"laundry", "dry cleaner"}, {"salon", "salon"},        {"eatery", "place to eat"}, {"hotel", "hotel"},
        {"bar", "bar"},                 {"club", "club"},           {"liquor", "liquor store"}, {"store", "corner store"},  {"gas", "gas station"},
        {"shop", "shop"},               {"electronics", "electronics shop"}, {"gym", "gym"},   {"clinic", "clinic"},       {"garage", "garage"},
        {"guns", "gun shop"},           {"dock", "marina"},         {"airstrip", "airstrip"},  {"warehouse", "warehouse"}, {"farm", "trailer park"},
        {"gamble", "betting place"},    {"church", "church"},       {"radio", "old mast"},     {"home", "homes"}};
    for (const auto& w : kWords)
        if (kind == w.first) return w.second;
    return "building";
}
// What it is, said first: its first kind, but a business before "farm" (gtadb's names: a salon by an RV park was a trailer park).
std::string mainKind(const Spot& s) {
    const std::string first = s.kinds.substr(0, s.kinds.find(','));
    if (first != "farm" || first.size() == s.kinds.size()) return first;
    const std::string rest = s.kinds.substr(first.size() + 1);
    return rest.substr(0, rest.find(','));
}
bool hasKind(const std::string& kinds, const std::string& k) { return ("," + kinds + ",").find("," + k + ",") != std::string::npos; }

// The kind of SPOT that makes it suit RACKET; empty: it doesn't.
std::string suitsAs(const Spot& s, int racket) {
    if (racket < 0 || racket >= racket::Count) return "";
    const std::string want = kRacketSpots[racket];
    if (want == "*") return s.paying ? mainKind(s) : "";
    size_t from = 0;
    while (from <= want.size()) {
        const size_t to = std::min(want.find(',', from), want.size());
        const std::string k = want.substr(from, to - from);
        if (hasKind(s.kinds, k)) return k;
        from = to + 1;
    }
    return "";
}
// The building on T nearest FROM that suits RACKET; null: none there.
const Spot* suitedSpot(const Turf& t, int racket, const Vector3& from) {
    const Spot* best = nullptr;
    for (const Spot& s : t.spots)
        if (!suitsAs(s, racket).empty() && (!best || dist2d(s.pos, from) < dist2d(best->pos, from))) best = &s;
    return best;
}
bool hasSuitedSpot(const Turf& t, int racket) { return suitedSpot(t, racket, t.center) != nullptr; }
int racketOfPiece(int kind) {  // the racket a piece belongs to; -1: none
    if (isUnit(kind)) return kUnits[kind - kUnitPiece].racket;
    if (kind >= kRacketPiece && kind < kRacketPiece + racket::Count) return kind - kRacketPiece;
    return -1;
}
bool nearSuited(const Turf& t, int racket, const Vector3& at) {
    const Spot* s = suitedSpot(t, racket, at);
    return s && dist2d(s->pos, at) <= kRightGap;
}
// A racket of T stands in the right building: one of its pieces is by a building that suits it.
bool rightBuilding(const Turf& t, int kind) {
    if (kind < 0 || t.spots.empty()) return false;
    for (const Spot& s : t.spots)  // somebody at a building that suits it works for it (shopkeep.h)
        if (s.hired && !suitsAs(s, kind).empty()) return true;
    for (const Piece& p : t.pieces)
        if (!p.fresh && racketOfPiece(p.kind) == kind && nearSuited(t, kind, p.pos)) return true;
    return false;
}

// ---- Your people at the doors ------------------------------------------------------------------------------------------
// A place for a guard by one of T's businesses (those that pay first), at street level: POS to stand, HANG the door they stay
// near. False: T has none, or none of them is at street level near REFZ (then the old way).
bool doorSpot(const Turf& t, float refZ, Vector3* pos, Vector3* hang) {
    std::vector<const Spot*> doors;
    for (const Spot& s : t.spots)
        if (s.paying) doors.push_back(&s);
    if (doors.empty())
        for (const Spot& s : t.spots) doors.push_back(&s);
    for (int tries = 0; tries < 4 && !doors.empty(); ++tries) {
        const Spot& s = *doors[size_t(irand(int(doors.size())))];
        const float a = frand(0.f, 6.2831853f), d = frand(2.f, 5.f);
        Vector3 p = vec(s.pos.x - std::sin(a) * d, s.pos.y + std::cos(a) * d, refZ);
        if (!streetLevel(&p, refZ)) continue;
        *pos = p, *hang = vec(s.pos.x, s.pos.y, p.z);
        return true;
    }
    return false;
}

// ---- The icons of the businesses that pay you ------------------------------------------------------------------------
std::map<std::pair<size_t, size_t>, int> g_shopIcons;  // (turf, spot): blip
void shopIconsTick(const Vector3& at) {
    std::set<std::pair<size_t, size_t>> want;
    for (size_t ti = 0; ti < g_turfs.size(); ++ti) {
        const Turf& t = g_turfs[ti];
        if (t.spots.empty() || dist2d(at, t.center) > t.radius + kShopsNear) continue;
        for (size_t si = 0; si < t.spots.size(); ++si) {
            const Spot& s = t.spots[si];
            const bool ours = mine(t) ? s.paying || mainKind(s) == "fence" : s.won;  // won: with you on a rival's turf
            if (ours && dist2d(at, s.pos) < kShopsNear) want.insert({ti, si});
        }
    }
    for (auto it = g_shopIcons.begin(); it != g_shopIcons.end();)
        if (!want.count(it->first)) removeBlip(it->second), it = g_shopIcons.erase(it);
        else ++it;
    static uint64_t full = 0;
    int added = 0;
    for (const auto& k : want) {
        if (g_shopIcons.count(k) || added >= 4 || now() < full) continue;  // a few a second
        const Spot& s = g_turfs[k.first].spots[k.second];
        const bool fence = mainKind(s) == "fence";
        const int b = addDotBlip(vec(s.pos.x, s.pos.y, at.z), fence ? "blip_style_objective_minor" : g_cfg.playerStyle, fence ? 0.75f : 0.5f);
        if (!b) {
            full = now() + 30000;  // the map is full: later
            break;
        }
        g_shopIcons[k] = b, ++added;
        static bool told = false;
        if (!told) told = true, logf("business icons: %s, first at %.0f, %.0f", g_cfg.playerStyle.c_str(), s.pos.x, s.pos.y);
    }
}

// ---- The runner's round ------------------------------------------------------------------------------------------------
struct Runner {
    Ped ped;
    size_t turf = 0;
    std::vector<Vector3> stops;
    size_t leg = 0;
    uint64_t legEnds = 0, ends = 0;
    bool making = false;
} g_runner;
void endRunner() {
    if (exists(g_runner.ped)) deleteEntity(g_runner.ped);
    g_runner = Runner{};
}
void runnerTick(const Vector3& at) {
    if (g_runner.making) return;
    if (g_runner.ped.valid()) {
        const bool gone = !exists(g_runner.ped) || isKilled(g_runner.ped);
        const bool away = dist2d(at, coords(g_runner.ped)) > 150.f;
        if (gone || away || now() > g_runner.ends || !mine(g_turfs[g_runner.turf])) return endRunner();
        if (now() < g_runner.legEnds) return;
        if (++g_runner.leg < g_runner.stops.size()) {
            TASK::TASK_WANDER_IN_AREA(g_runner.ped, g_runner.stops[g_runner.leg], 2.5f, 2.f, 10.f, FALSE);
            g_runner.legEnds = now() + 18000;
        } else if (g_runner.leg == g_runner.stops.size()) {
            TASK::TASK_WANDER_STANDARD(g_runner.ped, 10.f, 10);  // done: off down the street
            g_runner.legEnds = now() + 15000;
        } else if (!CAM::IS_SPHERE_VISIBLE(coords(g_runner.ped), 1.5f)) {
            endRunner();
        }
        return;
    }
    if (!g_runnerDue) return;
    static uint64_t dueSince = 0;
    if (!dueSince) dueSince = now();
    if (now() - dueSince > 60000) {  // nobody near a turf of yours: next round
        g_runnerDue = false, dueSince = 0;
        return;
    }
    for (size_t ti = 0; ti < g_turfs.size(); ++ti) {
        const Turf& t = g_turfs[ti];
        if (!mine(t) || t.safe || rootStep(t) < 1 || underAttack(int(ti)) || dist2d(at, t.center) > t.radius + 60.f) continue;
        std::vector<Vector3> doors;
        for (const Spot& s : t.spots)
            if (s.paying) doors.push_back(s.pos);
        if (doors.size() < 2) continue;
        std::shuffle(doors.begin(), doors.end(), g_rng);
        doors.resize(std::min<size_t>(doors.size(), 3));
        g_runnerDue = false, dueSince = 0;
        g_runner = Runner{};
        g_runner.making = true, g_runner.turf = ti, g_runner.stops = doors;
        post([ti, doors] {
            const Vector3 me0 = coords(me());
            Vector3 start{};
            bool found = false;
            for (int tries = 0; tries < 8 && !found; ++tries) {  // round the corner from a door, out of sight
                const Vector3& d = doors[0];
                const float a = frand(0.f, 6.2831853f), r = frand(12.f, 25.f);
                Vector3 p = vec(d.x - std::sin(a) * r, d.y + std::cos(a) * r, me0.z);
                if (!streetLevel(&p, me0.z) || CAM::IS_SPHERE_VISIBLE(vec(p.x, p.y, p.z + 1.f), 1.f)) continue;
                start = p, found = true;
            }
            Ped p;
            if (!found || !makePed(lookModel(g_look), start, frand(0.f, 6.2831853f), &p)) {
                g_runner = Runner{};
                return;
            }
            if (!g_runner.making || !mine(g_turfs[ti])) {  // the world changed meanwhile, or the turf is gone
                deleteEntity(p);
                g_runner = Runner{};
                return;
            }
            makeOurs(p, false);
            g_runner.ped = p, g_runner.making = false, g_runner.leg = 0, g_runner.turf = ti, g_runner.stops = doors;
            for (Vector3& s : g_runner.stops) s.z = start.z;
            TASK::TASK_WANDER_IN_AREA(p, g_runner.stops[0], 2.5f, 2.f, 10.f, FALSE);
            g_runner.legEnds = now() + 18000, g_runner.ends = now() + 120000;
            logf("runner does the round of %s: %zu doors", g_turfs[ti].name.c_str(), g_runner.stops.size());
        });
        return;
    }
}

// ---- Which shops of the game can be robbed: only looking, for now ------------------------------------------------------
// Names and arguments from rage.tools' list of the game's natives (ragetools/vi-natives on GitHub, "medium" certainty): a
// count, and the nearest site as a hash. Nothing is changed. The log shows whether the answers make sense where shops are.
constexpr uint64_t kRobberySiteCount = 0x5E5F5D677AF55278ull;    // SCRIPT::_GET_LOADED_ROBBERY_SITE_COUNT()
constexpr uint64_t kNearestRobberySite = 0x9CC1940246AC4957ull;  // SCRIPT::_GET_NEAREST_ROBBERY_SITE(Vector3, float, BOOL, BOOL)
constexpr uint64_t kNamedSiteInfo = 0x31A680B23ADA811Aull;       // SCRIPT::_GET_NAMED_ROBBERY_SITE_INFO(Hash, Any*) -> BOOL
constexpr uint64_t kOpenSiteFlag = 0x46C772BF4E1AA13Full;        // SCRIPT::_GET_OPEN_ROBBERY_SITE_FLAG(Hash, int) -> BOOL
constexpr uint64_t kMemberOfSite = 0x7DE5578A4424564Eull;        // SCRIPT::_IS_MEMBER_OF_ROBBERY_SITE(Ped, Hash, BOOL) -> BOOL
namespace shop { Ped facingAny(); }
int64_t wallet() {  // the cash you carry, as ViceHook reads it (0.14), -1: can't tell
    using Get = int64_t (*)(int);
    static Get get = [] {
        const HMODULE vh = GetModuleHandleW(L"ViceHook.dll");
        return vh ? reinterpret_cast<Get>(reinterpret_cast<void*>(GetProcAddress(vh, "moneyGet"))) : nullptr;
    }();
    return get ? get(0) : -1;
}
void shopProbe(const Vector3& at) {
    static uint64_t next = 0;
    static std::string last;
    if (!g_cfg.shopProbe || now() < next) return;
    next = now() + 1000;
    const int count = vh::invoke<int>(kRobberySiteCount);
    const uint32_t site = vh::invoke<uint32_t>(kNearestRobberySite, at, 60.f, FALSE, FALSE);
    std::string info = "-", flags = "-", member = "-";
    if (site) {
        alignas(16) static uint8_t buf[4096];
        std::memset(buf, 0, sizeof(buf));
        if (vh::invoke<BOOL>(kNamedSiteInfo, site, reinterpret_cast<uint64_t>(buf))) {
            info.clear();
            int end = 0;
            for (int i = 0; i < 256; ++i) if (buf[i]) end = i;
            for (int i = 0; i <= end && i < 256; i += 4) {
                char w[16];
                std::snprintf(w, sizeof(w), "%08X ", *reinterpret_cast<uint32_t*>(buf + i));
                info += w;
            }
            float f[3];
            std::memcpy(f, buf, sizeof(f));
            char c[64];
            std::snprintf(c, sizeof(c), "| as floats %.1f %.1f %.1f", f[0], f[1], f[2]);
            info += c;
        } else info = "no info";
        flags.clear();
        for (int i = 0; i < 32; ++i) flags += vh::invoke<BOOL>(kOpenSiteFlag, site, i) ? '1' : '0';
        const Ped f = shop::facingAny();
        if (f.valid()) member = vh::invoke<BOOL>(kMemberOfSite, f, site, FALSE) ? "yes" : "no";
        int n = 0;
        for (const Ped& p : passersBy(60.f, true))
            if (vh::invoke<BOOL>(kMemberOfSite, p, site, FALSE)) {
                const Vector3 q = coords(p);
                char w[64];
                std::snprintf(w, sizeof(w), "%s(%.0f, %.0f%s)", n++ ? ", " : "; staff at ", q.x, q.y, ENTITY::IS_ENTITY_A_MISSION_ENTITY(p) ? " mission" : "");
                member += w;
            }
    }
    const int wanted = PLAYER::GET_PLAYER_WANTED_LEVEL(me());
    char line[256];
    std::snprintf(line, sizeof(line), "%d sites, nearest %08X, open flags %s, faced is staff: %s, wallet $%lld, wanted %d", count, site, flags.c_str(),
                  member.c_str(), static_cast<long long>(wallet()), wanted);
    const std::string now_ = std::string(line) + " " + info;
    if (now_ == last) return;
    last = now_;
    const int turf = turfAt(at);
    logf("shop probe at %.0f, %.0f (%s): %s", at.x, at.y, turf >= 0 ? g_turfs[size_t(turf)].name.c_str() : "no turf", line);
    if (site) logf("  site info: %s", info.c_str());
}

// ---- Putting a racket down: where it suits -----------------------------------------------------------------------------
int g_suitedBlip = 0;
bool g_hasSuited = false;
Spot g_suited;  // a copy: the turfs may be loaded again
int ghostRacket() { return g_ghost.kind >= 0 ? racketOfPiece(g_ghost.kind) : -1; }
// What the plate over the ghost adds.
std::string ghostNote() {
    const int here = turfAt(coords(me())), r = ghostRacket();
    if (here < 0 || r < 0) return "";
    const Turf& t = g_turfs[size_t(here)];
    if (!hasSuitedSpot(t, r)) return "";
    const Spot* s = suitedSpot(t, r, g_ghost.pos);
    return dist2d(s->pos, g_ghost.pos) <= kRightGap ? std::string(" - right by the ") + spotWords(suitsAs(*s, r)) + ": +10%" : "";
}
void suitedTick(const Vector3& at) {
    const int here = turfAt(at), r = g_menuOpen ? ghostRacket() : -1;
    const Spot* s = here >= 0 && r >= 0 && mine(g_turfs[size_t(here)]) ? suitedSpot(g_turfs[size_t(here)], r, at) : nullptr;
    if (!s && !g_hasSuited) return;
    if (s && g_hasSuited && s->pos.x == g_suited.pos.x && s->pos.y == g_suited.pos.y && s->kinds == g_suited.kinds) return;
    removeBlip(g_suitedBlip);
    g_hasSuited = s != nullptr;
    if (s) g_suited = *s, g_suitedBlip = addDotBlip(vec(s->pos.x, s->pos.y, at.z), "blip_style_objective_minor", 0.9f);
}
// Over the building, while you put the racket down.
void drawSuitedSpot() {
    if (!g_hasSuited || !g_menuOpen) return;
    const Vector3 at = coords(me());
    if (dist2d(at, g_suited.pos) > 120.f) return;
    const int r = ghostRacket();
    if (r < 0 || suitsAs(g_suited, r).empty()) return;
    float z = at.z;
    if (!groundZ(g_suited.pos.x, g_suited.pos.y, at.z + 20.f, &z) || std::fabs(z - at.z) > 15.f) z = at.z;
    drawPlate(vec(g_suited.pos.x, g_suited.pos.y, z + 2.5f), std::string("The ") + spotWords(suitsAs(g_suited, r)) + ": " + kRackets[r].name + " here earns 10% more", 0xFFC94AFF);
}

// ---- Once a quarter of a second, and when the world changes -------------------------------------------------------------
void spotsTick() {
    if (isDead(me())) return;
    const Vector3 at = coords(me());
    suitedTick(at);
    static uint64_t next = 0;
    if (now() < next) return;
    next = now() + 1000;
    shopIconsTick(at);
    runnerTick(at);
    shopProbe(at);
}
void forgetSpots() {  // another world: handles and blips mean nothing here
    g_shopIcons.clear();
    g_runner = Runner{};
    g_suitedBlip = 0, g_hasSuited = false;
}
