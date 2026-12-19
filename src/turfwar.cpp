// Vice Wars: a gang turf war mod for GTA VI story mode, on ViceHook. Files keep the TurfWar name.
//
// Milestone 1: gangs and turfs.
//   - Gangs (TurfWar\gangs.txt) and turfs (TurfWar\turfs.txt), written from defaults on first start and then the
//     player's to edit. Who owns each turf is kept in TurfWar\save.ini.
//   - Every turf is a circle on the map in its owner's colour (a blip style), with a dot at its centre.
//   - Takeover: inside a rival turf, start a war from the menu. Defenders spawn in waves and fight you; clear them
//     all and the turf is yours. Dying or staying out of the turf too long loses the war.
//   - One key (Delete unless changed in the menu or TurfWar.ini) opens the menu: Up/Down, Enter, Backspace.
//
// Since 0.6.0 parts of it are in headers of their own, all included in this one file's namespace: data.h (the tables),
// turfs_default.h (the map, written by tools/make_turfs.py), district.h, build.h, backup.h and pages.h.
//
// Natives and how they are called follow Leonida Undead (ssyst3mfr/leonida-undead, MIT) and Kerosene (ACDevkit,
// MIT), both tested on 1.0.2.1. Spawning and weapons use ViceHook's own spawnPed and giveWeapon.
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <set>
#include <mutex>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "natives.h"  // ViceHook SDK: main.h, types.h, nativecaller.h
#include "vise/game_ui.hpp"  // VISE (MIT, letilav0): its game UI table, for the map (overlay.h)

namespace {

constexpr const char* kVersion = "1.0.1";

// ---- Natives (64-bit ids, game 1.0.2.1) -------------------------------------------------------------------------
namespace id {
constexpr uint64_t PLAYER_PED_ID = 0x6471F11FF69D8A77ull;
constexpr uint64_t GET_ENTITY_COORDS = 0x6C660BB25792A0F9ull;
constexpr uint64_t GET_ENTITY_HEADING = 0x91D0AAF83DCF226Aull;
constexpr uint64_t DOES_ENTITY_EXIST = 0xD1F0E9882BD42914ull;
constexpr uint64_t IS_ENTITY_DEAD = 0x18AFB44582A4E077ull;
constexpr uint64_t IS_ENTITY_A_PED = 0xD225B15A307E896Eull;
constexpr uint64_t IS_ENTITY_A_VEHICLE = 0xA03313B33C26950Bull;
constexpr uint64_t SET_ENTITY_VISIBLE = 0x37B27ED0E86B4B03ull;
constexpr uint64_t SET_ENTITY_AS_MISSION_ENTITY = 0xF7D1A79123E63D77ull;
constexpr uint64_t DELETE_PED = 0x066C9A3A33F10EBFull;
constexpr uint64_t DELETE_VEHICLE = 0x73B58F071DF56F62ull;
constexpr uint64_t DELETE_ENTITY = 0x42E65B68B32C7387ull;
constexpr uint64_t REQUEST_MODEL = 0x9DB903CF05D701C5ull;
constexpr uint64_t HAS_MODEL_LOADED = 0x622A2E49ED7C4747ull;
constexpr uint64_t SET_MODEL_AS_NO_LONGER_NEEDED = 0xD742B065B5269106ull;
constexpr uint64_t GET_GROUND_Z_AND_NORMAL = 0x9CE61954D5D63565ull;
constexpr uint64_t TASK_COMBAT_PED = 0xF8453B7B0E991B7Bull;
constexpr uint64_t IS_PED_IN_COMBAT = 0x9959D871B7A60E03ull;
constexpr uint64_t SET_BLOCKING_OF_NON_TEMPORARY_EVENTS = 0x9268240B607556B2ull;
constexpr uint64_t SET_PED_KEEP_TASK = 0xF043FD1068E2C789ull;
constexpr uint64_t SET_PED_COMBAT_ATTRIBUTES = 0xF86A1FE660886B8Cull;
constexpr uint64_t SET_PED_FLEE_ATTRIBUTES = 0x837128368F5D2EECull;
constexpr uint64_t SET_CURRENT_PED_WEAPON = 0xAB6883F352096D4Dull;
constexpr uint64_t GET_CURRENT_PED_WEAPON = 0x465FE2ABC5781BB4ull;
constexpr uint64_t GET_MAX_AMMO = 0x85DF36CC23E9EDD3ull;
constexpr uint64_t GET_MAX_WANTED_LEVEL = 0x1D4867B52FB3052Eull;
constexpr uint64_t SET_MAX_WANTED_LEVEL = 0x11DC91E6D75B42D3ull;
constexpr uint64_t BLIP_ADD_FOR_RADIUS = 0x15C345EFBC2ED6F4ull;  // (style, v3, radius, bool) -> blip
constexpr uint64_t BLIP_ADD_FOR_COORDS = 0x09692FFDAAB262ACull;  // (style, v3) -> blip
constexpr uint64_t BLIP_SET_ATTACHED = 0x62918CED7CBC0752ull;    // (blip, entity, 0x48C76438, 0, true) -> blip
constexpr uint64_t SET_BLIP_SPRITE = 0xF812ADA38B08B2CDull;
constexpr uint64_t SET_BLIP_SCALE = 0x84D05DA82C78BBE9ull;
constexpr uint64_t BLIP_SET_TEXT = 0xDDBB343E2839E45Eull;        // (blip, text label): the name on the big map
constexpr uint64_t DOES_BLIP_EXIST = 0xBF7F4C4E327D05E8ull;
constexpr uint64_t REMOVE_BLIP = 0xB8555AB50D3C3625ull;          // (pointer to the blip cell)
}  // namespace id


// ---- Files, log, time ---------------------------------------------------------------------------------------------
std::wstring g_dir;      // the folder of the .asi (the mods folder)
std::wstring g_dataDir;  // g_dir\TurfWar
FILE* g_log = nullptr;
std::mt19937 g_rng{std::random_device{}()};

uint64_t now() { return GetTickCount64(); }
float frand(float a, float b) { return std::uniform_real_distribution<float>(a, b)(g_rng); }
int irand(int n) { return n <= 1 ? 0 : std::uniform_int_distribution<int>(0, n - 1)(g_rng); }

void logf(const char* fmt, ...) {
    char line[768];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    if (!g_log) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fprintf(g_log, "%02d:%02d:%02d.%03d %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, line);
    fflush(g_log);
}

// Our own messages, drawn by drawToasts() on the right of the screen: ViceHook's notification boxes have a fixed
// size and long lines run out of them. Any fiber may add one.
struct Toast {
    std::string text;
    uint64_t ms = 0, until = 0;  // how long; until when, once it is on the screen
};
std::mutex g_toastLock;
std::deque<Toast> g_toasts;

void notifyf(const char* fmt, ...) {
    char line[384];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    {
        std::lock_guard<std::mutex> lock(g_toastLock);
        if (g_toasts.empty() || g_toasts.back().text != line) g_toasts.push_back({line, 4000 + 40 * strlen(line)});  // longer lines stay longer
        while (g_toasts.size() > 12) g_toasts.pop_front();
    }
    logf("notify: %s", line);
}

std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), w.data(), n);
    return w;
}

std::string trim(const std::string& s) {
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    const size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    size_t start = 0;
    for (;;) {
        const size_t at = s.find(sep, start);
        out.push_back(trim(s.substr(start, at == std::string::npos ? std::string::npos : at - start)));
        if (at == std::string::npos) break;
        start = at + 1;
    }
    return out;
}

bool fileExists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

// Reads a text file's lines, without comments (#) and blank lines.
std::vector<std::string> readLines(const std::wstring& path) {
    std::vector<std::string> out;
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return out;
    char buf[1024];
    while (fgets(buf, sizeof(buf), f)) {
        std::string l = trim(buf);
        if (l.size() >= 3 && uint8_t(l[0]) == 0xEF && uint8_t(l[1]) == 0xBB && uint8_t(l[2]) == 0xBF) l = trim(l.substr(3));
        if (!l.empty() && l[0] != '#') out.push_back(l);
    }
    fclose(f);
    return out;
}

void writeIfMissing(const std::wstring& path, const char* text) {
    if (fileExists(path)) return;
    if (FILE* f = _wfopen(path.c_str(), L"wb")) {
        fputs(text, f);
        fclose(f);
        logf("created %ls from defaults", path.c_str());
    }
}

// ---- Hashes -------------------------------------------------------------------------------------------------------
uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) {
        char c = *s;
        if (c >= 'A' && c <= 'Z') c = char(c + 32);
        h += uint8_t(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

// A model key: the low 64 bits of MurmurHash3 x64_128 (seed 0) of the lowercase name (ViceHook, tools/spawnlist.py).
uint64_t rotl64(uint64_t x, int r) { return (x << r) | (x >> (64 - r)); }
uint64_t fmix64(uint64_t k) {
    k ^= k >> 33;
    k *= 0xFF51AFD7ED558CCDull;
    k ^= k >> 33;
    k *= 0xC4CEB9FE1A85EC53ull;
    return k ^ (k >> 33);
}
uint64_t modelKey(const std::string& name) {
    std::string s = name;
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = char(c + 32);
    const uint8_t* d = reinterpret_cast<const uint8_t*>(s.data());
    const size_t len = s.size();
    const uint64_t c1 = 0x87C37B91114253D5ull, c2 = 0x4CF5AD432745937Full;
    uint64_t h1 = 0, h2 = 0;
    const size_t blocks = len / 16;
    for (size_t i = 0; i < blocks; ++i) {
        uint64_t k1, k2;
        memcpy(&k1, d + i * 16, 8);
        memcpy(&k2, d + i * 16 + 8, 8);
        k1 *= c1, k1 = rotl64(k1, 31), k1 *= c2, h1 ^= k1;
        h1 = rotl64(h1, 27), h1 += h2, h1 = h1 * 5 + 0x52DCE729;
        k2 *= c2, k2 = rotl64(k2, 33), k2 *= c1, h2 ^= k2;
        h2 = rotl64(h2, 31), h2 += h1, h2 = h2 * 5 + 0x38495AB5;
    }
    const uint8_t* tail = d + blocks * 16;
    uint64_t k1 = 0, k2 = 0;
    const size_t rest = len & 15;
    for (size_t i = rest; i > 8; --i) k2 ^= uint64_t(tail[i - 1]) << ((i - 9) * 8);
    if (rest > 8) k2 *= c2, k2 = rotl64(k2, 33), k2 *= c1, h2 ^= k2;
    for (size_t i = std::min<size_t>(rest, 8); i > 0; --i) k1 ^= uint64_t(tail[i - 1]) << ((i - 1) * 8);
    if (rest > 0) k1 *= c1, k1 = rotl64(k1, 31), k1 *= c2, h1 ^= k1;
    h1 ^= len, h2 ^= len;
    h1 += h2, h2 += h1;
    h1 = fmix64(h1), h2 = fmix64(h2);
    h1 += h2;
    return h1;
}

bool selfTest() {
    struct { const char* name; uint64_t key; } known[] = {
        {"player_story000_00", 0x6B13B6B43F959856ull},
        {"g_m_m_cashcity_00", 0x724ABB11BF7F968Full},
        {"g_m_m_italian_mafia_00", 0x60EF4825CE79BDFEull},
        {"g_m_m_m7mara_00", 0x738D7DEA1347CCC9ull},
    };
    bool ok = true;
    for (const auto& k : known) {
        const uint64_t got = modelKey(k.name);
        if (got != k.key) ok = false, logf("SELF-TEST FAILED: %s -> %016llX, want %016llX", k.name, got, k.key);
    }
    if (ok) logf("self-test: model keys ok");
    return ok;
}

// ---- Game helpers (script fibers only) ----------------------------------------------------------------------------
Ped me() { return vh::invoke<Entity>(id::PLAYER_PED_ID); }
bool exists(const Entity& e) { return e.valid() && vh::invoke<bool>(id::DOES_ENTITY_EXIST, e); }
bool isDead(const Entity& e) { return vh::invoke<bool>(id::IS_ENTITY_DEAD, e); }
// Killed peds in this build are often left at 6-10 health and not flagged dead (Kerosene's isKilled, MIT): at or
// below 20 health counts as killed, for peds with plenty to lose.
bool isKilled(const Ped& p) {
    if (!exists(p) || isDead(p)) return true;
    return ENTITY::GET_ENTITY_HEALTH(p) <= 20 && ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE) > 60;
}
Vector3 coords(const Entity& e) { return vh::invoke<Vector3>(id::GET_ENTITY_COORDS, e, FALSE); }
float heading(const Entity& e) { return vh::invoke<float>(id::GET_ENTITY_HEADING, e); }
float dist2d(const Vector3& a, const Vector3& b) { return std::hypot(a.x - b.x, a.y - b.y); }
Vector3 vec(float x, float y, float z) {
    Vector3 v;
    v.x = x, v.y = y, v.z = z;
    return v;
}
// Headings are radians: 0 faces north (+Y), +pi/2 west (-X).
float headingTo(const Vector3& from, const Vector3& to) { return std::atan2(-(to.x - from.x), to.y - from.y); }

bool groundZ(float x, float y, float fromZ, float* z) {
    alignas(16) float found[4] = {};
    alignas(16) float normal[4] = {};
    if (!vh::invoke<bool>(id::GET_GROUND_Z_AND_NORMAL, vec(x, y, fromZ), reinterpret_cast<uint64_t>(found),
                          reinterpret_cast<uint64_t>(normal)))
        return false;
    *z = found[0];
    return std::isfinite(*z);
}

// The DELETE_* natives take the address of a reference they clear (Kerosene, as in Leonida Undead).
bool deleteEntity(const Entity& e) {
    if (!exists(e)) return true;
    if (e == me()) return false;
    vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, e, TRUE, TRUE);
    alignas(16) Entity ref = e;
    if (vh::invoke<bool>(id::IS_ENTITY_A_PED, ref)) vh::invoke<void>(id::DELETE_PED, reinterpret_cast<uint64_t>(&ref));
    else if (vh::invoke<bool>(id::IS_ENTITY_A_VEHICLE, ref)) vh::invoke<void>(id::DELETE_VEHICLE, reinterpret_cast<uint64_t>(&ref));
    else vh::invoke<void>(id::DELETE_ENTITY, reinterpret_cast<uint64_t>(&ref));
    if (exists(e)) {
        ref = e;
        vh::invoke<void>(id::DELETE_ENTITY, reinterpret_cast<uint64_t>(&ref));
    }
    return !exists(e);
}

extern bool g_hold;  // the game is loading: hands off (see worldBusy)
void jobWait(DWORD ms) {  // in a job: at least this long, and until the world is ours again
    do WAIT(ms);
    while (g_hold);
}
bool loadModel(uint64_t key, int timeoutMs) {  // waits: worker fiber only
    vh::invoke<void>(id::REQUEST_MODEL, key, FALSE);
    for (int waited = 0; waited < timeoutMs; waited += 50) {
        if (vh::invoke<bool>(id::HAS_MODEL_LOADED, key)) return true;
        jobWait(50);
        vh::invoke<void>(id::REQUEST_MODEL, key, FALSE);
    }
    return vh::invoke<bool>(id::HAS_MODEL_LOADED, key);
}

// Spawns a ped of a model and waits for it: worker fiber only.
bool makePed(const std::string& model, Vector3 pos, float h, Ped* out) {
    const uint64_t key = modelKey(model);
    if (!loadModel(key, 3000)) logf("model %s not loaded in time, trying anyway", model.c_str());
    const bool ok = spawnPed(key, pos, h, out) && out->valid();
    vh::invoke<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, key);
    if (!ok) {
        logf("spawn of %s refused (see ViceHook.log)", model.c_str());
        return false;
    }
    vh::invoke<void>(id::SET_ENTITY_VISIBLE, *out, TRUE);  // async creation leaves peds hidden (Leonida Undead)
    vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, *out, TRUE, TRUE);
    return true;
}

// ---- Blips --------------------------------------------------------------------------------------------------------
// Blips live as long as the game runs, also across a plugin reload (Insert), when this plugin can't remove them. So
// every blip id goes into TurfWar\blips.tmp with the game's process id, and the next load in the same game removes
// the old ones first. A new game run has new blips: the file is then ignored.
std::vector<int> g_liveBlips;
bool g_blipsDirty = false;

void removeBlip(int& blip) {
    if (!blip) return;
    alignas(16) uint64_t cell[2] = {uint64_t(uint32_t(blip)), 0};
    vh::invoke<void>(id::REMOVE_BLIP, reinterpret_cast<uint64_t>(cell));
    g_liveBlips.erase(std::remove(g_liveBlips.begin(), g_liveBlips.end(), blip), g_liveBlips.end());
    g_blipsDirty = true;
    blip = 0;
}

int track(int blip) {
    if (blip) g_liveBlips.push_back(blip), g_blipsDirty = true;
    return blip;
}

void saveBlipList() {
    if (!g_blipsDirty) return;
    g_blipsDirty = false;
    if (FILE* f = _wfopen((g_dataDir + L"\\blips.tmp").c_str(), L"w")) {
        fprintf(f, "%lu", GetCurrentProcessId());
        for (int b : g_liveBlips) fprintf(f, " %d", b);
        fclose(f);
    }
}

void removeStaleBlips() {
    FILE* f = _wfopen((g_dataDir + L"\\blips.tmp").c_str(), L"r");
    if (!f) return;
    unsigned long pid = 0;
    int removed = 0;
    if (fscanf(f, "%lu", &pid) == 1 && pid == GetCurrentProcessId()) {
        int b = 0;
        while (fscanf(f, "%d", &b) == 1)
            if (b && vh::invoke<bool>(id::DOES_BLIP_EXIST, b)) {
                alignas(16) uint64_t cell[2] = {uint64_t(uint32_t(b)), 0};
                vh::invoke<void>(id::REMOVE_BLIP, reinterpret_cast<uint64_t>(cell));
                ++removed;
            }
    }
    fclose(f);
    if (removed) logf("removed %d blips left by the previous load", removed);
}

bool blipOk(int b) { return b != 0 && b != -1 && vh::invoke<bool>(id::DOES_BLIP_EXIST, b); }

// The game's round area. A style that draws no circle falls back to blip_style_area (seen working in game);
// each style's result is logged once, so the log tells which styles colour an area.
int addAreaBlip(const Vector3& pos, float radius, const std::string& style) {
    static std::vector<std::pair<std::string, bool>> tried;
    auto known = [&](const std::string& s) -> int {
        for (auto& t : tried)
            if (t.first == s) return t.second ? 1 : 0;
        return -1;
    };
    for (const std::string& s : {style, std::string("blip_style_area")}) {
        if (known(s) == 0) continue;
        const int b = vh::invoke<int>(id::BLIP_ADD_FOR_RADIUS, joaat(s.c_str()), pos, radius, FALSE);
        const bool ok = blipOk(b);
        if (!ok && known(s) == 1) return 0;  // it draws circles, so the map is full: not now
        if (known(s) < 0) tried.push_back({s, ok}), logf("area blip with %s: %s", s.c_str(), ok ? "ok" : "refused");
        if (!ok) continue;
        return track(b);
    }
    return 0;
}

int addDotBlip(const Vector3& pos, const std::string& style, float scale, const char* sprite = nullptr) {
    const int b = vh::invoke<int>(id::BLIP_ADD_FOR_COORDS, joaat(style.c_str()), pos);
    if (!blipOk(b)) {
        logf("dot blip with %s refused (%d)", style.c_str(), b);
        return 0;
    }
    if (sprite) vh::invoke<void>(id::SET_BLIP_SPRITE, b, joaat(sprite), FALSE);
    vh::invoke<uint64_t>(id::SET_BLIP_SCALE, b, scale);
    return track(b);
}

// `sprite` null: the style's own icon.
int addPedBlip(const Ped& p, const char* style = "blip_style_heat_vehicle", const char* sprite = "blip_npc", float scale = 0.8f) {  // default: dark red, hostile
    int b = vh::invoke<int>(id::BLIP_ADD_FOR_COORDS, joaat(style), coords(p));
    if (!blipOk(b)) return 0;
    const int got = vh::invoke<int>(id::BLIP_SET_ATTACHED, b, p, int(0x48C76438u), 0, TRUE);
    if (got != 0 && got != -1) b = got;
    if (sprite) vh::invoke<void>(id::SET_BLIP_SPRITE, b, joaat(sprite), FALSE);
    vh::invoke<uint64_t>(id::SET_BLIP_SCALE, b, scale);
    return track(b);
}

// ---- Config -------------------------------------------------------------------------------------------------------
std::string tidy(const std::string& s, size_t most);  // typing.h
struct Config {
    int menuKey = VK_DELETE;  // F11 before 0.8.0: Kerosene's noclip
    bool warNoPolice = true;
    bool testAttacks = false;  // [debug] test_attacks=1: the menu can start an attack on demand
    int policeAfter = 2;
    int mapRange = 1500;  // metres: turfs further off have no circle on the game's map
    int maxAlive = 4;
    float leaveSeconds = 20.f;
    bool scaleToCrew = true;  // fewer defenders for a small crew
    int warCooldown = 2;      // minutes before you can try a turf again after losing
    std::string playerGang = "Your Crew";
    std::string playerStyle = "blip_style_companion";
    std::string tag;  // on walls; empty: the first letters of the name
    std::string paintKey;
    int paint = 0;    // kPaints: the colour of the gang's cars, from the key (loadTags)
    bool carShow = false;  // [debug] car_show=1: every car of the game, to look at
    bool carShowPlay = false;  // car_show=2: and they all play by themselves, 25 s after the game is loaded
    bool shopProbe = false;  // [debug] shop_probe=1: the log says what the game tells about the shops you can rob near you (spots.h)
    std::string goTo;        // [debug] go_to=<turf>: once loaded, you stand by that turf's first business that pays (for testing)
    std::string missionStyle = "blip_style_mission", missionIcon;  // who wants to ask you a favour, on the map
    std::vector<std::string> crewModels{"g_m_m_fap_00", "g_m_m_fap_01", "g_m_m_fap_02"};
    uint32_t crewWeapon = 0xA0F6D6A7;  // Scorpio Nipper .38
    int crewMax = 7;  // hard cap; your rank sets the real crew size
} g_cfg;

std::string iniString(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, const char* def) {
    wchar_t buf[1024];
    GetPrivateProfileStringW(sec, key, widen(def).c_str(), buf, 1024, ini.c_str());
    char out[3072];
    WideCharToMultiByte(CP_UTF8, 0, buf, -1, out, sizeof(out), nullptr, nullptr);
    return out;
}

void loadConfig() {
    const std::wstring ini = g_dir + L"\\TurfWar.ini";
    const bool fresh = !fileExists(ini);
    writeIfMissing(ini,
                   "; Vice Wars settings. Restart the game (or press ViceHook's reload key) after a change.\n"
                   "[keys]\n"
                   "; Windows virtual-key code, decimal. 46 = Delete. Avoid F5-F10 under VODKA and larp (their own keys),\n"
                   "; F4 (ViceMenu, VISE) and F1, F3, F11, F12 with Kerosene. Or choose it in the menu: SETTINGS, Menu key.\n"
                   "menu=46\n"
                   "[player]\n"
                   "; your gang's name and its colour on the map (a blip style, see gangs.txt)\n"
                   "name=Your Crew\n"
                   "style=blip_style_companion\n"
                   "; your tag on walls (1 to 4 letters; empty: from the name) and the paint of your gang's cars; the menu sets them too\n"
                   "tag=\n"
                   "paint=none\n"
                   "[map]\n"
                   "; the icon of somebody who wants to ask you a favour: a blip style, and an icon (empty: the style's own;\n"
                   "; others: blip_objective, blip_npc_large, blip_npc_target)\n"
                   "mission_style=blip_style_mission\n"
                   "mission_icon=\n"
                   "[war]\n"
                   "; 1 = no police while a turf war is on (your wanted level is cleared when it starts)\n"
                   "no_police=1\n"
                   "; stars you get a few seconds after a war you survive: the police come to look (0 = none)\n"
                   "police_after=2\n"
                   "; turfs further off than this many metres have no circle on the game's map (0: all 142, with a dot for each at the\n"
                   "; edge of the minimap); the mod's own turf map and district list always have them\n"
                   "map_range=1500\n"
                   "; defenders alive at once; 4 leaves each gang its own number (at_once in gangs\\<gang>.ini), 5 adds one to all\n"
                   "max_alive=4\n"
                   "; seconds you may be outside the turf before the war is lost\n"
                   "leave_seconds=20\n"
                   "; 1 = a small crew meets fewer defenders (7 at least), 0 = always the number in gangs.txt\n"
                   "scale_to_crew=1\n"
                   "; minutes before you can go for the same turf again after losing (0 = at once)\n"
                   "cooldown_minutes=2\n"
                   "[crew]\n"
                   "; your recruits: ped models (comma separated), their weapon\n"
                   "; (a key from gangs.txt's list) and a hard cap on its size (your rank sets the real size)\n"
                   "models=g_m_m_fap_00, g_m_m_fap_01, g_m_m_fap_02\n"
                   "weapon=0xA0F6D6A7\n"
                   "max=7\n");
    if (!fresh) {
        // An older TurfWar.ini without a menu key (0.0.1 had a toggle on F10, which VODKA uses itself): F11, the key every
        // version up to 0.7 used, so someone who upgrades keeps the key they know. Only a new TurfWar.ini starts on Delete.
        if (GetPrivateProfileIntW(L"keys", L"menu", 0, ini.c_str()) == 0)
            WritePrivateProfileStringW(L"keys", L"menu", L"122", ini.c_str());
    }
    g_cfg.menuKey = int(GetPrivateProfileIntW(L"keys", L"menu", VK_DELETE, ini.c_str()));
    g_cfg.playerGang = iniString(ini, L"player", L"name", "Your Crew");
    g_cfg.playerStyle = iniString(ini, L"player", L"style", "blip_style_companion");
    g_cfg.playerGang = tidy(g_cfg.playerGang, 24);
    if (g_cfg.playerGang.empty()) g_cfg.playerGang = "Your Crew";
    g_cfg.tag = tidy(iniString(ini, L"player", L"tag", ""), 4);
    g_cfg.paintKey = iniString(ini, L"player", L"paint", "none");
    g_cfg.carShow = GetPrivateProfileIntW(L"debug", L"car_show", 0, ini.c_str()) != 0;
    g_cfg.carShowPlay = GetPrivateProfileIntW(L"debug", L"car_show", 0, ini.c_str()) == 2;
    g_cfg.shopProbe = GetPrivateProfileIntW(L"debug", L"shop_probe", 0, ini.c_str()) != 0;
    g_cfg.goTo = iniString(ini, L"debug", L"go_to", "");
    g_cfg.missionStyle = iniString(ini, L"map", L"mission_style", "blip_style_mission");
    g_cfg.missionIcon = iniString(ini, L"map", L"mission_icon", "");
    g_cfg.warNoPolice = GetPrivateProfileIntW(L"war", L"no_police", 1, ini.c_str()) != 0;
    g_cfg.testAttacks = GetPrivateProfileIntW(L"debug", L"test_attacks", 0, ini.c_str()) != 0;
    g_cfg.mapRange = std::clamp(int(GetPrivateProfileIntW(L"war", L"map_range", 1500, ini.c_str())), 0, 20000);
    g_cfg.policeAfter = std::clamp(int(GetPrivateProfileIntW(L"war", L"police_after", 2, ini.c_str())), 0, 5);
    g_cfg.maxAlive = std::clamp(int(GetPrivateProfileIntW(L"war", L"max_alive", 4, ini.c_str())), 1, 12);
    g_cfg.leaveSeconds = float(std::clamp(int(GetPrivateProfileIntW(L"war", L"leave_seconds", 20, ini.c_str())), 5, 300));
    g_cfg.scaleToCrew = GetPrivateProfileIntW(L"war", L"scale_to_crew", 1, ini.c_str()) != 0;
    g_cfg.warCooldown = std::clamp(int(GetPrivateProfileIntW(L"war", L"cooldown_minutes", 2, ini.c_str())), 0, 60);
    std::vector<std::string> models;
    for (const std::string& m : split(iniString(ini, L"crew", L"models", "g_m_m_fap_00, g_m_m_fap_01, g_m_m_fap_02"), ','))
        if (!m.empty()) models.push_back(m);
    if (!models.empty()) g_cfg.crewModels = models;
    g_cfg.crewWeapon = uint32_t(strtoul(iniString(ini, L"crew", L"weapon", "0xA0F6D6A7").c_str(), nullptr, 0));
    g_cfg.crewMax = std::clamp(int(GetPrivateProfileIntW(L"crew", L"max", 7, ini.c_str())), 1, 7);
    logf("crew: %zu models, weapon %08X, max %d", g_cfg.crewModels.size(), g_cfg.crewWeapon, g_cfg.crewMax);
    logf("config: menu key %d, player gang \"%s\" (%s), no police %d, max alive %d, leave %.0f s", g_cfg.menuKey,
         g_cfg.playerGang.c_str(), g_cfg.playerStyle.c_str(), int(g_cfg.warNoPolice), g_cfg.maxAlive, g_cfg.leaveSeconds);
}

// ---- Gangs and turfs ----------------------------------------------------------------------------------------------
const char* kDefaultGangs =
    "# Vice Wars gangs, one per line:\n"
    "#   id | name | map colour (blip style) | ped models, comma separated | weapons, comma separated | defenders\n"
    "# Map circle styles, as seen in game (map style test, 2026-12-14): blip_style_companion teal, blip_style_friendly\n"
    "# light blue, blip_style_activity blue, blip_style_objective_minor lavender, blip_style_area pink,\n"
    "# blip_style_loot_objective pink, blip_style_objective pink, blip_style_store grey, blip_style_safehouse grey with a\n"
    "# house, blip_style_mission black. These draw no circle: enemy, cop, dead, investigation, neutral, radius,\n"
    "# search_area, wanted_area, mission_area, objective_area. Hovering shows the style's own name, not the gang's.\n"
    "# Models: the game's g_m_* / g_f_* ped models. Weapons: 32-bit keys from ViceMenu's list\n"
    "# (0x63701876 Duke 1922 Pistol, 0xA0F6D6A7 Scorpio Nipper .38, 0xB0942FB7 Hawk & Little .38, 0x5875B5DC Klose K17,\n"
    "# 0x9B877501 Vom Feuer VF5 SMG, 0x42A2194A Schlamm DW-9 SMG, 0xF6A49C8C Shrewsbury Hobo Shotgun,\n"
    "# 0xDD26FA33 Mason & Keen Shortstraw, 0xA4C51AAE Girardi Super400, 0x5DD5E66D Kozlov KZ-59,\n"
    "# 0x298D4E30 Duke 556 Assault Rifle, 0x29E48687 Baseball Bat).\n"
    "# Defenders: how many fight for a turf of this gang in a takeover.\n"
    "# Each gang's boss, lieutenants, personality, member names and lines are in gangs\\<id>.ini.\n"
    "lowtide | Low Tide Boys | blip_style_objective | g_m_m_cashcity_00, g_f_m_cashcity_00 | 0xA0F6D6A7, 0x9B877501, 0xF6A49C8C | 8\n"
    "manglares | Los Manglares | blip_style_objective | g_m_m_polillanegra_00, g_m_m_polillanegra_01, g_m_m_polillanegra_02, g_f_m_polillanegra_00 | 0x63701876, 0x9B877501, 0x5DD5E66D | 10\n"
    "gatorroad | Gator Road MC | blip_style_objective | g_m_m_kingfishers_00, g_f_m_kingfishers_00 | 0xF6A49C8C, 0xDD26FA33, 0x29E48687 | 10\n"
    "bellacqua | The Bellacqua Family | blip_style_objective | g_m_m_italian_mafia_00, g_m_m_italian_mafia_01, g_m_m_italian_mafia_02 | 0xB0942FB7, 0xA4C51AAE, 0x298D4E30 | 12\n"
    "sangre | Sangre Azul | blip_style_objective | g_m_m_coa_cartel_00, g_m_m_guardia_00, g_f_m_guardia_00 | 0x5DD5E66D, 0x298D4E30, 0x42A2194A | 14\n";

// Default profiles, written to TurfWar\gangs\<id>.ini when missing. Invented characters. Lines: several per key,
// separated by "|"; {turf} is the turf, {you} your gang.
struct DefaultProfile {
    const char* id;
    const char* text;
};
const DefaultProfile kDefaultProfiles[] = {
    {"lowtide",
     "[gang]\n"
     "; aggressive, territorial, business, expansive or unpredictable\n"
     "personality=aggressive\n"
     "bio=Key Lento's corner boys. Young, loud and quick to shoot; they hit back the same night.\n"
     "[boss]\nname=Desmond Pike\nnickname=Tidewater\nmodel=g_m_m_cashcity_00\n"
     "[lieutenants]\nl1=Shorty Mack, g_m_m_cashcity_00\nl2=Kelz, g_f_m_cashcity_00\n"
     "[names]\nnames=Rollo, Dee, Junebug, Smoke, Tiny, Bishop, Reef, Moe, Skeeter, Nia\n"
     "[lines]\n"
     "war_start=You came to Low Tide? Bad tide for you.|Boys, {turf} got visitors. Send 'em back wet.|"
     "{you}? Never heard of you. Won't have to.\n"
     "war_won={turf} was ours before you could walk. We'll be back.|Enjoy it while it lasts.\n"
     "war_lost=Told you. The tide always comes back.|{turf} stays Low Tide. Go home.\n"},
    {"manglares",
     "[gang]\npersonality=territorial\n"
     "bio=Smugglers from the mangroves. They don't want your streets, but touch theirs and they never forget.\n"
     "[boss]\nname=Ines Ocampo\nnickname=La Viuda\nmodel=g_m_m_polillanegra_ldr_00\n"
     "[lieutenants]\nl1=Teo Garza, g_m_m_polillanegra_grd_00\nl2=Paloma Reyes, g_f_m_polillanegra_00\n"
     "[names]\nnames=Chuy, Nando, Lalo, Beto, Rafa, Yesi, Mono, Tono, Cuervo, Flaca\n"
     "[lines]\n"
     "war_start=The water hides a lot of bodies, {you}.|{turf} is ours. Every root of it.|"
     "My husband said the same thing you're thinking. Ask him how it went.\n"
     "war_won=Take {turf}. Count the days you keep it.|The mangroves grow back. So do we.\n"
     "war_lost=Go home, little crew.|Nobody takes from La Viuda.\n"},
    {"gatorroad",
     "[gang]\npersonality=unpredictable\n"
     "bio=A biker club off the swamp roads. Nobody knows what they'll do next, including them.\n"
     "[boss]\nname=Wade Holloway\nnickname=Gator\nmodel=g_m_m_kingfishers_ldr_00\n"
     "[lieutenants]\nl1=Buck Tanner, g_m_m_kingfishers_grd_00\nl2=Lurlene Pratt, g_f_m_kingfishers_00\n"
     "[names]\nnames=Cooter, Hank, Dusty, Jolene, Boone, Tater, Red, Clem, Earl, Darlene\n"
     "[lines]\n"
     "war_start=Y'all picked the wrong road.|Fire up the bikes, somebody's knockin' on {turf}.|"
     "Gator's hungry today.\n"
     "war_won=Keep {turf}. We'll take somethin' else.|Ain't over. Ain't never over.\n"
     "war_lost=Run along now.|Swamp eats city boys.\n"},
    {"bellacqua",
     "[gang]\npersonality=business\n"
     "bio=An old family with old money. Well armed, well paid, and they'd rather make a deal than a mess.\n"
     "[boss]\nname=Salvatore Bellacqua\nnickname=Uncle Sal\nmodel=g_m_m_italian_mafia_02\n"
     "[lieutenants]\nl1=Vinnie Two-Times, g_m_m_italian_mafia_01\nl2=Carla Bellacqua, g_m_m_italian_mafia_00\n"
     "[names]\nnames=Paulie, Frankie, Joey, Nicky, Tommy, Sonny, Gino, Rocco, Dom, Lou\n"
     "[lines]\n"
     "war_start=This is bad for business, {you}. Yours.|{turf} pays us. It'll pay for your funeral too.|"
     "You should have called first.\n"
     "war_won=Fine. {turf} is yours. For now we talk numbers, later we talk.|You've got some nerve. I respect that. "
     "Briefly.\n"
     "war_lost=Nothing personal. Strictly business.|Next time, make an appointment.\n"},
    {"sangre",
     "[gang]\npersonality=expansive\n"
     "bio=A cartel arm that wants the whole coast. Disciplined, many, and always looking for the next block.\n"
     "[boss]\nname=Aurelio Vance\nnickname=El Contador\nmodel=g_m_m_guardia_ldr_00\n"
     "[lieutenants]\nl1=Doc Salas, g_m_m_guardia_grd_00\nl2=Marisol Ibarra, g_f_m_guardia_00\n"
     "[names]\nnames=Ochoa, Ferro, Cano, Duran, Villa, Pardo, Soto, Rey, Nieto, Cruz\n"
     "[lines]\n"
     "war_start=I've already counted what {turf} costs you.|Send them all. Every one.|"
     "You are a line in my books, {you}. A short one.\n"
     "war_won=A loss on paper. We'll balance it.|{turf} goes in the red column. Temporarily.\n"
     "war_lost=Predictable.|The numbers never lie.\n"},
};


#include "data.h"
#include "turfs_default.h"
#include "spots_default.h"

const std::string kPlayerId = "player";

struct Person {
    std::string name, model;
};

enum class Personality { Aggressive, Territorial, Business, Expansive, Unpredictable };
const char* kPersonalityNames[] = {"aggressive", "territorial", "business", "expansive", "unpredictable"};

struct Gang {
    std::string id, name, style;
    std::vector<std::string> models;
    std::vector<uint32_t> weapons;
    int defenders = 8;
    int warMin = 7, warMax = 8, atOnce = 4, raid = 4;  // soldiers in a war (small crew - big crew), up at a time, in a raid
    // profile (gangs\<id>.ini)
    Personality personality = Personality::Aggressive;
    std::string bio, bossNick;
    Person boss;
    std::vector<Person> lieutenants;
    std::vector<std::string> names, linesStart, linesWon, linesLost;
    std::vector<std::string> cars;  // what they do drive-bys in: four doors
};

// A business or building that really stands on a turf (spots_default.h): what it is, in the kinds of tools/profile_turfs.py
// (the first is the main one), and where; its height is found when you're near. Paying: it pays for protection.
struct Spot {
    Vector3 pos;
    std::string kinds;
    bool paying = false;
    bool won = false;           // on a rival's turf: took your protection (shopkeep.h)
    uint64_t refusedUntil = 0;  // and when they said no, until when they'll keep saying it
    bool hired = false;         // on yours: works for a racket of yours there, as if it stood right by it (shopkeep.h)
    int askFor = 0;             // on yours: what they asked you for, until askUntil
    uint64_t askUntil = 0, helpedUntil = 0;
};
struct Turf {
    std::string name;
    Vector3 center;
    float radius = 150.f;
    std::string firstOwner, owner;
    int areaBlip = 0, dotBlip = 0;
    uint64_t robbedUntil = 0;   // a rival held up a business here: it earns less until then (robbery.h)
    uint64_t goodwillUntil = 0;  // you helped a business here out: 10% more until then (shopkeep.h)
    uint64_t scaredUntil = 0;    // you ran their people off: two defenders fewer, and no sentries, until then
    float stash = 0.f;  // income waiting to be collected (your turfs)
    bool safe = false;  // the game allows no violence there: never attacked, no guards, earns less, can't be built out
    bool water = false;  // by the water: room for a smuggler's dock
    int district = -1;
    // what stands there (turfs.txt, from the real places on it): its sort, businesses that pay, the rackets that fit (a bit
    // for each; 0: all of them, for a turf you added yourself), a fence of the game, a police station near, the game's own
    // criminal operation (its racket), its potential (1-5, 0: not known) and what is there, in words
    int type = ttype::Strip, shops = 4, op = -1, stars = 0;
    unsigned fits = 0;
    bool fence = false, hot = false;
    std::string about;
    std::vector<Spot> spots;  // its real businesses and buildings (spots.h)
    bool placed = false;  // its district is in turfs.txt (else: that of the nearest one that is)
    // built there (builds.txt)
    RacketSlot rackets[2];
    std::map<int, int> stored;  // equipment that is yours but not put down: which, how many
    int security = 0, vault = 0;
    std::vector<Piece> pieces;
    TurfCar car;
    // gang.h: your tag on a wall there, and how long until they paint over it (0: it stays)
    // roots.h: minutes it has been yours, the highest step its street cred was paid for, and what it did for you
    float roots = 0.f, streetLure = 0.f;  // streetLure: $ a minute of your product that sells there
    int rootPeak = 0, defended = 0;
    double earned = 0;
    bool tagged = false;
    Vector3 tagAt{};
    float tagLeft = 0.f;
};

std::vector<Gang> g_gangs;
std::vector<Turf> g_turfs;

const Gang* gangById(const std::string& gid) {
    for (const Gang& g : g_gangs)
        if (g.id == gid) return &g;
    return nullptr;
}
std::string ownerName(const std::string& gid) {
    if (gid == kPlayerId) return g_cfg.playerGang;
    const Gang* g = gangById(gid);
    return g ? g->name : gid;
}
std::string ownerStyle(const std::string& gid) {
    if (gid == kPlayerId) return g_cfg.playerStyle;
    const Gang* g = gangById(gid);
    return g ? g->style : "blip_style_area";
}

std::vector<std::string> splitTrim(const std::string& v, char sep) {
    std::vector<std::string> out;
    for (const std::string& x : split(v, sep))
        if (!trim(x).empty()) out.push_back(trim(x));
    return out;
}

const char* defaultCars(const std::string& gang) {
    if (gang == "lowtide") return "emperor, primo";
    if (gang == "manglares") return "stanier, intruder";
    if (gang == "gatorroad") return "granger, cavalcade3";
    if (gang == "bellacqua") return "schafter3, tailgater2";
    if (gang == "sangre") return "baller2, xls";
    return "primo, stanier";
}

// How many a gang sends: [gang] war=10-16 (or one number), at_once=5, raid=7 in gangs/<id>.ini. Without those: the numbers
// below for the five gangs (unless gangs.txt was given another number of defenders), else from the defenders.
void loadStrength(Gang& g, const std::wstring& ini) {
    g.warMax = g.defenders, g.warMin = std::min(g.defenders, 7);
    g.raid = std::clamp(g.defenders / 2, 4, 8);
    static const struct {
        const char* id;
        int defenders, warMin, warMax, atOnce, raid;
    } kStrength[] = {{"lowtide", 8, 8, 8, 4, 5},
                     {"manglares", 10, 10, 16, 5, 7},
                     {"gatorroad", 10, 10, 16, 6, 8},
                     {"bellacqua", 12, 20, 20, 7, 12},
                     {"sangre", 14, 20, 27, 8, 15}};
    for (const auto& k : kStrength)
        if (g.id == k.id && g.defenders == k.defenders)
            g.warMin = k.warMin, g.warMax = k.warMax, g.atOnce = k.atOnce, g.raid = k.raid;
    int lo = 0, hi = 0;
    const int n = sscanf(iniString(ini, L"gang", L"war", "").c_str(), "%d - %d", &lo, &hi);
    if (n >= 1 && lo > 0) g.warMin = lo, g.warMax = n == 2 ? std::max(lo, hi) : lo;
    g.warMin = std::clamp(g.warMin, 1, 60), g.warMax = std::clamp(g.warMax, g.warMin, 60);
    g.atOnce = std::clamp(atoi(iniString(ini, L"gang", L"at_once", std::to_string(g.atOnce).c_str()).c_str()), 1, 12);
    g.raid = std::clamp(atoi(iniString(ini, L"gang", L"raid", std::to_string(g.raid).c_str()).c_str()), 1, 30);
    logf("gang %s sends %d-%d to a war, %d at once, %d to a raid", g.id.c_str(), g.warMin, g.warMax, g.atOnce, g.raid);
}

void loadProfile(Gang& g) {
    CreateDirectoryW((g_dataDir + L"\\gangs").c_str(), nullptr);
    const std::wstring ini = g_dataDir + L"\\gangs\\" + widen(g.id) + L".ini";
    for (const DefaultProfile& d : kDefaultProfiles)
        if (g.id == d.id) writeIfMissing(ini, d.text);
    const std::string pers = iniString(ini, L"gang", L"personality", "aggressive");
    for (int i = 0; i < 5; ++i)
        if (pers == kPersonalityNames[i]) g.personality = Personality(i);
    loadStrength(g, ini);
    g.bio = iniString(ini, L"gang", L"bio", "");
    g.cars = splitTrim(iniString(ini, L"gang", L"cars", defaultCars(g.id)), ',');  // optional: vehicle model names
    g.boss.name = iniString(ini, L"boss", L"name", "");
    g.bossNick = iniString(ini, L"boss", L"nickname", "");
    g.boss.model = iniString(ini, L"boss", L"model", g.models.front().c_str());
    for (int i = 1; i <= 6; ++i) {
        const auto f = splitTrim(iniString(ini, L"lieutenants", (L"l" + std::to_wstring(i)).c_str(), ""), ',');
        if (f.empty()) continue;
        g.lieutenants.push_back({f[0], f.size() > 1 ? f[1] : g.models.front()});
    }
    g.names = splitTrim(iniString(ini, L"names", L"names", ""), ',');
    g.linesStart = splitTrim(iniString(ini, L"lines", L"war_start", ""), '|');
    g.linesWon = splitTrim(iniString(ini, L"lines", L"war_won", ""), '|');
    g.linesLost = splitTrim(iniString(ini, L"lines", L"war_lost", ""), '|');
}

// "Tidewater (Low Tide Boys)", or the gang's name when it has no boss
std::string bossTag(const Gang& g) {
    if (g.boss.name.empty()) return g.name;
    return (g.bossNick.empty() ? g.boss.name : g.bossNick) + " (" + g.name + ")";
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (size_t i = s.find(from); i != std::string::npos; i = s.find(from, i + to.size())) s.replace(i, from.size(), to);
    return s;
}
std::string fill(std::string line, const std::string& turf) {
    return replaceAll(replaceAll(line, "{turf}", turf), "{you}", g_cfg.playerGang);
}

// A random line from the boss, as a notification
void bossSays(const Gang& g, const std::vector<std::string>& lines, const std::string& turf) {
    if (lines.empty()) return;
    notifyf("%s: \"%s\"", bossTag(g).c_str(), fill(lines[size_t(irand(int(lines.size())))], turf).c_str());
}

void loadGangs() {
    const std::wstring path = g_dataDir + L"\\gangs.txt";
    writeIfMissing(path, kDefaultGangs);
    g_gangs.clear();
    for (const std::string& l : readLines(path)) {
        const auto f = split(l, '|');
        if (f.size() < 5) {
            logf("gangs.txt: skipped \"%s\" (needs 5 or 6 fields)", l.c_str());
            continue;
        }
        Gang g;
        g.id = f[0], g.name = f[1], g.style = f[2];
        for (const std::string& m : split(f[3], ','))
            if (!m.empty()) g.models.push_back(m);
        for (const std::string& w : split(f[4], ','))
            if (!w.empty()) g.weapons.push_back(uint32_t(strtoul(w.c_str(), nullptr, 0)));
        if (f.size() > 5) g.defenders = std::clamp(atoi(f[5].c_str()), 1, 60);
        if (g.models.empty()) {
            logf("gangs.txt: gang %s has no models, skipped", g.id.c_str());
            continue;
        }
        loadProfile(g);
        logf("gang %s \"%s\": %zu models, %zu weapons, %d defenders, %s, %s, boss %s, %zu lieutenants", g.id.c_str(),
             g.name.c_str(), g.models.size(), g.weapons.size(), g.defenders, g.style.c_str(),
             kPersonalityNames[int(g.personality)], g.boss.name.c_str(), g.lieutenants.size());
        g_gangs.push_back(g);
    }
}

// Turfs that got another name in 0.6.0, when their old name became that of the whole district. Same place, so who owns it,
// its stash and its guards come along.
struct Renamed {
    const char *from, *to;
};
const Renamed kRenamed[] = {{"Little Cuba", "Calle Grande"}, {"Salton", "Station Square"},     {"Balsero", "Rail Yard"},
                            {"Rockridge", "Juice Corner"},   {"La Perle", "Market Street"},     {"Southside", "Southside Yard"},
                            {"Crosstown", "Shunter Street"}, {"Stockyard", "The Yards"},        {"Downtown", "Courthouse Square"},
                            {"Bayside", "Bayfront"},         {"Decor District", "Gallery Row"}, {"Tequesta", "Riverwalk"},
                            {"Peacock Bay", "Salon Row"},
                            // 0.8: Key Lento turfs that became a real place next door
                            {"Marina", "Boat Works"},        {"Anchor Corner", "Rusty Anchor"}, {"Strip Mall", "One Stop"}};
std::string newName(const std::string& name) {
    for (const Renamed& n : kRenamed)
        if (name == n.from) return n.to;
    return name;
}
std::string oldName(const std::string& name) {
    for (const Renamed& n : kRenamed)
        if (name == n.to) return n.from;
    return "";
}

// The turfs of 0.5.0 and before: a line like one of these was nobody's own.
const char* const kOldTurfs[] = {
    "Home Block|-2320,-5520|55|player|safe", "Home Block|-2320,-5520|55|player", "Bert's Block|-2210,-5455|45|lowtide",
    "Anchor Corner|-2215,-5240|55|lowtide", "Supermarket Row|-2035,-5350|55|gatorroad", "Firehouse Lane|-1985,-5205|45|gatorroad",
    "Gift Shop Strip|-2397,-5880|45|manglares", "Marina|-2535,-5870|60|manglares", "Bank Corner|-2665,-6200|60|bellacqua",
    "Wonder Whale|-2950,-6440|55|sangre", "Strip Mall|-3106,-6520|50|sangre", "Little Cuba|-1210,89|70|manglares",
    "Salton|-1511,-239|80|manglares", "Balsero|-2244,610|70|manglares", "Rockridge|-1248,945|70|lowtide",
    "La Perle|-1057,1292|70|lowtide", "Southside|-1829,-2100|80|lowtide", "Crosstown|-629,1402|70|gatorroad",
    "Stockyard|-349,1774|60|gatorroad", "Downtown|-559,-196|80|bellacqua", "Bayside|-408,910|70|bellacqua",
    "Decor District|-246,2212|60|bellacqua", "Tequesta|-874,-1013|80|sangre", "Peacock Bay|-1197,-1747|70|sangre"};

// A turfs.txt from before 0.6.0 has no districts: the new one is written in its place, with every line that was your own
// under it. The old file stays as turfs.txt.0.5.0.bak.
void updateTurfsFile(const std::wstring& path) {
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return;
    std::string text;
    char buf[4096];
    for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;) text.append(buf, n);
    fclose(f);
    if (text.find("format 7") != std::string::npos) return;
    if (text.find("format 6") != std::string::npos) {  // 0.6-0.7: the map of 0.8 in its place, with the turfs you added yourself
        std::string own;
        bool below = false;
        int n = 0;
        for (const std::string& l : readLines(path)) {
            if (l[0] == '[') below = l.rfind("[nearest", 0) == 0;
            else if (below && l[0] != '#') own += l + "\n", ++n;
        }
        if (!CopyFileW(path.c_str(), (path + L".0.7.bak").c_str(), FALSE)) return logf("turfs.txt: no backup, not updated");
        if (FILE* w = _wfopen(path.c_str(), L"wb")) {
            fputs(kDefaultTurfs, w);
            fputs(own.c_str(), w);
            fclose(w);
            logf("turfs.txt: the map of 0.8, %d turfs of your own kept (old file: turfs.txt.0.7.bak)", n);
        }
        return;
    }
    std::string keep;
    int kept = 0;
    for (const std::string& l : readLines(path)) {
        const auto v = split(l, '|');
        if (v.size() < 4) continue;
        std::string flat, coordsOnly;
        for (char c : v[1])
            if (c != ' ' && c != '\t') coordsOnly += c;
        flat = v[0] + "|" + coordsOnly + "|" + v[2] + "|" + v[3] + (v.size() > 4 ? "|" + v[4] : "");
        bool known = false;
        for (const char* o : kOldTurfs) known = known || flat == o;
        if (known) continue;
        std::string line = newName(v[0]);
        for (size_t i = 1; i < v.size(); ++i) line += " | " + v[i];
        keep += line + "\n", ++kept;
    }
    if (!CopyFileW(path.c_str(), (path + L".0.5.0.bak").c_str(), FALSE)) return logf("turfs.txt: no backup, not updated");
    if (FILE* w = _wfopen(path.c_str(), L"wb")) {
        fputs(kDefaultTurfs, w);
        fputs(keep.c_str(), w);
        fclose(w);
        logf("turfs.txt: the whole map now, %d lines of your own kept (old file: turfs.txt.0.5.0.bak)", kept);
    }
}

int districtIndex(const std::string& name, bool create) {
    for (size_t i = 0; i < g_districts.size(); ++i)
        if (g_districts[i].name == name) return int(i);
    if (!create || name.empty()) return -1;
    District d;
    d.name = name;
    g_districts.push_back(d);
    return int(g_districts.size()) - 1;
}
// Turfs without a district of their own: that of the nearest turf that has one, within 600 m.
void placeInDistricts() {
    for (Turf& t : g_turfs) {
        if (t.placed) continue;
        t.district = -1;
        float best = 600.f;
        for (const Turf& o : g_turfs)
            if (o.placed && dist2d(o.center, t.center) < best) best = dist2d(o.center, t.center), t.district = o.district;
    }
}

// The real businesses and buildings of every turf, by its name; a turf you added yourself or renamed has none.
bool payingKind(const std::string& kind) {
    static const char* const kPaying[] = {"pawn", "jewels", "loans", "bank", "carwash", "laundry", "salon", "eatery", "hotel", "bar", "club", "liquor", "store",
                                          "gas", "shop", "electronics", "gym", "clinic", "garage", "guns", "dock", "airstrip", "warehouse", "farm", "gamble"};
    for (const char* k : kPaying)
        if (kind == k) return true;
    return false;
}
void loadShops();  // shopkeep.h
void attachSpots() {
    size_t n = 0;
    for (Turf& t : g_turfs) t.spots.clear();
    for (const SpotRow& r : kSpotRows)
        for (Turf& t : g_turfs)
            if (!t.safe && t.name == r.turf) {
                Spot s;
                s.pos = vec(r.x, r.y, 0.f), s.kinds = r.kinds;
                s.paying = payingKind(s.kinds.substr(0, s.kinds.find(',')));
                t.spots.push_back(s), ++n;
            }
    logf("%zu businesses and buildings on the turfs", n);
    loadShops();
}
void keepStarterEasy();
void moveLostTurfs();
void loadTurfs() {
    const std::wstring path = g_dataDir + L"\\turfs.txt";
    writeIfMissing(path, kDefaultTurfs);
    updateTurfsFile(path);
    g_turfs.clear();
    g_districts.clear();
    const std::wstring save = g_dataDir + L"\\save.ini";
    int section = -1;
    for (const std::string& l : readLines(path)) {
        if (l[0] == '[') {  // [district | region | perk | value]
            const auto f = split(l.substr(1, l.find(']') == std::string::npos ? std::string::npos : l.find(']') - 1), '|');
            section = f[0] == "nearest" ? -1 : districtIndex(f[0], true);
            if (section < 0) continue;
            District& d = g_districts[size_t(section)];
            if (f.size() > 1) d.region = f[1];
            if (f.size() > 2)
                for (int i = 0; i < perk::Count; ++i)
                    if (f[2] == kPerks[i].key) d.perk = i;
            if (f.size() > 3 && atof(f[3].c_str()) > 0) d.value = std::clamp(float(atof(f[3].c_str())), 0.1f, 10.f);
            if (f.size() > 4 && trim(f[4]) == "starter") d.starter = true;
            continue;
        }
        const auto f = split(l, '|');
        float x = 0, y = 0;
        if (f.size() < 4 || f[0].empty() || sscanf(f[1].c_str(), "%f , %f", &x, &y) != 2) {
            logf("turfs.txt: skipped \"%s\"", l.c_str());
            continue;
        }
        Turf t;
        t.name = f[0];
        t.center = vec(x, y, 10.f);
        t.radius = std::clamp(float(atof(f[2].c_str())), 15.f, 2000.f);
        t.firstOwner = f[3];
        t.district = section;
        for (size_t i = 4; i < f.size(); ++i) {
            if (f[i] == "safe") t.safe = true;
            if (f[i] == "water") t.water = true;
            if (f[i].rfind("in=", 0) == 0) t.district = districtIndex(trim(f[i].substr(3)), true);
            const size_t eq = f[i].find('=');
            if (eq == std::string::npos) continue;
            const std::string key = f[i].substr(0, eq), v = trim(f[i].substr(eq + 1));
            if (key == "type")
                for (int k = 0; k < ttype::Count; ++k)
                    if (v == kTurfTypes[k].key) t.type = k;
            if (key == "shops") t.shops = std::clamp(atoi(v.c_str()), 0, 12);
            if (key == "stars") t.stars = std::clamp(atoi(v.c_str()), 0, 5);
            if (key == "about") t.about = v;
            if (key == "fits")
                for (const std::string& r : splitTrim(v, ','))
                    for (int k = 0; k < racket::Count; ++k)
                        if (r == kRackets[k].key) t.fits |= 1u << k;
            if (key == "has")
                for (const std::string& h : splitTrim(v, ',')) {
                    if (h == "fence") t.fence = true;
                    if (h == "police") t.hot = true;
                    if (h.rfind("op:", 0) == 0)
                        for (int k = 0; k < racket::Count; ++k)
                            if (h.substr(3) == kRackets[k].key) t.op = k;
                }
        }
        t.placed = t.district >= 0;
        t.owner = iniString(save, L"owners", widen(t.name).c_str(), "");
        if (t.owner.empty() && !oldName(t.name).empty()) t.owner = iniString(save, L"owners", widen(oldName(t.name)).c_str(), "");
        if (t.owner.empty()) t.owner = t.firstOwner;
        if (t.safe && t.firstOwner == kPlayerId) t.owner = kPlayerId;  // lost before it was made safe: yours again
        if (t.owner != kPlayerId && !gangById(t.owner)) logf("turf %s: unknown owner %s", t.name.c_str(), t.owner.c_str());
        bool again = false;  // the same name further down the file: that line counts
        for (Turf& o : g_turfs)
            if (o.name == t.name) {
                if (!t.placed) t.district = o.district, t.placed = o.placed;
                t.water = t.water || o.water;
                o = t, again = true;
                break;
            }
        if (!again) g_turfs.push_back(t);
    }
    g_turfs.reserve(g_turfs.size() + 256);  // jobs hold on to turfs while they wait: adding one must not move them
    placeInDistricts();
    attachSpots();
    logf("%zu turfs in %zu districts loaded", g_turfs.size(), g_districts.size());
    keepStarterEasy();
    moveLostTurfs();
}

#include "turfs_gone.h"
// A save from 0.7 or before can hold turfs the map of 1.0.0 no longer has. Each one of yours goes to the nearest turf of the
// new map that isn't yours yet, with its stash, so nobody has fewer turfs after the upgrade. Runs once: the old name leaves
// the save. Turfs a gang held there simply go back to whoever the new map gives them.
int g_movedTurfs = 0;
void saveOwner(Turf& t);
std::string utf8Of(const std::wstring& w) {
    char out[1024];
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, out, sizeof(out), nullptr, nullptr);
    return out;
}
void moveLostTurfs() {
    const std::wstring save = g_dataDir + L"\\save.ini";
    std::vector<wchar_t> buf(1 << 16);
    const DWORD n = GetPrivateProfileSectionW(L"owners", buf.data(), DWORD(buf.size()), save.c_str());
    std::vector<std::string> lost;
    for (const wchar_t* p = buf.data(); p < buf.data() + n && *p; p += wcslen(p) + 1) {
        const std::wstring line(p);
        const size_t eq = line.find(L'=');
        if (eq == std::wstring::npos || utf8Of(line.substr(eq + 1)) != kPlayerId) continue;
        const std::string name = utf8Of(line.substr(0, eq));
        bool here = false;
        for (const Turf& t : g_turfs) here = here || t.name == name || t.name == newName(name);
        if (!here) lost.push_back(name);
    }
    for (const std::string& name : lost) {
        const GoneTurf* g = nullptr;
        for (const GoneTurf& o : kGoneTurfs)
            if (name == o.name || newName(name) == o.name) g = &o;
        Turf* best = nullptr;
        float bestD = 1e9f;
        if (g)
            for (Turf& t : g_turfs) {
                const float d = dist2d(vec(g->x, g->y, 0.f), t.center);
                if (!t.safe && t.owner != kPlayerId && d < bestD) bestD = d, best = &t;
            }
        const std::wstring key = widen(name);
        if (!best) {
            logf("upgrade: %s is no longer on the map and has no place to go", name.c_str());
            continue;
        }
        logf("upgrade: %s is no longer on the map; %s, %.0f m from it, is yours in its place (was %s)", name.c_str(),
             best->name.c_str(), bestD, best->owner.c_str());
        best->owner = kPlayerId;
        saveOwner(*best);
        const std::string stash = iniString(save, L"stash", key.c_str(), "");
        if (!stash.empty()) {
            const std::string mine = iniString(save, L"stash", widen(best->name).c_str(), "0");
            char sum[64];
            snprintf(sum, sizeof(sum), "%.0f", std::max(0., atof(stash.c_str())) + std::max(0., atof(mine.c_str())));
            WritePrivateProfileStringW(L"stash", widen(best->name).c_str(), widen(sum).c_str(), save.c_str());
            WritePrivateProfileStringW(L"stash", key.c_str(), nullptr, save.c_str());
        }
        WritePrivateProfileStringW(L"owners", key.c_str(), nullptr, save.c_str());
        ++g_movedTurfs;
    }
    if (g_movedTurfs) logf("upgrade: %d turfs of yours moved to the new map", g_movedTurfs);
}

void shopsChangedHands(Turf& t);  // shopkeep.h
void saveOwner(Turf& t) {
    shopsChangedHands(t);
    WritePrivateProfileStringW(L"owners", widen(t.name).c_str(), widen(t.owner).c_str(), (g_dataDir + L"\\save.ini").c_str());
}

// Key Lento, where you start, is where you learn the game: the two strongest gangs (the most defenders in gangs.txt) hold
// nothing there, take nothing there and send nobody after you there. The districts say "starter" in turfs.txt; a file
// from before 0.8.0 doesn't, and then these are.
const char* const kStarterDistricts[] = {"Upper Lento", "Lento Sound", "Lento Town", "Lower Lento"};
bool strongGang(const std::string& id) {
    if (g_gangs.size() < 3) return false;  // nobody left to hold the place
    std::vector<const Gang*> by;
    for (const Gang& g : g_gangs) by.push_back(&g);
    std::stable_sort(by.begin(), by.end(), [](const Gang* a, const Gang* b) { return a->defenders > b->defenders; });
    return by[0]->id == id || by[1]->id == id;
}
bool starterTurf(const Turf& t) { return t.district >= 0 && size_t(t.district) < g_districts.size() && g_districts[size_t(t.district)].starter; }
bool onStarterIsland(const Vector3& at) {  // within 500 m of a turf there
    for (const Turf& t : g_turfs)
        if (starterTurf(t) && dist2d(at, t.center) < t.radius + 500.f) return true;
    return false;
}
// Who the map of this version gives a turf, by its name ("" when it has none, or a strong gang).
std::string defaultOwner(const std::string& name) {
    const char* p = kDefaultTurfs;
    while (*p) {
        const char* end = strchr(p, '\n');
        const std::string l(p, end ? size_t(end - p) : strlen(p));
        p = end ? end + 1 : p + l.size();
        const auto f = split(l, '|');
        if (f.size() >= 4 && f[0] == name) return strongGang(f[3]) ? "" : f[3];
    }
    return "";
}
void keepStarterEasy() {
    bool marked = false;
    for (const District& d : g_districts) marked = marked || d.starter;
    if (!marked)
        for (District& d : g_districts)
            for (const char* n : kStarterDistricts) d.starter = d.starter || d.name == n;
    if (g_gangs.size() < 3) return;
    std::vector<const Gang*> weak;
    for (const Gang& g : g_gangs)
        if (!strongGang(g.id)) weak.push_back(&g);
    int moved = 0;
    for (Turf& t : g_turfs) {
        if (!starterTurf(t) || t.safe) continue;
        const bool first = strongGang(t.firstOwner), held = strongGang(t.owner);
        if (!first && !held) continue;
        if (first) {
            std::string to = defaultOwner(t.name);
            if (to.empty() || !gangById(to)) {  // a turf of its own: the weaker gang with the fewest in its district
                const Gang* best = weak[0];
                int fewest = 1 << 30;
                for (const Gang* g : weak) {
                    int n = 0;
                    for (const Turf& o : g_turfs) n += o.district == t.district && o.firstOwner == g->id;
                    if (n < fewest) fewest = n, best = g;
                }
                to = best->id;
            }
            t.firstOwner = to;
        }
        if (held) {
            logf("Key Lento: %s goes from %s to %s", t.name.c_str(), t.owner.c_str(), t.firstOwner.c_str());
            t.owner = t.firstOwner;
            saveOwner(t);
            ++moved;
        }
    }
    if (moved) logf("Key Lento: %d turfs of the strongest gangs went to the others there", moved);
}

int g_attackMark = -1;  // the turf under attack, as far as you know: its circle is pink until it's over
bool marked(const Turf& t) { return g_attackMark >= 0 && &t == &g_turfs[size_t(g_attackMark)]; }
namespace overlay {  // overlay.h: the map in our own colours, with VISE
uint32_t areaStyle(const Turf& t);
void badgeFor(Turf& t);
}  // namespace overlay
void showTurf(Turf& t) {
    removeBlip(t.areaBlip);
    removeBlip(t.dotBlip);
    if (const uint32_t ours = overlay::areaStyle(t)) {
        const int b = vh::invoke<int>(id::BLIP_ADD_FOR_RADIUS, ours, t.center, t.radius, FALSE);
        if (blipOk(b)) t.areaBlip = track(b);
    }
    const std::string style = marked(t) ? "blip_style_objective" : ownerStyle(t.owner);
    if (!t.areaBlip) t.areaBlip = addAreaBlip(t.center, t.radius, style);
    if (t.areaBlip) overlay::badgeFor(t);  // with VISE: a badge in the middle (it goes when the circle goes)
}

std::vector<size_t> turfsByDistance() {  // nearest to you first
    const Vector3 at = coords(me());
    std::vector<size_t> order(g_turfs.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return dist2d(at, g_turfs[a].center) < dist2d(at, g_turfs[b].center); });
    return order;
}
// Every circle out of the minimap's reach is a dot at its edge and, while you focus, around you: 142 of them made a string of
// beads (test 039; the modifier blip_modifier_radar_edge_never is taken but changes nothing, test 040). So only those near you.
// When you open the big map all of them are put on it (openMap): the minimap can't be seen then. As long as that hasn't been seen
// to work (another key, a controller), the few nearest ones of the others always have one, or there would be nothing to go for
// once the district is yours (test 042). Those five sat at the minimap's edge all the time (test 043).
constexpr int kNearRivals = 5;
bool g_mapKeyWorks = false;
bool tooFarForMap(const Turf& t, const Vector3& at, int& rivals, float slack = 0.f) {  // asked nearest first
    if (!g_mapKeyWorks && t.owner != kPlayerId && rivals++ < kNearRivals) return false;
    return g_cfg.mapRange > 0 && !marked(t) && dist2d(at, t.center) > float(g_cfg.mapRange) + slack;
}
uint64_t g_mapUntil = 0;  // all of them are on it, until a moment after the game goes on
bool g_mapFull = false;  // the game drew no more circles: the ones far away make room for those near you
void showAllTurfs() {
    int shown = 0, misses = 0, rivals = 0;
    const Vector3 at = coords(me());
    for (size_t i : turfsByDistance()) {
        if (misses >= 3) break;
        if (tooFarForMap(g_turfs[i], at, rivals)) continue;
        showTurf(g_turfs[i]);
        if (g_turfs[i].areaBlip) ++shown;
        else ++misses;
    }
    g_mapFull = misses >= 3 && shown > 0;
    logf("turfs on the map: %d of %zu%s", shown, g_turfs.size(), g_mapFull ? ", the game takes no more" : "");
}

// The game drops blips now and then (seen after a respawn, test 037: every turf gone from the map). Every few seconds the
// ones that are gone are drawn again. A handle that now sits somewhere else belongs to the game: forgotten, not removed.
void keepTurfsShown() {
    static uint64_t next = 0;
    if (now() < next || now() < g_mapUntil) return;
    next = now() + 3000;
    static int readable = -1;  // does this game tell where a round area is? asked once, of one that surely exists
    int redrawn = 0, refused = 0, rivals = 0;
    const std::vector<size_t> order = turfsByDistance();
    const Vector3 from = coords(me());
    for (size_t i : order) {
        Turf& t = g_turfs[i];
        if (tooFarForMap(t, from, rivals, t.areaBlip ? 250.f : 0.f)) {
            removeBlip(t.areaBlip), removeBlip(t.dotBlip);
            continue;
        }
        if (t.areaBlip) {
            const bool there = vh::invoke<bool>(id::DOES_BLIP_EXIST, t.areaBlip);
            const bool inPlace = there && dist2d(HUD::GET_BLIP_COORDS(t.areaBlip), t.center) < 5.f;
            if (readable < 0 && there) {
                readable = inPlace;
                logf("turf circles: position %s", readable ? "readable" : "not readable");
            }
            if (readable == 1 ? inPlace : there) continue;
            g_liveBlips.erase(std::remove(g_liveBlips.begin(), g_liveBlips.end(), t.areaBlip), g_liveBlips.end());
            g_blipsDirty = true;
            t.areaBlip = 0;
        }
        if (refused) continue;  // one try each time is enough when the map is full
        showTurf(t);
        if (t.areaBlip) {
            ++redrawn;
            continue;
        }
        ++refused;
        // No room: the furthest circle goes when this turf is clearly nearer. It gets drawn the next time round.
        const Vector3 at = coords(me());
        for (size_t k = order.size(); k-- > 0;) {
            Turf& last = g_turfs[order[k]];
            if (!last.areaBlip) continue;
            if (dist2d(at, last.center) > dist2d(at, t.center) + 500.f) removeBlip(last.areaBlip), removeBlip(last.dotBlip);
            break;
        }
    }
    if (redrawn > 5) logf("turf circles missing from the map: %d drawn", redrawn);
}

void openMap() {  // you pressed the key for it
    g_mapUntil = now() + 900;
    int added = 0, misses = 0;
    for (size_t i : turfsByDistance()) {
        Turf& t = g_turfs[i];
        if (t.areaBlip) continue;
        showTurf(t);
        if (t.areaBlip) ++added;
        else if (++misses >= 3) break;
    }
    logf("big map: %d more turfs on it%s", added, misses >= 3 ? ", the game takes no more" : "");
}

void markAttacked(int turf) {
    if (turf == g_attackMark) return;
    const int was = g_attackMark;
    g_attackMark = turf;
    for (const int i : {was, turf})
        if (i >= 0 && size_t(i) < g_turfs.size()) showTurf(g_turfs[size_t(i)]);
}
// In test 040 nothing on the big map showed which turf was attacked: the style it had (heat_vehicle) is not on that map.
int addAttackDot(const Vector3& at) { return addDotBlip(at, "blip_style_objective", 1.6f, "blip_emoji_skull"); }

void hideAllTurfs() {
    for (Turf& t : g_turfs) removeBlip(t.areaBlip), removeBlip(t.dotBlip);
}

int turfAt(const Vector3& p) {
    int best = -1;
    float bestGap = 1e9f;
    for (int i = 0; i < int(g_turfs.size()); ++i) {
        const float d = dist2d(p, g_turfs[size_t(i)].center);
        if (d <= g_turfs[size_t(i)].radius && d < bestGap) best = i, bestGap = d;
    }
    return best;
}

int playerTurfCount() {
    int n = 0;
    for (const Turf& t : g_turfs) n += t.owner == kPlayerId;
    return n;
}

int openTurfCount() {  // yours that can be attacked
    int n = 0;
    for (const Turf& t : g_turfs) n += t.owner == kPlayerId && !t.safe;
    return n;
}

bool guardable(const std::string& name) {  // a turf that exists and can be attacked
    for (const Turf& t : g_turfs)
        if (t.name == name) return !t.safe;
    return false;
}
bool safeTurf(const std::string& name) {
    for (const Turf& t : g_turfs)
        if (t.name == name) return t.safe;
    return false;
}

// ---- Worker jobs (code that waits runs on the worker fiber) ------------------------------------------------------
std::deque<std::function<void()>> g_jobs;
void post(std::function<void()> job) { g_jobs.push_back(std::move(job)); }

// ---- Crew data (the logic is after the war code) ------------------------------------------------------------------
struct CrewMember {
    Ped ped;
    int rid = -1;  // its record in the roster
    std::string model;
    int blip = 0;
    int slot = 0;
    uint64_t deadAt = 0, nextTask = 0, refollowAt = 0;
    Ped target;               // the defender it fights, during a war
    bool following = false;   // a follow task is running
    int pace = 0;
    bool riding = false;      // seated in the player's vehicle
    uint64_t combatAt = 0;    // when the fight order may be given again
    Vector3 fightPos{};       // where it was at the last check, to see it stand still
    uint64_t outSince = 0, outAsked = 0;  // told to get out of a car: first, last
    int seat = -1;            // the one it was just put in, still to be looked at
    // revive.h. On the ground deadAt is set too: out of everything, but not lost yet.
    enum Down { Up, Waiting, Rising } down = Up;
    uint64_t risingAt = 0;
    uint64_t joinedAt = 0;    // came out (of hospital, the reserve): at your side first in a fight
    std::vector<int> tried;   // the medics who had their try
    int helps = -1;           // a medic: the recruit it is going to, or kneels by
    uint64_t helpSince = 0, helpAsked = 0, kneelAt = 0;
    bool here() const { return deadAt == 0 || down != Up; }  // not on the way to hospital
};
std::vector<CrewMember> g_crew;
int g_crewPending = 0;  // recruits queued on the worker, not made yet

int crewAlive() {
    int n = 0;
    for (const CrewMember& c : g_crew) n += c.deadAt == 0;
    return n;
}

// ---- Economy ------------------------------------------------------------------------------------------------------
// Cash (the gang's bank, the mod's own), street cred (spent on unlocks) and lifetime cred (never spent: your rank).
// Numbers come from TurfWar\economy.ini (design/DESIGN.md explains them). State is kept in save.ini [gang].
const char* kDefaultEconomy =
    "; Vice Wars economy. design/economy_sim.py in the source is where these numbers come from. Restart the game after a\n"
    "; change.\n"
    "[meta]\n"
    "format=6\n"
    "[start]\n"
    "cash=1500\n"
    "[ranks]\n"
    "; name, lifetime street cred needed, crew size\n"
    "rank0=Nobody, 0, 2\n"
    "rank1=Hustler, 40, 3\n"
    "rank2=Corner Crew, 130, 3\n"
    "rank3=Street Gang, 300, 4\n"
    "rank4=Set, 600, 5\n"
    "rank5=Outfit, 1200, 5\n"
    "rank6=Syndicate, 2300, 6\n"
    "rank7=Crime Family, 4500, 7\n"
    "rank8=Established Power, 9000, 7\n"
    "[rookie]\n"
    "; recruit price and wage in $ per real minute\n"
    "cost=300\n"
    "wage=2\n"
    "[rewards]\n"
    "war_cred=15\n"
    "war_cred_per_defender=1\n"
    "; extra cred for your first wars, so the start moves fast\n"
    "first_wars_bonus=25, 20, 15, 10, 5\n"
    "kill_cred=1\n"
    "loot_per_defender=70\n"
    "[losses]\n"
    "; street cred you lose (never your rank): a drive-by nobody stopped, a turf taken from you, a war you started and lost.\n"
    "; Half of it when you were there to fight. 0 = none.\n"
    "drive_by=10\n"
    "turf=15\n"
    "war=5\n"
    "[turfs]\n"
    "; $ per real minute per turf you hold; the stash keeps at most this many minutes of it until you collect\n"
    "income=12\n"
    "stash_minutes=40\n"
    "; a safe turf (your home) earns this much of it, in percent\n"
    "safe_percent=33\n"
    "[tuning]\n"
    "; all in percent, 100 = as made: what rackets earn, what building costs, how fast heat builds up, how often rivals come\n"
    "racket_income=100\n"
    "build_prices=100\n"
    "heat=100\n"
    "attacks=100\n";

// The values of the economy.ini written before 0.6.0: one that still has them gets the new ones.
struct OldValue {
    const wchar_t *section, *key;
    const char* value;
};
const OldValue kOldEconomy[] = {{L"start", L"cash", "1500"},
                                {L"ranks", L"rank0", "Nobody, 0, 2"},
                                {L"ranks", L"rank1", "Hustler, 25, 3"},
                                {L"ranks", L"rank2", "Corner Crew, 70, 3"},
                                {L"ranks", L"rank3", "Street Gang, 160, 4"},
                                {L"ranks", L"rank4", "Set, 350, 5"},
                                {L"ranks", L"rank5", "Outfit, 700, 5"},
                                {L"ranks", L"rank6", "Syndicate, 1300, 6"},
                                {L"ranks", L"rank7", "Crime Family, 2300, 7"},
                                {L"ranks", L"rank8", "Established Power, 4000, 7"},
                                {L"rookie", L"cost", "300"},
                                {L"rookie", L"wage", "2"},
                                {L"rewards", L"war_cred", "20"},
                                {L"rewards", L"war_cred_per_defender", "2"},
                                {L"rewards", L"first_wars_bonus", "30, 25, 20, 15, 12, 10, 8, 5"},
                                {L"rewards", L"kill_cred", "1"},
                                {L"rewards", L"loot_per_defender", "100"},
                                {L"turfs", L"income", "15"},
                                {L"turfs", L"stash_minutes", "40"},
                                {L"turfs", L"safe_percent", "33"}};
constexpr int kOldRankCred[] = {0, 25, 70, 160, 350, 700, 1300, 2300, 4000};
constexpr int kRankCred[] = {0, 40, 130, 300, 600, 1200, 2300, 4500, 9000};

struct Rank {
    std::string name;
    int cred = 0, crew = 2;
};

struct Economy {
    std::vector<Rank> ranks;
    int startCash = 1500, rookieCost = 300, rookieWage = 2;
    int warCred = 15, warCredPerDefender = 1, killCred = 1, lootPerDefender = 70;
    std::vector<int> firstWarsBonus;
    float turfIncome = 12.f, stashMinutes = 40.f, safeShare = 0.33f;
    int loseDriveBy = 10, loseTurf = 15, loseWar = 5;
    float racketShare = 1.f, priceShare = 1.f, heatShare = 1.f, attackShare = 1.f;
} g_eco;

struct Bank {
    double cash = 0;
    int cred = 0, lifetime = 0, wars = 0;
} g_bank;

int iniInt(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, int def) {
    return int(GetPrivateProfileIntW(sec, key, def, ini.c_str()));
}

// An economy.ini from before 0.6.0: the new file in its place, with the values that were changed by hand kept. The old
// one stays as economy.ini.0.5.0.bak.
void updateEconomyFile(const std::wstring& ini) {
    if (iniInt(ini, L"meta", L"format", 0) >= 6) return;
    std::vector<std::pair<const OldValue*, std::string>> changed;
    for (const OldValue& o : kOldEconomy) {
        const std::string v = iniString(ini, o.section, o.key, "");
        if (!v.empty() && v != o.value) changed.push_back({&o, v});
    }
    if (!CopyFileW(ini.c_str(), (ini + L".0.5.0.bak").c_str(), FALSE)) return logf("economy.ini: no backup, not updated");
    FILE* f = _wfopen(ini.c_str(), L"wb");
    if (!f) return logf("economy.ini not updated");
    fputs(kDefaultEconomy, f);
    fclose(f);
    for (const auto& c : changed) WritePrivateProfileStringW(c.first->section, c.first->key, widen(c.second).c_str(), ini.c_str());
    logf("economy.ini updated, %zu values of your own kept (old file: economy.ini.0.5.0.bak)", changed.size());
}

void loadEconomy() {
    const std::wstring ini = g_dataDir + L"\\economy.ini";
    writeIfMissing(ini, kDefaultEconomy);
    updateEconomyFile(ini);
    g_eco = Economy{};
    for (int i = 0; i < 12; ++i) {
        const std::string v = iniString(ini, L"ranks", (L"rank" + std::to_wstring(i)).c_str(), "");
        const auto f = split(v, ',');
        if (v.empty() || f.size() < 3) break;
        g_eco.ranks.push_back({f[0], atoi(f[1].c_str()), std::clamp(atoi(f[2].c_str()), 1, 7)});
    }
    if (g_eco.ranks.empty()) g_eco.ranks.push_back({"Nobody", 0, 2});
    g_eco.startCash = iniInt(ini, L"start", L"cash", 1500);
    g_eco.rookieCost = iniInt(ini, L"rookie", L"cost", 300);
    g_eco.rookieWage = iniInt(ini, L"rookie", L"wage", 2);
    g_eco.warCred = iniInt(ini, L"rewards", L"war_cred", 15);
    for (const std::string& v : split(iniString(ini, L"rewards", L"first_wars_bonus", ""), ','))
        if (!v.empty()) g_eco.firstWarsBonus.push_back(atoi(v.c_str()));
    g_eco.warCredPerDefender = iniInt(ini, L"rewards", L"war_cred_per_defender", 1);
    g_eco.killCred = iniInt(ini, L"rewards", L"kill_cred", 1);
    g_eco.lootPerDefender = iniInt(ini, L"rewards", L"loot_per_defender", 70);
    g_eco.turfIncome = float(iniInt(ini, L"turfs", L"income", 12));
    g_eco.stashMinutes = float(iniInt(ini, L"turfs", L"stash_minutes", 40));
    g_eco.safeShare = float(std::clamp(iniInt(ini, L"turfs", L"safe_percent", 33), 0, 100)) / 100.f;
    g_eco.loseDriveBy = std::max(0, iniInt(ini, L"losses", L"drive_by", 10));
    g_eco.loseTurf = std::max(0, iniInt(ini, L"losses", L"turf", 15));
    g_eco.loseWar = std::max(0, iniInt(ini, L"losses", L"war", 5));
    auto percent = [&ini](const wchar_t* key) { return float(std::clamp(iniInt(ini, L"tuning", key, 100), 0, 1000)) / 100.f; };
    g_eco.racketShare = percent(L"racket_income"), g_eco.priceShare = percent(L"build_prices");
    g_eco.heatShare = percent(L"heat"), g_eco.attackShare = percent(L"attacks");
    logf("economy: %zu ranks, rookie $%d + $%d/min, turf $%.0f/min (stash %.0f min)", g_eco.ranks.size(),
         g_eco.rookieCost, g_eco.rookieWage, g_eco.turfIncome, g_eco.stashMinutes);
}

// ---- Standing with each gang ---------------------------------------------------------------------------------------
// 0-100, 50 to start. Starting a war costs 10, taking the turf 15 more; it heals by 1 every 4 minutes up to 50.
// Below 20 the gang is at war with you: its sentries open fire when you come close.
std::map<std::string, int> g_standing;
constexpr int kAtWar = 20;
int standing(const std::string& gang) {
    const auto it = g_standing.find(gang);
    return it == g_standing.end() ? 50 : it->second;
}
const char* standingName(int v) {
    return v >= 60 ? "Respect" : v >= 40 ? "Neutral" : v >= kAtWar ? "Bad blood" : "At war";
}
uint32_t standingColour(int v) { return v >= 60 ? 0x22E5D4FF : v >= 40 ? 0xF5EFFFFF : v >= kAtWar ? 0xFF8C42FF : 0xFF4747FF; }
void changeStanding(const std::string& gang, int delta, const char* why);

void loadBank() {
    const std::wstring save = g_dataDir + L"\\save.ini";
    const bool fresh = GetPrivateProfileIntW(L"gang", L"started", 0, save.c_str()) == 0;
    g_bank.cash = fresh ? g_eco.startCash : atof(iniString(save, L"gang", L"cash", "0").c_str());
    g_bank.cred = iniInt(save, L"gang", L"cred", 0);
    g_bank.lifetime = iniInt(save, L"gang", L"lifetime_cred", 0);
    g_bank.wars = iniInt(save, L"gang", L"wars_won", 0);
    // A save from before 0.6.0: the ranks are further apart now, and nobody goes back one for that.
    if (!fresh && iniInt(save, L"gang", L"format", 0) < 6) {
        CopyFileW(save.c_str(), (save + L".0.5.0.bak").c_str(), FALSE);
        int r = 0;
        for (int i = 0; i < 9; ++i)
            if (g_bank.lifetime >= kOldRankCred[i]) r = i;
        if (g_eco.ranks.size() == 9 && g_eco.ranks[size_t(r)].cred == kRankCred[r] && g_bank.lifetime < kRankCred[r]) {
            logf("lifetime cred %d -> %d: still %s", g_bank.lifetime, kRankCred[r], g_eco.ranks[size_t(r)].name.c_str());
            g_bank.lifetime = kRankCred[r];
        }
    }
    for (Turf& t : g_turfs)
        if (t.owner == kPlayerId) {
            std::string v = iniString(save, L"stash", widen(t.name).c_str(), "");
            if (v.empty() && !oldName(t.name).empty()) v = iniString(save, L"stash", widen(oldName(t.name)).c_str(), "");
            t.stash = std::max(0.f, float(atof(v.c_str())));
        }
    for (District& d : g_districts) {
        const auto f = split(iniString(save, L"districts", widen(d.name).c_str(), ""), ',');
        d.heat = std::clamp(float(atof(f[0].c_str())), 0.f, 100.f);
        d.paid = f.size() > 1 && f[1] == "1";
        if (f.size() > 2) d.respect = std::clamp(float(atof(f[2].c_str())), 0.f, 100.f);
        for (int i = 0; i < kRuleCount && f.size() > 3; ++i)
            if (f[3] == kRules[i].key) d.rule = i;
        d.hero = f.size() > 4 && f[4] == "1";
    }
    for (const Gang& g : g_gangs) g_standing[g.id] = std::clamp(iniInt(save, L"standing", widen(g.id).c_str(), 50), 0, 100);
    logf("bank: $%.0f, cred %d (lifetime %d)%s", g_bank.cash, g_bank.cred, g_bank.lifetime, fresh ? ", new game" : "");
}

// One of its four sections, or all of them (-1). Only what changed: a write takes 2 to 3 ms, so the main loop does one at a
// time instead of holding up a frame with all of them.
constexpr int kBankParts = 4;
void saveBank(int part) {
    static std::map<std::wstring, std::wstring> written;
    const std::wstring save = g_dataDir + L"\\save.ini";
    int n = 0;
    auto wanted = [&n, part] { return part < 0 || n++ == part; };
    // A section at a time: key by key, with a hundred turfs, would be a hundred writes of the whole file.
    auto section = [&save](const wchar_t* name, const std::vector<std::pair<std::string, std::string>>& values) {
        std::wstring all;
        for (const auto& v : values) all += widen(v.first) + L"=" + widen(v.second), all += L'\0';
        all += L'\0';
        const auto last = written.find(name);
        if (last != written.end() && last->second == all) return;
        if (WritePrivateProfileSectionW(name, all.c_str(), save.c_str())) written[name] = all;
    };
    if (wanted()) section(L"gang", {{"started", "1"},
                                    {"format", "6"},
                                    {"cash", std::to_string(int64_t(g_bank.cash))},
                                    {"cred", std::to_string(g_bank.cred)},
                                    {"wars_won", std::to_string(g_bank.wars)},
                                    {"lifetime_cred", std::to_string(g_bank.lifetime)}});
    std::vector<std::pair<std::string, std::string>> v;
    for (const Turf& t : g_turfs)
        if (t.owner == kPlayerId) v.push_back({t.name, std::to_string(int(t.stash))});
    if (wanted()) section(L"stash", v);
    v.clear();
    for (const auto& st : g_standing) v.push_back({st.first, std::to_string(st.second)});
    if (wanted()) section(L"standing", v);
    v.clear();
    for (const District& d : g_districts)
        if (d.heat > 0.f || d.paid || d.respect > 0.f)  // heat, paid, respect, rule, its legend joined
            v.push_back({d.name, std::to_string(int(std::lround(d.heat))) + ", " + std::to_string(int(d.paid)) + ", " +
                                     std::to_string(int(std::lround(d.respect))) + ", " + kRules[d.rule].key + ", " + std::to_string(int(d.hero))});
    if (wanted()) section(L"districts", v);
}

int rankIndex() {
    int r = 0;
    for (int i = 0; i < int(g_eco.ranks.size()); ++i)
        if (g_bank.lifetime >= g_eco.ranks[size_t(i)].cred) r = i;
    return r;
}
const Rank& rank() { return g_eco.ranks[size_t(rankIndex())]; }
bool g_underboss = false;  // you have one: one more along, lower wages (ranks.h)
int crewLimit() { return std::min(rank().crew + (g_underboss ? 1 : 0), g_cfg.crewMax); }

std::string money(double v) {
    char b[32];
    snprintf(b, sizeof(b), "%lld", (long long)std::llround(v));
    std::string s = b, out;
    const bool neg = !s.empty() && s[0] == '-';
    if (neg) s = s.substr(1);
    for (size_t i = 0; i < s.size(); ++i) {
        if (i && (s.size() - i) % 3 == 0) out += ',';
        out += s[i];
    }
    return (neg ? "-$" : "$") + out;
}

void addCash(double v, const char* why) {
    g_bank.cash += v;
    if (std::fabs(v) >= 1) logf("cash %+.0f (%s) -> %.0f", v, why, g_bank.cash);
}

// What you get is more with a name (the board, a district with the news on your side); returns how much it became.
int addCred(int v, const char* why) {
    if (v <= 0) return 0;
    static double rest = 0;  // so 15% more also counts for a kill worth 1
    const double more = double(v) * (1.0 + (has(node::WordOnTheStreet) ? 0.15 : 0.0) + (has(node::Legend) ? 0.25 : 0.0) +
                                     0.15 * double(g_perkPower[perk::Media])) + rest;
    v = int(more);
    rest = more - double(v);
    const int before = rankIndex();
    g_bank.cred += v;
    g_bank.lifetime += v;
    logf("cred +%d (%s) -> %d, lifetime %d", v, why, g_bank.cred, g_bank.lifetime);
    const int after = rankIndex();
    if (after > before) {
        const Rank& r = g_eco.ranks[size_t(after)];
        if (r.crew > g_eco.ranks[size_t(before)].crew) notifyf("Rank up: %s! Your crew can now be %d strong.", r.name.c_str(), r.crew);
        else notifyf("Rank up: %s!", r.name.c_str());
    }
    return v;
}
// Street cred you can spend goes down when you let something happen; your rank stays. Returns how much it cost.
int loseCred(int v, const char* why) {
    if (has(node::GoodPress)) v = (v + 1) / 2;
    v = std::min(v, g_bank.cred);
    if (v <= 0) return 0;
    g_bank.cred -= v;
    logf("cred -%d (%s) -> %d", v, why, g_bank.cred);
    return v;
}
float leaderIncome(const Turf& t);  // with the roster
#include "district.h"

int crewWages();
int wagesPerMinute() { return crewWages(); }

void sendWeakestHome();  // crew code, later in the file
int crewWages();
void creditKill(const Ped& victim);
int g_crewKills = 0;  // this war or attack: went down with a hit by your crew
void rosterWarEnd(bool won, int killed);

// Called every tick with the time since the last one. Income piles up in each of your turfs' stash; wages are paid
// from the bank every minute.
double g_wageClock = 0, g_lastWarning = -1e9, g_clock = 0;
float stashRoom(const Turf& t);
void bagmanMinute();  // these four: roots.h
void rootsMinute(int here);
namespace rob { void minute(int here); }
namespace hit { void minute(); void tick(); bool onFoot(); Ped nearest(const Vector3& at, float within); }  // robbery.h
void countEarned(Turf& t, double v);
void rootsHeld(Turf& t, bool fought);
void rootsLost(Turf& t);
void bossMinute();
void captainMinute();
int specSkill(int trade);          // both with the roster
void crewLoyalty(float points);
bool fighting();  // boss.h
constexpr int kUnpaidMinutes = 5;
void economyTick(double seconds, int here) {
    g_clock += seconds;
    for (Turf& t : g_turfs)
        if (t.owner == kPlayerId && !underAttack(int(&t - g_turfs.data()))) {  // no income while it's attacked
            const float rate = turfRate(t), room = stashRoom(t);
            if (t.stash < room) t.stash = std::min(room, t.stash + rate / 60.f * float(seconds));
        }
    if (here >= 0) {  // collect: stand in one of your turfs
        Turf& t = g_turfs[size_t(here)];
        if (t.owner == kPlayerId && t.stash >= 1.f) {
            const float whole = std::floor(t.stash), got = std::floor(whole * (1.f + kBooks[specSkill(spec::Books)]));
            t.stash -= whole;
            addCash(got, "turf stash");
            countEarned(t, double(got));
            if (got >= 25.f) notifyf("+%s collected from %s", money(got).c_str(), t.name.c_str());
        }
    }
    g_wageClock += seconds;
    if (g_wageClock >= 60.0) {
        g_wageClock -= 60.0;
        districtMinute();
        rootsMinute(here);
        rob::minute(here);
        hit::minute();
        bossMinute();
        bagmanMinute();
        captainMinute();
        const int wages = wagesPerMinute();
        static int unpaid = 0;  // minutes in a row
        if (wages > 0 && g_bank.cash < wages) {  // short: what lies in the stashes first, wherever that is
            double lent = 0;
            for (Turf& t : g_turfs) {
                if (!mine(t) || underAttack(int(&t - g_turfs.data()))) continue;
                const float take = std::floor(std::min(t.stash, float(std::ceil(wages - g_bank.cash - lent))));
                if (take > 0.f) t.stash -= take, lent += double(take);
            }
            if (lent > 0) addCash(lent, "stashes, for wages");
        }
        if (wages > 0 && g_bank.cash < wages && fighting()) {
            logf("wages wait: a fight is on");  // nobody talks about money now
        } else if (wages > 0) {
            addCash(-wages, "wages");
            if (g_bank.cash >= 0) unpaid = 0;
            if (g_bank.cash < 0) {
                g_bank.cash = 0;
                crewLoyalty(kLoyalUnpaid);
                if (++unpaid < kUnpaidMinutes) {
                    notifyf("You couldn't pay your crew. %d more minutes like this and somebody goes home.", kUnpaidMinutes - unpaid);
                } else {
                    unpaid = 0;
                    sendWeakestHome();
                }
            } else if (g_bank.cash < wages * 10.0 && g_clock - g_lastWarning > 300.0) {
                g_lastWarning = g_clock;
                notifyf("Money's running out: %s left, wages %s a minute. Collect from your turfs.",
                        money(g_bank.cash).c_str(), money(wages).c_str());
            }
        }
    }
}

// ---- Turf war -----------------------------------------------------------------------------------------------------
struct Defender {
    Ped ped;
    int blip = 0;
    std::string name;  // lieutenants have one
    bool down = false, recycle = false;
    Vector3 lastPos{};
    uint64_t farSince = 0, stillSince = 0;
    uint64_t downAt = 0, nextTask = 0;
};

struct War {
    bool on = false;
    int turf = -1;
    std::string gang;
    int toSpawn = 0, total = 0, killed = 0, wave = 1;
    Personality mood = Personality::Aggressive;  // the gang's personality, or this war's pick for an unpredictable one
    int spawnMs = 1500, health = 0, accuracy = 0;  // 0: the game's default
    bool lieutenantDown = false, lieutenantCame = false;
    uint64_t nextSpawn = 0, outsideSince = 0, startedAt = 0;
    bool spawning = false;
    int savedMaxWanted = -1;
    std::vector<Defender> defenders;
    int maxAlive = 4;  // at once
    bool forced = false;  // they started it: losing costs no street cred
} g_war;

std::vector<std::pair<Ped, uint64_t>> g_bodies;  // dead defenders, deleted a while after the war
std::map<int, uint64_t> g_turfCooldown;  // turf index -> no attack on it before this time
std::map<int, uint64_t> g_warCooldown;   // turf index -> no new war of yours for it before this time

// Defenders come in three waves: 30 %, 30 % and the rest, the lieutenant last. How many have come by the end of one.
constexpr int kWaves = 3;
int waveEnd(int wave) { return wave >= kWaves ? g_war.total : (g_war.total * 3 * wave + 9) / 10; }

int warWait(int turf) {  // seconds until you can go for this turf again
    const auto it = g_warCooldown.find(turf);
    return it == g_warCooldown.end() || now() >= it->second ? 0 : int((it->second - now()) / 1000) + 1;
}

int aliveDefenders() {
    int n = 0;
    for (const Defender& d : g_war.defenders) n += !d.down;
    return n;
}

// Combat attribute ids and the CombatMovement/Range/TargetLoss enums for this game build: Kerosene's table
// (builds/b1794606036.h, MIT), verified in game there.
namespace ca {
constexpr int AlwaysFight = 7, AlwaysFlee = 8, CanBeOverwhelmed = 15, CanCharge = 16, CanChaseTargetOnFoot = 17,
              DisableFleeFromCombat = 43, DisableReactToBuddyShot = 50, MaintainMinDistanceToTarget = 76,
              SwitchToAdvanceIfCantFindCover = 96, FriendlyBlocking = 113, DoDrivebys = 61, LeaveVehicles = 75,
              UseVehicle = 115;
constexpr int MoveWillAdvance = 2, RangeMedium = 1, RangeFar = 2, NeverLoseTarget = 1;
}  // namespace ca

void setupDefender(const Ped& p, const Gang& g, bool lieutenant) {
    // Come and get you: advance, charge, chase on foot, never give up on the target.
    PED::SET_PED_COMBAT_MOVEMENT(p, ca::MoveWillAdvance);
    PED::SET_PED_COMBAT_RANGE(p, ca::RangeMedium);
    PED::SET_PED_TARGET_LOSS_RESPONSE(p, ca::NeverLoseTarget);
    for (int f : {ca::CanCharge, ca::CanChaseTargetOnFoot, ca::SwitchToAdvanceIfCantFindCover})
        PED::SET_PED_COMBAT_ATTRIBUTES(p, f, TRUE);
    for (int f : {ca::AlwaysFlee, ca::MaintainMinDistanceToTarget, ca::CanBeOverwhelmed})
        PED::SET_PED_COMBAT_ATTRIBUTES(p, f, FALSE);
    const int health = lieutenant ? 500 : g_war.health, accuracy = lieutenant ? 60 : g_war.accuracy;
    if (health > 0) {
        ENTITY::SET_ENTITY_MAX_HEALTH(p, health);
        ENTITY::SET_ENTITY_HEALTH(p, health, Entity{}, FALSE, FALSE);
    }
    if (accuracy > 0) PED::SET_PED_ACCURACY(p, accuracy);
    if (!g.weapons.empty()) {
        const uint32_t w = g.weapons[size_t(irand(int(g.weapons.size())))];
        if (giveWeapon(p, w)) vh::invoke<void>(id::SET_CURRENT_PED_WEAPON, p, w, TRUE, 0, FALSE, FALSE, 0);
        else logf("weapon %08X refused", w);
    }
    vh::invoke<void>(id::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, p, TRUE);
    vh::invoke<void>(id::SET_PED_KEEP_TASK, p, TRUE);
    vh::invoke<void>(id::SET_PED_COMBAT_ATTRIBUTES, p, 7, TRUE);   // always fight (Leonida Undead)
    vh::invoke<void>(id::SET_PED_COMBAT_ATTRIBUTES, p, 43, TRUE);  // never flee from combat (Leonida Undead)
    vh::invoke<void>(id::SET_PED_COMBAT_ATTRIBUTES, p, 46, TRUE);  // always fights (Kerosene)
    vh::invoke<void>(id::SET_PED_FLEE_ATTRIBUTES, p, 0, FALSE);
    if (g_cfg.warNoPolice) LAW::_SET_PED_LAW_BEHAVIOUR(p, 0);  // as for the crew: the police leave them be
    vh::invoke<void>(id::TASK_COMBAT_PED, p, me(), 0u, 0, 0, 0);
}

// Where you look, as a heading in radians (0 = north, like headingTo).
float camHeading() { return CAM::GET_GAMEPLAY_CAM_ROT(2).z * 0.017453293f; }

// Street level at x, y: the top surface there, within 3 m of refZ. A roof, a balcony or a bridge above is higher, so
// it doesn't count (as Kerosene's bodyguards check).
bool streetLevel(Vector3* p, float refZ) {
    float gz;
    if (!groundZ(p->x, p->y, refZ + 40.f, &gz) || std::fabs(gz - refZ) > 3.f) return false;
    p->z = gz;
    return true;
}

// A spot for a defender: 30-50 m away, at street level, not far outside the turf (turfs can be small: defenders may
// come from just outside), and never behind you. First choice: ahead of you and out of sight (round a corner, behind a
// building); then ahead of you; then anywhere to your sides. Worker fiber.
bool defenderSpot(const Turf& t, const Vector3& at, Vector3* out) {
    const float look = camHeading();
    for (int tries = 0; tries < 36; ++tries) {
        const int phase = tries / 12;  // 0: ahead, unseen; 1: ahead; 2: ahead or to a side
        const float spread = phase < 2 ? 1.2f : 1.75f;  // about 70 or 100 degrees either way
        const float a = look + frand(-spread, spread), r = frand(30.f, 50.f);
        Vector3 p = vec(at.x - std::sin(a) * r, at.y + std::cos(a) * r, at.z);
        if (dist2d(p, t.center) > t.radius + 35.f) continue;
        if (!streetLevel(&p, at.z)) continue;
        if (phase == 0 && CAM::IS_SPHERE_VISIBLE(vec(p.x, p.y, p.z + 1.f), 1.f)) continue;
        *out = p;
        return true;
    }
    return false;
}

void spawnDefender() {
    g_war.spawning = true;
    post([] {
        const Gang* g = gangById(g_war.gang);
        if (!g_war.on || !g) { g_war.spawning = false; return; }
        const Turf& t = g_turfs[size_t(g_war.turf)];
        const Vector3 at = coords(me());
        Vector3 pos;
        if (!defenderSpot(t, at, &pos)) {
            g_war.nextSpawn = now() + 1000;
            g_war.spawning = false;
            return;
        }
        // the last one in is a lieutenant, if the gang has any
        const bool lieutenant = g_war.toSpawn == 1 && !g_war.lieutenantCame && !g->lieutenants.empty();
        const Person lt = lieutenant ? g->lieutenants[size_t(irand(int(g->lieutenants.size())))] : Person{};
        const std::string model = lieutenant ? lt.model : g->models[size_t(irand(int(g->models.size())))];
        Ped p;
        if (g_war.on && makePed(model, pos, headingTo(pos, at), &p)) {
            if (!g_war.on) {  // the war ended while the ped was being made
                deleteEntity(p);
                g_war.spawning = false;
                return;
            }
            setupDefender(p, *g, lieutenant);
            Defender d;
            d.ped = p;
            d.name = lt.name;
            if (lieutenant) {  // one per war, also when a stuck defender is sent back in last
                g_war.lieutenantCame = true;
                notifyf("%s's lieutenant %s shows up.", g->name.c_str(), lt.name.c_str());
            }
            d.blip = addPedBlip(p);
            d.nextTask = now() + 2500;
            g_war.defenders.push_back(d);
            --g_war.toSpawn;
            logf("defender %d/%d: %s at %.0f m", g_war.total - g_war.toSpawn, g_war.total, model.c_str(), dist2d(pos, at));
        }
        g_war.nextSpawn = now() + uint64_t(g_war.spawnMs);
        g_war.spawning = false;
    });
}

// Police during a war: none (cleared and kept away every tick); after it, some stars a few seconds later.
uint64_t g_policeAt = 0;
void holdPolice(bool on) {
    const Ped p = me();
    if (on) {
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p);
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p, TRUE);
        PLAYER::SET_POLICE_IGNORE_PLAYER(p, TRUE);
    } else {
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p, FALSE);
        PLAYER::SET_POLICE_IGNORE_PLAYER(p, FALSE);
    }
}
// The same while a turf of yours is attacked and for a while after (the last shots are still being reported). A war that
// starts in the middle takes the hold over, with the wanted limit to put back after it.
bool g_attackHold = false;
int g_attackMaxWanted = -1;
uint64_t g_attackCalmUntil = 0;
void holdForAttack(bool live) {
    const uint64_t t = now();
    if (live) g_attackCalmUntil = t + 15000;
    const bool want = g_cfg.warNoPolice && !g_war.on && t < g_attackCalmUntil;
    static uint64_t next = 0;
    if (want) {
        if (!g_attackHold) {
            g_attackHold = true, next = 0;
            g_attackMaxWanted = vh::invoke<int>(id::GET_MAX_WANTED_LEVEL);
            vh::invoke<void>(id::SET_MAX_WANTED_LEVEL, 0);
            logf("police held off during the attack (max wanted was %d)", g_attackMaxWanted);
        }
        if (t >= next) next = t + 500, holdPolice(true);
    } else if (g_attackHold) {
        g_attackHold = false;
        if (g_attackMaxWanted >= 0) vh::invoke<void>(id::SET_MAX_WANTED_LEVEL, g_attackMaxWanted);
        holdPolice(false);
        logf("police back");
    }
}
void policeTick() {
    if (!g_policeAt || now() < g_policeAt || g_attackHold) return;
    g_policeAt = 0;
    if (g_war.on || isDead(me())) return;
    if (vh::invoke<int>(id::GET_MAX_WANTED_LEVEL) <= 0) return;  // another mod keeps the police away: nobody calls them
    PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(me(), g_cfg.policeAfter);
    notifyf("Somebody called the cops about the shooting.");
}

void changeStanding(const std::string& gang, int delta, const char* why) {
    const Gang* g = gangById(gang);
    if (!g) return;
    const int before = standing(gang), after = std::clamp(before + delta, 0, 100);
    g_standing[gang] = after;
    logf("standing with %s %+d (%s) -> %d", g->name.c_str(), delta, why, after);
    if (std::string(standingName(before)) != standingName(after)) {
        if (after < kAtWar) notifyf("%s is at war with you: their people shoot on sight.", g->name.c_str());
        else notifyf("%s: %s.", g->name.c_str(), standingName(after));
    }
}

// How many come, between the gang's fewest and most: the most with a crew of three at rank 4 (or more
// of either), the fewest when you are on your own at the start.
int expectedForce(const Gang& g) {
    if (!g_cfg.scaleToCrew) return std::max(1, int(std::lround(float(g.warMax) * (has(node::Feared) ? 0.85f : 1.f))));
    const float t = std::clamp(float(2 * crewAlive() + rankIndex()) / 10.f, 0.f, 1.f);
    const float n = float(g.warMin) + t * float(g.warMax - g.warMin);
    return std::max(1, int(std::lround(n * (has(node::Feared) ? 0.85f : 1.f))));
}
int atOnce(const Gang& g) { return std::clamp(g.atOnce + g_cfg.maxAlive - 4, 1, 12); }  // max_alive moves all gangs
const char* forceName(const Gang& g) {
    const int f = g.warMax;
    return f <= 8 ? "small" : f <= 16 ? "average" : f <= 20 ? "strong" : "an army";
}
bool orderFight(const Ped& p, const Ped& target);  // below, with the attacks
void backupPeds(std::vector<Ped>& out);            // below, with the backup cars

// Sentries: a few of the owner's soldiers hanging around a rival turf you come near. They leave you alone until you
// start something (shoot at or near them, hit one, run one over); then the war for that turf starts and they fight in
// it as its first defenders.
std::vector<Ped> g_sentries;
std::vector<int> g_sentryBlips;  // one per sentry, in the gang's map colour
int g_sentryTurf = -1;
bool g_sentryAlarm = false;  // robbery.h: you held up a shop where their lookouts stand
bool g_sentrySpawning = false;
uint64_t g_sentryNext = 0;

void dropSentries() {
    for (Ped& s : g_sentries) deleteEntity(s);
    for (int& b : g_sentryBlips) removeBlip(b);
    g_sentries.clear();
    g_sentryAlarm = false;
    g_sentryBlips.clear();
    g_sentryTurf = -1;
}

int withTag(const Turf& t, int force);  // gang.h: fewer people where your tag is on the wall
int withShops(const Turf& t, int force);  // shopkeep.h: and where the businesses are with you
bool inGangColours();
void startWar(int turfIndex, bool forced = false) {
    Turf& t = g_turfs[size_t(turfIndex)];
    const Gang* g = gangById(t.owner);
    if (!g) return notifyf("Vice Wars: %s has no known gang", t.name.c_str());
    if (t.safe) return notifyf("Nobody fights over %s.", t.name.c_str());
    if (const int wait = warWait(turfIndex))
        return notifyf("They're all over %s after the last fight. Give it %d:%02d.", t.name.c_str(), wait / 60, wait % 60);
    g_war = War{};
    g_war.on = true;
    g_war.forced = forced;
    g_crewKills = 0;
    g_war.turf = turfIndex;
    g_war.gang = g->id;
    g_war.mood = g->personality == Personality::Unpredictable ? Personality(irand(4)) : g->personality;
    switch (g_war.mood) {
        case Personality::Aggressive: g_war.spawnMs = 900, g_war.accuracy = 45; break;    // fast and trigger-happy
        case Personality::Territorial: g_war.spawnMs = 1000; break;                       // quick to turn out
        case Personality::Business: g_war.health = 300, g_war.accuracy = 50; break;        // fewer, better paid
        case Personality::Expansive: g_war.spawnMs = 1200; break;
        default: break;
    }
    const int full = g->warMax;
    g_war.total = g_war.toSpawn = withShops(t, withTag(t, expectedForce(*g))) + std::max(0, t.stars - 3);  // a turf worth a lot is held by more
    if (now() < t.scaredUntil) g_war.total = g_war.toSpawn = std::max((g_war.total + 1) / 2, g_war.total - 2);  // you ran some of them off
    g_war.maxAlive = atOnce(*g);
    changeStanding(g->id, -10, "attacked");
    if (g_sentryTurf == turfIndex) {  // the sentries are its first defenders
        for (const Ped& s : g_sentries) {
            if (!exists(s)) continue;
            Defender d;
            d.ped = s;
            --g_war.toSpawn;
            if (isKilled(s)) {
                d.down = true, d.downAt = now();
                ++g_war.killed;
                addCred(g_eco.killCred, "kill");
            } else {
                TASK::CLEAR_PED_TASKS(s, FALSE, FALSE);  // done strolling
                setupDefender(s, *g, false);
                d.blip = addPedBlip(s);
                d.nextTask = now() + 2500;
            }
            g_war.defenders.push_back(d);
        }
        for (int& b : g_sentryBlips) removeBlip(b);  // they turn red
        g_sentries.clear();
        g_sentryBlips.clear();
        g_sentryTurf = -1;
    } else {
        dropSentries();
    }
    g_war.startedAt = now();
    g_war.nextSpawn = now() + 1500;
    if (g_cfg.warNoPolice) {
        g_war.savedMaxWanted = g_attackHold ? g_attackMaxWanted : vh::invoke<int>(id::GET_MAX_WANTED_LEVEL);
        g_attackHold = false, g_attackCalmUntil = 0;
        vh::invoke<void>(id::SET_MAX_WANTED_LEVEL, 0);
        holdPolice(true);
        g_policeAt = 0;
    }
    notifyf("War for %s! %s sends %d soldiers, in %d waves.", t.name.c_str(), g->name.c_str(), g_war.total, kWaves);
    bossSays(*g, g->linesStart, t.name);
    logf("=== war for %s against %s (%d defenders of %d, crew %d, %s, max wanted was %d) ===", t.name.c_str(),
         g->name.c_str(), g_war.total, full, crewAlive(), kPersonalityNames[int(g_war.mood)], g_war.savedMaxWanted);
}

extern int g_intel;
extern uint64_t g_lastAttackEnd, g_favourAt;  // attacks, below; boss.h
void endWar(bool won, const char* why) {
    if (!g_war.on) return;
    Turf& t = g_turfs[size_t(g_war.turf)];
    for (Defender& d : g_war.defenders) {
        removeBlip(d.blip);
        g_bodies.push_back({d.ped, now() + (d.down ? 15000 : 0)});  // the living go now, bodies in 15 s
    }
    if (g_war.savedMaxWanted >= 0) {
        vh::invoke<void>(id::SET_MAX_WANTED_LEVEL, g_war.savedMaxWanted);
        holdPolice(false);
        if (g_cfg.policeAfter > 0 && g_intel < 3 && !isDead(me())) g_policeAt = now() + 8000;
    }
    const std::string loser = ownerName(g_war.gang);
    const Gang* lg = gangById(g_war.gang);
    g_war.on = false;
    if (won) {
        g_lastAttackEnd = now();  // five minutes of peace to patch everybody up
        g_favourAt = std::max(g_favourAt, now() + 60000);
        g_turfCooldown[g_war.turf] = now() + 10 * 60000;  // time to post guards before anyone comes for it
        changeStanding(g_war.gang, -15, "turf taken");
        t.owner = kPlayerId;
        t.stash = 0.f;
        saveOwner(t);
        showTurf(t);
        addHeat(t.district, 6.f * g_eco.heatShare);
        const int bonus = g_bank.wars < int(g_eco.firstWarsBonus.size()) ? g_eco.firstWarsBonus[size_t(g_bank.wars)] : 0;
        ++g_bank.wars;
        const int cred = addCred(g_eco.warCred + g_eco.warCredPerDefender * g_war.total + bonus, "war won") + (inGangColours() ? addCred((g_eco.warCred + g_eco.warCredPerDefender * g_war.total + 5) / 10, "in your colours") : 0);
        const double loot = double(g_eco.lootPerDefender) * g_war.total;
        addCash(loot, "war loot");
        notifyf("%s is yours from %s! +%d cred, +%s loot. Turfs held: %d/%zu", t.name.c_str(), loser.c_str(), cred,
                money(loot).c_str(), playerTurfCount(), g_turfs.size());
        if (lg) bossSays(*lg, lg->linesWon, t.name);
        updateDistricts(true);
    } else {
        const int lost = g_war.forced ? 0 : loseCred(g_eco.loseWar, "war lost");
        notifyf("War for %s lost: %s.%s", t.name.c_str(), why, lost ? (" -" + std::to_string(lost) + " street cred.").c_str() : "");
        g_warCooldown[g_war.turf] = now() + uint64_t(g_cfg.warCooldown) * 60000;
        if (lg && strcmp(why, "you gave up") != 0) bossSays(*lg, lg->linesLost, t.name);
    }
    rosterWarEnd(won, g_war.killed);
    if (g_crewKills > 0) notifyf("Your crew helped take down %d of them.", g_crewKills);
    logf("=== war for %s %s (%s), %d of %d killed, %d with the crew, %.0f s ===", t.name.c_str(), won ? "won" : "lost", why,
         g_war.killed, g_war.total, g_crewKills, double(now() - g_war.startedAt) / 1000.0);
}

void updateWar() {
    const uint64_t t = now();
    const Ped p = me();
    if (!g_war.on) return;
    const Turf& turf = g_turfs[size_t(g_war.turf)];
    if (isDead(p)) return endWar(false, "you died");
    if (g_cfg.warNoPolice) {  // the game can raise it again (a crime seen nearby): keep it at zero
        static uint64_t nextHold = 0;
        if (t >= nextHold) nextHold = t + 500, holdPolice(true);
    }
    const Vector3 at = coords(p);
    if (dist2d(at, turf.center) > turf.radius + 25.f) {
        if (!g_war.outsideSince) g_war.outsideSince = t;
        if (float(t - g_war.outsideSince) / 1000.f > g_cfg.leaveSeconds) return endWar(false, "you left the turf");
    } else {
        g_war.outsideSince = 0;
    }
    std::vector<Ped> backup;
    backupPeds(backup);
    for (Defender& d : g_war.defenders) {
        if (d.down) continue;
        if (isKilled(d.ped)) {
            d.down = true;
            d.downAt = t;
            ++g_war.killed;
            addCred(g_eco.killCred, "kill");
            creditKill(d.ped);
            if (!d.name.empty()) {
                g_war.lieutenantDown = true;
                notifyf("Lieutenant %s is down!", d.name.c_str());
                addCred(5, "lieutenant");
            }
            removeBlip(d.blip);
            continue;
        }
        // Stuck or lost: a defender that stays far away (70 m+) for 20 s, or doesn't move for 25 s while 30 m+
        // away, is taken away and comes back near you.
        {
            const Vector3 pos = coords(d.ped);
            const float away = dist2d(pos, at);
            if (away > 70.f) { if (!d.farSince) d.farSince = t; } else d.farSince = 0;
            if (dist2d(pos, d.lastPos) > 2.f || away < 30.f) d.lastPos = pos, d.stillSince = t;
            if (!d.stillSince) d.stillSince = t;
            if ((d.farSince && t - d.farSince > 20000) || t - d.stillSince > 25000) {
                logf("defender recycled (%.0f m away, %s)", away, d.farSince ? "far" : "stuck");
                d.recycle = true;
                continue;
            }
        }
        if (t >= d.nextTask) {
            d.nextTask = t + 2500;
            // The nearest of you and your crew. Defenders ignore events, so they only fight who they are told to.
            const Vector3 dp = coords(d.ped);
            Ped target = p;
            float best = dist2d(dp, at);
            for (const CrewMember& c : g_crew) {
                if (c.deadAt || !exists(c.ped)) continue;
                const float cd = dist2d(dp, coords(c.ped));
                if (cd + 5.f < best) best = cd, target = c.ped;  // you stay the target unless a recruit is clearly closer
            }
            for (const Ped& b : backup) {
                const float bd = dist2d(dp, coords(b));
                if (bd + 5.f < best) best = bd, target = b;
            }
            orderFight(d.ped, target);  // given every time, the order itself kept them standing still (test 037)
        }
    }
    for (size_t i = g_war.defenders.size(); i-- > 0;) {
        Defender& d = g_war.defenders[i];
        if (!d.recycle) continue;
        removeBlip(d.blip);
        deleteEntity(d.ped);
        g_war.defenders.erase(g_war.defenders.begin() + long(i));
        ++g_war.toSpawn;  // comes back near you
    }
    // The next wave: when this one is all in and at most one of it is still up, after a breather.
    const int came = g_war.total - g_war.toSpawn;
    if (g_war.toSpawn > 0 && g_war.wave < kWaves && !g_war.spawning && came >= waveEnd(g_war.wave) && aliveDefenders() <= 1) {
        while (g_war.wave < kWaves && came >= waveEnd(g_war.wave)) ++g_war.wave;
        g_war.nextSpawn = t + 7000;
        logf("wave %d of %d: %d more", g_war.wave, kWaves, waveEnd(g_war.wave) - came);
        for (const CrewMember& c : g_crew)  // they patch themselves up
            if (c.deadAt == 0 && exists(c.ped) && !isKilled(c.ped))
                ENTITY::SET_ENTITY_HEALTH(c.ped, ENTITY::GET_ENTITY_MAX_HEALTH(c.ped, FALSE), Entity{}, FALSE, FALSE);
        notifyf("%s wave coming. Catch your breath.", g_war.wave == kWaves ? "Last" : "Next");
    }
    if (g_war.toSpawn > 0 && came < waveEnd(g_war.wave) && !g_war.spawning && aliveDefenders() < g_war.maxAlive &&
        t >= g_war.nextSpawn)
        spawnDefender();
    if (g_war.toSpawn <= 0 && !g_war.spawning && aliveDefenders() == 0) endWar(true, "all defenders down");
}

void spawnSentries(int turfIndex) {
    g_sentrySpawning = true;
    g_sentryTurf = turfIndex;
    post([turfIndex] {
        const Turf& t = g_turfs[size_t(turfIndex)];
        const Gang* g = gangById(t.owner);
        const int want = g ? std::clamp((g->defenders + 2) / 3, 4, 6) : 0;  // at least 4, a third of the defenders
        const float refZ = coords(me()).z;
        for (int n = 0, tries = 0; g && n < want && tries < want * 10 && g_sentryTurf == turfIndex && !g_war.on; ++tries) {
            const float a = frand(0.f, 6.2831853f), r = t.radius * frand(0.15f, 0.7f);
            Vector3 pos = vec(t.center.x - std::sin(a) * r, t.center.y + std::cos(a) * r, refZ);
            if (!streetLevel(&pos, refZ)) continue;
            Ped s;
            if (!makePed(g->models[size_t(irand(int(g->models.size())))], pos, frand(0.f, 6.2831853f), &s)) continue;
            if (g_sentryTurf != turfIndex || g_war.on) {  // you left, or a war started meanwhile
                deleteEntity(s);
                break;
            }
            if (!g->weapons.empty()) giveWeapon(s, g->weapons[size_t(irand(int(g->weapons.size())))]);
            vh::invoke<void>(id::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, s, TRUE);  // no fleeing from a car horn
            vh::invoke<void>(id::SET_PED_KEEP_TASK, s, TRUE);
            TASK::TASK_WANDER_IN_AREA(s, t.center, t.radius * 0.6f, 2.f, 8.f, FALSE);
            g_sentries.push_back(s);
            g_sentryBlips.push_back(addPedBlip(s, g->style.c_str()));
            ++n;
        }
        logf("%zu sentries of %s in %s", g_sentries.size(), g ? g->name.c_str() : "?", t.name.c_str());
        g_sentrySpawning = false;
    });
}

void sentryTick() {
    static uint64_t nextHeal = now() + 240000;  // standing heals by 1 every 4 minutes, up to 50
    if (now() >= nextHeal) {
        nextHeal = now() + 240000;
        for (auto& st : g_standing)
            if (st.second < 50) ++st.second;
    }
    if (g_war.on || g_sentrySpawning) return;
    const Ped p = me();
    if (isDead(p)) return;
    const Vector3 at = coords(p);
    if (g_sentryTurf >= 0) {
        const Turf& t = g_turfs[size_t(g_sentryTurf)];
        if (t.owner == kPlayerId || dist2d(at, t.center) - t.radius > 150.f) return dropSentries();
        // Trouble: one hit, down or knocked over near you, or you shooting close to one; at war, just coming close.
        const bool shooting = PED::IS_PED_SHOOTING(p) != FALSE;
        const bool atWar = standing(t.owner) < kAtWar;
        for (const Ped& s : g_sentries) {
            if (!exists(s)) continue;
            const float d = dist2d(coords(s), at);
            const bool hurt = ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(s, p, TRUE, FALSE) || isKilled(s);
            const bool seen = atWar && d < 30.f && dist2d(at, t.center) < t.radius + 15.f;  // not for driving by
            const bool alarm = g_sentryAlarm && d < 80.f;
            if (hurt || seen || alarm || (shooting && d < 40.f) || (d < 12.f && PED::IS_PED_RAGDOLL(s))) {
                const Gang* g = gangById(t.owner);
                g_sentryAlarm = false;
                if (alarm && !hurt) notifyf("%s's lookouts saw you rob their shop. They open fire!", g ? g->name.c_str() : "A rival");
                else if (seen && !hurt) notifyf("%s's people know your face. They open fire!", g ? g->name.c_str() : "A rival");
                else notifyf("You started trouble on %s's turf.", g ? g->name.c_str() : "a rival");
                logf("sentry triggered the war (%s)", hurt ? "hurt" : alarm ? "held up their shop" : shooting ? "shots" : "knocked over");
                if (alarm && !hurt) return startWar(g_sentryTurf, true);
                return startWar(g_sentryTurf, seen && !hurt);
            }
        }
        return;
    }
    if (now() < g_sentryNext) return;
    g_sentryNext = now() + 3000;
    if (ENTITY::GET_ENTITY_SPEED(p) > 20.f) return;  // racing past: the next turf is seconds away in the city
    int best = -1;
    float bestGap = 60.f;  // within 60 m of a rival turf's edge
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        const Turf& t = g_turfs[i];
        if (t.owner == kPlayerId || t.safe || !gangById(t.owner) || warWait(int(i)) || now() < t.scaredUntil) continue;
        const float gap = dist2d(at, t.center) - t.radius;
        if (gap < bestGap) bestGap = gap, best = int(i);
    }
    if (best >= 0) spawnSentries(best);
}

void clearBodies(bool all) {
    const uint64_t t = now();
    for (size_t i = 0; i < g_bodies.size();) {
        if (all || t >= g_bodies[i].second) {
            deleteEntity(g_bodies[i].first);
            g_bodies.erase(g_bodies.begin() + long(i));
        } else {
            ++i;
        }
    }
}


// Some seats are on the outside: in test 043 two of the crew lay on the roof of a minivan, and one never got off it again.
// Which ones those are the game doesn't say, so it shows from where somebody's head is next to yours. (Somebody in a car is said
// to be where the car is: test 045.) When that can't be measured, only the first three seats count, or all of a pickup's. Kept
// for each model.
std::map<uint64_t, std::set<int>> g_outsideSeats;
bool outsideSeat(const Ped& p, const Ped& driver, const Vehicle& veh, int seat) {
    const Vector3 mid = coords(veh);  // our own sums: the native for this gives 0, 0, 0 (test 044)
    const float c = std::cos(heading(veh)), s = std::sin(heading(veh));
    auto seen = [&](const Vector3& w) { return vec((w.x - mid.x) * c + (w.y - mid.y) * s, (w.y - mid.y) * c - (w.x - mid.x) * s, w.z - mid.z); };
    auto head = [&](const Ped& who) {  // a bone is called by the hash of its name
        const int bone = PED::GET_PED_BONE_INDEX(who, int(joaat("skel_head")));
        return bone < 0 ? vec(0, 0, -100.f) : seen(ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(who, bone));
    };
    const Vector3 a = head(p), b = head(driver);
    auto sits = [](const Vector3& h) { return std::fabs(h.x) < 3.f && std::fabs(h.y) < 6.f && h.z > -1.f && h.z < 4.f && std::fabs(h.x) + std::fabs(h.y) > 0.1f; };
    const bool measured = sits(a) && sits(b);
    static const std::set<uint64_t> pickups = [] {
        std::set<uint64_t> keys;
        for (const char* m : kPickups) keys.insert({modelKey(m), uint64_t(uint32_t(modelKey(m))), uint64_t(joaat(m))});  // whichever the game answers with
        return keys;
    }();
    const uint64_t model = vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, veh);
    const bool bed = pickups.count(model) && (measured ? b.y - a.y > 1.3f : seat > 2);  // in the back of a pickup: where a crew belongs
    const bool outside = !bed && (measured ? a.z - b.z > 0.4f || std::fabs(a.x) - std::fabs(b.x) > 0.45f || a.y - b.y > 1.f : seat > 2);  // above you, beside the car, on the hood (a Toros, test 046)
    logf("seat %d of %llX: %.2f, %.2f, %.2f from the car, you %.2f, %.2f, %.2f%s%s", seat, (unsigned long long)model, a.x, a.y, a.z, b.x, b.y, b.z, measured ? "" : " (not measured)", outside ? ": on the outside, not that one" : bed ? ": in the bed" : "");
    return outside;
}
void offTheCar(const Ped& p, const Vector3& to) {  // at once
    TASK::CLEAR_PED_TASKS_IMMEDIATELY(p, FALSE, FALSE);
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(p, to, FALSE, FALSE, FALSE, 0.f);
}
// Out of the car first, and no other order until they are: told to fight in the same moment they stayed in their seats and were
// shot there (test 042). True as long as it isn't out.
Vector3 slotPos(const Ped& m, int slot);
bool gettingOut(CrewMember& c, const Ped& m, uint64_t t) {
    if (!PED::IS_PED_IN_ANY_VEHICLE(c.ped, FALSE, FALSE, FALSE) && !PED::GET_VEHICLE_PED_IS_USING(c.ped, FALSE).valid()) {
        if (c.outSince) logf("crew %d: out of the car in %.1f s", c.rid, double(t - c.outSince) / 1000.0), c.outSince = 0, c.following = false;
        c.riding = false;
        return false;
    }
    if (!c.outSince) c.outSince = t;
    if (PED::IS_PED_GROUP_MEMBER(c.ped, PED::GET_PED_GROUP_INDEX(m), FALSE)) PED::REMOVE_PED_FROM_GROUP(c.ped);
    if (t - c.outSince < 3500) {
        if (c.outSince == t || t - c.outAsked > 1800) c.outAsked = t, TASK::TASK_LEAVE_ANY_VEHICLE(c.ped, 0, 0);
    } else {  // stuck in there: next to you
        logf("crew %d: can't get out of the car, put next to you", c.rid);
        offTheCar(c.ped, slotPos(m, c.slot));
    }
    c.riding = c.following = false;
    c.target = Entity{};
    c.nextTask = t + 250;
    return true;
}

// ---- Crew ---------------------------------------------------------------------------------------------------------
// Recruits on your side, after Kerosene's bodyguards (MIT): your relationship group (and home group, as the game
// puts peds back in their own), no damage from your group, no law role, members of your ped group. Re-applied every
// couple of seconds, as game scripts reset peds. They follow you in formation, ride along in your vehicle's free
// seats, and in a turf war each one fights the defender nearest to it.
const float kCrewSlots[7][2] = {{-1.4f, -1.2f}, {1.4f, -1.2f}, {-2.4f, -2.6f}, {2.4f, -2.6f}, {0.f, -3.0f}, {-3.4f, -0.2f}, {3.4f, -0.2f}};

// ---- Roster -------------------------------------------------------------------------------------------------------
// Everyone in your gang, also those not with you: hired at a tier your rank unlocks, levelled up by fighting, kitted
// out at the armory, and posted: following you (paid a wage), in reserve (home, unpaid) or guarding one of your turfs
// (unpaid). Someone who goes down goes to hospital for a few minutes. Kept in TurfWar\crew.txt.
struct Tier {
    const char* name;
    node::Id need;  // on the unlock board
    int cost, wage, health, accuracy, weapon;  // weapon: index in kWeapons
    const char* blurb;
};
const Tier kTiers[] = {
    {"Rookie", node::None, 300, 2, 250, 40, 1, "Fresh off the corner. Cheap, eager, not much of a shot."},
    {"Soldier", node::Soldiers, 900, 4, 400, 52, 3, "Has been in a few fights and walked away from them."},
    {"Enforcer", node::Enforcers, 2500, 7, 540, 63, 6, "Collects debts. Doesn't flinch when the shooting starts."},
    {"Hitter", node::Hitters, 6000, 12, 700, 74, 5, "A professional. Takes the hard corners first."},
    {"Made Man", node::MadeMen, 15000, 20, 900, 84, 11, "Loyal to the end, and very hard to kill."},
};
constexpr int kTierCount = int(sizeof(kTiers) / sizeof(kTiers[0]));
struct Gear {
    const char* name;
    uint32_t hash;
    int grade, price;  // grade: what it takes to open it (weaponNode) and to make it standard (kitCred)
};
node::Id weaponNode(int grade) {
    static const node::Id need[] = {node::None, node::StreetGuns, node::CloseQuarters, node::HeavyHitters, node::Military, node::Military};
    return need[std::clamp(grade, 0, 5)];
}
const Gear kWeapons[] = {
    {"Baseball Bat", 0x29E48687, 0, 50},
    {"Scorpio Nipper .38", 0xA0F6D6A7, 0, 150},
    {"Duke 1922 Pistol", 0x63701876, 0, 250},
    {"Hawk & Little .38", 0xB0942FB7, 1, 300},
    {"Klose K17", 0x5875B5DC, 1, 450},
    {"Shrewsbury Hobo Shotgun", 0xF6A49C8C, 2, 1000},
    {"Vom Feuer VF5 SMG", 0x9B877501, 2, 1200},
    {"Schlamm DW-9 SMG", 0x42A2194A, 3, 1500},
    {"Mason & Keen Shortstraw", 0xDD26FA33, 3, 1800},
    {"Girardi Super400", 0xA4C51AAE, 4, 2200},
    {"Kozlov KZ-59", 0x5DD5E66D, 4, 3500},
    {"Duke 556 Assault Rifle", 0x298D4E30, 5, 5000},
};
constexpr int kWeaponCount = int(sizeof(kWeapons) / sizeof(kWeapons[0]));
struct Vest {
    const char* name;
    int grade, price, health;  // this build has no armour native: a vest is extra health
};
const Vest kVests[] = {{"No vest", 0, 0, 0}, {"Light vest", 1, 400, 60}, {"Street plate", 3, 1200, 130}, {"Heavy plate", 5, 3000, 220}};
node::Id vestNode(int grade) { return grade <= 0 ? node::None : grade < 3 ? node::LightVests : grade < 5 ? node::StreetPlates : node::HeavyPlates; }
constexpr int kVestCount = int(sizeof(kVests) / sizeof(kVests[0]));
struct Trait {
    const char* name;
    const char* text;
};
enum { SteadyHands, Tough, Loyal, Hothead, Lucky, FastLearner, kTraitCount };
const Trait kTraits[kTraitCount] = {{"Steady hands", "+10 aim"},
                                    {"Tough", "+25% health"},
                                    {"Loyal", "half the wage, loyalty grows faster"},
                                    {"Hothead", "charges in, +5 aim"},
                                    {"Lucky", "out of hospital twice as fast"},
                                    {"Fast learner", "+50% experience"}};
struct Look {
    const char* name;
    std::vector<std::string> models;
};
const Look kLooks[] = {
    {"Street", {"g_m_m_fap_00", "g_m_m_fap_01", "g_m_m_fap_02", "g_f_m_fap_02"}},
    {"Corner boys", {"g_m_m_cashcity_00", "g_f_m_cashcity_00"}},
    {"Bikers", {"g_m_m_kingfishers_00", "g_f_m_kingfishers_00"}},
    {"Suits", {"g_m_m_italian_mafia_00", "g_m_m_italian_mafia_01", "g_m_m_italian_mafia_02", "a_f_m_aa_corporate_formal_mixed_high_00"}},
    {"Cartel", {"g_m_m_coa_cartel_00", "g_m_m_guardia_00", "g_f_m_guardia_00"}},
    {"Security", {"g_m_m_penthouse_security_00", "g_m_m_penthouse_security_01", "s_f_x_aa_privatesecurityhighend_00", "s_f_x_di_privatesecurity_00"}},
    {"Islanders", {"g_m_m_san4san_00", "g_f_m_san4san_00"}},
    {"Mara", {"g_m_m_m7mara_00", "g_m_m_m7mara_01", "g_f_m_m7mara_00"}},
    {"Koltan", {"g_m_m_koltandassoc_00", "g_f_m_koltandassoc_00"}},
    {"Black Moth", {"g_m_m_polillanegra_00", "g_m_m_polillanegra_01", "g_f_m_polillanegra_00"}},
};
constexpr int kLookCount = int(sizeof(kLooks) / sizeof(kLooks[0]));
const char* const kMenNames[] = {"Dre", "Manny", "Tito", "Rico", "Junior", "Kev", "Ray", "Benny", "Nando", "Shay", "Gio",
                                 "Moe", "Tre", "Zeke", "Dom", "Nico", "Jojo", "Pete", "Andre", "Ty", "Rocco"};
const char* const kWomenNames[] = {"Tasha", "Keisha", "Lupe", "Yaya", "Luz", "Carmen", "Fern", "Shay", "Jojo", "Rosa", "Nia",
                                   "Marisol", "Inez", "Bianca", "Dee", "Yolanda"};
const char* const kNicknames[] = {"Smoke", "Dash", "Pooch", "Lefty", "Ghost", "Biscuit", "Tank", "Sly", "Ace",
                                  "Static", "Hollywood", "Slim", "Bones", "Peanut", "Trigger", "Mouse", "Duke", "Cricket"};
const char* const kLastNames[] = {"Alvarez", "Brooks", "Cruz", "Dixon", "Esposito", "Flores", "Grant", "Huerta",
                                  "Jenkins", "Lopez", "Mendez", "Nash", "Ortiz", "Price", "Reyes", "Santos", "Tate",
                                  "Vega", "Wade", "Young", "Pike", "Duval", "Marsh", "Coleman"};
template <size_t N>
const char* pick(const char* const (&list)[N]) { return list[irand(int(N))]; }

struct Recruit {
    int id = 0;
    std::string name, model, post = "follow";  // post: follow, reserve, or the name of the turf it guards
    int tier = 0, trait = 0, level = 1, xp = 0, kills = 0, wars = 0, weapon = 1, vest = 0;
    int hospital = 0;  // seconds until it's back
    float loyalty = 0.f;    // grows while they walk with you (kLoyalty)
    int rank = 0;           // in your gang (kCrewRanks)
    int job = -1, jobLeft = 0, jobLead = 0, rest = 0;  // on a job (kJobs): seconds to go, who leads it; lying low afterwards
    enum Mood { Unasked, Asked, Push, Back } jobMood = Unasked;  // the leader's call halfway
    int spec = spec::None;  // the trade they learned (kSpecs)
    std::vector<uint32_t> sold;  // a dealer: the weapons you bought from them once; free from them after that (ammo isn't)
};
std::vector<Recruit> g_roster;
int g_nextRecruitId = 1;
int rosterMax() { return has(node::BiggerGang) ? 24 : 16; }
int guardSlots() { return 3 + int(perkPower(perk::Barracks)); }
struct Kit {
    int weapon = -1, vest = 0;  // what new hires get (-1: the tier's own weapon)
} g_kit;
int g_look = 0;  // how new hires dress

Recruit* recruitById(int id) {
    for (Recruit& r : g_roster)
        if (r.id == id) return &r;
    return nullptr;
}
int xpToNext(int level) { return 100 * level; }
int loyaltyLevel(const Recruit& r) {
    int l = 0;
    while (l + 1 < kLoyaltyLevels && r.loyalty >= float(kLoyalty[l + 1].from)) ++l;
    return l;
}
int tradeSkill(const Recruit& r) { return std::max(1, loyaltyLevel(r) - 1); }  // 1 to 3
int specSkill(int trade) {  // of the best one who walks with you and is up; 0: nobody
    int best = 0;
    for (const CrewMember& c : g_crew)
        if (c.deadAt == 0)
            if (const Recruit* r = recruitById(c.rid))
                if (r->spec == trade) best = std::max(best, tradeSkill(*r));
    return best;
}
int memberHealth(const Recruit& r) {
    float h = float(kTiers[r.tier].health) * (1.f + 0.06f * float(r.level - 1));
    if (r.trait == Tough) h *= 1.25f;
    h *= 1.f + kLoyalty[loyaltyLevel(r)].health + kCrewRanks[r.rank].health;
    return int(h) + kVests[r.vest].health;
}
int memberAccuracy(const Recruit& r) {
    int a = kTiers[r.tier].accuracy + 2 * (r.level - 1) + kLoyalty[loyaltyLevel(r)].aim;
    if (r.trait == SteadyHands) a += 10;
    if (r.trait == Hothead) a += 5;
    return std::min(a, 95);
}
int memberWage(const Recruit& r) {
    const int w = std::max(1, int(std::lround(float(kTiers[r.tier].wage + r.level / 3) * kLoyalty[loyaltyLevel(r)].wage * (1.f + 0.2f * float(r.rank)))));
    return r.trait == Loyal ? (w + 1) / 2 : w;
}
std::string memberTitle(const Recruit& r) { return std::string(r.rank ? kCrewRanks[r.rank].name : kTiers[r.tier].name) + " " + r.name; }
float leaderIncome(const Turf& t) {  // what the best one on guard there adds, as a share; and your tag on the wall
    float best = 0.f;
    for (const Recruit& r : g_roster)
        if (r.rank >= RankLieutenant && r.post == t.name && r.hospital == 0) best = std::max(best, kCrewRanks[r.rank].income);
    return best + (t.tagged ? 0.05f : 0.f);
}
int kitPrice() { return gearPrice((g_kit.weapon >= 0 ? kWeapons[g_kit.weapon].price : 0) + kVests[g_kit.vest].price); }

int guardsPosted(const std::string& turf) {
    int n = 0;
    for (const Recruit& r : g_roster) n += r.post == turf && r.hospital == 0;
    return n;
}
// Someone went down: how long that takes and what it costs, which is paid here. Returns the bill.
int toHospital(Recruit& r) {
    float s = r.trait == Lucky ? 150.f : 300.f, bill = 150.f;
    if (has(node::Medic)) s *= 0.5f, bill *= 0.5f;
    if (perkPower(perk::Hospital) > 0.f) s *= 0.5f, bill = 0.f;
    s *= 1.f - 0.12f * bestRacket(racket::Clinic);
    if (const int skill = specSkill(spec::Medic)) s *= kMedic[skill - 1].hospital;
    r.hospital = std::max(30, int(s));
    const int pays = int(std::clamp(g_bank.cash, 0.0, double(bill)));  // never more than you have
    if (pays > 0) addCash(-pays, "hospital");
    return pays;
}

void findUnderboss() {
    g_underboss = std::any_of(g_roster.begin(), g_roster.end(), [](const Recruit& r) { return r.rank == RankUnderboss && r.hospital == 0; });
}
void saveRoster() {
    if (FILE* f = _wfopen((g_dataDir + L"\\crew.txt").c_str(), L"w")) {
        fprintf(f, "# Vice Wars crew: id | name | model | post | tier | trait | level | xp | kills | wars | weapon | vest | hospital s | loyalty | trade | rank | job, s left, leader, call, s of rest | weapons sold once\n");
        for (const Recruit& r : g_roster) {
            std::string sold;
            for (const uint32_t w : r.sold) {
                char h[12];
                snprintf(h, sizeof(h), "%s%08X", sold.empty() ? "" : " ", w);
                sold += h;
            }
            fprintf(f, "%d | %s | %s | %s | %d | %d | %d | %d | %d | %d | %d | %d | %d | %.1f | %s | %d | %d %d %d %d %d | %s\n", r.id, r.name.c_str(),
                    r.model.c_str(), r.post.c_str(), r.tier, r.trait, r.level, r.xp, r.kills, r.wars, r.weapon, r.vest,
                    r.hospital, double(r.loyalty), r.spec >= 0 ? kSpecs[r.spec].key : "-", r.rank, r.job, r.jobLeft, r.jobLead, int(r.jobMood), r.rest,
                    sold.empty() ? "-" : sold.c_str());
        }
        fclose(f);
    }
    findUnderboss();
    const std::wstring save = g_dataDir + L"\\save.ini";
    WritePrivateProfileStringW(L"crew", L"kit_weapon", std::to_wstring(g_kit.weapon).c_str(), save.c_str());
    WritePrivateProfileStringW(L"crew", L"kit_vest", std::to_wstring(g_kit.vest).c_str(), save.c_str());
    WritePrivateProfileStringW(L"crew", L"look", std::to_wstring(g_look).c_str(), save.c_str());
}
void saveCrewCount() { saveRoster(); }

bool isWoman(const std::string& model) { return model.find("_f_") != std::string::npos; }  // a_f_y_..., g_f_m_...
// A name that goes with the model: in test 041 a Carmen with a late husband turned out to be an old man.
const char* firstName(const std::string& model) { return isWoman(model) ? pick(kWomenNames) : pick(kMenNames); }
// -1: a man's name, 1: a woman's, 0: either, or one you made up yourself.
int nameSays(const std::string& name) {
    const std::string first = name.substr(0, name.find(' '));
    const auto in = [&](const auto& list) { return std::any_of(std::begin(list), std::end(list), [&](const char* n) { return first == n; }); };
    return int(in(kWomenNames)) - int(in(kMenNames));
}
std::string randomName(const std::string& model) {
    const std::string first = firstName(model), last = pick(kLastNames);
    if (irand(3) == 0) return first + " \"" + pick(kNicknames) + "\" " + last;
    return first + " " + last;
}
std::string lookModel(int look) {
    const Look& l = kLooks[std::clamp(look, 0, kLookCount - 1)];
    return l.models[size_t(irand(int(l.models.size())))];
}
std::string lookModel(int look, const std::string& name) {  // one that goes with the name, when this look has any
    std::vector<std::string> fits;
    for (const std::string& m : kLooks[std::clamp(look, 0, kLookCount - 1)].models)
        if (nameSays(name) == 0 || (nameSays(name) > 0) == isWoman(m)) fits.push_back(m);
    return fits.empty() ? lookModel(look) : fits[size_t(irand(int(fits.size())))];
}

Recruit newRecruit(int tier) {
    Recruit r;
    r.id = g_nextRecruitId++;
    r.model = lookModel(g_look);
    r.name = randomName(r.model);
    r.tier = tier;
    r.trait = irand(kTraitCount);
    if (has(node::BootCamp)) r.level = 3;
    r.weapon = g_kit.weapon >= 0 ? g_kit.weapon : kTiers[tier].weapon;
    r.vest = g_kit.vest;
    return r;
}

void loadRoster() {
    const std::wstring save = g_dataDir + L"\\save.ini";
    g_kit.weapon = std::clamp(iniInt(save, L"crew", L"kit_weapon", -1), -1, kWeaponCount - 1);
    g_kit.vest = std::clamp(iniInt(save, L"crew", L"kit_vest", 0), 0, kVestCount - 1);
    g_look = std::clamp(iniInt(save, L"crew", L"look", 0), 0, kLookCount - 1);
    g_roster.clear();
    if (FILE* f = _wfopen((g_dataDir + L"\\crew.txt").c_str(), L"r")) {
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            if (line[0] == '#') continue;
            const std::vector<std::string> v = splitTrim(line, '|');
            if (v.size() < 13) continue;
            Recruit r;
            r.id = atoi(v[0].c_str()), r.name = v[1], r.model = v[2], r.post = v[3];
            for (int look = 0; look < kLookCount && v.size() < 14; ++look) {  // before 0.6 names and models were drawn apart
                const std::vector<std::string>& in = kLooks[look].models;
                if (nameSays(r.name) == 0 || (nameSays(r.name) > 0) == isWoman(r.model)) break;
                if (std::find(in.begin(), in.end(), r.model) != in.end()) r.model = lookModel(look, r.name);
            }
            if (!guardable(r.post)) r.post = newName(r.post);
            if (r.post != "follow" && !guardable(r.post)) r.post = "reserve";
            r.tier = std::clamp(atoi(v[4].c_str()), 0, kTierCount - 1);
            r.trait = std::clamp(atoi(v[5].c_str()), 0, kTraitCount - 1);
            r.level = std::clamp(atoi(v[6].c_str()), 1, 10), r.xp = atoi(v[7].c_str()), r.kills = atoi(v[8].c_str());
            r.wars = atoi(v[9].c_str()), r.weapon = std::clamp(atoi(v[10].c_str()), 0, kWeaponCount - 1);
            r.vest = std::clamp(atoi(v[11].c_str()), 0, kVestCount - 1), r.hospital = std::max(0, atoi(v[12].c_str()));
            // From before loyalty: what they went through with you counts, up to just below Ride or die.
            r.loyalty = v.size() > 13 ? float(atof(v[13].c_str())) : float(std::min(kLoyalty[3].from - 1, 12 * r.wars + r.kills));
            if (!(r.loyalty >= 0.f && r.loyalty < 1e6f)) r.loyalty = 0.f;
            for (int s = 0; v.size() > 14 && s < spec::Count; ++s)
                if (v[14] == kSpecs[s].key) r.spec = s;
            if (v.size() > 15) r.rank = std::clamp(atoi(v[15].c_str()), 0, kCrewRankCount - 1);
            if (const std::vector<std::string> j = v.size() > 16 ? splitTrim(v[16], ' ') : std::vector<std::string>{}; j.size() == 5) {
                r.job = std::clamp(atoi(j[0].c_str()), -1, kJobCount - 1), r.jobLeft = std::clamp(atoi(j[1].c_str()), 0, 3600), r.jobLead = atoi(j[2].c_str());
                r.jobMood = Recruit::Mood(std::clamp(atoi(j[3].c_str()), 0, 3)), r.rest = std::clamp(atoi(j[4].c_str()), 0, kJobRest);
            }
            if (v.size() > 17)
                for (const std::string& h : splitTrim(v[17], ' '))
                    if (h != "-" && !h.empty()) r.sold.push_back(uint32_t(strtoul(h.c_str(), nullptr, 16)));
            g_nextRecruitId = std::max(g_nextRecruitId, r.id + 1);
            g_roster.push_back(r);
        }
        fclose(f);
    } else {  // a save from before the roster: as many rookies as the crew count
        const int n = std::clamp(int(GetPrivateProfileIntW(L"crew", L"count", 0, save.c_str())), 0, 7);
        for (int i = 0; i < n; ++i) g_roster.push_back(newRecruit(0));
        if (n) saveRoster();
    }
    findUnderboss();
    logf("roster: %zu (kit %d/%d, look %s)", g_roster.size(), g_kit.weapon, g_kit.vest, kLooks[g_look].name);
}

int followersLive() {
    int n = 0;
    for (const CrewMember& c : g_crew) n += c.here() && c.rid >= 0;
    return n;
}
int crewWages() {
    int w = 0;
    for (const CrewMember& c : g_crew)
        if (c.deadAt == 0)
            if (const Recruit* r = recruitById(c.rid)) w += memberWage(*r);
    if (g_underboss) w = int(std::lround(float(w) * 0.9f));
    if (perkPower(perk::OldMoney) > 0.f) w = int(std::lround(float(w) * (1.f - 0.25f * perkPower(perk::OldMoney))));
    return w;
}

// Stats and gear on a live ped of this recruit.
void applyRecruit(const Ped& p, const Recruit& r) {
    const int hp = memberHealth(r);
    ENTITY::SET_ENTITY_MAX_HEALTH(p, hp);
    ENTITY::SET_ENTITY_HEALTH(p, hp, Entity{}, FALSE, FALSE);
    PED::SET_PED_ACCURACY(p, memberAccuracy(r));
    PED::SET_PED_SHOOT_RATE(p, 200 + 50 * r.tier);  // 100 is the game's usual
    uint32_t w = kWeapons[r.weapon].hash;
    bool armed = giveWeapon(p, w);
    if (!armed) {  // a weapon the game refuses: the .38 every rookie gets, so nobody fights bare-handed
        logf("%s: %s refused, a .38 instead", r.name.c_str(), kWeapons[r.weapon].name);
        w = kWeapons[1].hash;
        armed = giveWeapon(p, w);
    }
    if (armed) vh::invoke<void>(id::SET_CURRENT_PED_WEAPON, p, w, TRUE, 0, FALSE, FALSE, 0);
}

// Loyalty, up or down. A step up shows on the live ped (health, aim), and loyaltyNews tells you.
std::vector<std::pair<int, int>> g_loyaltyUp;  // recruit, new level
void addLoyalty(Recruit& r, float points) {
    const int before = loyaltyLevel(r);
    if (points < 0.f && before >= kLoyaltyLevels - 1) return;  // family is for good
    if (points < 0.f) points = std::max(points, float(kLoyalty[before].from) - r.loyalty);  // what they reached, they keep
    if (points > 0.f && r.trait == Loyal) points *= 1.5f;
    r.loyalty = std::max(0.f, r.loyalty + points);
    const int after = loyaltyLevel(r);
    if (after == before) return;
    logf("loyalty: %s is now %s (%.0f)", r.name.c_str(), kLoyalty[after].name, r.loyalty);
    if (after < before) return;
    g_loyaltyUp.push_back({r.id, after});
    for (const CrewMember& c : g_crew)
        if (c.rid == r.id && c.deadAt == 0 && exists(c.ped)) applyRecruit(c.ped, r);
}
void crewLoyalty(float points) {  // everyone with you who is up
    for (const CrewMember& c : g_crew)
        if (c.deadAt == 0)
            if (Recruit* r = recruitById(c.rid)) addLoyalty(*r, points);
}

// A recruit ignores what happens around it (you aiming at it, a stray shot, a gunfight nearby) and does only what we
// tell it; it holds fire while you are in its line, and never flees.
//
// How it fights: the chase style of Kerosene Bodyguards Plus (atatotata, MIT; attribute and float ids as they read them from this
// build): go at the target and shoot from some 20 m, no sitting behind cover, no backing off. Before 0.5.0 the crew had
// no movement set and range "far": it sat behind cars, out of range with a shotgun (tests 036-038).
void hardenCrew(const Ped& p, bool hothead = false) {
    PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, TRUE);
    PED::SET_PED_KEEP_TASK(p, TRUE);
    PED::SET_PED_COMBAT_ABILITY(p, 2);
    PED::SET_PED_COMBAT_MOVEMENT(p, ca::MoveWillAdvance);
    PED::SET_PED_COMBAT_RANGE(p, 3);
    PED::SET_PED_TARGET_LOSS_RESPONSE(p, ca::NeverLoseTarget);
    for (int f : {7, 43, 38, 42, 48, 50, 54, 23, 115, 75, 61, 127, 113, 17}) PED::SET_PED_COMBAT_ATTRIBUTES(p, f, TRUE);
    for (int f : {8, 15, 19, 25, 64, 65, 76, 78, 80, 90, 96, 102, 122, 123, 124, 144, 145, 161, 13, 22})
        PED::SET_PED_COMBAT_ATTRIBUTES(p, f, FALSE);
    PED::SET_PED_COMBAT_ATTRIBUTES(p, ca::CanCharge, hothead);
    static const std::pair<int, float> floats[] = {{8, 0.f},   {7, 0.f},   {69, 0.f},  {12, 0.f},       {44, 2.f},      {48, -1.f},
                                                   {50, -1.f}, {55, 20.f}, {30, 80.f}, {61, 100000.f}, {62, 100000.f}};
    for (const auto& f : floats) PED::SET_COMBAT_FLOAT(p, f.first, f.second);
}

// join: also into your ped group (out of a fight only: the group's follow task cancels combat, per Kerosene).
void makeOurs(const Ped& p, bool join = true) {
    const Ped m = me();
    LAW::_SET_PED_LAW_BEHAVIOUR(p, 0);
    const Hash side = PED::GET_PED_RELATIONSHIP_GROUP_HASH(m);
    if (side) {
        PED::SET_PED_RELATIONSHIP_GROUP_HASH(p, side);
        PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(p, side);
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(p, FALSE, side);
    }
    const Entity group = PED::GET_PED_GROUP_INDEX(m);
    if (join && group.valid()) {
        PED::SET_PED_AS_GROUP_MEMBER(p, group);
        PED::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(p, group, FALSE);  // the game's catch-up pop looks like a respawn
    }
}

int freeSlot() {
    for (int s = 0; s < 7; ++s) {
        bool used = false;
        for (const CrewMember& c : g_crew) used = used || (c.here() && c.slot == s);
        if (!used) return s;
    }
    return 0;
}

Vector3 slotPos(const Ped& m, int slot) {
    const Vector3 at = coords(m);
    const float h = heading(m), rx = kCrewSlots[slot][0], fy = kCrewSlots[slot][1];
    // right = (cos h, sin h), forward = (-sin h, cos h)
    Vector3 p = vec(at.x + std::cos(h) * rx - std::sin(h) * fy, at.y + std::sin(h) * rx + std::cos(h) * fy, at.z);
    float gz;
    if (groundZ(p.x, p.y, at.z + 3.f, &gz) && std::fabs(gz - at.z) < 4.f) p.z = gz;
    return p;
}

// Brings a recruit into the world beside you, following. Worker fiber.
std::vector<int> g_spawning;  // recruits being made
bool inBackup(int rid);        // on its way, or here, in a backup car
void dropFromBackup(int rid);  // and out of it
bool isLive(int rid) {
    if (inBackup(rid)) return true;
    for (const CrewMember& c : g_crew)
        if (c.rid == rid && c.here()) return true;
    return std::find(g_spawning.begin(), g_spawning.end(), rid) != g_spawning.end();
}
void spawnFollower(int rid) {
    if (isLive(rid)) return;
    g_spawning.push_back(rid);
    ++g_crewPending;
    post([rid] {
        auto done = [rid] {
            g_spawning.erase(std::remove(g_spawning.begin(), g_spawning.end(), rid), g_spawning.end());
            --g_crewPending;
        };
        const Recruit* r = recruitById(rid);
        if (!r) return done();
        const std::string model = r->model;
        const Ped m = me();
        const int slot = freeSlot();
        Vector3 pos = slotPos(m, slot);
        pos.x += frand(-0.5f, 0.5f);
        Ped p;
        if (!makePed(model, pos, heading(m), &p)) {
            logf("couldn't bring %s (%s)", r->name.c_str(), model.c_str());
            return done();
        }
        r = recruitById(rid);  // the roster may have changed meanwhile
        if (!r || r->post != "follow" || r->hospital > 0) {
            deleteEntity(p);
            return done();
        }
        applyRecruit(p, *r);
        hardenCrew(p, r->trait == Hothead);
        PED::SET_PED_FLEE_ATTRIBUTES(p, 0, FALSE);
        makeOurs(p);
        CrewMember c;
        c.ped = p;
        c.rid = rid;
        c.model = model;
        c.slot = slot;
        c.joinedAt = now();
        c.blip = vh::invoke<int>(id::BLIP_ADD_FOR_COORDS, joaat("blip_style_companion"), coords(p));
        if (blipOk(c.blip)) {
            const int got = vh::invoke<int>(id::BLIP_SET_ATTACHED, c.blip, p, int(0x48C76438u), 0, TRUE);
            if (got != 0 && got != -1) c.blip = got;
            vh::invoke<void>(id::SET_BLIP_SPRITE, c.blip, joaat("blip_npc"), FALSE);
            vh::invoke<uint64_t>(id::SET_BLIP_SCALE, c.blip, 0.7f);
            track(c.blip);
        } else {
            c.blip = 0;
        }
        g_crew.push_back(c);
        logf("%s joins you (slot %d)", memberTitle(*r).c_str(), slot);
        done();
    });
}

// Takes a recruit's ped out of the world (it went to reserve, to guard a turf, or was kicked out).
void dropGuard(int rid);
void unspawn(int rid) {
    dropGuard(rid);
    for (size_t i = g_crew.size(); i-- > 0;)
        if (g_crew[i].rid == rid) {
            removeBlip(g_crew[i].blip);
            deleteEntity(g_crew[i].ped);
            g_crew.erase(g_crew.begin() + long(i));
        }
}

// Everyone posted to follow you who isn't in hospital comes along, up to your rank's crew size.
void ensureFollowers() {
    int room = crewLimit() - followersLive() - g_crewPending;
    for (const Recruit& r : g_roster) {
        if (room <= 0) break;
        if (r.post != "follow" || r.hospital > 0 || isLive(r.id)) continue;
        spawnFollower(r.id);
        --room;
    }
}

int followersPosted() {
    int n = 0;
    for (const Recruit& r : g_roster) n += r.post == "follow";
    return n;
}

void hire(int tier) {
    const Tier& t = kTiers[tier];
    if (!has(t.need)) return notifyf("%s: first on the unlock board, under Crew.", t.name);
    if (int(g_roster.size()) >= rosterMax()) return notifyf("Your gang is full (%d). Kick someone out first.", rosterMax());
    const int price = t.cost + kitPrice();
    if (g_bank.cash < price)
        return notifyf("%s costs %s with the standard kit; you have %s", t.name, money(price).c_str(), money(g_bank.cash).c_str());
    addCash(-price, "hire");
    Recruit r = newRecruit(tier);
    r.post = followersPosted() < crewLimit() ? "follow" : "reserve";
    g_roster.push_back(r);
    saveRoster();
    notifyf("%s joined %s (%s, %s).", memberTitle(r).c_str(), g_cfg.playerGang.c_str(), kTraits[r.trait].name,
            r.post == "follow" ? "with you" : "in reserve: you can't take more along");
    ensureFollowers();
}

void setPost(int rid, const std::string& post) {
    Recruit* r = recruitById(rid);
    if (!r || r->post == post) return;
    if (r->job >= 0) return notifyf("%s is on a job.", r->name.c_str());
    if (post == "follow" && followersPosted() >= crewLimit())
        return notifyf("You can take %d along as %s. Send someone home first.", crewLimit(), rank().name.c_str());
    if (safeTurf(post)) return notifyf("%s is safe: no guards needed.", post.c_str());
    if (post != "follow" && post != "reserve") {
        int n = 0;
        for (const Recruit& o : g_roster) n += o.post == post;
        if (n >= guardSlots()) return notifyf("%s has %d guards already", post.c_str(), guardSlots());
    }
    dropFromBackup(rid);
    r->post = post;
    unspawn(rid);
    saveRoster();
    if (post == "follow") ensureFollowers();
    const std::string where = post == "follow" ? "with you" : post == "reserve" ? "goes home" : "guards " + post;
    notifyf("%s %s.", r->name.c_str(), where.c_str());
}

void fire(int rid) {
    const Recruit* r = recruitById(rid);
    if (!r) return;
    notifyf("%s is out of the gang.", r->name.c_str());
    unspawn(rid);
    dropFromBackup(rid);
    g_roster.erase(std::remove_if(g_roster.begin(), g_roster.end(), [rid](const Recruit& x) { return x.id == rid; }),
                   g_roster.end());
    saveRoster();
}

// Experience, and a level up (better health and aim) on the live ped too.
void addXp(Recruit& r, int xp) {
    float f = r.trait == FastLearner ? 1.5f : 1.f;
    if (has(node::OldHeads)) f *= 1.5f;
    f *= 1.f + 0.25f * perkPower(perk::Veterans);
    if (const int skill = specSkill(spec::Coach))
        for (const CrewMember& c : g_crew)
            if (c.rid == r.id && c.deadAt == 0) f *= 1.f + 0.25f * float(skill);
    const float more = float(xp) * f;  // what's left over is a chance of one more
    xp = int(more) + (frand(0.f, 1.f) < more - float(int(more)) ? 1 : 0);
    r.xp += xp;
    while (r.level < 10 && r.xp >= xpToNext(r.level)) {
        r.xp -= xpToNext(r.level);
        ++r.level;
        notifyf("%s is now level %d.", r.name.c_str(), r.level);
        for (const CrewMember& c : g_crew)
            if (c.rid == r.id && c.deadAt == 0) applyRecruit(c.ped, r);
    }
}

int wholeGangXp(int xp) {  // the fight club: everyone who isn't with you
    int n = 0;
    for (Recruit& r : g_roster)
        if (r.post != "follow" && r.hospital == 0 && r.level < 10) addXp(r, xp), ++n;
    static int minutes = 0;
    if (n && ++minutes % 5 == 0) saveRoster();
    return n;
}

int backupKiller(const Ped& victim);
void backupWarXp(int xp);
// A defender went down: the crew member who hit it gets the kill.
void creditKill(const Ped& victim) {  // anyone of yours who hit the victim
    for (const CrewMember& c : g_crew) {
        if (c.deadAt || !exists(c.ped)) continue;
        if (ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(victim, c.ped, TRUE, FALSE)) {
            if (Recruit* r = recruitById(c.rid)) ++r->kills, addXp(*r, 12);
            ++g_crewKills;
            return;
        }
    }
    if (const int by = backupKiller(victim)) {
        if (Recruit* r = recruitById(by)) ++r->kills, addXp(*r, 12);
        ++g_crewKills;
    }
}

// After a war, everyone who came along and is still standing gains experience.
void rosterWarEnd(bool won, int killed) {
    for (const CrewMember& c : g_crew) {
        if (c.deadAt) continue;
        if (Recruit* r = recruitById(c.rid)) ++r->wars, addXp(*r, (won ? 40 : 15) + killed * 2);
    }
    backupWarXp((won ? 40 : 15) + killed * 2);
    crewLoyalty(won ? kLoyalWon : kLoyalLost);
    saveRoster();
}

void promote(int rid) {
    Recruit* r = recruitById(rid);
    if (!r || r->tier + 1 >= kTierCount) return;
    const Tier& next = kTiers[r->tier + 1];
    if (r->level < 5) return notifyf("%s needs level 5 to be promoted", r->name.c_str());
    if (!has(next.need)) return notifyf("%s: first on the unlock board, under Crew.", next.name);
    const int price = next.cost / 2;
    if (g_bank.cash < price) return notifyf("The promotion costs %s", money(price).c_str());
    addCash(-price, "promotion");
    ++r->tier;
    r->level = 1, r->xp = 0;
    for (const CrewMember& c : g_crew)
        if (c.rid == rid && c.deadAt == 0) applyRecruit(c.ped, *r);
    saveRoster();
    notifyf("%s is promoted to %s.", r->name.c_str(), next.name);
}

// The armory: a weapon or a vest for one recruit, or (rid 0) the standard kit, which costs street cred to set.
int kitCred(int grade) { return 5 + 5 * grade; }
void buyWeapon(int rid, int w) {
    const Gear& g = kWeapons[w];
    if (!has(weaponNode(g.grade))) return notifyf("%s: first on the unlock board, under Weapons.", g.name);
    if (rid == 0) {
        if (g_kit.weapon == w) return;
        const int cred = kitCred(g.grade);
        if (g_bank.cred < cred) return notifyf("Making it standard costs %d street cred; you have %d", cred, g_bank.cred);
        g_bank.cred -= cred;
        g_kit.weapon = w;
        saveRoster();
        return notifyf("Standard kit: %s (-%d cred). Every hire pays %s more for it.", g.name, cred, money(gearPrice(g.price)).c_str());
    }
    Recruit* r = recruitById(rid);
    if (!r || r->weapon == w) return;
    if (g_bank.cash < gearPrice(g.price)) return notifyf("%s costs %s", g.name, money(gearPrice(g.price)).c_str());
    addCash(-gearPrice(g.price), "weapon");
    r->weapon = w;
    for (const CrewMember& c : g_crew)
        if (c.rid == rid && c.deadAt == 0) applyRecruit(c.ped, *r);
    saveRoster();
    notifyf("%s now carries a %s.", r->name.c_str(), g.name);
}
void buyVest(int rid, int v) {
    const Vest& g = kVests[v];
    if (!has(vestNode(g.grade))) return notifyf("%s: first on the unlock board, under Weapons.", g.name);
    if (rid == 0) {
        if (g_kit.vest == v) return;
        const int cred = kitCred(g.grade);
        if (g_bank.cred < cred) return notifyf("Making it standard costs %d street cred; you have %d", cred, g_bank.cred);
        g_bank.cred -= cred;
        g_kit.vest = v;
        saveRoster();
        return notifyf("Standard kit: %s (-%d cred).", g.name, cred);
    }
    Recruit* r = recruitById(rid);
    if (!r || r->vest == v) return;
    if (g_bank.cash < gearPrice(g.price)) return notifyf("%s costs %s", g.name, money(gearPrice(g.price)).c_str());
    addCash(-gearPrice(g.price), "vest");
    r->vest = v;
    for (const CrewMember& c : g_crew)
        if (c.rid == rid && c.deadAt == 0) applyRecruit(c.ped, *r);
    saveRoster();
    notifyf("%s wears a %s.", r->name.c_str(), g.name);
}

void newLook(int rid) {
    Recruit* r = recruitById(rid);
    if (!r) return;
    const bool woman = isWoman(r->model);  // whatever you call them
    for (int tries = 0; tries < 20; ++tries)
        if (r->model = lookModel(g_look); isWoman(r->model) == woman) break;
    saveRoster();
    if (r->post == "follow") unspawn(rid), ensureFollowers();
    notifyf("%s changes clothes.", r->name.c_str());
}

// Broke: the least valuable follower walks out.
void sendWeakestHome() {  // nobody ever leaves the gang over money: they sit at home until you call them again
    int worst = -1, worstScore = 1 << 30;
    for (const Recruit& r : g_roster) {
        if (r.post != "follow" || r.hospital > 0 || loyaltyLevel(r) >= kLoyaltyLevels - 1 || r.rank >= RankCaptain) continue;  // family and captains stay
        const int score = r.rank * 150 + r.tier * 100 + r.level;
        if (score < worstScore) worstScore = score, worst = r.id;
    }
    if (worst < 0) return;
    const std::string name = recruitById(worst)->name;
    setPost(worst, "reserve");
    notifyf("%s goes home until there's money again. Still yours: call them back from the roster.", name.c_str());
}

// Hospital countdown, guards at their turf while you're near, and the followers you should have. Once a second.
struct Guard {
    int rid;  // in the roster; -1: one of the turf's own men (security level 2 and up, build.h)
    Ped ped;
    size_t turf;
    int muscle = -1;  // which of the turf's own men
};
std::vector<Guard> g_guards;
bool doorSpot(const Turf& t, float refZ, Vector3* pos, Vector3* hang);  // spots.h
void dropGuard(int rid) {  // off their post now, not at the next look round: nobody is in two places
    for (size_t i = g_guards.size(); i-- > 0;)
        if (g_guards[i].rid == rid && g_guards[i].muscle < 0) {
            if (g_guards[i].ped.valid()) deleteEntity(g_guards[i].ped);
            g_guards.erase(g_guards.begin() + long(i));
        }
}
void jobTick();  // ranks.h
void rankTick();
void rosterTick() {
    static uint64_t next = 0;
    if (now() < next) return;
    next = now() + 1000;
    bool changed = false;
    for (Recruit& r : g_roster)
        if (r.hospital > 0 && --r.hospital == 0) notifyf("%s is out of hospital.", r.name.c_str()), changed = true;
    if (changed) saveRoster();
    jobTick();
    rankTick();
    if (isDead(me())) return;
    static int seconds = 0;
    if (++seconds >= 60) {  // another minute at your side
        seconds = 0;
        crewLoyalty(kLoyalMinute);
        if (!g_crew.empty()) saveRoster();
    }
    ensureFollowers();
    const Vector3 at = coords(me());
    for (size_t i = g_guards.size(); i-- > 0;) {
        Guard& gd = g_guards[i];
        if (!gd.ped.valid() || gd.muscle >= 0) continue;  // being made, or not in the roster
        Recruit* r = recruitById(gd.rid);
        const Turf& t = g_turfs[gd.turf];
        const bool down = exists(gd.ped) && isKilled(gd.ped);
        if (down && r) {
            const int bill = toHospital(*r);
            notifyf("%s went down guarding %s: hospital, %s.", r->name.c_str(), t.name.c_str(), money(bill).c_str());
            saveRoster();
        } else if (r && r->post == t.name && t.owner == kPlayerId && dist2d(at, t.center) < 260.f && exists(gd.ped)) {
            continue;
        }
        if (exists(gd.ped) && !down) deleteEntity(gd.ped);
        g_guards.erase(g_guards.begin() + long(i));
    }
    for (size_t ti = 0; ti < g_turfs.size(); ++ti) {
        const Turf& t = g_turfs[ti];
        if (t.owner != kPlayerId || dist2d(at, t.center) > 200.f) continue;
        for (const Recruit& r : g_roster) {
            if (r.post != t.name || r.hospital > 0 || inBackup(r.id)) continue;
            bool there = false;
            for (const Guard& gd : g_guards) there = there || gd.rid == r.id;
            if (there) continue;
            g_guards.push_back({r.id, Ped{}, ti, -1});
            const int rid = r.id;
            post([rid, ti] {
                const Recruit* rr = recruitById(rid);
                const Turf& tt = g_turfs[ti];
                auto drop = [rid, ti] {
                    for (size_t k = 0; k < g_guards.size(); ++k)
                        if (g_guards[k].rid == rid && g_guards[k].turf == ti && !g_guards[k].ped.valid()) return void(g_guards.erase(g_guards.begin() + long(k)));
                };
                if (!rr) return drop();
                const float a = frand(0.f, 6.2831853f), d = tt.radius * frand(0.1f, 0.5f);
                Vector3 pos = vec(tt.center.x - std::sin(a) * d, tt.center.y + std::cos(a) * d, coords(me()).z), hang = tt.center;
                float roam = tt.radius * 0.5f;
                if (doorSpot(tt, coords(me()).z, &pos, &hang)) roam = 4.f;  // at the door of one of its businesses
                else if (!streetLevel(&pos, pos.z)) pos = vec(tt.center.x, tt.center.y, coords(me()).z);
                Ped p;
                if (!makePed(rr->model, pos, frand(0.f, 6.2831853f), &p)) return drop();
                rr = recruitById(rid);
                for (Guard& gd : g_guards)
                    if (gd.rid == rid && gd.turf == ti && !gd.ped.valid() && rr) {
                        gd.ped = p;
                        applyRecruit(p, *rr);
                        hardenCrew(p, rr->trait == Hothead);
                        makeOurs(p, false);  // not in your ped group: its follow task would pull them off their post
                        TASK::TASK_WANDER_IN_AREA(p, hang, roam, 2.f, 10.f, FALSE);
                        return;
                    }
                deleteEntity(p);  // no longer wanted
            });
        }
    }
}

// ---- Pushback: raids and drive-bys on your turfs ------------------------------------------------------------------
// Now and then a rival comes for one of your turfs: the worse your standing with it and the more turfs you hold, the
// more often. A raid tries to take the turf: if its people hold it for two minutes (no guards standing, you not
// there), it's theirs. A drive-by is a hit and run: it takes half the stash. Intel, bought in the menu, warns you one
// or two minutes ahead and puts a red dot on the map. Near the turf it is fought out for real (your guards, your crew
// and you against their people); far away, it's decided on strength: your guards against theirs.
struct IntelLevel {
    const char* name;
    int rank, cash, cred, warnSeconds;
    const char* text;
};
const IntelLevel kIntel[] = {
    {"No intel", 0, 0, 0, 0, "You hear about an attack when the shooting starts."},
    {"Lookouts", 1, 2000, 10, 60, "Kids on bikes watch the streets: a warning a minute ahead."},
    {"Informant", 3, 6000, 25, 120, "Someone inside talks: two minutes ahead, who and how many."},
    {"Police scanner", 5, 15000, 50, 120, "Two minutes ahead, and nobody calls the cops after your wars."},
};
constexpr int kIntelCount = int(sizeof(kIntel) / sizeof(kIntel[0]));
int g_intel = 0;

// How a car of ours is being driven: see driveTo.
struct Drive {
    int way = 0, tried = 0;
    bool going = false;    // it got going
    uint64_t orderAt = 0;  // the last driving order, and where the car was then
    Vector3 from{};
};

struct Attack {
    enum Phase { None, Warning, Live, Away } phase = None;
    int turf = -1, size = 0, spawned = 0, down = 0, spotMisses = 0;
    std::string gang;
    bool raid = true;
    uint64_t startsAt = 0, endsAt = 0, holdSince = 0, nextSpawn = 0, nextOrders = 0, nextBack = 0;
    int dot = 0;
    bool spawning = false;
    std::vector<Ped> people;
    std::vector<Ped> fallen;  // counted as down
    // A drive-by's car. In: on its way; Through: slow past the turf, shooting; Out: off at speed; Stopped: it's
    // wrecked, stuck or without its driver, and they go on on foot. The driver is people[0].
    enum CarStage { NoCar, In, Through, Out, Stopped } stage = NoCar;
    Vehicle car;
    int carBlip = 0, carMisses = 0;
    std::vector<int> dots;  // map dots on the people on foot, in the order of people (0: none)
    bool onFoot = false;    // no car could be had: they come on foot
    bool passed = false;    // it got to the turf
    bool tellsDriveable = false, roaming = false, reordered = false;
    Vector3 via{}, out{};   // the road at the turf, and the one it leaves by
    float nearest = 1e9f;
    uint64_t stageAt = 0, carAt = 0, stillSince = 0;
    Drive drive;
    bool reclaim = false;   // one of the raids to take a district back from you
    bool showedUp = false;  // you were there to fight
    bool neighbours = false;  // people from the neighbourhood came out to help
} g_attack;
constexpr uint64_t kCalmStart = 3 * 60000;  // no attack right after a start or a load (test 042: one at once)
uint64_t g_nextAttackRoll = 0, g_lastAttackEnd = 0;

// The old owners of a district you run, coming for it together: a few raids in a row, until they're through or they've had
// enough.
struct Reclaim {
    int district = -1, left = 0, total = 0, held = 0;
    uint64_t nextAt = 0;
} g_reclaim;
void wreckTurf(Turf& t);  // build.h

void loadIntel() { g_intel = std::clamp(iniInt(g_dataDir + L"\\save.ini", L"defense", L"intel", 0), 0, kIntelCount - 1); }
void buyIntel(int level) {
    const IntelLevel& l = kIntel[level];
    if (level != g_intel + 1) return;
    if (rankIndex() < l.rank) return notifyf("%s: unlocked at %s", l.name, g_eco.ranks[size_t(l.rank)].name.c_str());
    if (g_bank.cash < l.cash || g_bank.cred < l.cred)
        return notifyf("%s costs %s and %d street cred", l.name, money(l.cash).c_str(), l.cred);
    addCash(-l.cash, "intel");
    g_bank.cred -= l.cred;
    g_intel = level;
    WritePrivateProfileStringW(L"defense", L"intel", std::to_wstring(g_intel).c_str(), (g_dataDir + L"\\save.ini").c_str());
    notifyf("Intel: %s. %s", l.name, l.text);
}

bool underAttack(int turf) { return g_attack.phase >= Attack::Live && g_attack.turf == turf; }

// Your guards posted to this turf and not in hospital, as a strength.
int guardPower(const std::string& turf, int* count) {
    int power = 0, n = 0;
    for (const Recruit& r : g_roster)
        if (r.post == turf && r.hospital == 0) power += 10 * (r.tier + 1) + 2 * r.level + kVests[r.vest].health / 20 + kCrewRanks[r.rank].guard, ++n;
    if (count) *count = n;
    return power;
}

// Fight orders that don't cut into a fight that's going on: a new target, or the same one again only when the ped hasn't
// fired or moved for 6 s (IS_PED_IN_COMBAT says no even while they shoot). Standing idle after an order, it runs to
// its target first: it may not know a way to a shot. True when an idle ped was given its order again.
struct FightOrder {
    Ped ped, target;
    uint64_t at = 0, shotAt = 0, runUntil = 0;
    int idle = 0;
    Vector3 pos{};
};
std::vector<FightOrder> g_orders;
bool orderFight(const Ped& p, const Ped& target) {
    FightOrder* o = nullptr;
    for (FightOrder& x : g_orders)
        if (x.ped == p) o = &x;
    if (!o) {
        g_orders.push_back({});
        o = &g_orders.back();
        o->ped = p;
    }
    const Vector3 at = coords(p);
    const uint64_t t = now();
    bool again = false;
    if (o->target == target) {
        if (t - o->at < 6000) return false;
        const bool busy = t - o->shotAt < 6000 || dist2d(at, o->pos) > 1.5f;
        o->at = t, o->pos = at;
        if (busy) {
            o->idle = 0;
            return false;
        }
        ++o->idle;
        again = true;
    } else {
        // Two targets about as near: stay with the one it has for a while.
        if (o->runUntil > t) return false;
        if (o->target.valid() && exists(o->target) && !isKilled(o->target) && t - o->at < 4000) return false;
        o->idle = 0;
    }
    o->target = target, o->at = t, o->pos = at;
    TASK::CLEAR_PED_TASKS(p, FALSE, FALSE);
    if (o->idle >= 1 && dist2d(at, coords(target)) > 12.f) {
        o->idle = 0;
        o->runUntil = t + 4500;
        o->target = Entity{};
        TASK::TASK_GO_TO_ENTITY(p, target, 5000, 8.f, 3.f);
        return true;
    }
    PED::REGISTER_TARGET(p, target, TRUE);
    vh::invoke<void>(id::TASK_COMBAT_PED, p, target, 0u, 0, 0, 0);
    return again;
}
void watchFighters() {  // every frame: a shot lasts one or two
    for (FightOrder& o : g_orders)
        if (exists(o.ped) && PED::IS_PED_SHOOTING(o.ped)) o.shotAt = now();
}
void pruneOrders() {  // now and then: the dead and the gone
    for (size_t i = g_orders.size(); i-- > 0;)
        if (!exists(g_orders[i].ped) || isKilled(g_orders[i].ped)) g_orders.erase(g_orders.begin() + long(i));
}

// Shooting from a car. Three ways to ask for it, none of them seen in this game yet: the one in use is dropped for the
// next when nobody fires within 5 s, and the log says which one works. 0: TASK_DRIVE_BY (GTA V's burst pattern for
// drive-bys), 1: TASK_VEHICLE_SHOOT_AT_PED, 2: plain combat with leaving the car turned off (rivals only: it could
// still make them get out).
struct CarShooter {
    bool rival = false;
    Ped ped, target;
    int way = -1;
    bool fired = false;
    uint64_t at = 0, shotAt = 0;
};
std::vector<CarShooter> g_carShooters;
int g_carWay[2] = {0, 0};
bool g_carWaySure[2] = {false, false};

int g_carNoShots = 0;  // times a rival in a car got no shot off; often enough and they get out to fight
void shootFromCar(const Ped& p, const Ped& target, bool rival) {
    CarShooter* c = nullptr;
    for (CarShooter& x : g_carShooters)
        if (x.ped == p) c = &x;
    if (!c) {
        g_carShooters.push_back({});
        c = &g_carShooters.back();
        c->ped = p, c->rival = rival;
    }
    const uint64_t t = now();
    const int ways = rival ? 3 : 2;
    if (c->way < 0) c->way = g_carWay[rival] % ways;
    if (c->target == target && c->at) {
        if (t - c->at < 5000 || t - c->shotAt < 4000) return;
        const bool sure = g_carWaySure[rival] && c->way == g_carWay[rival];
        if (!c->fired && !sure && dist2d(coords(p), coords(target)) < 60.f) {
            logf("car shooting: way %d gave no shots at %.0f m (drive-by task %d, armed %d), trying the next", c->way,
                 dist2d(coords(p), coords(target)), int(PED::IS_PED_DOING_DRIVEBY(p)), int(WEAPON::IS_PED_ARMED(p, 7)));
            c->way = (c->way + 1) % ways;
            if (!g_carWaySure[rival]) g_carWay[rival] = c->way;
            if (rival) ++g_carNoShots;
        }
    }
    c->target = target, c->at = t, c->fired = false;
    PED::SET_PED_FIRING_PATTERN(p, 0xD31265F2u);
    if (c->way == 0) TASK::TASK_DRIVE_BY(p, target, Entity{}, Vector3{}, 120.f, 50, TRUE, 0xD31265F2u);
    else if (c->way == 1) TASK::TASK_VEHICLE_SHOOT_AT_PED(p, target, 100.f);
    else vh::invoke<void>(id::TASK_COMBAT_PED, p, target, 0u, 0, 0, 0);
}
bool stopCarShooting(const Ped& p) {  // true when it was shooting from a car
    for (size_t i = 0; i < g_carShooters.size(); ++i)
        if (g_carShooters[i].ped == p) {
            g_carShooters.erase(g_carShooters.begin() + long(i));
            return true;
        }
    return false;
}
void watchCarShooters() {  // every frame: a shot lasts one or two
    for (CarShooter& c : g_carShooters)
        if (exists(c.ped) && PED::IS_PED_SHOOTING(c.ped)) {
            c.shotAt = now();
            if (!c.fired && !g_carWaySure[c.rival]) {
                logf("car shooting: way %d works for %s", c.way, c.rival ? "rivals" : "the crew");
                g_carWay[c.rival] = c.way;
                g_carWaySure[c.rival] = true;
            }
            c.fired = true;
        }
}

// Cars the attacks leave behind: gone once you're well away (you may have taken one).
std::vector<Vehicle> g_oldCars;
void clearOldCars() {
    for (size_t i = g_oldCars.size(); i-- > 0;) {
        if (exists(g_oldCars[i]) && dist2d(coords(g_oldCars[i]), coords(me())) < 150.f) continue;
        deleteEntity(g_oldCars[i]);
        g_oldCars.erase(g_oldCars.begin() + long(i));
    }
}

// The attackers off the books: the living go now, bodies in 15 s, the car when you're away from it. Guards go back to
// walking their turf.
void dropAttackers() {
    removeBlip(g_attack.carBlip);
    for (int& b : g_attack.dots) removeBlip(b);
    g_attack.dots.clear();
    for (const Ped& p : g_attack.people) g_bodies.push_back({p, now() + (isKilled(p) ? 15000 : 0)});
    g_attack.people.clear();
    if (g_attack.car.valid()) g_oldCars.push_back(g_attack.car);
    g_attack.car = Vehicle{};
    g_attack.stage = Attack::NoCar;
    g_orders.clear();
    for (size_t i = g_carShooters.size(); i-- > 0;) {
        bool crew = false;
        for (const CrewMember& c : g_crew) crew = crew || c.ped == g_carShooters[i].ped;
        if (!crew) g_carShooters.erase(g_carShooters.begin() + long(i));
    }
    for (const Guard& gd : g_guards) {
        if (!gd.ped.valid() || !exists(gd.ped) || isKilled(gd.ped)) continue;
        const Turf& t = g_turfs[gd.turf];
        TASK::TASK_WANDER_IN_AREA(gd.ped, t.center, t.radius * 0.5f, 2.f, 10.f, FALSE);
    }
}

void robEquipment(Turf& t, const std::string& who);  // build.h
void endAttack(bool held) {
    Turf& t = g_turfs[size_t(g_attack.turf)];
    const Gang* g = gangById(g_attack.gang);
    const std::string who = g ? g->name : "A rival";
    removeBlip(g_attack.dot);
    dropAttackers();
    const bool raid = g_attack.raid, reclaim = g_attack.reclaim, fought = g_attack.showedUp || g_attack.down > 0;
    bool over = false;  // the turf changed hands
    if (held) {
        const int cred = addCred(5 + g_attack.down, "turf held");
        notifyf("%s held against %s! +%d cred.", t.name.c_str(), who.c_str(), cred);
        rootsHeld(t, fought);
        for (Recruit& r : g_roster)
            if (r.post == t.name && r.hospital == 0) addXp(r, 20);
        if (fought) {
            crewLoyalty(kLoyalHeld);
            for (const CrewMember& c : g_crew)
                if (Recruit* r = c.deadAt ? nullptr : recruitById(c.rid)) ++r->wars, addXp(*r, 20);
            for (Recruit& r : g_roster) r.wars += r.post == t.name && r.hospital == 0;
        }
    } else if (raid) {
        const int lost = loseCred(fought ? (g_eco.loseTurf + 1) / 2 : g_eco.loseTurf, "turf lost");
        notifyf("%s took %s from you%s.%s", who.c_str(), t.name.c_str(), fought ? "" : ", and nobody stopped them",
                lost ? (" -" + std::to_string(lost) + " street cred.").c_str() : "");
        t.owner = g_attack.gang;
        t.stash = 0.f;
        saveOwner(t);
        showTurf(t);
        wreckTurf(t);
        rootsLost(t);
        over = true;
        for (Recruit& r : g_roster)
            if (r.post == t.name) r.post = "reserve";  // the guards come home
        if (g && !g->linesWon.empty()) bossSays(*g, g->linesWon, t.name);
    } else {
        const float stolen = std::floor(t.stash * kVaults[t.vault].stolen * (rootStep(t) >= 3 ? 0.5f : 1.f));
        t.stash -= stolen;
        const int lost = loseCred(fought ? (g_eco.loseDriveBy + 1) / 2 : g_eco.loseDriveBy, "drive-by not stopped");
        const std::string word = lost ? " Word gets around: -" + std::to_string(lost) + " street cred." : "";
        if (stolen >= 1.f)
            notifyf("%s's drive-by on %s: they got away with %s of the stash.%s", who.c_str(), t.name.c_str(), money(stolen).c_str(), word.c_str());
        else
            notifyf("%s shot up %s and left: the stash was empty.%s", who.c_str(), t.name.c_str(), word.c_str());
        robEquipment(t, who);
        if (t.tagged && irand(2)) t.tagged = false, notifyf("They crossed out your tag in %s as well.", t.name.c_str());
    }
    saveRoster();
    logf("=== %s on %s by %s: %s (%d of %d down, %d with the crew) ===", g_attack.raid ? "raid" : "drive-by", t.name.c_str(), who.c_str(),
         held ? "held" : "lost", g_attack.down, g_attack.size, g_crewKills);
    g_turfCooldown[g_attack.turf] = now() + 15 * 60000;
    g_lastAttackEnd = now();
    const int district = t.district;
    g_attack = Attack{};
    if (held) addRespect(district, fought ? 8.f : 3.f, "turf held");
    else if (!over) addRespect(district, fought ? -3.f : -6.f, "drive-by");
    if (over) updateDistricts(true);
    if (!reclaim || g_reclaim.district < 0) return;
    const District& d = g_districts[size_t(g_reclaim.district)];
    --g_reclaim.left;
    if (held) ++g_reclaim.held;
    g_reclaim.nextAt = now() + 75000;
    if (over) {
        addHeat(district, -35.f);
        notifyf("They have a foot in %s again. They leave it at that, for now.", d.name.c_str());
        g_reclaim = Reclaim{};
    } else if (g_reclaim.left <= 0) {
        addHeat(district, -45.f);
        addRespect(district, 15.f, "district kept");
        const int cred = addCred(15 * g_reclaim.total, "district kept");
        const double cash = std::floor(400.0 * g_reclaim.total * double(d.value));
        addCash(cash, "district kept");
        notifyf("%s is still yours, and everybody saw it: +%d street cred, +%s.", d.name.c_str(), cred, money(cash).c_str());
        g_reclaim = Reclaim{};
    } else {
        notifyf("They're not done with %s: %d more to come.", d.name.c_str(), g_reclaim.left);
    }
}

// Far away: strength against strength, after a while. Guards can end up in hospital either way.
void resolveAway() {
    const Turf& t = g_turfs[size_t(g_attack.turf)];
    const int ours = guardPower(t.name, nullptr) + turfDefence(t);
    const Gang* ag = gangById(g_attack.gang);  // the full raid only comes where you are: three guards have to stand a chance
    const int came = ag && g_attack.raid ? std::min(g_attack.size, std::clamp(ag->defenders / 2, 4, 8)) : g_attack.size;
    const float theirs = float(std::max(1, came - g_attack.down)) * 14.f * frand(0.7f, 1.3f);
    const bool held = ours > 0 && float(ours) >= theirs;
    logf("decided from afar: %d against %.0f", ours, theirs);
    for (Recruit& r : g_roster)
        if (r.post == t.name && r.hospital == 0 && frand(0.f, 1.f) < (held ? 0.25f : 0.6f)) {
            toHospital(r);
        }
    g_attack.down += held ? g_attack.size - g_attack.down : 0;
    endAttack(held);
}

enum class Force { No, Raid, DriveBy };  // the menu's test options
// How likely an attack is, each minute: your standing with the gangs that hold turfs, how much you hold, the hottest
// district you're in, how many you run, and what your money rackets make.
float attackChance() {
    int worst = 50;
    float heat = 0.f;
    for (const Gang& g : g_gangs) {
        bool holds = false;
        for (const Turf& t : g_turfs) holds = holds || t.owner == g.id;
        if (holds) worst = std::min(worst, standing(g.id));
    }
    for (const District& d : g_districts)
        if (d.held) heat = std::max(heat, d.heat);
    float lure = 0.f;
    for (const Turf& t : g_turfs)
        if (mine(t)) lure += moneyLure(t);
    const float p = 0.02f + 0.04f * std::min(1.f, lure / 600.f) + 0.05f * float(50 - worst) / 50.f + 0.002f * float(std::min(20, openTurfCount())) + 0.08f * heat / 100.f +
                    0.01f * float(std::min(4, g_bosses));
    return std::min(0.22f, p) * g_eco.attackShare;
}
// force: a test from the menu, at your nearest turf. reclaim: the district they want back.
void planAttack(Force want = Force::No, int reclaim = -1) {
    const bool force = want != Force::No;
    const Vector3 at = coords(me());
    std::vector<int> open;
    std::vector<float> weight;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        const Turf& t = g_turfs[i];
        if (t.owner != kPlayerId || t.safe || (reclaim >= 0 && t.district != reclaim)) continue;
        const auto cd = g_turfCooldown.find(int(i));
        if (!force && reclaim < 0 && cd != g_turfCooldown.end() && now() < cd->second) continue;
        // Where it's hot, where you run the place, and rather where you are than across the map.
        const District* d = districtOf(t);
        float w = 1.f + (d ? d->heat / 25.f : 0.f) + (d && d->boss ? 1.f : 0.f);
        const float gap = dist2d(at, t.center);
        w *= gap < 1500.f ? 3.f : gap < 4000.f ? 1.5f : 1.f;
        w += std::min(8.f, moneyLure(t) / 20.f);  // where there is something to get
        w *= 0.5f + 0.25f * float(std::clamp(t.stars, 1, 5));  // what it's worth: a five-star turf twice as often as a two
        if (t.type == ttype::Homes) w *= 0.5f;                 // nothing much there
        if (t.hot) w *= 0.6f;                                    // the police station around the corner
        if (kSecurity[t.security].defence >= 45) w *= 0.7f;
        open.push_back(int(i)), weight.push_back(w);
    }
    if (open.empty()) return;
    int target = open[0];
    if (force) {
        for (int i : open)
            if (dist2d(at, g_turfs[size_t(i)].center) < dist2d(at, g_turfs[size_t(target)].center)) target = i;
    } else {
        if (reclaim < 0 && frand(0.f, 1.f) >= attackChance()) return;
        target = open[size_t(std::discrete_distribution<int>(weight.begin(), weight.end())(g_rng))];
    }
    // Who: whoever had it before, has turfs around it, or can't stand you. A gang without turfs has nobody to send, except
    // to take back a district that was its own.
    const Turf& goal = g_turfs[size_t(target)];
    std::vector<const Gang*> able;
    std::vector<float> keen;
    for (const Gang& gg : g_gangs) {
        int holds = 0, around = 0, had = 0;
        for (const Turf& t : g_turfs) {
            holds += t.owner == gg.id;
            around += t.owner == gg.id && t.district == goal.district;
            had += t.firstOwner == gg.id && t.district == goal.district && !t.safe;
        }
        if (reclaim >= 0 ? had == 0 : holds == 0) continue;
        if (starterTurf(goal) && strongGang(gg.id)) continue;  // Key Lento: not them
        able.push_back(&gg);
        keen.push_back(1.f + (goal.firstOwner == gg.id ? 3.f : 0.f) + (around ? 2.f : 0.f) + float(std::max(0, 50 - standing(gg.id))) / 12.f);
    }
    if (able.empty()) {
        if (reclaim >= 0) {  // nobody of them left: that was that
            g_reclaim = Reclaim{};
            addHeat(reclaim, -30.f);
        }
        return;
    }
    const Gang& g = *able[size_t(std::discrete_distribution<int>(keen.begin(), keen.end())(g_rng))];
    g_attack = Attack{};
    if (!g_war.on) g_crewKills = 0;
    g_attack.turf = target;
    g_attack.gang = g.id;
    g_attack.reclaim = reclaim >= 0;
    g_attack.raid = force ? want == Force::Raid : reclaim >= 0 || irand(3) != 0;
    g_attack.size = rankIndex() >= 4 ? 4 : 3;  // a car full
    if (g_attack.raid) {
        const District* d = districtOf(goal);
        const float f = (has(node::Feared) ? 0.85f : 1.f) * (reclaim >= 0 || (d && d->heat >= 80.f) ? 1.2f : 1.f);
        g_attack.size = std::max(2, int(std::lround(float(g.raid) * f)));
    }
    int warn = kIntel[g_intel].warnSeconds + int(60.f * perkPower(perk::Lookouts)) + ruleOf(districtOf(goal)).warning + 20 * specSkill(spec::Spotter);
    if (force) warn = std::max(30, warn);
    if (reclaim >= 0) warn = std::max(60, warn);  // they make no secret of it
    const Turf& t = g_turfs[size_t(g_attack.turf)];
    g_attack.startsAt = now() + uint64_t(warn) * 1000;
    g_attack.phase = Attack::Warning;
    if (warn > 0) {
        g_attack.dot = addAttackDot(t.center);
        if (g_intel >= 2 || force || reclaim >= 0)
            notifyf("Intel: %s is coming for %s in %s, %d of them (%s).", g.name.c_str(), t.name.c_str(),
                    warn < 60 ? (std::to_string(warn) + " s").c_str() : (std::to_string(warn / 60) + " min").c_str(),
                    g_attack.size, g_attack.raid ? "a raid" : "a drive-by");
        else
            notifyf("Lookouts: trouble is coming to %s in %d:%02d.", t.name.c_str(), warn / 60, warn % 60);
    }
    for (const RacketSlot& s : t.rackets)
        if (warn > 0 && s.kind >= 0 && kRackets[s.kind].money && moneyLure(t) >= 30.f) {
            notifyf("They're after your %s in %s.", lowerFirst(kRackets[s.kind].name).c_str(), t.name.c_str());
            break;
        }
    logf("attack planned: %s on %s by %s, %d people, in %d s%s", g_attack.raid ? "raid" : "drive-by", t.name.c_str(),
         g.name.c_str(), g_attack.size, warn, g_attack.reclaim ? ", to take the district back" : "");
}

// A spot on the turf's edge at street level, for an attacker to come in from. Worker fiber.
// With you near: like a defender, 30-50 m off and not behind you (the edge is often not streamed in, or a deck or
// a beach a few metres off your height: seen in game, Wonder Whale, nobody came). Away: the turf's edge.
bool attackSpot(const Turf& t, const Vector3& at, Vector3* out) {
    if (dist2d(at, t.center) < t.radius + 120.f && defenderSpot(t, at, out)) return true;
    for (int tries = 0; tries < 16; ++tries) {
        const float a = frand(0.f, 6.2831853f), r = t.radius + frand(5.f, 25.f);
        Vector3 p = vec(t.center.x - std::sin(a) * r, t.center.y + std::cos(a) * r, at.z);
        if (streetLevel(&p, at.z)) return *out = p, true;
    }
    return false;
}

void spawnAttacker() {
    g_attack.spawning = true;
    post([] {
        const Gang* g = gangById(g_attack.gang);
        if (g_attack.phase != Attack::Live || !g) return void(g_attack.spawning = false);
        const Turf& t = g_turfs[size_t(g_attack.turf)];
        Vector3 pos;
        if (!attackSpot(t, coords(me()), &pos)) {
            if (++g_attack.spotMisses % 5 == 1) logf("attack: no spot for an attacker yet (%d tries)", g_attack.spotMisses);
            g_attack.nextSpawn = now() + 1000;
            return void(g_attack.spawning = false);
        }
        Ped p;
        if (makePed(g->models[size_t(irand(int(g->models.size())))], pos, headingTo(pos, t.center), &p)) {
            if (g_attack.phase != Attack::Live) {
                deleteEntity(p);
                return void(g_attack.spawning = false);
            }
            setupDefender(p, *g, false);  // armed, aggressive, ignores events
            TASK::TASK_WANDER_IN_AREA(p, t.center, t.radius * 0.4f, 1.f, 2.f, FALSE);
            g_attack.people.push_back(p);
            g_attack.dots.push_back(addPedBlip(p));
            ++g_attack.spawned;
            logf("attacker %d/%d in, %.0f m from you", g_attack.spawned, g_attack.size, dist2d(pos, coords(me())));
        }
        g_attack.nextSpawn = now() + 700;
        g_attack.spawning = false;
    });
}

// The road nearest PROBE: a point and which way it runs (radians).
bool roadNode(const Vector3& probe, Vector3* pos, float* dir) {
    alignas(16) float p[8] = {};
    alignas(16) float h[4] = {};
    if (!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(probe, reinterpret_cast<Any>(p), reinterpret_cast<Any>(h), 1, 3.f, FALSE))
        return false;
    if (!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2]) || !std::isfinite(h[0])) return false;
    if (std::hypot(p[0], p[1]) < 1.f) return false;
    *pos = vec(p[0], p[1], p[2]);
    *dir = std::fabs(h[0]) > 6.3f ? h[0] * 0.017453293f : h[0];  // degrees, as in GTA V, or radians
    return true;
}

// The road nearest a spot, within REACH of it. The game says "none" for some spots right beside one (Supermarket Row, test
// 040), so it is asked around it too.
bool roadBy(const Vector3& c, float reach, Vector3* pos, float* dir) {
    float best = reach;
    for (int i = 0; i < 25; ++i) {
        const float d = i == 0 ? 0.f : i <= 8 ? 20.f : i <= 16 ? 45.f : 80.f, a = float(i) * 0.7853982f;
        Vector3 p;
        float h;
        if (!roadNode(vec(c.x - std::sin(a) * d, c.y + std::cos(a) * d, c.z), &p, &h)) continue;
        const float gap = dist2d(p, c);
        if (gap >= best) continue;
        best = gap, *pos = p, *dir = h;
        if (i == 0) return true;  // it knows the place
    }
    return best < reach;
}

// Where the car starts (a road 90-260 m out, you not near and preferably not looking), passes and leaves.
bool carRoute(const Turf& t, Vector3* from, float* face, Vector3* via, Vector3* out) {
    const Vector3 at = coords(me());
    const Vector3 c = vec(t.center.x, t.center.y, dist2d(at, t.center) < 200.f ? at.z : t.center.z);
    float h;
    // Past the turf; a road not quite at it will do, and near the turf the road nearest you.
    if (!roadBy(c, t.radius + 60.f, via, &h)) {
        if (dist2d(at, t.center) > t.radius + 60.f || !roadBy(at, 120.f, via, &h)) {
            logf("drive-by: no road by %s", t.name.c_str());
            return false;
        }
    }
    int noRoad = 0, badDistance = 0, inView = 0, noExit = 0;
    for (int tries = 0; tries < 40; ++tries) {
        const bool loose = tries >= 24;  // anything out of reach that leads here
        const float a = frand(0.f, 6.2831853f), r = loose ? frand(90.f, 280.f) : frand(130.f, 190.f);
        const float dx = -std::sin(a), dy = std::cos(a);
        Vector3 f;
        if (!roadNode(vec(via->x + dx * r, via->y + dy * r, via->z), &f, &h)) {
            ++noRoad;
            continue;
        }
        const float way = dist2d(f, *via);
        if (way < (loose ? 60.f : 90.f) || way > (loose ? 330.f : 260.f) || dist2d(f, at) < (loose ? 55.f : 70.f)) {
            ++badDistance;
            continue;
        }
        if (tries < 16 && dist2d(f, at) < 160.f && CAM::IS_SPHERE_VISIBLE(vec(f.x, f.y, f.z + 1.f), 2.f)) {
            ++inView;
            continue;
        }
        Vector3 o;
        float oh;
        if (!roadNode(vec(via->x - dx * 230.f, via->y - dy * 230.f, via->z), &o, &oh) || dist2d(o, *via) < 100.f) {
            if (tries < 20) {
                ++noExit;
                continue;
            }
            o = f;  // a dead end: back the way it came
        }
        const float ahead = (via->x - f.x) * -std::sin(h) + (via->y - f.y) * std::cos(h);
        *from = f, *face = ahead < 0.f ? h + 3.1415927f : h, *out = o;
        return true;
    }
    logf("drive-by: no start for the car (no road %d, distance %d, in view %d, no way out %d)", noRoad, badDistance, inView, noExit);
    return false;
}

constexpr int kDriveFast = 786468 | 512;  // GTA V's driving flags: round traffic, no red lights, oncoming lane allowed
// Three ways to make a car drive itself. 0, the drive order for the driver, worked for one car and left another standing
// (test 037), so a car that doesn't get going is given the others in turn. 1: the car's own autopilot, in the order VISE
// Street Scene (null-pointer-it, MIT) found to work, call ids from VISE (letilav0, MIT). 2: the drive order for the car.
constexpr int kDriveWays = 3;
const char* const kDriveWayNames[kDriveWays] = {"driver order", "autopilot", "car order"};
void driveTo(const Ped& driver, const Vehicle& car, const Vector3& to, float speed, Drive& d) {
    ENTITY::FREEZE_ENTITY_POSITION(car, FALSE);
    VEHICLE::SET_VEHICLE_HANDBRAKE(car, FALSE);
    VEHICLE::SET_VEHICLE_ENGINE_ON(car, TRUE, TRUE, FALSE);
    const BOOL pilot = d.way == 1;
    if (d.way > 0) {
        vh::invoke<void>(0x07E9C92EEC14D8A4ull, car, pilot);  // _ALLOW_AUTOPILOT_FOR_VEHICLE
        vh::invoke<void>(0xBA00E44BE991C666ull, car, pilot);  // _SET_AUTOPILOT_ACTIVE
    }
    if (d.way == 1) {
        vh::invoke<void>(0x56E97964CDFBF2A6ull, car, TRUE);  // _REQUEST_AUTOPILOT_DRIVE_FLAG
        // _TASK_VEHICLE_AUTOPILOT_TO_COORD; mode 3 is the fast one, and any driving flags stop it
        vh::invoke<void>(0xB79C24D385DE0363ull, car, 3, to, speed, 0u);
    } else if (d.way == 2) {
        TASK::_TASK_VEHICLE_DRIVE_TO_COORD_2(car, to, speed, 1, kDriveFast, 8.f, -1.f);
    } else {
        TASK::TASK_VEHICLE_DRIVE_TO_COORD(driver, car, to, speed, 1, 0, kDriveFast, 8.f, -1.f);
        TASK::SET_DRIVE_TASK_CRUISE_SPEED(driver, speed);
    }
    d.orderAt = now();
    d.from = coords(car);
}
// Until it got going: does the order work? If not, the next way to ask.
void keepDriving(const char* who, Drive& d, const Ped& driver, const Vehicle& car, const Vector3& goal, float speed) {
    if (d.going || !d.orderAt) return;
    const float moved = dist2d(coords(car), d.from);
    const uint64_t since = now() - d.orderAt;
    if (moved > 15.f) {
        d.going = true;
        logf("%s driving: %s works, %.0f m in %.1f s", who, kDriveWayNames[d.way], moved, float(since) / 1000.f);
    } else if (since > 5000 && moved < 5.f && d.tried + 1 < kDriveWays) {
        logf("%s driving: %s moved it %.1f m, trying the next", who, kDriveWayNames[d.way], moved);
        ++d.tried;
        d.way = (d.way + 1) % kDriveWays;
        driveTo(driver, car, goal, speed, d);
    }
}

// A weapon that works from a car window: the gang's pistols and SMGs, else a Klose K17.
uint32_t windowWeapon(const Gang& g) {
    std::vector<uint32_t> ok;
    for (uint32_t w : g.weapons)
        for (uint32_t k : {0x63701876u, 0xA0F6D6A7u, 0xB0942FB7u, 0x5875B5DCu, 0x9B877501u, 0x42A2194Au})
            if (w == k) ok.push_back(w);
    return ok.empty() ? 0x5875B5DCu : ok[size_t(irand(int(ok.size())))];
}

void carMissed(const char* why) {
    ++g_attack.carMisses;
    logf("drive-by: no car (%s), try %d", why, g_attack.carMisses);
    if (g_attack.carMisses >= 4) {
        g_attack.onFoot = true;
        g_attack.endsAt = now() + 75000;
        logf("drive-by: they come on foot");
    }
    g_attack.nextSpawn = now() + 1500;
    g_attack.spawning = false;
}

void spawnCar() {
    g_attack.spawning = true;
    post([] {
        const Gang* g = gangById(g_attack.gang);
        if (g_attack.phase != Attack::Live || !g) {
            g_attack.spawning = false;
            return;
        }
        const Turf& t = g_turfs[size_t(g_attack.turf)];
        Vector3 from, via, out;
        float face = 0.f;
        if (!carRoute(t, &from, &face, &via, &out)) return carMissed("no road found");
        const std::string model = g->cars.empty() ? "primo" : g->cars[size_t(irand(int(g->cars.size())))];
        const uint64_t key = modelKey(model);
        if (!loadModel(key, 4000)) logf("car %s not loaded in time, trying anyway", model.c_str());
        Vehicle car;
        const bool made = spawnVehicle(key, vec(from.x, from.y, from.z + 1.f), face, &car) && car.valid();
        vh::invoke<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, key);
        if (!made) return carMissed(model.c_str());
        vh::invoke<void>(id::SET_ENTITY_VISIBLE, car, TRUE);
        vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, car, TRUE, TRUE);
        std::vector<Ped> people;
        for (int i = 0; i < g_attack.size; ++i) {
            Ped p;
            const Vector3 beside = vec(from.x + 3.f + float(i), from.y + 3.f, from.z + 0.5f);
            if (!makePed(g->models[size_t(irand(int(g->models.size())))], beside, face, &p)) {
                if (i == 0) break;  // no driver, no drive-by
                continue;
            }
            setupDefender(p, *g, false);
            TASK::CLEAR_PED_TASKS(p, FALSE, FALSE);
            const uint32_t w = windowWeapon(*g);
            if (giveWeapon(p, w)) vh::invoke<void>(id::SET_CURRENT_PED_WEAPON, p, w, TRUE, 0, FALSE, FALSE, 0);
            PED::SET_PED_COMBAT_ATTRIBUTES(p, ca::DoDrivebys, TRUE);
            PED::SET_PED_COMBAT_ATTRIBUTES(p, ca::UseVehicle, TRUE);
            PED::SET_PED_COMBAT_ATTRIBUTES(p, ca::LeaveVehicles, FALSE);  // not until theirs is done for
            const int seat = int(people.size()) - 1;                      // -1: the driver
            PED::SET_PED_INTO_VEHICLE(p, car, seat);
            jobWait(50);
            if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(car, seat) != p) {
                logf("drive-by: seat %d of %s not taken", seat, model.c_str());
                deleteEntity(p);
                if (i == 0) break;
                continue;
            }
            if (i > 0) {  // the gun in hand at the window
                vh::invoke<void>(id::SET_CURRENT_PED_WEAPON, p, w, TRUE, 0, FALSE, FALSE, 0);
                WEAPON::SET_CURRENT_PED_VEHICLE_WEAPON(p, w);
            }
            people.push_back(p);
        }
        if (people.size() < 2 || g_attack.phase != Attack::Live) {
            for (const Ped& p : people) deleteEntity(p);
            deleteEntity(car);
            if (g_attack.phase == Attack::Live) return carMissed("no crew in it");
            g_attack.spawning = false;
            return;
        }
        VEHICLE::SET_VEHICLE_ENGINE_ON(car, TRUE, TRUE, FALSE);
        PED::SET_DRIVER_ABILITY(people[0], 1.f);
        PED::SET_DRIVER_AGGRESSIVENESS(people[0], 0.8f);
        g_attack.drive = Drive{};
        driveTo(people[0], car, via, 20.f, g_attack.drive);
        g_attack.people = people;
        g_attack.dots.assign(people.size(), 0);
        g_attack.size = g_attack.spawned = int(people.size());
        g_attack.car = car;
        g_attack.via = via, g_attack.out = out;
        g_attack.tellsDriveable = VEHICLE::IS_VEHICLE_DRIVEABLE(car, FALSE, FALSE) != FALSE;
        g_attack.carBlip = addPedBlip(car);
        g_attack.stage = Attack::In;
        g_attack.stageAt = g_attack.carAt = g_attack.stillSince = now();
        g_attack.spawning = false;
        logf("drive-by: %s with %zu, %.0f m from you, %.0f m to the turf, driveable reads %d", model.c_str(), people.size(),
             dist2d(from, coords(me())), dist2d(from, via), int(g_attack.tellsDriveable));
    });
}

void setStage(Attack::CarStage s, const char* why) {
    static const char* names[] = {"no car", "in", "through", "out", "stopped"};
    logf("drive-by: %s -> %s (%s)", names[g_attack.stage], names[s], why);
    g_attack.stage = s;
    g_attack.stageAt = g_attack.stillSince = now();
    g_attack.reordered = false;
}

// The car, four times a second. True when the attack ended.
bool carTick(const Turf& turf, const Vector3& at) {
    Attack& a = g_attack;
    if (a.stage == Attack::NoCar || a.stage == Attack::Stopped || a.people.empty()) return false;
    const uint64_t t = now();
    const Ped driver = a.people[0];
    const bool there = exists(a.car);
    if (there && ENTITY::GET_ENTITY_SPEED(a.car) > 1.5f) a.stillSince = t;
    const char* why = nullptr;
    if (!there) why = "the car is gone";
    else if (isKilled(driver)) why = "the driver is down";
    else if (a.tellsDriveable && !VEHICLE::IS_VEHICLE_DRIVEABLE(a.car, FALSE, FALSE)) why = "wrecked";
    else if (!PED::IS_PED_IN_ANY_VEHICLE(driver, FALSE, FALSE, FALSE)) why = "the driver got out";
    else if (t - a.stillSince > (a.drive.going ? 11000u : 18000u)) why = "stuck";
    else if (a.stage == Attack::Through && !g_carWaySure[1] && g_carNoShots >= 4 && dist2d(coords(a.car), a.via) < 25.f)
        why = "no shots from the car, they get out";
    if (!there) {  // gone with the people in it (you died, or the game took it): nobody won this by fighting
        int left = 0;
        for (const Ped& p : a.people) left += exists(p);
        if (left == 0) {
            logf("drive-by: the car and its people are gone");
            removeBlip(a.carBlip);
            endAttack(!a.passed);
            return true;
        }
    }
    if (why) {
        const bool bail = there && a.stage == Attack::Through;
        setStage(Attack::Stopped, why);
        removeBlip(a.carBlip);
        int left = 0;
        for (size_t i = 0; i < a.people.size(); ++i) {
            const Ped p = a.people[i];
            stopCarShooting(p);
            if (!exists(p) || isKilled(p)) continue;
            PED::SET_PED_COMBAT_ATTRIBUTES(p, ca::LeaveVehicles, TRUE);
            TASK::TASK_LEAVE_ANY_VEHICLE(p, 0, 0);
            a.dots[i] = addPedBlip(p);
            ++left;
        }
        a.nextOrders = t + 2500;  // out first, then fight
        a.endsAt = t + 120000;
        if (left > 0) notifyf(bail ? "They're getting out of the car!" : "Their car isn't going anywhere. Finish it!");
        return false;
    }
    const Vector3 cp = coords(a.car);
    const float d = dist2d(cp, a.via);
    const Vector3 goal = a.stage == Attack::Out ? a.out : a.via;
    const float pace = a.stage == Attack::Out ? 26.f : a.stage == Attack::Through ? 10.f : 20.f;
    keepDriving("drive-by", a.drive, driver, a.car, goal, pace);
    if (a.drive.going && t - a.stillSince > 5000 && !a.reordered) {  // held up: ask again, once a stage
        a.reordered = true;
        logf("drive-by: standing still, driving order again");
        driveTo(driver, a.car, goal, pace, a.drive);
    }
    if (a.stage == Attack::In) {
        if (d < turf.radius + 35.f) {
            a.passed = true;
            setStage(Attack::Through, "at the turf");
            driveTo(driver, a.car, a.via, 10.f, a.drive);
        } else if (t - a.stageAt > 75000) {
            setStage(Attack::Out, "never got there");
            driveTo(driver, a.car, a.out, 26.f, a.drive);
        }
    } else if (a.stage == Attack::Through) {
        a.nearest = std::min(a.nearest, d);
        if (d < 14.f || d > a.nearest + 15.f || t - a.stageAt > 25000) {
            setStage(Attack::Out, "past the turf");
            driveTo(driver, a.car, a.out, 26.f, a.drive);
            notifyf("They're making a run for it. Stop that car!");
        }
    } else {  // Out
        if (!a.roaming && (dist2d(cp, a.out) < 30.f || t - a.stageAt > 40000)) {
            // On and on, away from you: a road further along. Nowhere to go: cruise.
            Vector3 next;
            float h;
            const float dd = std::max(1.f, dist2d(cp, at));
            if (roadNode(vec(cp.x + (cp.x - at.x) / dd * 250.f, cp.y + (cp.y - at.y) / dd * 250.f, cp.z), &next, &h) &&
                dist2d(next, cp) > 80.f) {
                a.out = next, a.stageAt = t;
                driveTo(driver, a.car, a.out, 26.f, a.drive);
            } else {
                a.roaming = true;
                if (a.drive.way > 0) vh::invoke<void>(0xBA00E44BE991C666ull, a.car, FALSE);
                TASK::TASK_VEHICLE_DRIVE_WANDER(driver, a.car, 26.f, Hash(kDriveFast), FALSE);
            }
        }
        const bool lostThem = dist2d(cp, at) > 260.f && dist2d(cp, turf.center) > turf.radius + 130.f;
        if (lostThem || t - a.carAt > 240000) {
            logf("drive-by: got away, %.0f m from you", dist2d(cp, at));
            for (const Ped& p : a.people)
                if (!isKilled(p)) deleteEntity(p);
            endAttack(!a.passed);
            return true;
        }
    }
    return false;
}

uint64_t holdTime(const Turf& t) { return t.security >= 3 ? 180000 : 120000; }  // how long they have to hold a turf

void startReclaim(int district) {
    g_reclaim = Reclaim{};
    g_reclaim.district = district;
    g_reclaim.total = g_reclaim.left = g_districts[size_t(district)].need >= 6 ? 3 : 2;
    g_reclaim.nextAt = now() + 30000;
    notifyf("THEY WANT %s BACK. The gangs you threw out are coming together, %d raids in a row. Get your people ready!",
            g_districts[size_t(district)].name.c_str(), g_reclaim.total);
    logf("=== reclaim of %s: %d raids ===", g_districts[size_t(district)].name.c_str(), g_reclaim.total);
}

void attackTick() {
    const uint64_t t = now();
    if (g_attack.phase == Attack::None) {
        if (g_war.on || isDead(me())) return;
        if (g_reclaim.district >= 0) {  // they're coming for a whole district
            if (!g_districts[size_t(g_reclaim.district)].boss) return void(g_reclaim = Reclaim{});
            if (t >= g_reclaim.nextAt) planAttack(Force::No, g_reclaim.district);
            return;
        }
        if (t < g_nextAttackRoll || t - g_lastAttackEnd < 5 * 60000 || openTurfCount() == 0) return;
        g_nextAttackRoll = t + 60000;
        for (size_t i = 0; i < g_districts.size(); ++i) {
            const District& d = g_districts[i];
            if (d.boss && d.heat >= kReclaimHeat && frand(0.f, 1.f) < 0.25f * std::min(2.f, g_eco.attackShare)) return startReclaim(int(i));
        }
        return planAttack();
    }
    Turf& turf = g_turfs[size_t(g_attack.turf)];
    if (turf.owner != kPlayerId) {  // no longer yours (reset, edited): call it off
        removeBlip(g_attack.dot);
        dropAttackers();
        g_attack = Attack{};
        return;
    }
    const Gang* g = gangById(g_attack.gang);
    const std::string who = g ? g->name : "A rival";
    const Vector3 at = coords(me());
    const float away = dist2d(at, turf.center);
    if (g_attack.phase == Attack::Warning) {
        if (t < g_attack.startsAt) return;
        if (!g_attack.dot) g_attack.dot = addAttackDot(turf.center);
        notifyf("%s %s %s!", who.c_str(), g_attack.raid ? "is raiding" : "does a drive-by on", turf.name.c_str());
        // Far away it takes them longer to get through: time for you to drive there, if you want to.
        const uint64_t shortest = g_attack.raid ? 150000 : 60000, drive = uint64_t(std::min(360000.f, away / 25.f * 1000.f + 20000.f));
        g_attack.endsAt = t + (away < 350.f ? shortest : std::max(shortest, drive));
        g_attack.phase = away < 350.f ? Attack::Live : Attack::Away;
        return;
    }
    if (g_attack.phase == Attack::Away) {
        if (away < 300.f && !isDead(me())) {  // you came: it's fought out now
            g_attack.phase = Attack::Live;
            g_attack.endsAt = std::max(g_attack.endsAt, t + (g_attack.raid ? 150000 : 60000));
            return;
        }
        if (t >= g_attack.endsAt) resolveAway();
        return;
    }
    if (away < turf.radius + 60.f && !isDead(me())) g_attack.showedUp = true;
    // Live. The dot blinks.
    if (g_attack.dot) vh::invoke<uint64_t>(id::SET_BLIP_SCALE, g_attack.dot, t / 500 % 2 ? 1.8f : 1.2f);
    if (carTick(turf, at)) return;
    const bool chasing = g_attack.car.valid() && exists(g_attack.car) && dist2d(coords(g_attack.car), at) < 300.f;
    if (away > 450.f && !g_attack.spawning && !chasing) {  // you left: decided on strength
        dropAttackers();
        g_attack.size = std::max(1, g_attack.size - g_attack.down);  // come back, and the rest of them are there again
        g_attack.down = g_attack.spawned = 0;
        g_attack.phase = Attack::Away;
        g_attack.endsAt = std::max(g_attack.endsAt, t + 30000);
        return;
    }
    // count the fallen
    int alive = 0;
    for (const Ped& p : g_attack.people) {
        if (!exists(p)) continue;
        if (isKilled(p)) continue;
        ++alive;
    }
    for (size_t i = 0; i < g_attack.people.size(); ++i) {
        const Ped p = g_attack.people[i];
        if (!exists(p) || !isKilled(p)) continue;
        if (std::find(g_attack.fallen.begin(), g_attack.fallen.end(), p) != g_attack.fallen.end()) continue;
        g_attack.fallen.push_back(p);
        removeBlip(g_attack.dots[i]);
        ++g_attack.down;
        addCred(g_eco.killCred, "kill");
        creditKill(p);
        for (const Guard& gd : g_guards)
            if (gd.ped.valid() && exists(gd.ped) && ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(p, gd.ped, TRUE, FALSE)) {
                if (Recruit* r = recruitById(gd.rid)) ++r->kills, addXp(*r, 12);
                break;
            }
    }
    if (g_attack.spawned < g_attack.size && !g_attack.spawning && t >= g_attack.nextSpawn && (!g || alive < atOnce(*g))) {
        if (g_attack.raid || g_attack.onFoot) spawnAttacker();
        else spawnCar();
    }
    if (g_attack.spawned >= g_attack.size && alive == 0 && !g_attack.spawning) return endAttack(true);
    // orders every second: attackers go for the nearest of you, your crew and the guards; guards fight back
    if (t >= g_attack.nextOrders) {
        g_attack.nextOrders = t + 1000;
        std::vector<Ped> ours;
        if ((away < 150.f || chasing) && !isDead(me())) ours.push_back(me());
        for (const CrewMember& c : g_crew)
            if (c.deadAt == 0 && exists(c.ped)) ours.push_back(c.ped);
        for (const Guard& gd : g_guards)
            if (gd.ped.valid() && exists(gd.ped) && !isKilled(gd.ped)) ours.push_back(gd.ped);
        backupPeds(ours);
        const bool back = t >= g_attack.nextBack;
        if (back) g_attack.nextBack = t + 12000;
        for (const Ped& p : g_attack.people) {
            if (!exists(p) || isKilled(p)) continue;
            const Vector3 pp = coords(p);
            Ped best;
            float bd = 120.f;
            for (const Ped& o : ours)
                if (dist2d(pp, coords(o)) < bd) bd = dist2d(pp, coords(o)), best = o;
            if (!best.valid()) {  // nobody to fight: to the turf, if a fight led them away from it
                if (back && g_attack.raid && dist2d(pp, turf.center) > turf.radius)
                    TASK::TASK_WANDER_IN_AREA(p, turf.center, turf.radius * 0.4f, 1.f, 2.f, FALSE);
                continue;
            }
            if (!PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) orderFight(p, best);
            else if (g_attack.stage != Attack::Stopped && p != g_attack.people[0] && bd < 80.f) shootFromCar(p, best, true);
        }
        for (const Guard& gd : g_guards) {
            if (!gd.ped.valid() || !exists(gd.ped) || isKilled(gd.ped) || gd.turf != size_t(g_attack.turf)) continue;
            const Vector3 gp = coords(gd.ped);
            Ped best;
            float bd = 90.f;
            for (const Ped& p : g_attack.people)
                if (exists(p) && !isKilled(p) && dist2d(gp, coords(p)) < bd) bd = dist2d(gp, coords(p)), best = p;
            if (best.valid()) orderFight(gd.ped, best);
        }
    }
    // a raid takes the turf when its people hold it: nobody of yours standing in it, you not in it
    if (g_attack.raid && alive > 0) {
        bool defended = away < turf.radius + 30.f, inside = false;
        for (const Ped& p : g_attack.people)  // they went after you, down the road: then nobody is taking it
            inside = inside || (exists(p) && !isKilled(p) && dist2d(coords(p), turf.center) < turf.radius + 20.f);
        defended = defended || !inside;
        for (const Guard& gd : g_guards)
            defended = defended || (gd.turf == size_t(g_attack.turf) && gd.ped.valid() && exists(gd.ped) && !isKilled(gd.ped));
        if (defended) g_attack.holdSince = 0;
        else if (!g_attack.holdSince) g_attack.holdSince = t;
        if (g_attack.holdSince && t - g_attack.holdSince > holdTime(turf)) return endAttack(false);
    }
    const bool driving = g_attack.stage != Attack::NoCar && g_attack.stage != Attack::Stopped;  // carTick ends that one
    const bool carComing = !g_attack.onFoot && g_attack.stage == Attack::NoCar;                 // still being made
    if (!g_attack.raid && !driving && !carComing && !g_attack.spawning && t >= g_attack.endsAt) {  // the drive-by is over: they leave with what they got
        if (alive > 0) endAttack(false);
        else endAttack(true);
    }
    if (g_attack.raid && g_attack.spawned == 0 && t >= g_attack.endsAt) endAttack(true);  // nobody ever got in
}

const char* wayTo(const Vector3& to) {  // from you: "N", "SW"
    static const char* dirs[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    const Vector3 at = coords(me());
    const float deg = std::atan2(to.x - at.x, to.y - at.y) * 57.29578f;  // 0 = north (+y), clockwise
    return dirs[int(std::lround((deg < 0 ? deg + 360.f : deg) / 45.f)) % 8];
}
// The attack line on the HUD (when there's no war of yours).
bool attackHud(char* a, size_t na, char* b, size_t nb) {
    if (g_attack.phase == Attack::None || g_attack.turf < 0) return false;
    const Turf& t = g_turfs[size_t(g_attack.turf)];
    const Gang* g = gangById(g_attack.gang);
    const uint64_t n = now();
    if (g_attack.phase == Attack::Warning) {
        if (!g_attack.dot) return false;  // no intel: you don't know yet
        const int s = int((g_attack.startsAt > n ? g_attack.startsAt - n : 0) / 1000);
        snprintf(a, na, "%s: %s", t.name.c_str(), g_intel >= 2 && g ? (g->name + " coming").c_str() : "trouble coming");
        snprintf(b, nb, "in %d:%02d  |  %.0f m %s, pink on the map", s / 60, s % 60, dist2d(coords(me()), t.center), wayTo(t.center));
        return true;
    }
    snprintf(a, na, "%s: %s by %s", t.name.c_str(), g_attack.raid ? "raid" : "drive-by", g ? g->name.c_str() : "a rival");
    if (g_attack.phase == Attack::Away) {
        const int s = int((g_attack.endsAt > n ? g_attack.endsAt - n : 0) / 1000);
        snprintf(b, nb, "%.0f m %s, pink on the map  |  decided without you in %d:%02d", dist2d(coords(me()), t.center), wayTo(t.center),
                 s / 60, s % 60);
    } else if (g_attack.holdSince) {
        const int s = std::max(0, int(holdTime(t) / 1000) - int((n - g_attack.holdSince) / 1000));
        snprintf(b, nb, "They hold it! Lost in %d:%02d  |  %.0f m away", s / 60, s % 60, dist2d(coords(me()), t.center));
    } else if (g_attack.stage != Attack::Stopped && g_attack.car.valid() && exists(g_attack.car)) {
        snprintf(b, nb, "%s %.0f m away  |  %d in it", g_attack.stage == Attack::Out ? "Getting away! Car" : "Car",
                 dist2d(coords(me()), coords(g_attack.car)), std::max(0, g_attack.size - g_attack.down));
    } else {
        snprintf(b, nb, "%d of them  |  %.0f m away", std::max(0, g_attack.size - g_attack.down), dist2d(coords(me()), t.center));
    }
    return true;
}

void dismissCrew() {
    for (Recruit& r : g_roster)
        if (r.post == "follow") r.post = "reserve", unspawn(r.id);
    saveRoster();
    notifyf("Everyone with you went home (reserve).");
}

// The defender nearest to POS that is still up, or none.
Ped nearestDefender(const Vector3& pos) {
    Ped best;
    float bd = 90.f;  // one across town is not a reason to leave you
    for (const Defender& d : g_war.defenders) {
        if (d.down || !exists(d.ped)) continue;
        const float dd = dist2d(pos, coords(d.ped));
        if (dd < bd) bd = dd, best = d.ped;
    }
    return best;
}

bool crewFighting() { return g_war.on || g_attack.phase == Attack::Live || hit::onFoot(); }  // hit.h: a hit you fight out of the car

// Who the crew fights: the war's defenders, the people attacking a turf of yours (not further than 90 m off), or a hit sent
// after you (from the car while they chase you, on foot once they get out).
Ped nearestFoe(const Vector3& pos) {
    if (g_war.on) return nearestDefender(pos);
    Ped best;
    if (g_attack.phase != Attack::Live) return hit::nearest(pos, 90.f);
    float bd = 90.f;
    for (const Ped& p : g_attack.people) {
        if (!exists(p) || isKilled(p)) continue;
        const float d = dist2d(pos, coords(p));
        if (d < bd) bd = d, best = p;
    }
    return best;
}

#include "revive.h"

void updateCrew() {
    const uint64_t t = now();
    startOfFight();
    static uint64_t nextPrune = 0;
    if (t >= nextPrune) nextPrune = t + 10000, pruneOrders();
    const Ped m = me();
    if (isDead(m)) return;
    const Vector3 here = coords(m);
    const Vehicle veh = PED::IS_PED_IN_ANY_VEHICLE(m, FALSE, FALSE, FALSE) ? PED::GET_VEHICLE_PED_IS_USING(m, FALSE) : Vehicle{};
    const float speed = ENTITY::GET_ENTITY_SPEED(m);
    bool changed = false;
    for (size_t i = 0; i < g_crew.size();) {
        CrewMember& c = g_crew[i];
        if (!exists(c.ped)) {
            removeBlip(c.blip);
            g_crew.erase(g_crew.begin() + long(i));
            changed = true;
            continue;
        }
        if (c.deadAt == 0 && isKilled(c.ped)) {
            c.deadAt = t;
            changed = true;
            c.helps = -1, c.kneelAt = 0;
            c.tried.clear();
            if (waitsForMedic(c, t)) c.down = CrewMember::Waiting;
            else toHospitalNow(c, t);
        } else if (c.down != CrewMember::Up) {
            downTick(c, t);
            changed = changed || c.down == CrewMember::Up;
        }
        if (c.deadAt && c.down == CrewMember::Up && t - c.deadAt > 15000) {
            deleteEntity(c.ped);
            g_crew.erase(g_crew.begin() + long(i));
            continue;
        }
        ++i;
    }
    if (changed) saveCrewCount();

    for (CrewMember& c : g_crew) {
        if (c.deadAt || t < c.nextTask) continue;
        c.nextTask = t + 500;
        const Vector3 at = coords(c.ped);
        const float gap = dist2d(at, here);

        // Turned on you (you aimed at it, hit it, it caught a stray): drop that fight, forget you, back on your side.
        if (vh::invoke<bool>(id::IS_PED_IN_COMBAT, c.ped, m)) {
            TASK::CLEAR_PED_TASKS(c.ped, FALSE, FALSE);
            PED::_REMOVE_TARGET(c.ped, m);
            ENTITY::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(c.ped);
            makeOurs(c.ped, !crewFighting());  // in the group it would follow you instead of fighting
            const Recruit* hr = recruitById(c.rid);
            hardenCrew(c.ped, hr && hr->trait == Hothead);
            c.target = Entity{};
            c.following = false;
            logf("crew member turned on you: put back on your side");
            continue;
        }

        if (helpTick(c, t)) continue;  // a medic, on the way to somebody who is down

        // In your car, with someone to shoot at: from the window.
        if (veh.valid() && PED::GET_VEHICLE_PED_IS_USING(c.ped, FALSE) == veh) {
            const Ped foe = nearestFoe(at);
            if (foe.valid() && dist2d(at, coords(foe)) < 70.f) {
                shootFromCar(c.ped, foe, false);
                continue;
            }
        }
        if (stopCarShooting(c.ped)) TASK::CLEAR_PED_TASKS(c.ped, FALSE, FALSE), c.following = false;

        // In a war or an attack: fight a defender, the one it has until that one is down or far, then the nearest. Out of your
        // ped group while fighting (its follow task would cancel the fight); back in after.
        if (crewFighting() && !veh.valid()) {
            // Out of the car first, and no other order until they are: told to fight in the same moment they stayed in their
            // seats and were shot there (test 042).
            if (gettingOut(c, m, t)) continue;
            Ped foe = c.target;
            if (!foe.valid() || !exists(foe) || isKilled(foe) || dist2d(at, coords(foe)) > 70.f) foe = nearestFoe(at);
            // Just back (from hospital, say) in the middle of a fight: 20 s at your side, taking on only who comes near you.
            // Alone at the defenders they were shot down again and again (2026-12-19).
            if (c.joinedAt && t - c.joinedAt < 20000 && foe.valid() && dist2d(coords(foe), here) > 25.f) {
                foe = Ped{};
                if (!c.following) logf("crew %d: just back, with you first", c.rid);
            }
            if (foe.valid()) {
                if (PED::IS_PED_GROUP_MEMBER(c.ped, PED::GET_PED_GROUP_INDEX(m), FALSE)) PED::REMOVE_PED_FROM_GROUP(c.ped);
                if (foe != c.target) {
                    logf("crew %d takes on a defender %.0f m away", c.rid, dist2d(at, coords(foe)));
                    PED::REMOVE_PED_DEFENSIVE_AREA(c.ped, FALSE);
                }
                c.target = foe;
                c.following = false;
                // Saved by the medic in the last 30 s and still lying: on their feet, now and then. Only then: in cover they
                // crouch with the head as low, and were pulled out of the fight for it (2026-12-19).
                static std::map<int, uint64_t> lifted;
                const auto saved = g_savedAt.find(c.rid);
                const bool justSaved = saved != g_savedAt.end() && t - saved->second < 30000;
                if (justSaved && lyingDown(c.ped) && !PED::IS_PED_IN_ANY_VEHICLE(c.ped, FALSE, FALSE, FALSE) && t - lifted[c.rid] > 8000) {
                    lifted[c.rid] = t;
                    TASK::CLEAR_PED_TASKS_IMMEDIATELY(c.ped, FALSE, FALSE);
                    logf("crew %d: still on the ground, put on their feet", c.rid);
                }
                if (orderFight(c.ped, foe)) logf("crew %d: not fighting yet, order again", c.rid);
                continue;
            }
        }
        c.target = Entity{};

        // Ride along: a free seat in your vehicle, inside it.
        if (veh.valid()) {
            c.outSince = 0;
            std::set<int>& bad = g_outsideSeats[uint64_t(ENTITY::GET_ENTITY_MODEL(veh))];
            if (PED::GET_VEHICLE_PED_IS_USING(c.ped, FALSE) == veh) {
                if (c.seat < 0 || !outsideSeat(c.ped, m, veh, c.seat)) {
                    c.seat = -1;  // looked at once, the moment after it sat down
                    continue;
                }
                bad.insert(c.seat);
            }
            c.seat = -1;
            for (int seat = 0; seat < 8; ++seat)
                if (!bad.count(seat) && VEHICLE::IS_VEHICLE_SEAT_FREE(veh, seat)) {
                    PED::SET_PED_INTO_VEHICLE(c.ped, veh, seat);
                    if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(veh, seat) == c.ped) {
                        c.riding = true;
                        c.following = false;
                        c.seat = seat;
                        break;
                    }
                }
            if (c.seat < 0 && PED::GET_VEHICLE_PED_IS_USING(c.ped, FALSE) == veh) {  // on the outside, and nothing inside is free
                offTheCar(c.ped, slotPos(m, c.slot));
                c.riding = c.following = false;
            }
            continue;  // no seat: wait where it is, it catches up when you get out
        }
        // Out with you, and no order to follow before they are: that called the getting out off (test 043).
        if (gettingOut(c, m, t)) continue;

        // Left far behind (you drove off without a free seat): back to you, out of sight behind you.
        if (gap > 60.f) {
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(c.ped, slotPos(m, c.slot), FALSE, FALSE, FALSE, 0.f);
            c.following = false;
        }
        // Follow: your pace, one step up when behind. Re-issued only when it changes, or it stutters.
        int pace = speed < 2.2f ? 1 : speed < 5.f ? 2 : 3;
        if (gap > 7.f) pace = std::min(3, pace + 1);
        if (!c.following || pace != c.pace || (gap > 6.f && t >= c.refollowAt)) {
            c.refollowAt = t + 3000;
            const Vector3 off = vec(kCrewSlots[c.slot][0], kCrewSlots[c.slot][1], 0.f);
            TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(c.ped, m, off, float(pace), -1, 0.75f, TRUE, FALSE, FALSE, FALSE, FALSE);
            c.following = true;
            c.pace = pace;
        }
    }
}

std::vector<std::string> wrap(const std::string& text, size_t width);
float windowAspect();
float textWidth(const std::string& s, float size);
// Where to draw text of this size so its capitals sit in the middle of a box. The font leaves room above the letters: the
// middle of a capital is 0.73 x the size below the y that drawText takes (measured on a screenshot), not half.
float midText(float top, float height, float size) { return top + height / 2.f - 0.73f * size; }
#include "labels.h"
#include "pocket.h"
#include "paint.h"
#include "build.h"
#include "gang.h"
#include "backup.h"
#include "cars.h"
#include "ranks.h"
#include "boss.h"
#include "roots.h"

namespace zombix { void start(); }  // specialists.h
void loadMapKey();
uint64_t g_nextCrewSide = 0;
void keepCrewOurs() {
    if (now() < g_nextCrewSide) return;
    g_nextCrewSide = now() + 2000;
    for (const CrewMember& c : g_crew)
        if (c.deadAt == 0 && exists(c.ped)) makeOurs(c.ped, !crewFighting() && c.helps < 0), PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(c.ped, TRUE);
}

// The unlock board. A save from before it existed: whatever you already had stays open.
void startBoard() {
    loadBoard();
    const int version = iniInt(g_dataDir + L"\\save.ini", L"board", L"version", 0);
    if (version >= 7) return;
    if (version == 6) {  // before the Money and Services branches: what these two opened is spread over more of them now
        if (has(node::DirtyWork))
            for (const node::Id n : {node::Chemistry, node::GreaseMonkeys, node::BackDoors, node::TrainingGround}) grantNode(n);
        if (has(node::BigBusiness))
            for (const node::Id n : {node::HighRollers, node::CleanMoney}) grantNode(n);
        return saveBoard();
    }
    auto gear = [](int weapon, int vest) {
        if (weapon >= 0) grantNode(weaponNode(kWeapons[weapon].grade));
        grantNode(vestNode(kVests[vest].grade));
    };
    gear(g_kit.weapon, g_kit.vest);
    for (const Recruit& r : g_roster) {
        grantNode(kTiers[r.tier].need);
        gear(r.weapon == kTiers[r.tier].weapon ? -1 : r.weapon, r.vest);  // what you bought, not what they came with
    }
    if (g_bank.lifetime > 0) grantNode(node::Threads);  // the looks were free
    if (nodesOwned())
        notifyf("New: the unlock board. %d things you already had are open, and you have %d street cred to spend.", nodesOwned(), g_bank.cred);
    logf("unlock board: new, %d nodes open from before", nodesOwned());
    saveBoard();
}

// The crew you had: brought back a few seconds after the game is ready (a restart, a reload).
void restoreCrew() {
    loadRoster();
    loadIntel();
    zombix::start();
    loadMapKey();
    startBoard();
    ensureFollowers();
    if (followersPosted() > 0) notifyf("Your crew is back (%d)", std::min(followersPosted(), crewLimit()));
}

// ---- Menu ---------------------------------------------------------------------------------------------------------
// A menu row. A row without `run` is a section header (title only) or an info line (greyed, never selected).
struct Item {
    std::string label, value, desc;  // value: right-aligned; desc: shown under the menu while selected
    std::function<void()> run;
    bool header = false;
    enum Mark { Plain, Locked, TooDear, Owned } mark = Plain;  // how the value is coloured
    uint32_t tint = 0;                                         // or the value in this colour
    int ghost = -1;                                            // the piece it puts down: shown where it will stand
    int points = 0;                                            // the id of the piece it is about: marked
    bool note = false;                                         // only explains: can be selected for its text, Enter does nothing
};

// What a row gets that only explains something: action(label, text, readOnly, value).
void readOnly() {}

Item action(std::string label, std::string desc, std::function<void()> run, std::string value = "") {
    Item i;
    i.label = std::move(label), i.desc = std::move(desc), i.run = std::move(run), i.value = std::move(value);
    const auto f = i.run.target<void (*)()>();
    i.note = f && *f == &readOnly;
    return i;
}
Item info(std::string label, std::string value = "") {
    Item i;
    i.label = std::move(label), i.value = std::move(value);
    return i;
}
Item header(std::string label) {
    Item i;
    i.label = std::move(label), i.header = true;
    return i;
}

// A row for something that needs a rank and money or cred: locked (with what unlocks it), too dear, or for sale.
Item gated(Item i, int needRank, double cash, int cred) {
    if (rankIndex() < needRank) {
        const Rank& r = g_eco.ranks[size_t(needRank)];
        i.mark = Item::Locked;
        i.value = "Locked: " + r.name;
        i.desc = "LOCKED. Opens at rank " + r.name + ": " + std::to_string(r.cred) + " street cred earned, you earned " +
                 std::to_string(g_bank.lifetime) + ". " + i.desc;
    } else if (g_bank.cash < cash || g_bank.cred < cred) {
        i.mark = Item::TooDear;
        i.desc = std::string("You can't pay for this yet. ") + i.desc;
    }
    return i;
}
Item owned(Item i, const char* value) {
    i.mark = Item::Owned, i.value = value;
    return i;
}

bool g_menuOpen = false;
void closeMenu() { g_menuOpen = false; }
int g_sel = 0;
volatile bool g_keyMenu = false, g_keyUp = false, g_keyDown = false, g_keyEnter = false, g_keyBack = false;
volatile bool g_keyLeft = false, g_keyRight = false;  // turn the ghost
int g_ghostRow = -1, g_pointRow = 0;                  // Item::ghost and Item::points of the selected row

// The game's map stands everything still, us too, and the overlay keeps its last picture: the name plates hung over it
// (test 042). And only the turfs near you have a circle. So both are put right the moment you press the key for it. Which key
// that is, is yours to choose: it is the one after which the game stands still most of the times you press it.
struct KeyStat {
    int presses = 0, stills = 0;
};
std::map<DWORD, KeyStat> g_keyStats;
DWORD g_lastKey = 0, g_mapKey = 0;
uint64_t g_lastKeyAt = 0, g_noPlatesUntil = 0;
bool g_openMap = false;
bool opensMap(DWORD key) {
    if (key == g_mapKey || key == VK_ESCAPE) return true;
    const KeyStat& k = g_keyStats[key];
    return k.stills >= 1 && k.stills * 2 >= k.presses;
}
void loadMapKey() {
    g_mapKey = DWORD(iniInt(g_dataDir + L"\\save.ini", L"ui", L"map_key", 0));
    g_mapKeyWorks = g_mapKey != 0;
    if (!g_mapKey) g_mapKey = 'M';
}
void stoodStill(uint64_t from, uint64_t until) {  // the game, between these moments
    if (until - from < 1500 || !g_lastKey || from > g_lastKeyAt + 1200) return;
    KeyStat& k = g_keyStats[g_lastKey];
    ++k.stills;
    logf("the game stood still %.1f s after key %u (%d of %d)", double(until - from) / 1000.0, unsigned(g_lastKey), k.stills, k.presses);
    if (g_lastKey == VK_ESCAPE || (g_lastKey == g_mapKey && g_mapKeyWorks) || k.stills < 2 || !opensMap(g_lastKey)) return;
    g_mapKey = g_lastKey, g_mapKeyWorks = true;
    WritePrivateProfileStringW(L"ui", L"map_key", std::to_wstring(g_mapKey).c_str(), (g_dataDir + L"\\save.ini").c_str());
}
#include "typing.h"

// The menu key, chosen in the menu: the next key you press (Esc: keep the old one). Any key will do but those the menu itself
// needs (Enter, Backspace, the arrows) and Ctrl (the menu key doesn't count with Ctrl held); one that something else also
// uses (the runners, ViceMenu, VISE, ViceHook, Kerosene, the game) is taken all the same, with a word about it.
volatile bool g_pickKey = false;
volatile int g_pickedKey = 0;
std::string keyName(int vk) {
    if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "Num " + std::to_string(vk - VK_NUMPAD0);
    switch (vk) {
    case VK_HOME: return "Home";
    case VK_END: return "End";
    case VK_PRIOR: return "Page Up";
    case VK_NEXT: return "Page Down";
    case VK_DELETE: return "Delete";
    case VK_INSERT: return "Insert";
    case VK_MULTIPLY: return "Num *";
    case VK_DIVIDE: return "Num /";
    case VK_SUBTRACT: return "Num -";
    case VK_ADD: return "Num +";
    case VK_DECIMAL: return "Num .";
    case VK_SCROLL: return "Scroll Lock";
    case VK_PAUSE: return "Pause";
    case VK_ESCAPE: return "Esc";
    case VK_RETURN: return "Enter";
    case VK_SPACE: return "Space";
    }
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) return std::string(1, char(vk));
    return "key " + std::to_string(vk);
}
// Kerosene's keys when it chooses them itself (its settings.ini, "auto"): ghost, clean, noclip, first person.
bool keroseneRuns() { return GetModuleHandleW(L"Kerosene.asi") != nullptr; }
bool keroseneKey(int vk) { return vk == VK_F1 || vk == VK_F3 || vk == VK_F11 || vk == VK_F12; }
const char* keyRefused(int vk) {  // why not, or nullptr
    if (vk == VK_RETURN || vk == VK_BACK || vk == VK_UP || vk == VK_DOWN || vk == VK_LEFT || vk == VK_RIGHT) return "one the menu needs";
    if (vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL) return "Ctrl: the menu key doesn't count with it";
    return nullptr;
}
const char* keyShared(int vk) {  // who else uses it, or nullptr
    if (vk == VK_F2 || (vk >= VK_F5 && vk <= VK_F10)) return "the runner (larp, VODKA)";
    if (keroseneKey(vk) && keroseneRuns()) return "Kerosene (ghost, clean, noclip or first person)";
    if (vk == VK_F4) return "ViceMenu and VISE";
    if (vk == VK_INSERT) return "ViceHook (its reload key)";
    const bool loose = (vk >= VK_F1 && vk <= VK_F24) || (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) || vk == VK_HOME || vk == VK_END ||
                       vk == VK_PRIOR || vk == VK_NEXT || vk == VK_DELETE || vk == VK_MULTIPLY || vk == VK_DIVIDE || vk == VK_SUBTRACT ||
                       vk == VK_ADD || vk == VK_DECIMAL || vk == VK_SCROLL || vk == VK_PAUSE;
    return loose ? nullptr : "the game, maybe";
}
void setMenuKey(int vk) {
    g_cfg.menuKey = vk;
    WritePrivateProfileStringW(L"keys", L"menu", std::to_wstring(vk).c_str(), (g_dir + L"\\TurfWar.ini").c_str());
    logf("menu key: %s (%d)", keyName(vk).c_str(), vk);
}
// In the menu, once a frame: the key that was pressed while choosing one.
void pickedKey() {
    if (!g_pickKey) return;
    if (!g_menuOpen) return void(g_pickKey = false);
    const int k = g_pickedKey;
    if (!k) return;
    g_pickedKey = 0;
    g_pickKey = false;
    if (k == VK_ESCAPE) return notifyf("The menu key stays %s.", keyName(g_cfg.menuKey).c_str());
    if (k == g_cfg.menuKey) return notifyf("The menu key stays %s.", keyName(k).c_str());
    if (const char* why = keyRefused(k)) {
        g_pickKey = true;
        static int lastKey = 0;  // held, or the key's repeat coming in as new presses (seen with F8 in larp): say it once
        static uint64_t lastAt = 0;
        if (k == lastKey && now() - lastAt < 2000) return void(lastAt = now());
        lastKey = k, lastAt = now();
        return notifyf("%s can't be the menu key: it's %s. Press another one, or Esc.", keyName(k).c_str(), why);
    }
    setMenuKey(k);
    if (const char* also = keyShared(k))
        notifyf("The Vice Wars menu opens with %s now. %s uses it too: both will answer it.", keyName(k).c_str(), also);
    else notifyf("The Vice Wars menu opens with %s now.", keyName(k).c_str());
}

void onKey(DWORD key, WORD, BYTE scan, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (isUpNow) return;
    if (g_pickKey) {  // choosing the menu key: this one is it
        if (!wasDownBefore) g_pickedKey = int(key);
        return;
    }
    if (g_typing.on) return typeKey(key, scan, wasDownBefore != FALSE);
    if (!wasDownBefore) {
        g_lastKey = key, g_lastKeyAt = now();
        ++g_keyStats[key].presses;
        if (opensMap(key)) g_noPlatesUntil = now() + 900, g_openMap = true;
    }
    // Not with Ctrl: Ctrl+F12 is LarpMoreBetter's bug report
    if (int(key) == g_cfg.menuKey && !wasDownBefore && !(GetAsyncKeyState(VK_CONTROL) & 0x8000)) g_keyMenu = true;
    if (!g_menuOpen) return;
    if (key == VK_UP) g_keyUp = true;          // repeats allowed: hold to scroll
    else if (key == VK_DOWN) g_keyDown = true;
    else if (key == VK_LEFT) g_keyLeft = true;
    else if (key == VK_RIGHT) g_keyRight = true;
    else if (key == VK_RETURN && !wasDownBefore) g_keyEnter = true;
    else if (key == VK_BACK && !wasDownBefore) g_keyBack = true;
}

void addTurfHere() {
    const Vector3 at = coords(me());
    const std::string owner = g_gangs.empty() ? kPlayerId : g_gangs[0].id;
    Turf t;
    for (size_t n = g_turfs.size() + 1;; ++n) {  // a name nobody has
        t.name = "Turf " + std::to_string(n);
        bool taken = false;
        for (const Turf& o : g_turfs) taken = taken || o.name == t.name;
        if (!taken) break;
    }
    t.center = vec(at.x, at.y, 10.f);
    t.radius = 50.f;
    t.firstOwner = t.owner = owner;
    if (FILE* f = _wfopen((g_dataDir + L"\\turfs.txt").c_str(), L"ab")) {
        fprintf(f, "%s | %.0f, %.0f | %.0f | %s\n", t.name.c_str(), at.x, at.y, t.radius, owner.c_str());
        fclose(f);
    }
    if (g_turfs.size() == g_turfs.capacity()) return notifyf("It's in turfs.txt: restart the game to see it.");
    g_turfs.push_back(t);
    placeInDistricts();
    updateDistricts(false);
    showTurf(g_turfs.back());
    notifyf("Added %s (%s) at %.0f, %.0f: rename it in turfs.txt", t.name.c_str(), ownerName(owner).c_str(), at.x, at.y);
}

void resetTurfs() {
    if (g_war.on || g_attack.phase != Attack::None) return notifyf("Not in the middle of a fight.");
    std::wstring owners;
    for (Turf& t : g_turfs) {
        const bool was = t.owner == kPlayerId;
        t.owner = t.firstOwner;
        owners += widen(t.name) + L"=" + widen(t.owner), owners += L'\0';
        if (was && t.owner != kPlayerId) {  // what you built there goes with it
            t.stash = 0.f, t.security = t.vault = 0;
            for (RacketSlot& s : t.rackets) s = RacketSlot{};
            t.stored.clear();
            for (const Piece& p : t.pieces) deleteEntity(p.obj);
            t.pieces.clear();
            leaveTurfCar(t), t.car = TurfCar{};
            for (Recruit& r : g_roster)
                if (r.post == t.name) r.post = "reserve";
        }
        if (t.areaBlip) showTurf(t);
    }
    owners += L'\0';
    WritePrivateProfileSectionW(L"owners", owners.c_str(), (g_dataDir + L"\\save.ini").c_str());
    g_baseDirty = true;
    for (District& d : g_districts) d.heat = d.respect = 0.f, d.rule = 0;
    g_reclaim = Reclaim{};
    saveBuilds();
    saveRoster();
    if (g_favour.on) endFavour(false);
    updateDistricts(false);
    notifyf("All turfs are back with their first owners");
}

std::string districtLine(const District& d);
Item powerRow(int district);
bool g_turfMap = false;  // the menu's turf map is open

// The turf map's background: our own survey of the ground, made while you play (nothing is read from the game's
// files). The world is cut into 20 m cells; each tick a few unknown cells near you are probed: water (the water's
// surface above the ground), road, or land. Kept in TurfWar\mapcache.txt, so the map fills in as you explore.
namespace survey {
constexpr float kCell = 20.f;
enum : uint8_t { Unknown = 0, Water = 1, Land = 2, Road = 3 };
std::unordered_map<int64_t, uint8_t> g_cells;
bool g_loaded = false, g_dirty = false;
int64_t key(int ix, int iy) { return (int64_t(ix) << 32) ^ int64_t(uint32_t(iy)); }
uint8_t at(int ix, int iy) {
    const auto it = g_cells.find(key(ix, iy));
    return it == g_cells.end() ? Unknown : it->second;
}
std::wstring path() { return g_dataDir + L"\\mapcache.txt"; }
void load() {
    g_loaded = true;
    if (FILE* f = _wfopen(path().c_str(), L"r")) {
        int ix, iy, t;
        while (fscanf(f, "%d %d %d", &ix, &iy, &t) == 3) g_cells[key(ix, iy)] = uint8_t(t);
        fclose(f);
    }
    logf("map survey: %zu cells known", g_cells.size());
}
void save() {
    if (!g_dirty) return;
    g_dirty = false;
    if (FILE* f = _wfopen(path().c_str(), L"w")) {
        for (const auto& c : g_cells) fprintf(f, "%d %d %d\n", int(c.first >> 32), int(int32_t(uint32_t(c.first))), int(c.second));
        fclose(f);
    }
}
// Probe up to 24 unknown cells within 220 m of you (the ground further out may not be loaded).
void tick() {
    if (!g_loaded) load();
    const Ped p = me();
    if (!p.valid()) return;
    const Vector3 at0 = coords(p);
    for (int n = 0, tries = 0; n < 24 && tries < 80; ++tries) {
        const float a = frand(0.f, 6.2831853f), r = 220.f * std::sqrt(frand(0.f, 1.f));
        const int ix = int(std::floor((at0.x + std::cos(a) * r) / kCell)), iy = int(std::floor((at0.y + std::sin(a) * r) / kCell));
        if (at(ix, iy) != Unknown) continue;
        const Vector3 c = vec((float(ix) + 0.5f) * kCell, (float(iy) + 0.5f) * kCell, at0.z);
        float gz;
        if (!groundZ(c.x, c.y, at0.z + 120.f, &gz)) continue;  // not loaded: try later
        alignas(16) float wz[4] = {};
        const bool water = WATER::GET_WATER_HEIGHT(vec(c.x, c.y, gz + 50.f), reinterpret_cast<Any>(wz)) && wz[0] > gz + 0.3f;
        uint8_t t = water ? Water : Land;
        if (!water && PATHFIND::IS_POINT_ON_ROAD(vec(c.x, c.y, gz + 0.5f), Entity{})) t = Road;
        g_cells[key(ix, iy)] = t;
        g_dirty = true;
        ++n;
    }
}
}  // namespace survey

namespace overlay { uint32_t colourOf(const std::string& owner); }
// Our own colour for an owner: as on the game's map when Vice Wars colours it (overlay.h); else your crew aqua, each gang
// one of the brand's colours (by its place in gangs.txt).
uint32_t ownerColour(const std::string& owner) {
    if (const uint32_t c = overlay::colourOf(owner)) return (c << 8) | 0xFFu;
    static const uint32_t kGangColours[] = {0xFF2E88FF, 0xFFC94AFF, 0xFF8C42FF, 0xB48CFFFF, 0xFF4747FF, 0x7CFF6BFF};
    if (owner == kPlayerId) return 0x22E5D4FF;
    for (size_t i = 0; i < g_gangs.size(); ++i)
        if (g_gangs[i].id == owner) return kGangColours[i % 6];
    return 0x9B8DB8FF;
}

// The turf map: the turfs within 1.5 km of you (or else around the nearest one), drawn to scale as circles of
// strips (the overlay has rectangles only), each with its name; you as a white square; a legend underneath.
void drawTurfMap(float px, float py, float pw, float ph) {
    drawRect(px, py, pw, ph, 0x0D0A1AEB);
    drawRect(px, py, pw, 0.004f, 0xFF2E88FF);
    drawText("TURF MAP", px + 0.012f, py + 0.012f, 0.017f, 0x22E5D4FF, 0);
    const Vector3 at = coords(me());
    int nearest = -1;
    float best = 1e9f;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        const float d = dist2d(at, g_turfs[i].center);
        if (d < best) best = d, nearest = int(i);
    }
    if (nearest < 0) return;
    const Vector3 focus = best < 1500.f ? at : g_turfs[size_t(nearest)].center;
    std::vector<size_t> shown;
    float minX = focus.x, maxX = focus.x, minY = focus.y, maxY = focus.y;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        const Turf& t = g_turfs[i];
        if (dist2d(t.center, focus) > 1500.f) continue;
        shown.push_back(i);
        minX = std::min(minX, t.center.x - t.radius), maxX = std::max(maxX, t.center.x + t.radius);
        minY = std::min(minY, t.center.y - t.radius), maxY = std::max(maxY, t.center.y + t.radius);
    }
    const float aspect = windowAspect(), top = py + 0.045f, legendH = 0.035f;
    const float areaW = pw - 0.03f, areaH = ph - 0.06f - legendH;
    const float spanX = std::max(maxX - minX, 100.f), spanY = std::max(maxY - minY, 100.f);
    const float kx = std::min(areaW / spanX, areaH / (spanY * aspect)), ky = kx * aspect;  // metres to screen units
    const float ox = px + 0.015f + (areaW - spanX * kx) / 2.f, oy = top + (areaH - spanY * ky) / 2.f;
    auto sx = [&](float x) { return ox + (x - minX) * kx; };
    auto sy = [&](float y) { return oy + (maxY - y) * ky; };
    // Background: the surveyed cells, a row at a time, runs of the same kind drawn as one rectangle.
    {
        const int ix0 = int(std::floor(minX / survey::kCell)), ix1 = int(std::floor(maxX / survey::kCell));
        const int iy0 = int(std::floor(minY / survey::kCell)), iy1 = int(std::floor(maxY / survey::kCell));
        const float cw = survey::kCell * kx, chh = survey::kCell * ky;
        for (int iy = iy0; iy <= iy1; ++iy) {
            int run = ix0;
            uint8_t kind = survey::at(ix0, iy);
            for (int ix = ix0 + 1; ix <= ix1 + 1; ++ix) {
                const uint8_t k = ix <= ix1 ? survey::at(ix, iy) : 255;
                if (k == kind) continue;
                if (kind != survey::Unknown) {
                    const uint32_t col = kind == survey::Water ? 0x16124AFF : kind == survey::Road ? 0x5A5280FF : 0x2C2650FF;
                    const float x0 = std::max(sx(float(run) * survey::kCell), px + 0.004f);
                    const float x1 = std::min(sx(float(ix) * survey::kCell), px + pw - 0.004f);
                    const float y0 = sy(float(iy + 1) * survey::kCell);
                    if (x1 > x0 && y0 >= top && y0 + chh <= py + ph - legendH) drawRect(x0, y0, x1 - x0, chh + 0.0004f, col);
                }
                run = ix, kind = k;
            }
        }
        (void)cw;
    }
    for (size_t i : shown) {
        const Turf& t = g_turfs[i];
        const uint32_t c = ownerColour(t.owner);
        const float cx = sx(t.center.x), cy = sy(t.center.y), rx = t.radius * kx, ry = t.radius * ky;
        const int strips = std::clamp(int(ry * 900.f), 8, 28);
        for (int k = 0; k < strips; ++k) {
            const float v = -1.f + (float(k) + 0.5f) * 2.f / float(strips), half = rx * std::sqrt(1.f - v * v);
            const float y0 = cy + v * ry - ry / float(strips), hh = ry * 2.f / float(strips) + 0.0004f;
            drawRect(cx - half, y0, half * 2.f, hh, (c & 0xFFFFFF00u) | 0x58);
            const float edge = std::max(0.0018f, half * 0.12f);  // a brighter rim
            drawRect(cx - half, y0, edge, hh, (c & 0xFFFFFF00u) | 0xE0);
            drawRect(cx + half - edge, y0, edge, hh, (c & 0xFFFFFF00u) | 0xE0);
        }
        const bool war = g_war.on && g_war.turf == int(i);
        const bool room = shown.size() <= 14 || dist2d(t.center, focus) < 450.f;  // in the city the names would run into each other
        if (room || war) drawText(t.name.c_str(), cx, midText(cy, 0.f, 0.0135f), 0.0135f, war ? 0xFF4747FF : 0xF5EFFFFF, 1);
    }
    for (size_t di = 0; di < g_districts.size(); ++di) {  // a district's name over the top of its turfs
        float sum = 0.f, high = -1e9f;
        int n = 0;
        for (size_t i : shown)
            if (g_turfs[i].district == int(di)) sum += g_turfs[i].center.x, high = std::max(high, g_turfs[i].center.y + g_turfs[i].radius), ++n;
        if (!n) continue;
        const District& d = g_districts[di];
        const std::string label = d.name + (d.need ? "  " + districtLine(d) : "");
        drawText(label.c_str(), sx(sum / float(n)), std::max(top - 0.004f, sy(high) - 0.020f), 0.0150f, d.boss ? 0x22E5D4FF : 0xFFC94AFF, 1);
    }
    {  // you: a white square, with a pink dot where you look
        const float ux = sx(at.x), uy = sy(at.y), look = camHeading();
        drawRect(ux - 0.004f, uy - 0.004f * aspect, 0.008f, 0.008f * aspect, 0xFFFFFFFF);
        const float dx = -std::sin(look) * 0.011f, dy = -std::cos(look) * 0.011f * aspect;
        drawRect(ux + dx - 0.0025f, uy + dy - 0.0025f * aspect, 0.005f, 0.005f * aspect, 0xFF2E88FF);
        drawText("YOU", ux, uy + 0.008f * aspect, 0.012f, 0xFFFFFFFF, 1);
    }
    // scale bar: 250 m
    {
        const float bx = px + pw - 0.015f - 250.f * kx, byy = py + 0.022f;
        drawRect(bx, byy, 250.f * kx, 0.003f, 0xF5EFFFC0);
        drawText("250 m", bx + 125.f * kx, byy + 0.005f, 0.012f, 0xF5EFFFC0, 1);
        drawText("N ^", bx - 0.02f, byy - 0.006f, 0.013f, 0xF5EFFFC0, 1);
    }
    // legend
    float lx = px + 0.012f;
    const float ly = py + ph - legendH + 0.008f;
    auto chip = [&](const std::string& owner, const std::string& name) {
        drawRect(lx, ly + 0.003f, 0.010f, 0.010f * aspect, ownerColour(owner));
        drawText(name.c_str(), lx + 0.014f, midText(ly + 0.003f, 0.010f * aspect, 0.0135f), 0.0135f, 0xF5EFFFD0, 0);
        lx += 0.024f + textWidth(name, 0.0135f);
    };
    chip(kPlayerId, g_cfg.playerGang);
    for (const Gang& g : g_gangs) chip(g.id, g.name);
}

int g_gangPage = -1;  // the rival whose page is open in the menu
enum Page {
    PageMain, PageRoster, PageMember, PageHire, PageArmory, PageLook,
    PageTurf, PageRackets, PageEquipment, PagePieces, PageTurfCar, PageGuards,  // only on a turf of yours
    PageBoard, PageBranch, PageDistricts, PageDistrict, PageRides, PageColours,
    PageRules, PageFavour, PageTrade, PageTalk,
    PageGang, PageGangCars, PagePaint, PageJobs, PageShow, PageBusiness
};
int g_page = PageMain, g_memberId = 0, g_armoryFor = 0;  // g_armoryFor: a recruit's id, or 0 for the standard kit

#include "spots.h"
#include "shopkeep.h"
#include "robbery.h"
#include "hit.h"
#include "specialists.h"
#include "pages.h"
#include "gang_pages.h"
#include "overlay.h"

void rankRows(std::vector<Item>& items, const Recruit& r);  // gang_pages.h
void renameMember(int rid);
std::string postText(const Recruit& r) {
    if (inBackup(r.id)) return "in a backup car";
    if (r.job >= 0) return "on a job " + mmss(r.jobLeft);
    if (r.hospital > 0) {
        char b[32];
        snprintf(b, sizeof(b), "hospital %d:%02d", r.hospital / 60, r.hospital % 60);
        return b;
    }
    return r.post == "follow" ? "with you" : r.post == "reserve" ? "home" : "guards " + r.post;
}

void specialistRows(std::vector<Item>& items);  // specialists.h
std::string tradeValue(const Recruit& r);
std::string loyaltyValue(const Recruit& r);

std::vector<Item> crewPageItems() {
    std::vector<Item> items;
    auto back = [](int to) { return action("Back", "Back.", [to] { g_page = to; }); };
    if (g_page == PageRoster) {
        items.push_back(header("ROSTER  " + std::to_string(g_roster.size()) + "/" + std::to_string(rosterMax())));
        if (g_roster.empty()) items.push_back(info("Nobody yet", "hire someone"));
        for (const Recruit& r : g_roster) {
            const int id = r.id;
            items.push_back(action(r.name,
                                   (r.rank ? std::string(kCrewRanks[r.rank].name) + ". " : std::string()) + kTiers[r.tier].name + ", level " + std::to_string(r.level) + ". " +
                                       kTraits[r.trait].name + ": " + kTraits[r.trait].text + ". " + std::to_string(r.kills) +
                                       " kills in " + std::to_string(r.wars) + " fights. " + kWeapons[r.weapon].name + ", " +
                                       kVests[r.vest].name + ". " + kLoyalty[loyaltyLevel(r)].name +
                                       (r.spec >= 0 ? std::string(", your ") + kSpecs[r.spec].lower : std::string()) + ".",
                                   [id] { g_memberId = id, g_page = PageMember; },
                                   (readyForRank(r) ? "!  " : "") + std::string(r.rank ? kCrewRanks[r.rank].name : r.spec >= 0 ? kSpecs[r.spec].brief : kTiers[r.tier].name) + " Lv " + std::to_string(r.level) + "  " + postText(r)));
        }
        items.push_back(back(PageMain));
    } else if (g_page == PageMember) {
        const Recruit* r = recruitById(g_memberId);
        if (!r) {
            g_page = PageRoster;
            return crewPageItems();
        }
        const int id = r->id;
        items.push_back(header(r->name));
        items.push_back(info(kTiers[r->tier].name, "Lv " + std::to_string(r->level) + "  (" + std::to_string(r->xp) + "/" +
                                                       std::to_string(xpToNext(r->level)) + " xp)"));
        items.push_back(info(kTraits[r->trait].name, kTraits[r->trait].text));
        items.push_back(info("Health / aim", std::to_string(memberHealth(*r)) + " / " + std::to_string(memberAccuracy(*r))));
        items.push_back(info("Record", std::to_string(r->kills) + " kills, " + std::to_string(r->wars) + " fights"));
        items.push_back(info("Gear", std::string(kWeapons[r->weapon].name) + ", " + kVests[r->vest].name));
        items.push_back(info("Wage", money(memberWage(*r)) + " a minute when with you"));
        items.push_back(info("Where", postText(*r)));
        rankRows(items, *r);
        items.push_back(header("LOYALTY"));
        items.push_back(info("Loyalty", loyaltyValue(*r)));
        if (const int next = loyaltyLevel(*r) + 1; next < kLoyaltyLevels)
            items.push_back(action("Next step", std::string(kLoyalty[next].name) + ": " + kLoyalty[next].text +
                                                    ". It grows while they walk with you, and with every war won, raid held and bullet taken together.",
                                   readOnly, kLoyalty[next].name));
        Item trade = action(r->spec >= 0 ? "Another trade" : "Teach a trade",
                            "A trade counts while they walk with you, and gets better with loyalty.",
                            [id] {
                                const Recruit* q = recruitById(id);
                                if (q && loyaltyLevel(*q) < 1) return notifyf("%s doesn't know you well enough yet. Take them along for a while.", q->name.c_str());
                                g_page = PageTrade;
                            },
                            tradeValue(*r));
        if (loyaltyLevel(*r) < 1) trade.mark = Item::Locked;
        items.push_back(trade);
        items.push_back(header("ORDERS"));
        items.push_back(action("Come with me", "Follows you and fights with you. Paid a wage every minute.",
                               [id] { setPost(id, "follow"); }));
        items.push_back(action("Go home", "Waits at home, in reserve. No wage.", [id] { setPost(id, "reserve"); }));
        int rows = 0;
        for (size_t ti : turfsByDistance()) {  // the nearest; on a turf itself its own menu posts guards too
            const Turf& t = g_turfs[ti];
            if (t.owner != kPlayerId || t.safe) continue;
            if (++rows > 8) break;
            int n = 0;
            for (const Recruit& o : g_roster) n += o.post == t.name;
            const std::string name = t.name;
            items.push_back(action("Guard " + t.name, "Stands guard there, no wage. Guards are around when you are near.",
                                   [id, name] { setPost(id, name); }, std::to_string(n) + "/" + std::to_string(guardSlots())));
        }
        items.push_back(header("GEAR"));
        items.push_back(action("Armory", "Buy a weapon or a vest for " + r->name + ".",
                               [id] { g_armoryFor = id, g_page = PageArmory; }));
        if (r->tier + 1 < kTierCount) {
            const Tier& next = kTiers[r->tier + 1];
            items.push_back(nodeGated(action("Promote to " + std::string(next.name),
                                             "From level 5. The level starts over, on better base stats.",
                                             [id] { promote(id); }, money(next.cost / 2)), next.need, next.cost / 2));
        }
        items.push_back(action("Another name", "Type what you want to call them. Tab gives you an idea.", [id] { renameMember(id); }));
        items.push_back(action("New clothes", std::string("A new look from your crew look (") + kLooks[g_look].name + ").",
                               [id] { newLook(id); }));
        items.push_back(action("Kick out of the gang", "Gone for good, with everything they learned.", [id] {
            if (sure("kick them out for good")) fire(id), g_page = PageRoster;
        }));
        items.push_back(back(PageRoster));
    } else if (g_page == PageHire) {
        items.push_back(header("HIRE"));
        items.push_back(info("Standard kit", (g_kit.weapon >= 0 ? std::string(kWeapons[g_kit.weapon].name) : "own weapon") +
                                                 ", " + kVests[g_kit.vest].name));
        for (int i = 0; i < kTierCount; ++i) {
            const Tier& t = kTiers[i];
            char d[320];
            snprintf(d, sizeof(d), "%s Health %d, aim %d, wage %d a minute. Comes with a trait of their own. The price includes the standard kit.",
                     t.blurb, t.health, t.accuracy, t.wage);
            items.push_back(nodeGated(action(t.name, d, [i] { hire(i); }, money(t.cost + kitPrice())), t.need, t.cost + kitPrice()));
        }
        items.push_back(back(PageMain));
    } else if (g_page == PageArmory) {
        const Recruit* r = g_armoryFor ? recruitById(g_armoryFor) : nullptr;
        const int forId = r ? g_armoryFor : 0;
        items.push_back(header(r ? "ARMORY: " + r->name : "STANDARD KIT"));
        if (!r) items.push_back(info("Street cred", std::to_string(g_bank.cred)));
        items.push_back(header("WEAPONS"));
        for (int w = 0; w < kWeaponCount; ++w) {
            const Gear& g = kWeapons[w];
            const bool worn = r ? r->weapon == w : g_kit.weapon == w;
            const std::string price = r ? money(gearPrice(g.price)) : std::to_string(kitCred(g.grade)) + " cred";
            const Item it = action(g.name, r ? "Buy it and hand it over." : "Every new hire gets one, and pays " + money(gearPrice(g.price)) + " for it.",
                                   [forId, w] { buyWeapon(forId, w); }, price);
            items.push_back(worn                         ? owned(it, "equipped")
                            : has(weaponNode(g.grade)) ? gated(it, 0, r ? gearPrice(g.price) : 0, r ? 0 : kitCred(g.grade))
                                                       : nodeGated(it, weaponNode(g.grade), 0));
        }
        items.push_back(header("VESTS"));
        for (int v = 0; v < kVestCount; ++v) {
            const Vest& g = kVests[v];
            const bool worn = r ? r->vest == v : g_kit.vest == v;
            const std::string price = r ? money(gearPrice(g.price)) : std::to_string(kitCred(g.grade)) + " cred";
            const Item it = action(g.name, "+" + std::to_string(g.health) + " health.", [forId, v] { buyVest(forId, v); }, price);
            items.push_back(worn                       ? owned(it, "worn")
                            : has(vestNode(g.grade)) ? gated(it, 0, r ? gearPrice(g.price) : 0, r ? 0 : kitCred(g.grade))
                                                     : nodeGated(it, vestNode(g.grade), 0));
        }
        items.push_back(back(r ? PageMember : PageMain));
    } else if (g_page == PageLook) {
        items.push_back(header("CREW LOOK"));
        for (int l = 0; l < kLookCount; ++l)
            items.push_back(nodeGated(action(kLooks[l].name, "New hires dress like this. The others too, with New clothes on their page.",
                                             [l] {
                                                 if (l >= 2 && !has(node::Threads)) return notifyf("First Threads, on the unlock board under Style.");
                                                 g_look = l;
                                                 saveRoster();
                                                 notifyf("Crew look: %s", kLooks[l].name);
                                             },
                                             l == g_look ? "current" : ""), l < 2 ? node::None : node::Threads, 0));
        items.push_back(back(PageMain));
    }
    return items;
}


std::vector<Item> gangPageItems() {
    std::vector<Item> items;
    const Gang& g = g_gangs[size_t(g_gangPage)];
    items.push_back(header(g.name));
    const int st = standing(g.id);
    items.push_back(info("Standing", std::string(standingName(st)) + "  " + std::to_string(st) + "/100"));
    if (const std::string w = hit::warning(g.id); !w.empty()) items.push_back(info("Hits", w));
    if (strongGang(g.id)) items.push_back(info("Key Lento", "One of the two strongest: they hold nothing there and send nobody there."));
    items.push_back(info("Style", kPersonalityNames[int(g.personality)]));
    items.push_back(info("Strength", std::string(forceName(g)) + ", about " + std::to_string(expectedForce(g)) + " in a war"));
    if (!g.boss.name.empty()) items.push_back(info("Boss", g.boss.name + (g.bossNick.empty() ? "" : " \"" + g.bossNick + "\"")));
    for (const Person& l : g.lieutenants) items.push_back(info("Lieutenant", l.name));
    int held = 0;
    for (const Turf& t : g_turfs) held += t.owner == g.id;
    items.push_back(header("TURFS (" + std::to_string(held) + ")"));
    int rows = 0;
    for (size_t ti : turfsByDistance()) {  // the nearest: rows you can't select don't scroll
        const Turf& t = g_turfs[ti];
        if (t.owner != g.id) continue;
        if (++rows > 8) break;
        const District* d = districtOf(t);
        items.push_back(info(t.name, (d ? d->name + "  " : "") + distanceText(t.center)));
    }
    if (held > 8) items.push_back(info("and " + std::to_string(held - 8) + " more", "see Districts"));
    if (st < 60) {
        const int gang = g_gangPage;
        items.push_back(gated(action("Send a peace offering", "15 better standing. Below 20 they shoot on sight, and the worse it is the more they come for you.",
                                     [gang] { sendPeace(gang); }, money(peaceCash()) + " + " + std::to_string(kPeaceCred) + " cred"),
                              0, peaceCash(), kPeaceCred));
    }
    items.push_back(action("Back", "Back to the menu.", [] { g_gangPage = -1; }));
    return items;
}

// A rival's story and what it thinks of you, beside the menu on its page.
void drawGangLore(float bx, float by) {
    const Gang& g = g_gangs[size_t(g_gangPage)];
    std::vector<std::string> lines = wrap(g.bio, 40);
    const int st = standing(g.id);
    const float bw = 0.24f, lh = 0.021f;
    const float bh = 0.090f + lh * float(lines.size()) + (g.linesStart.empty() ? 0.f : lh * 3.f);
    drawRect(bx, by, bw, bh, 0x0D0A1AEB);
    drawRect(bx, by, 0.003f, bh, ownerColour(g.id));
    float y = by + 0.010f;
    drawText("STANDING", bx + 0.012f, y, 0.0135f, 0x9B8DB8FF, 0);
    drawText(standingName(st), bx + bw - 0.012f, y, 0.0145f, standingColour(st), 2);
    y += 0.026f;
    drawRect(bx + 0.012f, y, bw - 0.024f, 0.008f, 0x2C2650FF);  // the bar, with a mark where they turn hostile
    drawRect(bx + 0.012f, y, (bw - 0.024f) * float(st) / 100.f, 0.008f, standingColour(st));
    drawRect(bx + 0.012f + (bw - 0.024f) * float(kAtWar) / 100.f, y - 0.003f, 0.0015f, 0.014f, 0xFF4747FF);
    y += 0.022f;
    for (const std::string& l : lines) drawText(l.c_str(), bx + 0.012f, y, 0.0145f, 0xF5EFFFE0, 0), y += lh;
    if (!g.linesStart.empty()) {
        y += 0.008f;
        for (const std::string& l : wrap("\"" + fill(g.linesStart[0], "your turf") + "\"", 40))
            drawText(l.c_str(), bx + 0.012f, y, 0.0140f, 0xFFC94AFF, 0), y += lh;
    }
}

std::vector<Item> menuItems(int here) {
    if (g_gangPage >= 0 && g_gangPage < int(g_gangs.size())) return gangPageItems();
    if (g_page >= PageTurf) {
        std::vector<Item> page = newPageItems(here);
        if (!page.empty()) return page;
        g_page = PageMain;
    }
    if (g_page != PageMain) return crewPageItems();
    g_gangPage = -1;
    std::vector<Item> items;
    callRows(items);
    if (fightHere()) {
        items.push_back(header("FIGHT"));
        const int wait = backupWait(), price = backupPrice(), home = int(backupCrew().size());
        char left[32];
        snprintf(left, sizeof(left), "in %d:%02d", wait / 60, wait % 60);
        const Item it = action("Call backup", std::to_string(backupSeats()) + " people in a car: " + std::to_string(home) +
                                                  " from your reserve, hired guns for the rest. They go home when the fight is over.",
                               [] { callBackup(); }, wait ? std::string(left) : price ? money(price) : std::string("free"));
        items.push_back(wait ? it : nodeGated(it, node::BackupCar, price));
    }
    items.push_back(header("TURF"));
    if (g_war.on) {
        const Turf& t = g_turfs[size_t(g_war.turf)];
        items.push_back(info("War for " + t.name, std::to_string(g_war.total - g_war.killed) + " left"));
        items.push_back(action("Give up this war", "Ends the war. The turf stays with " + ownerName(g_war.gang) + ".",
                               [] { endWar(false, "you gave up"); }));
    } else if (here >= 0 && g_turfs[size_t(here)].owner != kPlayerId) {
        const Turf& t = g_turfs[size_t(here)];
        const Gang* g = gangById(t.owner);
        items.push_back(info(t.name, ownerName(t.owner)));
        items.push_back(action("Take over " + t.name,
                               "Start a war: " + std::to_string(g ? withShops(t, withTag(t, expectedForce(*g))) + std::max(0, t.stars - 3) : 0) + " soldiers of " +
                                   ownerName(t.owner) + " come for you. Take them all down to win the turf.",
                               [here] { startWar(here); }));
        tagRow(items, here);
    } else if (here >= 0) {
        const Turf& t = g_turfs[size_t(here)];
        if (t.safe) items.push_back(info(t.name, "home: safe, nothing to build"));
        else items.push_back(action("Manage " + t.name, "Rackets, security, guards and your base. Only while you're here.",
                                    [] { g_page = PageTurf; }, perMinute(turfRate(t))));
    } else {
        items.push_back(info("Not in a turf", "find one on the map"));
    }

    items.push_back(action(g_turfMap ? "Close the turf map" : "Turf map",
                           "Every turf near you in its owner's colour, with its name. You are the white square.",
                           [] { g_turfMap = !g_turfMap; }));

    if (g_cityHere >= 0 && g_cityHere < int(g_districts.size())) {  // the district you're in, and who is in charge
        const District& d = g_districts[size_t(g_cityHere)];
        items.push_back(header("DISTRICT: " + upper(d.name)));
        items.push_back(powerRow(g_cityHere));
        items.push_back(action("About this district", "Who holds what here, its perk, and what you get when you run it.",
                               [] { g_district = g_cityHere, g_page = PageDistrict; }, d.boss ? "" : "you " + districtLine(d)));
    }

    items.push_back(header("GANG"));
    items.push_back(action("Unlock board", "Eight branches to spend street cred on, in any order: crew, specialists, weapons, cars, money, services, turfs and style.",
                           [] { g_page = PageBoard; },
                           std::to_string(nodesOwned()) + "/" + std::to_string(int(node::Count)) + (nodesToBuy() ? "  !" : "")));
    items.push_back(action("Districts", "Hold every turf in a district and you run it: more income and a perk for the whole gang, and rivals who want it back.",
                           [] { g_page = PageDistricts; }, std::to_string(g_bosses) + " run by you"));
    items.push_back(action("The trade", "What your grow houses, labs, presses and docks make sells on your own strips and in your nightlife, for more.",
                           [] { g_page = PageBusiness; }, tradeTag()));
    items.push_back(info("Income", perMinute(totalRate()) + ", wages " + money(wagesPerMinute())));
    if (const int next = rankIndex() + 1; next < int(g_eco.ranks.size()))
        items.push_back(info("Next: " + g_eco.ranks[size_t(next)].name,
                             std::to_string(g_bank.lifetime) + "/" + std::to_string(g_eco.ranks[size_t(next)].cred) + " cred earned"));
    items.push_back(action("Your gang", "Its name, its tag on the walls, its cars and their paint, and its colour on the map.", [] { g_page = PageGang; }, gangTag()));
    if (const int c = gangCar(); c >= 0)
        items.push_back(nodeGated(action(std::string("Call your ") + kCars[c].name, "Your gang's car, on the road nearest you.", [c] { callRide(c); }, rideTag(c)), node::None, ridePrice(c)));
    items.push_back(action(gangCar() >= 0 ? "Call another car" : "Call a ride", "Have a car brought to the road nearest you.", [] { g_page = PageRides; }));

    items.push_back(header("CREW"));
    char crewCount[64];
    snprintf(crewCount, sizeof(crewCount), "%d/%d with you  |  %zu in the gang", crewAlive(), crewLimit(), g_roster.size());
    items.push_back(info(g_cfg.playerGang, crewCount));
    specialistRows(items);
    items.push_back(action("Roster", "Everyone in your gang: level, kills, gear, where they are. Enter on a name: their page.",
                           [] { g_page = PageRoster; }, peopleReady() ? std::to_string(peopleReady()) + " to promote  !" : ""));
    items.push_back(action("Jobs", "Send a Sergeant or higher out with people you have at home: money and street cred, at a risk.", [] { g_page = PageJobs; },
                           jobsRunning() ? std::to_string(jobsRunning()) + " running" : ""));
    items.push_back(action("Hire", "Hire people. Better ones open on the unlock board.", [] { g_page = PageHire; }));
    items.push_back(action("Standard kit", "The weapon and vest every new hire gets. Costs street cred to set; every hire then pays for the kit.",
                           [] { g_armoryFor = 0, g_page = PageArmory; }));
    items.push_back(action("Crew look", std::string("How new hires dress. Now: ") + kLooks[g_look].name + ".", [] { g_page = PageLook; },
                           kLooks[g_look].name));
    if (crewAlive() > 0)
        items.push_back(action("Send everyone home", "Everyone with you goes to reserve: no wages.", [] { dismissCrew(); }));

    items.push_back(header("DEFENSE"));
    items.push_back(info("Intel", kIntel[g_intel].name));
    if (g_intel + 1 < kIntelCount) {
        const IntelLevel& l = kIntel[g_intel + 1];
        items.push_back(gated(action("Buy " + std::string(l.name), std::string(l.text) + " Costs " + money(l.cash) + " and " +
                                   std::to_string(l.cred) + " street cred.",
                               [] { buyIntel(g_intel + 1); }, money(l.cash) + " + " + std::to_string(l.cred) + " cred"),
                              l.rank, l.cash, l.cred));
    }

    if (g_cfg.testAttacks && g_attack.phase == Attack::None && openTurfCount() > 0)
        items.push_back(action("Test: a raid", "A rival comes for your nearest turf: warning, red dot, then the attack. (TurfWar.ini [debug] test_attacks=1)",
                               [] { planAttack(Force::Raid); }));
    if (g_cfg.testAttacks && g_attack.phase == Attack::None && openTurfCount() > 0)
        items.push_back(action("Test: a drive-by", "A rival car comes past your nearest turf, shooting from the windows, after a 30 s warning.",
                               [] { planAttack(Force::DriveBy); }));
    if (g_cfg.testAttacks && g_attack.phase == Attack::None && !g_war.on && !hit::going())
        items.push_back(action("Test: a hit", "The gang that likes you least sends a car after you now: it comes up from behind and tries to run you off the road.",
                               [] { hit::test(); }));

    if (g_cfg.testAttacks && g_attack.phase == Attack::None && g_reclaim.district < 0 && managed(here)) {
        const District* d = districtOf(g_turfs[size_t(here)]);
        if (d && d->boss)
            items.push_back(action("Test: they want it back", "The old owners of this district come for it, a few raids in a row.",
                                   [here] { startReclaim(g_turfs[size_t(here)].district); }));
    }

    if (g_cfg.carShow) items.push_back(action("Showroom", "Every car of the game in front of you, one by one. (TurfWar.ini [debug] car_show=1)", [] { g_page = PageShow; }));

    items.push_back(header("RIVALS"));
    for (const Gang& g : g_gangs) {
        int held = 0;
        for (const Turf& t : g_turfs) held += t.owner == g.id;
        std::string desc = std::string(kPersonalityNames[int(g.personality)]) + ". " + g.bio;
        if (!g.boss.name.empty())
            desc += " Boss: " + g.boss.name + (g.bossNick.empty() ? "" : " \"" + g.bossNick + "\"") + ".";
        if (!g.lieutenants.empty()) {
            desc += " Lieutenants:";
            for (size_t i = 0; i < g.lieutenants.size(); ++i) desc += (i ? ", " : " ") + g.lieutenants[i].name;
            desc += ".";
        }
        const int index = int(&g - g_gangs.data());
        items.push_back(action(g.name, desc + " Enter: their page.", [index] { g_gangPage = index; },
                               std::to_string(held) + " turfs"));
    }

    items.push_back(header("TURFS"));
    items.push_back(action("Add turf here", "Adds a 50 m turf where you stand to turfs.txt. Rename it there.",
                           [] { addTurfHere(); }));
    items.push_back(action("Reset all turfs", "Every turf goes back to its first owner from turfs.txt, and what you built there is gone.",
                           [] {
                               if (sure("give up every turf")) resetTurfs();
                           }));

    items.push_back(header("SETTINGS"));
    items.push_back(action("Menu key",
                           g_pickKey ? "Press the key you want for this menu now, or Esc to keep " + keyName(g_cfg.menuKey) + "."
                                     : "Enter, then the key you want for this menu, any but Enter, Backspace, the arrows and Ctrl. If "
                                       "something else uses it too, it says so.",
                           [] {
                               g_pickedKey = 0, g_pickKey = true;
                               notifyf("Press the key you want for the Vice Wars menu (Esc: keep %s).", keyName(g_cfg.menuKey).c_str());
                           },
                           g_pickKey ? "press a key..." : keyName(g_cfg.menuKey)));
    return items;
}

bool selectable(const Item& i) { return bool(i.run); }

// The game window's width / height (the overlay's 0..1 coordinates stretch with it), 16:9 if unknown.
float windowAspect() {
    RECT r{};
    const HWND wnd = GetForegroundWindow();
    if (wnd && GetClientRect(wnd, &r) && r.bottom > 0 && r.right > 0) return float(r.right) / float(r.bottom);
    return 16.f / 9.f;
}

// Width / height of a PNG from its header, 4 if unreadable.
float readPngAspect(const std::wstring& path) {
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return 4.f;
    unsigned char h[24] = {};
    const size_t n = fread(h, 1, sizeof(h), f);
    fclose(f);
    if (n < 24 || h[1] != 'P' || h[2] != 'N' || h[3] != 'G') return 4.f;
    const uint32_t pw = (uint32_t(h[16]) << 24) | (uint32_t(h[17]) << 16) | (uint32_t(h[18]) << 8) | h[19];
    const uint32_t ph = (uint32_t(h[20]) << 24) | (uint32_t(h[21]) << 16) | (uint32_t(h[22]) << 8) | h[23];
    return pw && ph ? float(pw) / float(ph) : 4.f;
}

// drawText doesn't wrap: break at spaces into lines of at most `width` characters.
std::vector<std::string> wrap(const std::string& text, size_t width) {
    std::vector<std::string> lines;
    std::string line;
    for (const std::string& word : split(text, ' ')) {
        if (!line.empty() && line.size() + 1 + word.size() > width) lines.push_back(line), line.clear();
        line += (line.empty() ? "" : " ") + word;
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

void moveSel(const std::vector<Item>& items, int dir) {
    const int n = int(items.size());
    for (int step = 0; step < n; ++step) {
        g_sel = (g_sel + dir + n) % n;
        if (selectable(items[size_t(g_sel)])) return;
    }
}

void runMenu(int here) {
    g_ghostRow = -1, g_pointRow = 0;
    pickedKey();
    if (g_keyMenu) {
        g_keyMenu = false;
        g_menuOpen = !g_menuOpen;
        g_sel = -1;
        if (g_menuOpen) {  // in a fight: the main menu, with the backup on top. On a turf of yours: that turf's
            if (fightHere() || g_call) g_page = PageMain, g_gangPage = -1;
            else if (favourClose()) g_page = PageFavour, g_gangPage = -1;
            else if (g_facing) g_talkTo = g_facing, g_page = PageTalk, g_gangPage = -1;
            else if (managed(here)) g_page = PageTurf, g_gangPage = -1;
            else if ((g_page >= PageTurf && g_page <= PageGuards) || g_page == PageTalk) g_page = PageMain;
        }
    }
    if (g_typing.on) {  // the keys are for the text
        g_keyUp = g_keyDown = g_keyEnter = g_keyBack = g_keyLeft = g_keyRight = false;
        if (!g_menuOpen || isDead(me())) g_typing.on = false;
    }
    if (!g_menuOpen) {
        g_keyUp = g_keyDown = g_keyEnter = g_keyBack = g_keyLeft = g_keyRight = false;
        return;
    }
    for (int vk : {VK_UP, VK_DOWN, VK_RETURN, VK_BACK}) blockGameKey(vk);
    std::vector<Item> items = menuItems(here);
    if (g_sel < 0 || g_sel >= int(items.size()) || !selectable(items[size_t(g_sel)])) g_sel = -1, moveSel(items, 1);
    if (g_keyUp) g_keyUp = false, moveSel(items, -1);
    if (g_keyDown) g_keyDown = false, moveSel(items, 1);
    if (g_keyBack) {  // on a gang's page: back to the menu
        g_keyBack = false;
        if (g_gangPage >= 0) g_gangPage = -1, g_sel = -1;
        else if (g_page != PageMain) g_page = parentPage(g_page), g_sel = -1;
        else g_menuOpen = false;
        if (g_menuOpen) items = menuItems(here), moveSel(items, 1);
    }
    if (g_keyEnter && g_menuOpen) {
        g_keyEnter = false;
        const std::string picked = items[size_t(g_sel)].label;
        const int page = g_page, gang = g_gangPage;
        items[size_t(g_sel)].run();
        items = menuItems(here);
        if (g_page != page || g_gangPage != gang) {  // another page: from its top
            g_sel = -1, moveSel(items, 1);
        } else {  // keep the cursor on the same row when the list changes around it
            for (int i = 0; i < int(items.size()); ++i)
                if (items[size_t(i)].label == picked) g_sel = i;
            if (g_sel >= int(items.size()) || !selectable(items[size_t(g_sel)])) g_sel = std::min(g_sel, int(items.size())), moveSel(items, -1);
        }
    }
    if (!g_menuOpen) return;
    if (g_sel >= 0 && g_sel < int(items.size())) g_ghostRow = items[size_t(g_sel)].ghost, g_pointRow = items[size_t(g_sel)].points;
    if (g_ghostRow >= 0) blockGameKey(VK_LEFT), blockGameKey(VK_RIGHT);
    else g_keyLeft = g_keyRight = false;

    // Layout (fractions of the window). Colours 0xRRGGBBAA.
    // Brand palette "Neon Sunset" (design/BRAND.md).
    const uint32_t kGold = 0xFFC94AFF, kPink = 0xFF2E88FF, kAqua = 0x22E5D4FF, kBg = 0x0D0A1AEB, kRowSel = 0xFF2E8840,
                   kGrey = 0x9B8DB8FF, kInk = 0x0D0A1AFF;
    // The logo (TurfWar\logo.png) in the title band, if it loaded; else the title in text.
    static int logo = -2;
    static float logoAspect = 1.f;  // width / height in pixels
    if (logo == -2) {
        const std::wstring path = g_dataDir + L"\\logo.png";
        char utf8[MAX_PATH * 3];
        WideCharToMultiByte(CP_UTF8, 0, path.c_str(), -1, utf8, sizeof(utf8), nullptr, nullptr);
        logo = createTexture(utf8);
        logoAspect = readPngAspect(path);
        logf("menu logo %s: %s (aspect %.2f)", utf8, logo >= 0 ? "loaded" : "not found, text title", logoAspect);
    }
    const float x = 0.025f, y = 0.06f, w = 0.27f, row = 0.030f;
    const float logoW = w - 0.030f, logoH = logo >= 0 ? logoW / logoAspect * windowAspect() : 0.f;
    const float bandH = logo >= 0 ? logoH + 0.020f : 0.045f, headH = bandH + 0.034f;
    // The rows that fit above the bottom of the screen; the list scrolls to keep the selected row in view.
    auto rowH = [&](size_t i) { return items[i].header ? row * 1.15f : row; };
    const float room = 0.96f - 0.045f - (y + headH);
    static size_t first = 0;
    if (first >= items.size()) first = 0;
    if (g_sel >= 0) {
        const size_t sel = size_t(g_sel);
        if (sel < first) first = sel > 0 && items[sel - 1].header ? sel - 1 : sel;  // keep its section's header
        for (;;) {  // scroll down until the selected row fits
            float used = 0.f;
            for (size_t i = first; i <= sel && i < items.size(); ++i) used += rowH(i);
            if (used <= room || first >= sel) break;
            ++first;
        }
    }
    size_t last = first;  // one past the last row shown
    float h = headH;
    while (last < items.size() && h - headH + rowH(last) <= room) h += rowH(last), ++last;
    const std::string desc = g_sel >= 0 && g_sel < int(items.size()) ? items[size_t(g_sel)].desc : "";

    // Header: title band and your gang's line.
    drawRect(x, y, w, h + 0.045f, kBg);
    if (logo >= 0) {  // logo on the night band, a sunset line under it
        drawImage(logo, x + (w - logoW) / 2.f, y + 0.010f, logoW, logoH, 1.f);
        constexpr int kStrips = 16;
        for (int i = 0; i < kStrips; ++i) {
            const float f = float(i) / float(kStrips - 1);
            const uint32_t g = uint32_t(0x2E + (0x8C - 0x2E) * f), b = uint32_t(0x88 + (0x42 - 0x88) * f);
            drawRect(x + w * float(i) / kStrips, y + bandH - 0.004f, w / kStrips + 0.0005f, 0.004f,
                     (0xFFu << 24) | (g << 16) | (b << 8) | 0xFF);
        }
        drawText(kVersion, x + w - 0.008f, y + bandH - 0.022f, 0.013f, 0x9B8DB8FF, 2);
    } else {
    // Title band: a sunset from neon pink to orange, in strips (the overlay draws flat rectangles only).
    constexpr int kStrips = 16;
    for (int i = 0; i < kStrips; ++i) {
        const float f = float(i) / float(kStrips - 1);
        const uint32_t r = 0xFF, g = uint32_t(0x2E + (0x8C - 0x2E) * f), b = uint32_t(0x88 + (0x42 - 0x88) * f);
        drawRect(x + w * float(i) / kStrips, y, w / kStrips + 0.0005f, 0.045f, (r << 24) | (g << 16) | (b << 8) | 0xFF);
    }
    drawText("VICE WARS", x + 0.012f, midText(y, 0.045f, 0.028f), 0.028f, kInk, 0);
    drawText(kVersion, x + w - 0.010f, midText(y, 0.045f, 0.015f), 0.015f, 0x0D0A1AB0, 2);
    }
    char crew[128];
    snprintf(crew, sizeof(crew), "%s%s  |  %s  |  %d cred  |  %d/%zu turfs", g_cfg.playerGang.size() > 9 ? "" : (g_cfg.playerGang + "  |  ").c_str(),
             rank().name.c_str(), money(g_bank.cash).c_str(), g_bank.cred, playerTurfCount(), g_turfs.size());
    drawText(crew, x + 0.012f, midText(y + bandH, 0.034f, 0.017f), 0.017f, kGrey, 0);

    float ry = y + headH, selY = -1.f;
    for (size_t i = first; i < last; ++i) {
        const Item& it = items[i];
        if (it.header) {
            drawText(it.label.c_str(), x + 0.012f, ry + 0.010f, 0.015f, kAqua, 0);
            drawRect(x + 0.012f, ry + row * 1.15f - 0.003f, w - 0.024f, 0.0015f, 0x22E5D460);
            ry += row * 1.15f;
            continue;
        }
        const bool sel = int(i) == g_sel;
        if (sel) selY = ry;
        if (sel) {
            drawRect(x + 0.006f, ry + 0.002f, w - 0.012f, row - 0.004f, kRowSel);
            drawRect(x + 0.006f, ry + 0.002f, 0.003f, row - 0.004f, kPink);
        }
        // Locked rows are dim with an orange "Locked: <rank>"; too dear is red, what you have is aqua.
        // A row that only explains is a shade dimmer, and the line at the bottom says so in words.
        const uint32_t col = it.mark == Item::Locked ? 0x8A7FA3FF : it.note ? 0xC4BBD8FF : selectable(it) ? 0xF5EFFFFF : kGrey;
        const uint32_t marks[] = {sel ? kGold : kGrey, 0xFF8C42FF, 0xFF6B6BFF, kAqua};
        drawText(it.label.c_str(), x + 0.018f, midText(ry, row, 0.018f), 0.018f, col, 0);
        if (!it.value.empty()) drawText(it.value.c_str(), x + w - 0.014f, midText(ry, row, 0.016f), 0.016f, it.tint ? it.tint : marks[it.mark], 2);
        ry += row;
    }

    // More above or below: small arrows at the right.
    const char* more = first > 0 ? (last < items.size() ? "^ v more" : "^ more") : last < items.size() ? "v more" : "";
    if (*more) drawText(more, x + w - 0.014f, midText(y + h, 0.045f, 0.013f), 0.013f, kGrey, 2);
    const bool noteSel = g_sel >= 0 && g_sel < int(items.size()) && items[size_t(g_sel)].note;
    drawText(g_ghostRow >= 0 ? "Up/Down select   Left/Right turn   Enter put down"
             : noteSel       ? "Up/Down select   Backspace close   This row only explains"
                             : "Up/Down select   Enter choose   Backspace close",
             x + 0.012f, midText(y + h, 0.045f, 0.014f), 0.014f, kGrey, 0);

    // What the selected row does: a box to the right of the menu, level with the row, kept on screen.
    if (g_page != PageMain) g_turfMap = false;  // on the other pages it would cover what you build
    if (g_gangPage >= 0) drawGangLore(x + w + 0.006f, y);
    else if (g_page == PageDistrict && !g_turfMap) drawDistrictCard(x + w + 0.006f, y);
    else if (g_page == PageBusiness && !g_turfMap) drawTradeCard(x + w + 0.006f, y);
    else if (g_turfMap) drawTurfMap(x + w + 0.006f, y, 0.97f - (x + w + 0.006f), 0.88f);
    else if (!desc.empty() && selY >= 0.f) {
        const std::vector<std::string> lines = wrap(desc, 48);
        const float lh = 0.021f, bh = 0.016f + lh * float(lines.size()), bw = 0.21f, bx = x + w + 0.006f;
        const float by = std::min(selY, 0.97f - bh);
        drawRect(bx, by, bw, bh, kBg);
        drawRect(bx, by, 0.003f, bh, kPink);
        for (size_t i = 0; i < lines.size(); ++i)
            drawText(lines[i].c_str(), bx + 0.012f, by + 0.008f + lh * float(i), 0.0145f, 0xF5EFFFE0, 0);
    }
}

// ---- HUD ----------------------------------------------------------------------------------------------------------
// Width of a line of overlay text: an estimate (the overlay has no measuring call), about 0.27 x the text height per
// character on 16:9, a little generous.
float textWidth(const std::string& s, float size) { return float(s.size()) * size * 0.28f * (16.f / 9.f) / windowAspect(); }

void drawPanel(const char* title, const std::string& l1, const std::string& l2, uint32_t accent) {
    const float x = 0.015f, y = 0.60f;  // below the menu
    const float w = std::max({0.20f, textWidth(l1, 0.021f) + 0.024f, textWidth(l2, 0.018f) + 0.024f});
    drawRect(x, y, w, 0.085f, 0x0D0A1AC8);
    drawRect(x, y, 0.004f, 0.085f, accent);
    drawText(title, x + 0.011f, y + 0.004f, 0.019f, 0x9B8DB8FF, 0);
    drawText(l1.c_str(), x + 0.011f, y + 0.029f, 0.021f, 0xF5EFFFFF, 0);
    drawText(l2.c_str(), x + 0.011f, y + 0.055f, 0.018f, 0xF5EFFFC0, 0);
}

bool attackHud(char* a, size_t na, char* b, size_t nb);
void drawHud(int here) {
    char a[160], b[160];
    if (g_war.on) {
        const Turf& t = g_turfs[size_t(g_war.turf)];
        snprintf(a, sizeof(a), "%s vs %s", t.name.c_str(), ownerName(g_war.gang).c_str());
        if (g_war.outsideSince) {
            const float left = g_cfg.leaveSeconds - float(now() - g_war.outsideSince) / 1000.f;
            snprintf(b, sizeof(b), "Back into the turf! %.0f s", std::max(0.f, left));
        } else {
            const Vector3 at = coords(me());
            float best = 1e9f;
            Vector3 closest{};
            for (const Defender& d : g_war.defenders) {
                if (d.down || !exists(d.ped)) continue;
                const Vector3 dp = coords(d.ped);
                if (dist2d(dp, at) < best) best = dist2d(dp, at), closest = dp;
            }
            if (best < 1e8f) {
                static const char* dirs[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
                const float deg = std::atan2(closest.x - at.x, closest.y - at.y) * 57.29578f;  // 0 = north (+y), clockwise
                const int k = int(std::lround((deg < 0 ? deg + 360.f : deg) / 45.f)) % 8;
                snprintf(b, sizeof(b), "Wave %d/%d  |  %d left  |  nearest %.0f m %s", g_war.wave, kWaves,
                         g_war.total - g_war.killed, best, dirs[k]);
            } else {
                snprintf(b, sizeof(b), "Wave %d/%d  |  %d left  (more coming)", g_war.wave, kWaves, g_war.total - g_war.killed);
            }
        }
        drawPanel("VICE WARS", a, b, 0xFF4747FF);
        return;
    }
    if (attackHud(a, sizeof(a), b, sizeof(b))) return drawPanel("UNDER ATTACK", a, b, 0xFF4747FF);
    if (favourClose()) {
        snprintf(a, sizeof(a), "%s wants a word with you", g_favour.name.c_str());
        return drawPanel("A FAVOUR", a, "Menu key: hear them out", 0xFFC94AFF);
    }
    if (g_favour.on && calm() && exists(g_favour.ped)) {
        const Vector3 to = coords(g_favour.ped);
        const int left = int((g_favour.until > now() ? g_favour.until - now() : 0) / 1000);
        snprintf(a, sizeof(a), "%s wants to ask you something", g_favour.name.c_str());
        snprintf(b, sizeof(b), "%.0f m %s, walk up to them  |  waits %d:%02d", dist2d(coords(me()), to), wayTo(to), left / 60, left % 60);
        return drawPanel("FROM THE NEIGHBOURHOOD", a, b, 0xFFC94AFF);
    }
    if (const Recruit* r = g_facing ? recruitById(g_facing) : nullptr; r && r->spec >= 0)
        return drawPanel(upper(kSpecs[r->spec].name).c_str(), r->name, r->spec == spec::Talker ? "Menu key: about those stars" : "Menu key: see what they sell", 0x22E5D4FF);
    if (here < 0) {  // the streets between your turfs are yours too
        if (g_cityHere < 0 || !g_districts[size_t(g_cityHere)].boss) return;
        const District& c = g_districts[size_t(g_cityHere)];
        snprintf(b, sizeof(b), "Respect %d/100  |  heat: %s  |  %s", int(c.respect), heatName(c.heat), kRules[c.rule].name);
        return drawPanel("YOUR DISTRICT", c.name + ": " + kRespect[respectLevel(c)].name, b, 0x22E5D4FF);
    }
    const Turf& t = g_turfs[size_t(here)];
    const bool ours = mine(t);
    const District* d = districtOf(t);
    const std::string share = d ? d->name + (d->boss ? ": yours" : " " + std::to_string(d->held) + "/" + std::to_string(d->need)) : "";
    snprintf(a, sizeof(a), "%s: %s", t.name.c_str(), ownerName(t.owner).c_str());
    if (ours && t.safe) snprintf(b, sizeof(b), "Home: safe, earns %.0f%% (%d/%zu held)", g_eco.safeShare * 100.f, playerTurfCount(), g_turfs.size());
    else if (ours) snprintf(b, sizeof(b), "%s a minute  |  %s  |  menu key: manage", money(turfRate(t)).c_str(), d ? share.c_str() : "yours");
    else snprintf(b, sizeof(b), "Rival turf%s%s. Menu key: take it over", d ? ", " : "", share.c_str());
    drawPanel("TURF", a, b, ours ? 0x22E5D4FF : 0xFF8C42FF);
}

// A name plate at a spot in the world, if it is on screen, with a line in the colour of its side.
void drawPlate(const Vector3& head, const std::string& text, uint32_t colour) {
    alignas(16) float sx[4] = {}, sy[4] = {};
    if (!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(head, reinterpret_cast<Any>(sx), reinterpret_cast<Any>(sy))) return;
    if (sx[0] < 0.f || sx[0] > 1.f || sy[0] < 0.f || sy[0] > 1.f) return;
    const float w = textWidth(text, 0.015f) + 0.012f;
    drawRect(sx[0] - w / 2.f, sy[0] - 0.026f, w, 0.024f, 0x0D0A1AB0);
    drawRect(sx[0] - w / 2.f, sy[0] - 0.004f, w, 0.003f, colour);
    drawText(text.c_str(), sx[0], midText(sy[0] - 0.026f, 0.022f, 0.015f), 0.015f, 0xF5EFFFFF, 1);
}
void drawTag(const Ped& p, const std::string& text, uint32_t colour, const Vector3& from) {  // over a head, within 60 m
    if (!exists(p) || isKilled(p)) return;
    Vector3 head = coords(p);
    if (dist2d(head, from) > 60.f) return;
    head.z += 1.15f;
    drawPlate(head, text, colour);
}
// Sentries carry their gang's name, so you can tell them from passers-by; the guards of your own turfs "Guard" and who
// it is (the turf's own men have no name).
void drawTags() {
    drawDowned();
    drawTagsOnWalls();
    // Not while they speak: the words come in the same place (test 041).
    if (g_favour.on && !speaks(g_favour.ped)) drawTag(g_favour.ped, g_favour.name + " wants a word", 0xFFC94AFF, coords(me()));
    if (g_ghost.kind >= 0 && !g_ghost.rests) {  // between you and it
        const Vector3 at = g_ghost.pos, m = coords(me());
        drawPlate(vec((at.x + m.x) / 2.f, (at.y + m.y) / 2.f, m.z + 0.9f),
                  g_ghost.ok ? std::string(pieceName(g_ghost.kind)) + (g_ghost.obj.valid() || g_ghost.fails >= 2 ? "" : " (loading)") + ghostNote() : g_ghost.why, g_ghost.ok ? 0x22E5D4FF : 0xFF4747FF);
    }
    drawSuitedSpot();
    if (g_pointRow && g_menuOpen)
        for (const Turf& t : g_turfs)
            for (const Piece& p : t.pieces)
                if (p.id == g_pointRow) drawPlate(vec(p.pos.x, p.pos.y, p.pos.z + 1.3f), std::string("This one: ") + pieceName(p.kind), 0xFFC94AFF);
    drawTrades();
    if ((g_sentryTurf < 0 || g_sentries.empty()) && g_guards.empty()) return;
    const Vector3 at = coords(me());
    if (g_sentryTurf >= 0)
        if (const Gang* g = gangById(g_turfs[size_t(g_sentryTurf)].owner))
            for (const Ped& s : g_sentries) drawTag(s, g->name, 0xFF8C42FF, at);
    for (const Guard& gd : g_guards) {
        if (!gd.ped.valid()) continue;  // being made
        const Recruit* r = gd.muscle < 0 ? recruitById(gd.rid) : nullptr;
        drawTag(gd.ped, r ? "Guard: " + r->name : std::string("Guard"), 0x22E5D4FF, at);
    }
}

// Messages on the right, newest at the bottom; each box as tall as its wrapped text.
void drawToasts() {
    std::vector<std::string> shown;
    {
        std::lock_guard<std::mutex> lock(g_toastLock);
        const uint64_t at = GetTickCount64();
        for (size_t i = 0; i < g_toasts.size() && shown.size() < 4;) {  // four at a time; the others wait their turn
            Toast& t = g_toasts[i];
            if (t.until && t.until <= at) {
                g_toasts.erase(g_toasts.begin() + long(i));
                continue;
            }
            if (!t.until) t.until = at + (g_toasts.size() > 6 ? t.ms * 2 / 3 : t.ms);
            shown.push_back(t.text);
            ++i;
        }
    }
    const float w = 0.25f, x = 1.f - 0.015f - w, size = 0.0165f, lh = 0.024f;
    float y = 0.30f;
    for (const std::string& text : shown) {
        // A boss's line ("Boss (Gang): "...") gets its speaker on a line of its own, in gold.
        std::string who, body = text;
        const size_t q = text.find(": \"");
        if (q != std::string::npos && q < 60) who = text.substr(0, q), body = text.substr(q + 2);
        const std::vector<std::string> lines = wrap(body, 44);
        const float h = 0.014f + lh * float(lines.size() + (who.empty() ? 0 : 1));
        drawRect(x, y, w, h, 0x0D0A1AE0);
        drawRect(x, y, 0.004f, h, who.empty() ? 0xFF2E88FF : 0xFFC94AFF);
        float ty = y + 0.007f;
        if (!who.empty()) drawText(who.c_str(), x + 0.012f, ty, size, 0xFFC94AFF, 0), ty += lh;
        for (const std::string& l : lines) drawText(l.c_str(), x + 0.012f, ty, size, 0xF5EFFFFF, 0), ty += lh;
        y += h + 0.008f;
    }
}

// ---- Loading a save -------------------------------------------------------------------------------------------------
// The plugin keeps running while the game takes its world down for a load: orders given to people at that moment, in the
// middle of a war, are the likely cause of the crash in test 039, and the crew came back behind the loading screen. So
// nothing is done in the world while the game loads or fades, nor for a moment after the game stood still (the pause
// menu, from where a save is loaded).
struct Living {
    int known = 0, there = 0;
    void look(const Ped& p) {
        if (p.valid()) ++known, there += exists(p);
    }
};
Living ourPeople() {
    Living l;
    for (const CrewMember& c : g_crew) l.look(c.ped);
    for (const Guard& gd : g_guards) l.look(gd.ped);
    for (const Ped& s : g_sentries) l.look(s);
    for (const Defender& d : g_war.defenders) l.look(d.ped);
    for (const Ped& p : g_attack.people) l.look(p);
    return l;
}
// Another world than the one our people were in. The old handles and blip numbers mean nothing here and may belong to
// something else by now: forgotten, not deleted. A fight that was going on is called off, without a winner.
void forgetWorld() {
    if (g_war.on) {
        if (g_war.savedMaxWanted >= 0) vh::invoke<void>(id::SET_MAX_WANTED_LEVEL, g_war.savedMaxWanted), holdPolice(false);
        notifyf("The fight over %s is off.", g_turfs[size_t(g_war.turf)].name.c_str());
    }
    const bool spawning = g_war.spawning;
    g_war = War{};
    g_war.spawning = spawning;  // a job still running clears it
    if (g_attack.phase != Attack::None) {
        g_turfCooldown[g_attack.turf] = now() + 5 * 60000;
        g_lastAttackEnd = now();
        if (g_attack.reclaim) g_reclaim.nextAt = now() + 75000;  // this one still has to come
        const bool making = g_attack.spawning;
        g_attack = Attack{};
        g_attack.spawning = making;
    }
    g_attackCalmUntil = 0;
    g_policeAt = 0;
    g_crew.clear(), g_sentries.clear(), g_sentryBlips.clear(), g_backups.clear(), g_speech.clear();
    g_sentryTurf = -1;
    g_guards.erase(std::remove_if(g_guards.begin(), g_guards.end(), [](const Guard& gd) { return gd.ped.valid(); }), g_guards.end());
    g_orders.clear(), g_carShooters.clear(), g_bodies.clear(), g_oldCars.clear(), g_crewCars.clear();
    g_ride = Vehicle{}, g_rideBlip = 0;
    forgetSpots();
    shop::forget();
    paint::g_queue.clear(), paint::g_done.clear();
    g_spray = Spraying{}, g_show = Showroom{}, g_typing.on = false;
    g_lastCar = Vehicle{}, g_facing = 0;
    if (g_favour.on) g_favour = Favour{}, g_favourAt = now() + 2 * 60000;
    for (Turf& t : g_turfs) {
        t.areaBlip = t.dotBlip = 0;
        for (Piece& p : t.pieces) p.obj = Object{}, p.held = false;
        t.car.veh = Vehicle{}, t.car.blip = 0;
    }
    g_ghost.obj = Object{}, endGhost();
    g_moving = 0, g_movingTurf = -1, g_attackMark = -1;
    g_nextAttackRoll = std::max(g_nextAttackRoll, now() + kCalmStart);
    g_liveBlips.clear();
    g_blipsDirty = g_baseDirty = true;
    showAllTurfs();
    logf("another world: started over with our people, cars and blips");
}

bool g_hold = true;  // hands off the world
// Every frame. True while the world is to be left alone.
bool worldBusy(bool started) {
    static uint64_t last = 0, freeAt = 0, busySince = 0;
    static bool loaded = false, stood = false, giveUp = false;
    static int was = 0;
    const uint64_t t = now();
    if (last && t - last > 700) {  // it stood still
        freeAt = std::max(freeAt, t + 1500);
        stood = stood || t - last > 2000;
        stoodStill(last, t);
    }
    last = t;
    const int state = CAM::IS_SCREEN_FADED_OUT() ? 2 : DLC::GET_IS_LOADING_SCREEN_ACTIVE() ? 1 : 0;
    if (state != was) logf("the game %s", state == 1 ? "is loading" : state == 2 ? "faded out" : "is back"), was = state;
    if (!state) busySince = 0, giveUp = false;
    else if (!busySince) busySince = t;
    if (state && !giveUp && t - busySince > 4 * 60000) giveUp = true, logf("it says so for 4 minutes: not waiting any longer");
    if (state && !giveUp) {
        loaded = loaded || state == 1;
        freeAt = std::max(freeAt, t + 1500);
    }
    if (t < freeAt) return true;
    if (started && (loaded || stood)) {
        const Living l = ourPeople();
        if (!l.there && (loaded || l.known)) forgetWorld();
    }
    loaded = stood = false;
    return false;
}

// ---- Fibers -------------------------------------------------------------------------------------------------------
// What we cost: the time of our own part of a frame, in the log every 20 seconds.
struct FrameCost {
    LARGE_INTEGER hz{}, from{};
    double sum = 0, tickSum = 0, worst = 0;
    int frames = 0, ticks = 0;
    uint64_t next = 0, since = 0;
    void start() {
        if (!hz.QuadPart) QueryPerformanceFrequency(&hz);
        QueryPerformanceCounter(&from);
    }
    void stop(bool tick) {
        LARGE_INTEGER to;
        QueryPerformanceCounter(&to);
        const double ms = double(to.QuadPart - from.QuadPart) * 1000.0 / double(hz.QuadPart);
        if (!since) since = now(), next = since + 20000;
        (tick ? tickSum : sum) += ms, worst = std::max(worst, ms);
        ++(tick ? ticks : frames);
        if (now() < next) return;
        const double all = double(std::max<uint64_t>(1, now() - since));
        logf("cost: %.1f frames a second; ours %.2f ms a frame, %.2f ms with the quarter-second work, worst %.1f: %.1f%% of the time", (frames + ticks) * 1000.0 / all,
             sum / std::max(1, frames), tickSum / std::max(1, ticks), worst, (sum + tickSum) * 100.0 / all);
        *this = FrameCost{};
    }
} g_frameCost;

void goToTick(const Ped& p);  // [debug] go_to, further down
void mainFiber() {
    bool ready = false;
    uint64_t nextTick = 0;
    for (;;) {
        const Ped p = me();
        if (!p.valid()) {
            g_hold = true;
            WAIT(250);
            continue;
        }
        g_hold = worldBusy(ready);
        if (g_hold) {
            WAIT(0);
            continue;
        }
        if (!ready) {
            ready = true;
            g_nextAttackRoll = now() + kCalmStart;
            removeStaleBlips();
            removeStaleBase();
            showAllTurfs();
            restoreCrew();
            saveBlipList();
            char key[32];
            snprintf(key, sizeof(key), "%s", keyName(g_cfg.menuKey).c_str());
            notifyf("Vice Wars %s: %zu turfs on the map. %s opens the menu.", kVersion, g_turfs.size(), key);
            if (g_movedTurfs)
                notifyf("The new map: %d of your turfs aren't on it any more. The nearest turfs are yours in their place.",
                        g_movedTurfs);
            if (keroseneKey(g_cfg.menuKey) && keroseneRuns())
                notifyf("%s is also one of Kerosene's keys. Choose another for Vice Wars in its menu: SETTINGS, Menu key (Delete, say).", key);
        }
        goToTick(p);
        g_frameCost.start();
        const bool tick = now() >= nextTick;
        const int here = turfAt(coords(p));
        if (g_openMap) g_openMap = false, openMap();
        if (tick) {
            nextTick = now() + 250;
            static uint64_t lastEco = now();
            const uint64_t ecoNow = now();
            economyTick(std::min(double(ecoNow - lastEco) / 1000.0, 1.0), here);  // a pause or a hitch counts as 1 s
            lastEco = ecoNow;
            updateWar();
            sentryTick();
            policeTick();
            updateCrew();
            rosterTick();
            muscleTick();
            spotsTick();
            shop::tick(here);
            overlay::tick();
            attackTick();
            backupTick();
            rideTick();
            turfCarTick();
            baseTick();
            bayTick(here);
            tagTick(0.25f);
            paint::tick();
            showTick();
            turfVisit(here);
            bossTick();
            specialistTick();
            keepTurfsShown();
            g_hour = CLOCK::GET_CLOCK_HOURS();
            markAttacked(g_attack.phase == Attack::None || (g_attack.phase == Attack::Warning && !g_attack.dot) ? -1 : g_attack.turf);
            nameIcons();
            holdForAttack(g_attack.phase == Attack::Live && !g_war.on);
            keepCrewOurs();
            clearBodies(false);
            clearOldCars();
            saveBlipList();
            static uint64_t nextSave = 0;
            static int part = -1;  // all of it once, then each part every 10 s
            if (now() >= nextSave) nextSave = now() + 2500, saveBank(part), part = (part + 1) % kBankParts;
            survey::tick();
            rob::tick();
            hit::tick();
            static uint64_t nextSurveySave = 0;
            if (now() >= nextSurveySave) nextSurveySave = now() + 30000, survey::save();
        }
        watchCarShooters();
        watchFighters();
        if (!g_menuOpen) drawHud(here);  // the menu shows the same, and would overlap
        if (now() >= g_noPlatesUntil) drawTags(), drawSpeech();
        drawBanner(g_menuOpen);
        drawToasts();
        runMenu(here);
        drawShow();
        drawTyping();
        if (labels::g_state == labels::State::Searching) labels::searchTick();
        ghostTick(here, g_ghostRow);
        shop::listTick();
        overlay::frameTick();
        g_frameCost.stop(tick);
        WAIT(0);
    }
}

// [debug] go_to: 20 s after the game is loaded and calm (the story may still put you somewhere in the first seconds).
void goToTick(const Ped& p) {
    static uint64_t at = 0;
    if (g_cfg.goTo.empty() || at == 1) return;
    if (!at) at = now() + 20000;
    if (now() < at || !calm() || PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) return;
    at = 1;
    for (const Turf& t : g_turfs)
        if (!g_cfg.goTo.empty() && t.name == g_cfg.goTo)
            for (const Spot& s : t.spots)
                if (s.paying) {  // held up high until the ground there is loaded
                    const Vector3 to = vec(s.pos.x + 2.f, s.pos.y, 0.f);
                    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(p, vec(to.x, to.y, 250.f), FALSE, FALSE, FALSE, 0.f);
                    ENTITY::FREEZE_ENTITY_POSITION(p, TRUE);
                    float z = 0.f;
                    bool found = false;
                    for (int i = 0; i < 100 && !found; ++i) {  // 10 s at most
                        STREAMING::REQUEST_COLLISION_AT_COORD(vec(to.x, to.y, 20.f));
                        WAIT(100);
                        found = groundZ(to.x, to.y, 250.f, &z);
                    }
                    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(p, vec(to.x, to.y, (found ? z : 20.f) + 0.5f), FALSE, FALSE, FALSE, 0.f);
                    ENTITY::FREEZE_ENTITY_POSITION(p, FALSE);
                    logf("debug: to %s on %s (%.1f, %.1f, ground %s)", spotWords(mainKind(s)), t.name.c_str(), s.pos.x, s.pos.y, found ? "found" : "not found");
                    break;
                }
}

void workerFiber() {
    for (;;) {
        if (!g_hold && !g_jobs.empty()) {
            std::function<void()> job = std::move(g_jobs.front());
            g_jobs.pop_front();
            job();
        }
        WAIT(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        wchar_t path[MAX_PATH];
        GetModuleFileNameW(module, path, MAX_PATH);
        g_dir = path;
        g_dir.resize(g_dir.find_last_of(L"\\/"));
        g_dataDir = g_dir + L"\\TurfWar";
        CreateDirectoryW(g_dataDir.c_str(), nullptr);
        g_log = _wfsopen((g_dir + L"\\TurfWar.log").c_str(), L"w", _SH_DENYNO);
        logf("Vice Wars %s loaded from %ls (ViceHook %06X)", kVersion, g_dir.c_str(), getHookVersion());
        selfTest();
        loadConfig();
        loadGangs();
        loadTurfs();
        loadEconomy();
        loadBank();
        loadBuilds();
        loadTags();
        loadRoots();
        loadGangCars();
        updateDistricts(false);
        scriptRegister(module, mainFiber);
        scriptRegister(module, workerFiber);
        keyboardHandlerRegister(onKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        // No natives here. Blips are removed by the next load (blips.tmp); spawned peds stay until the game cleans up.
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
        if (g_log) fclose(g_log);
    }
    return TRUE;
}
