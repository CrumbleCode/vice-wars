// Vice Wars: a gang turf war mod for GTA VI story mode, on ViceHook. Files keep the TurfWar name.
//
// Milestone 1: gangs and turfs.
//   - Gangs (TurfWar\gangs.txt) and turfs (TurfWar\turfs.txt), written from defaults on first start and then the
//     player's to edit. Who owns each turf is kept in TurfWar\save.ini.
//   - Every turf is a circle on the map in its owner's colour (a blip style), with a dot at its centre.
//   - Takeover: inside a rival turf, start a war from the menu. Defenders spawn in waves and fight you; clear them
//     all and the turf is yours. Dying or staying out of the turf too long loses the war.
//   - One key (F11 unless changed in TurfWar.ini) opens the menu: Up/Down, Enter, Backspace.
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
#include <mutex>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "natives.h"  // ViceHook SDK: main.h, types.h, nativecaller.h

namespace {

constexpr const char* kVersion = "0.5.0";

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
constexpr uint64_t GET_MAX_WANTED_LEVEL = 0x1D4867B52FB3052Eull;
constexpr uint64_t SET_MAX_WANTED_LEVEL = 0x11DC91E6D75B42D3ull;
constexpr uint64_t BLIP_ADD_FOR_RADIUS = 0x15C345EFBC2ED6F4ull;  // (style, v3, radius, bool) -> blip
constexpr uint64_t BLIP_ADD_FOR_COORDS = 0x09692FFDAAB262ACull;  // (style, v3) -> blip
constexpr uint64_t BLIP_SET_ATTACHED = 0x62918CED7CBC0752ull;    // (blip, entity, 0x48C76438, 0, true) -> blip
constexpr uint64_t SET_BLIP_SPRITE = 0xF812ADA38B08B2CDull;
constexpr uint64_t SET_BLIP_SCALE = 0x84D05DA82C78BBE9ull;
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
    uint64_t until = 0;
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
        const uint64_t at = GetTickCount64();
        g_toasts.push_back({line, at + 5000 + 45 * strlen(line)});  // longer lines stay longer
        while (g_toasts.size() > 4) g_toasts.pop_front();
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

bool loadModel(uint64_t key, int timeoutMs) {  // waits: worker fiber only
    vh::invoke<void>(id::REQUEST_MODEL, key, FALSE);
    for (int waited = 0; waited < timeoutMs; waited += 50) {
        if (vh::invoke<bool>(id::HAS_MODEL_LOADED, key)) return true;
        WAIT(50);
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
        if (known(s) < 0) tried.push_back({s, ok}), logf("area blip with %s: %s", s.c_str(), ok ? "ok" : "refused");
        if (ok) return track(b);
    }
    return 0;
}

int addDotBlip(const Vector3& pos, const std::string& style, float scale) {
    const int b = vh::invoke<int>(id::BLIP_ADD_FOR_COORDS, joaat(style.c_str()), pos);
    if (!blipOk(b)) {
        logf("dot blip with %s refused (%d)", style.c_str(), b);
        return 0;
    }
    vh::invoke<uint64_t>(id::SET_BLIP_SCALE, b, scale);
    return track(b);
}

int addPedBlip(const Ped& p, const char* style = "blip_style_heat_vehicle") {  // default: dark red, hostile
    int b = vh::invoke<int>(id::BLIP_ADD_FOR_COORDS, joaat(style), coords(p));
    if (!blipOk(b)) return 0;
    const int got = vh::invoke<int>(id::BLIP_SET_ATTACHED, b, p, int(0x48C76438u), 0, TRUE);
    if (got != 0 && got != -1) b = got;
    vh::invoke<void>(id::SET_BLIP_SPRITE, b, joaat("blip_npc"), FALSE);
    vh::invoke<uint64_t>(id::SET_BLIP_SCALE, b, 0.8f);
    return track(b);
}

// ---- Config -------------------------------------------------------------------------------------------------------
struct Config {
    int menuKey = VK_F11;
    bool warNoPolice = true;
    bool testAttacks = false;  // [debug] test_attacks=1: the menu can start an attack on demand
    int policeAfter = 2;
    int maxAlive = 4;
    float leaveSeconds = 20.f;
    bool scaleToCrew = true;  // fewer defenders for a small crew
    int warCooldown = 2;      // minutes before you can try a turf again after losing
    std::string playerGang = "Your Crew";
    std::string playerStyle = "blip_style_companion";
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
                   "; Windows virtual-key code, decimal. 122 = F11. Avoid F5-F10 under VODKA and larp (their own keys)\n"
                   "; and F4 (ViceMenu, VISE).\n"
                   "menu=122\n"
                   "[player]\n"
                   "; your gang's name and its colour on the map (a blip style, see gangs.txt)\n"
                   "name=Your Crew\n"
                   "style=blip_style_companion\n"
                   "[war]\n"
                   "; 1 = no police while a turf war is on (your wanted level is cleared when it starts)\n"
                   "no_police=1\n"
                   "; stars you get a few seconds after a war you survive: the police come to look (0 = none)\n"
                   "police_after=2\n"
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
        // TurfWar.ini from 0.0.1 had a toggle key on F10, which VODKA uses for its own menu: move to the new key.
        if (GetPrivateProfileIntW(L"keys", L"menu", 0, ini.c_str()) == 0)
            WritePrivateProfileStringW(L"keys", L"menu", L"122", ini.c_str());
    }
    g_cfg.menuKey = int(GetPrivateProfileIntW(L"keys", L"menu", VK_F11, ini.c_str()));
    g_cfg.playerGang = iniString(ini, L"player", L"name", "Your Crew");
    g_cfg.playerStyle = iniString(ini, L"player", L"style", "blip_style_companion");
    g_cfg.warNoPolice = GetPrivateProfileIntW(L"war", L"no_police", 1, ini.c_str()) != 0;
    g_cfg.testAttacks = GetPrivateProfileIntW(L"debug", L"test_attacks", 0, ini.c_str()) != 0;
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


// District centres: medians of the places in each district of "GTA VI Landmarks Data" (CC BY 4.0, gtadb.org and
// contributors, via Kerosene's data/locations.txt). Approximate.
// Positions from "GTA VI Landmarks Data" (CC BY 4.0, gtadb.org and contributors, via Kerosene's
// data/locations.txt): Key Lento's places grouped into blocks, and Vice City's district centres. Approximate.
const char* kDefaultTurfs =
    "# Vice Wars turfs, one per line:   name | x, y | radius in metres | gang id of its first owner | safe (optional)\n"
    "# Owner \"player\" is a turf of yours. The menu's \"Add turf here\" appends one where you stand.\n"
    "# \"safe\": never attacked or fought over, earns a third (economy.ini, safe_percent). For places where the game itself\n"
    "# allows no violence, like around your home at the start.\n"
    "# Who owns a turf now is kept in save.ini (the menu's \"Reset all turfs\" goes back to this file).\n"
    "#\n"
    "# Key Lento: small blocks, for testing\n"
    "Home Block | -2320, -5520 | 55 | player | safe\n"
    "Anchor Corner | -2215, -5240 | 55 | lowtide\n"
    "Supermarket Row | -2035, -5350 | 55 | gatorroad\n"
    "Firehouse Lane | -1985, -5205 | 45 | gatorroad\n"
    "Gift Shop Strip | -2397, -5880 | 45 | manglares\n"
    "Marina | -2535, -5870 | 60 | manglares\n"
    "Bank Corner | -2665, -6200 | 60 | bellacqua\n"
    "Wonder Whale | -2950, -6440 | 55 | sangre\n"
    "Strip Mall | -3106, -6520 | 50 | sangre\n"
    "#\n"
    "# Vice City: one block in each district centre\n"
    "Little Cuba | -1210, 89 | 70 | manglares\n"
    "Salton | -1511, -239 | 80 | manglares\n"
    "Balsero | -2244, 610 | 70 | manglares\n"
    "Rockridge | -1248, 945 | 70 | lowtide\n"
    "La Perle | -1057, 1292 | 70 | lowtide\n"
    "Southside | -1829, -2100 | 80 | lowtide\n"
    "Crosstown | -629, 1402 | 70 | gatorroad\n"
    "Stockyard | -349, 1774 | 60 | gatorroad\n"
    "Downtown | -559, -196 | 80 | bellacqua\n"
    "Bayside | -408, 910 | 70 | bellacqua\n"
    "Decor District | -246, 2212 | 60 | bellacqua\n"
    "Tequesta | -874, -1013 | 80 | sangre\n"
    "Peacock Bay | -1197, -1747 | 70 | sangre\n";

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

struct Turf {
    std::string name;
    Vector3 center;
    float radius = 150.f;
    std::string firstOwner, owner;
    int areaBlip = 0, dotBlip = 0;
    float stash = 0.f;  // income waiting to be collected (your turfs)
    bool safe = false;  // the game allows no violence there: never attacked, no guards, earns less, no upgrades later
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

// A turfs.txt from 0.4.0 or older: your home becomes safe and Bert's Block goes (the game allows no violence in either).
// Only lines nobody changed; the old file is kept as turfs.txt.0.4.0.bak.
void updateTurfsFile(const std::wstring& path) {
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return;
    std::string text;
    char buf[4096];
    for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;) text.append(buf, n);
    fclose(f);
    std::string out;
    bool changed = false;
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        end = end == std::string::npos ? text.size() : end + 1;
        const std::string line = text.substr(at, end - at);
        const size_t last = line.find_last_not_of("\r\n \t");
        const std::string body = last == std::string::npos ? "" : line.substr(0, last + 1);
        at = end;
        if (body == "Bert's Block | -2210, -5455 | 45 | lowtide") {
            changed = true;
        } else if (body == "Home Block | -2320, -5520 | 55 | player") {
            out += body + " | safe" + line.substr(last + 1);
            changed = true;
        } else {
            out += line;
        }
    }
    if (!changed) return;
    if (!CopyFileW(path.c_str(), (path + L".0.4.0.bak").c_str(), FALSE)) return logf("turfs.txt: no backup, not updated");
    if (FILE* w = _wfopen(path.c_str(), L"wb")) {
        fwrite(out.data(), 1, out.size(), w);
        fclose(w);
        logf("turfs.txt updated: Home Block is safe, Bert's Block is gone (old file: turfs.txt.0.4.0.bak)");
    }
}

void loadTurfs() {
    const std::wstring path = g_dataDir + L"\\turfs.txt";
    writeIfMissing(path, kDefaultTurfs);
    updateTurfsFile(path);
    g_turfs.clear();
    const std::wstring save = g_dataDir + L"\\save.ini";
    for (const std::string& l : readLines(path)) {
        const auto f = split(l, '|');
        float x = 0, y = 0;
        if (f.size() < 4 || sscanf(f[1].c_str(), "%f , %f", &x, &y) != 2) {
            logf("turfs.txt: skipped \"%s\"", l.c_str());
            continue;
        }
        Turf t;
        t.name = f[0];
        t.center = vec(x, y, 10.f);
        t.radius = std::clamp(float(atof(f[2].c_str())), 15.f, 2000.f);
        t.firstOwner = f[3];
        t.safe = f.size() > 4 && f[4] == "safe";
        t.owner = iniString(save, L"owners", widen(t.name).c_str(), t.firstOwner.c_str());
        if (t.safe && t.firstOwner == kPlayerId) t.owner = kPlayerId;  // lost before it was made safe: yours again
        if (t.owner != kPlayerId && !gangById(t.owner)) logf("turf %s: unknown owner %s", t.name.c_str(), t.owner.c_str());
        g_turfs.push_back(t);
    }
    logf("%zu turfs loaded", g_turfs.size());
}

void saveOwner(const Turf& t) {
    WritePrivateProfileStringW(L"owners", widen(t.name).c_str(), widen(t.owner).c_str(), (g_dataDir + L"\\save.ini").c_str());
}

void showTurf(Turf& t) {
    removeBlip(t.areaBlip);
    removeBlip(t.dotBlip);
    const std::string style = ownerStyle(t.owner);
    t.areaBlip = addAreaBlip(t.center, t.radius, style);  // no dot in the middle: the minimap keeps those at its edge
}

void showAllTurfs() {
    for (Turf& t : g_turfs) showTurf(t);
    logf("turfs on the map: %zu", g_turfs.size());
}

// The game drops blips now and then (seen after a respawn, test 037: every turf gone from the map). Every few seconds the
// ones that are gone are drawn again. A handle that now sits somewhere else belongs to the game: forgotten, not removed.
void keepTurfsShown() {
    static uint64_t next = 0;
    if (now() < next) return;
    next = now() + 3000;
    static int readable = -1;  // does this game tell where a round area is? asked once, of one that surely exists
    int redrawn = 0;
    for (Turf& t : g_turfs) {
        if (!t.areaBlip) continue;  // refused when made: no use asking every time
        const bool exists = vh::invoke<bool>(id::DOES_BLIP_EXIST, t.areaBlip);
        const bool inPlace = dist2d(HUD::GET_BLIP_COORDS(t.areaBlip), t.center) < 5.f;
        if (readable < 0 && exists) {
            readable = inPlace;
            logf("turf circles: position %s", readable ? "readable" : "not readable");
        }
        if (readable == 1 ? inPlace : exists) continue;
        g_liveBlips.erase(std::remove(g_liveBlips.begin(), g_liveBlips.end(), t.areaBlip), g_liveBlips.end());
        g_blipsDirty = true;
        const int old = t.areaBlip;
        t.areaBlip = 0;
        showTurf(t);
        if (!t.areaBlip) t.areaBlip = old;  // not now: try again next time
        else ++redrawn;
    }
    if (redrawn) logf("turf circles were gone from the map: %d drawn again", redrawn);
}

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
    "; Vice Wars economy. design/DESIGN.md in the source explains the numbers. Restart the game after a change.\n"
    "[start]\n"
    "cash=1500\n"
    "[ranks]\n"
    "; name, lifetime street cred needed, crew size\n"
    "rank0=Nobody, 0, 2\n"
    "rank1=Hustler, 25, 3\n"
    "rank2=Corner Crew, 70, 3\n"
    "rank3=Street Gang, 160, 4\n"
    "rank4=Set, 350, 5\n"
    "rank5=Outfit, 700, 5\n"
    "rank6=Syndicate, 1300, 6\n"
    "rank7=Crime Family, 2300, 7\n"
    "rank8=Established Power, 4000, 7\n"
    "[rookie]\n"
    "; recruit price and wage in $ per real minute\n"
    "cost=300\n"
    "wage=2\n"
    "[rewards]\n"
    "war_cred=20\n"
    "war_cred_per_defender=2\n"
    "; extra cred for your first wars, so the start moves fast\n"
    "first_wars_bonus=30, 25, 20, 15, 12, 10, 8, 5\n"
    "kill_cred=1\n"
    "loot_per_defender=100\n"
    "[turfs]\n"
    "; $ per real minute per turf you hold; the stash keeps at most this many minutes of it until you collect\n"
    "income=15\n"
    "stash_minutes=40\n"
    "; a safe turf (your home) earns this much of it, in percent\n"
    "safe_percent=33\n";

struct Rank {
    std::string name;
    int cred = 0, crew = 2;
};

struct Economy {
    std::vector<Rank> ranks;
    int startCash = 500, rookieCost = 300, rookieWage = 2;
    int warCred = 20, warCredPerDefender = 2, killCred = 1, lootPerDefender = 100;
    std::vector<int> firstWarsBonus;
    float turfIncome = 15.f, stashMinutes = 40.f, safeShare = 0.33f;
} g_eco;

struct Bank {
    double cash = 0;
    int cred = 0, lifetime = 0, wars = 0;
    bool dirty = false;
} g_bank;

int iniInt(const std::wstring& ini, const wchar_t* sec, const wchar_t* key, int def) {
    return int(GetPrivateProfileIntW(sec, key, def, ini.c_str()));
}

void loadEconomy() {
    const std::wstring ini = g_dataDir + L"\\economy.ini";
    writeIfMissing(ini, kDefaultEconomy);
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
    g_eco.warCred = iniInt(ini, L"rewards", L"war_cred", 20);
    for (const std::string& v : split(iniString(ini, L"rewards", L"first_wars_bonus", ""), ','))
        if (!v.empty()) g_eco.firstWarsBonus.push_back(atoi(v.c_str()));
    g_eco.warCredPerDefender = iniInt(ini, L"rewards", L"war_cred_per_defender", 2);
    g_eco.killCred = iniInt(ini, L"rewards", L"kill_cred", 1);
    g_eco.lootPerDefender = iniInt(ini, L"rewards", L"loot_per_defender", 100);
    g_eco.turfIncome = float(iniInt(ini, L"turfs", L"income", 15));
    g_eco.stashMinutes = float(iniInt(ini, L"turfs", L"stash_minutes", 40));
    g_eco.safeShare = float(std::clamp(iniInt(ini, L"turfs", L"safe_percent", 33), 0, 100)) / 100.f;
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
    g_bank.dirty = fresh;
    for (Turf& t : g_turfs)
        if (t.owner == kPlayerId) t.stash = float(atof(iniString(save, L"stash", widen(t.name).c_str(), "0").c_str()));
    for (const Gang& g : g_gangs) g_standing[g.id] = std::clamp(iniInt(save, L"standing", widen(g.id).c_str(), 50), 0, 100);
    logf("bank: $%.0f, cred %d (lifetime %d)%s", g_bank.cash, g_bank.cred, g_bank.lifetime, fresh ? ", new game" : "");
}

void saveBank() {
    if (!g_bank.dirty) return;
    g_bank.dirty = false;
    const std::wstring save = g_dataDir + L"\\save.ini";
    WritePrivateProfileStringW(L"gang", L"started", L"1", save.c_str());
    WritePrivateProfileStringW(L"gang", L"cash", std::to_wstring(int64_t(g_bank.cash)).c_str(), save.c_str());
    WritePrivateProfileStringW(L"gang", L"cred", std::to_wstring(g_bank.cred).c_str(), save.c_str());
    WritePrivateProfileStringW(L"gang", L"wars_won", std::to_wstring(g_bank.wars).c_str(), save.c_str());
    WritePrivateProfileStringW(L"gang", L"lifetime_cred", std::to_wstring(g_bank.lifetime).c_str(), save.c_str());
    for (const Turf& t : g_turfs)
        if (t.owner == kPlayerId)
            WritePrivateProfileStringW(L"stash", widen(t.name).c_str(), std::to_wstring(int(t.stash)).c_str(), save.c_str());
    for (const auto& st : g_standing)
        WritePrivateProfileStringW(L"standing", widen(st.first).c_str(), std::to_wstring(st.second).c_str(), save.c_str());
}

int rankIndex() {
    int r = 0;
    for (int i = 0; i < int(g_eco.ranks.size()); ++i)
        if (g_bank.lifetime >= g_eco.ranks[size_t(i)].cred) r = i;
    return r;
}
const Rank& rank() { return g_eco.ranks[size_t(rankIndex())]; }
int crewLimit() { return std::min(rank().crew, g_cfg.crewMax); }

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
    g_bank.dirty = true;
    if (std::fabs(v) >= 1) logf("cash %+.0f (%s) -> %.0f", v, why, g_bank.cash);
}

void addCred(int v, const char* why) {
    if (v <= 0) return;
    const int before = rankIndex();
    g_bank.cred += v;
    g_bank.lifetime += v;
    g_bank.dirty = true;
    logf("cred +%d (%s) -> %d, lifetime %d", v, why, g_bank.cred, g_bank.lifetime);
    const int after = rankIndex();
    if (after > before) {
        const Rank& r = g_eco.ranks[size_t(after)];
        if (r.crew > g_eco.ranks[size_t(before)].crew) notifyf("Rank up: %s! Your crew can now be %d strong.", r.name.c_str(), r.crew);
        else notifyf("Rank up: %s!", r.name.c_str());
    }
}

int crewWages();
int wagesPerMinute() { return crewWages(); }

void dismissWeakest();  // crew code, later in the file
int crewWages();
void creditKill(const Ped& victim);
int g_crewKills = 0;  // this war or attack: went down with a hit by your crew
void rosterWarEnd(bool won, int killed);

// Called every tick with the time since the last one. Income piles up in each of your turfs' stash; wages are paid
// from the bank every minute.
double g_wageClock = 0, g_lastWarning = -1e9, g_clock = 0;
bool underAttack(int turf);
void economyTick(double seconds, int here) {
    g_clock += seconds;
    const float perSecond = g_eco.turfIncome / 60.f;
    for (Turf& t : g_turfs)
        if (t.owner == kPlayerId)
            if (!underAttack(int(&t - g_turfs.data()))) {  // no income while it's attacked
                const float share = t.safe ? g_eco.safeShare : 1.f;
                t.stash = std::min(t.stash + perSecond * share * float(seconds), g_eco.turfIncome * share * g_eco.stashMinutes);
            }
    if (here >= 0) {  // collect: stand in one of your turfs
        Turf& t = g_turfs[size_t(here)];
        if (t.owner == kPlayerId && t.stash >= 1.f) {
            const float got = std::floor(t.stash);
            t.stash -= got;
            addCash(got, "turf stash");
            if (got >= 25.f) notifyf("+%s collected from %s", money(got).c_str(), t.name.c_str());
        }
    }
    g_wageClock += seconds;
    if (g_wageClock >= 60.0) {
        g_wageClock -= 60.0;
        const int wages = wagesPerMinute();
        if (wages > 0) {
            addCash(-wages, "wages");
            if (g_bank.cash < 0) {
                g_bank.cash = 0;
                notifyf("You couldn't pay your crew: one of them walked out.");
                dismissWeakest();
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
    PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(me(), g_cfg.policeAfter);
    notifyf("Somebody called the cops about the shooting.");
}

void changeStanding(const std::string& gang, int delta, const char* why) {
    const Gang* g = gangById(gang);
    if (!g) return;
    const int before = standing(gang), after = std::clamp(before + delta, 0, 100);
    g_standing[gang] = after;
    g_bank.dirty = true;
    logf("standing with %s %+d (%s) -> %d", g->name.c_str(), delta, why, after);
    if (std::string(standingName(before)) != standingName(after)) {
        if (after < kAtWar) notifyf("%s is at war with you: their people shoot on sight.", g->name.c_str());
        else notifyf("%s: %s.", g->name.c_str(), standingName(after));
    }
}

// How many come, between the gang's fewest and most: the most with a crew of three at rank 4 (or more
// of either), the fewest when you are on your own at the start.
int expectedForce(const Gang& g) {
    if (!g_cfg.scaleToCrew) return g.warMax;
    const float t = std::clamp(float(2 * crewAlive() + rankIndex()) / 10.f, 0.f, 1.f);
    return g.warMin + int(std::lround(t * float(g.warMax - g.warMin)));
}
int atOnce(const Gang& g) { return std::clamp(g.atOnce + g_cfg.maxAlive - 4, 1, 12); }  // max_alive moves all gangs
const char* forceName(const Gang& g) {
    const int f = g.warMax;
    return f <= 8 ? "small" : f <= 16 ? "average" : f <= 20 ? "strong" : "an army";
}
bool orderFight(const Ped& p, const Ped& target);  // below, with the attacks

// Sentries: a few of the owner's soldiers hanging around a rival turf you come near. They leave you alone until you
// start something (shoot at or near them, hit one, run one over); then the war for that turf starts and they fight in
// it as its first defenders.
std::vector<Ped> g_sentries;
std::vector<int> g_sentryBlips;  // one per sentry, in the gang's map colour
int g_sentryTurf = -1;
bool g_sentrySpawning = false;
uint64_t g_sentryNext = 0;

void dropSentries() {
    for (Ped& s : g_sentries) deleteEntity(s);
    for (int& b : g_sentryBlips) removeBlip(b);
    g_sentries.clear();
    g_sentryBlips.clear();
    g_sentryTurf = -1;
}

void startWar(int turfIndex) {
    Turf& t = g_turfs[size_t(turfIndex)];
    const Gang* g = gangById(t.owner);
    if (!g) return notifyf("Vice Wars: %s has no known gang", t.name.c_str());
    if (t.safe) return notifyf("Nobody fights over %s.", t.name.c_str());
    if (const int wait = warWait(turfIndex))
        return notifyf("They're all over %s after the last fight. Give it %d:%02d.", t.name.c_str(), wait / 60, wait % 60);
    g_war = War{};
    g_war.on = true;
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
    g_war.total = g_war.toSpawn = expectedForce(*g);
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
        g_turfCooldown[g_war.turf] = now() + 10 * 60000;  // time to post guards before anyone comes for it
        changeStanding(g_war.gang, -15, "turf taken");
        t.owner = kPlayerId;
        t.stash = 0.f;
        saveOwner(t);
        showTurf(t);
        const int bonus = g_bank.wars < int(g_eco.firstWarsBonus.size()) ? g_eco.firstWarsBonus[size_t(g_bank.wars)] : 0;
        ++g_bank.wars;
        const int cred = g_eco.warCred + g_eco.warCredPerDefender * g_war.total + bonus;
        const double loot = double(g_eco.lootPerDefender) * g_war.total;
        addCash(loot, "war loot");
        notifyf("%s is yours from %s! +%d cred, +%s loot. Turfs held: %d/%zu", t.name.c_str(), loser.c_str(), cred,
                money(loot).c_str(), playerTurfCount(), g_turfs.size());
        addCred(cred, "war won");
        if (lg) bossSays(*lg, lg->linesWon, t.name);
    } else {
        notifyf("War for %s lost: %s", t.name.c_str(), why);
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
                addCred(10, "lieutenant");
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
            if (st.second < 50) ++st.second, g_bank.dirty = true;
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
            const bool seen = atWar && d < 30.f;
            if (hurt || seen || (shooting && d < 40.f) || (d < 12.f && PED::IS_PED_RAGDOLL(s))) {
                const Gang* g = gangById(t.owner);
                if (seen && !hurt) notifyf("%s's people know your face. They open fire!", g ? g->name.c_str() : "A rival");
                else notifyf("You started trouble on %s's turf.", g ? g->name.c_str() : "a rival");
                logf("sentry triggered the war (%s)", hurt ? "hurt" : shooting ? "shots" : "knocked over");
                return startWar(g_sentryTurf);
            }
        }
        return;
    }
    if (now() < g_sentryNext) return;
    g_sentryNext = now() + 3000;
    int best = -1;
    float bestGap = 60.f;  // within 60 m of a rival turf's edge
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        const Turf& t = g_turfs[i];
        if (t.owner == kPlayerId || t.safe || !gangById(t.owner) || warWait(int(i))) continue;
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
    int rank, cost, wage, health, accuracy, weapon;  // weapon: index in kWeapons
    const char* blurb;
};
const Tier kTiers[] = {
    {"Rookie", 0, 300, 2, 250, 40, 1, "Fresh off the corner. Cheap, eager, not much of a shot."},
    {"Soldier", 2, 900, 4, 400, 52, 3, "Has been in a few fights and walked away from them."},
    {"Enforcer", 4, 2500, 7, 540, 63, 6, "Collects debts. Doesn't flinch when the shooting starts."},
    {"Hitter", 5, 6000, 12, 700, 74, 5, "A professional. Takes the hard corners first."},
    {"Made Man", 7, 15000, 20, 900, 84, 11, "Loyal to the end, and very hard to kill."},
};
constexpr int kTierCount = int(sizeof(kTiers) / sizeof(kTiers[0]));
struct Gear {
    const char* name;
    uint32_t hash;
    int rank, price;
};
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
    int rank, price, health;  // this build has no armour native: a vest is extra health
};
const Vest kVests[] = {{"No vest", 0, 0, 0}, {"Light vest", 1, 400, 60}, {"Street plate", 3, 1200, 130}, {"Heavy plate", 5, 3000, 220}};
constexpr int kVestCount = int(sizeof(kVests) / sizeof(kVests[0]));
struct Trait {
    const char* name;
    const char* text;
};
enum { SteadyHands, Tough, Loyal, Hothead, Lucky, FastLearner, kTraitCount };
const Trait kTraits[kTraitCount] = {{"Steady hands", "+10 aim"},
                                    {"Tough", "+25% health"},
                                    {"Loyal", "works for half the wage"},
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
    {"Suits", {"g_m_m_italian_mafia_00", "g_m_m_italian_mafia_01", "g_m_m_italian_mafia_02"}},
    {"Cartel", {"g_m_m_coa_cartel_00", "g_m_m_guardia_00", "g_f_m_guardia_00"}},
    {"Security", {"g_m_m_penthouse_security_00", "g_m_m_penthouse_security_01"}},
    {"Islanders", {"g_m_m_san4san_00", "g_f_m_san4san_00"}},
    {"Mara", {"g_m_m_m7mara_00", "g_m_m_m7mara_01", "g_f_m_m7mara_00"}},
    {"Koltan", {"g_m_m_koltandassoc_00", "g_f_m_koltandassoc_00"}},
    {"Black Moth", {"g_m_m_polillanegra_00", "g_m_m_polillanegra_01", "g_f_m_polillanegra_00"}},
};
constexpr int kLookCount = int(sizeof(kLooks) / sizeof(kLooks[0]));
const char* const kFirstNames[] = {"Dre", "Manny", "Tito", "Rico", "Junior", "Kev", "Ray", "Benny", "Nando", "Shay",
                                   "Tasha", "Keisha", "Lupe", "Gio", "Moe", "Tre", "Yaya", "Zeke", "Dom", "Nico",
                                   "Jojo", "Pete", "Luz", "Andre", "Carmen", "Ty", "Rocco", "Fern"};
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
};
std::vector<Recruit> g_roster;
int g_nextRecruitId = 1;
constexpr int kRosterMax = 16, kGuardsPerTurf = 3, kHospitalBill = 150;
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
int memberHealth(const Recruit& r) {
    float h = float(kTiers[r.tier].health) * (1.f + 0.06f * float(r.level - 1));
    if (r.trait == Tough) h *= 1.25f;
    return int(h) + kVests[r.vest].health;
}
int memberAccuracy(const Recruit& r) {
    int a = kTiers[r.tier].accuracy + 2 * (r.level - 1);
    if (r.trait == SteadyHands) a += 10;
    if (r.trait == Hothead) a += 5;
    return std::min(a, 95);
}
int memberWage(const Recruit& r) {
    const int w = kTiers[r.tier].wage + r.level / 3;
    return r.trait == Loyal ? (w + 1) / 2 : w;
}
std::string memberTitle(const Recruit& r) { return std::string(kTiers[r.tier].name) + " " + r.name; }
int kitPrice() { return (g_kit.weapon >= 0 ? kWeapons[g_kit.weapon].price : 0) + kVests[g_kit.vest].price; }

void saveRoster() {
    if (FILE* f = _wfopen((g_dataDir + L"\\crew.txt").c_str(), L"w")) {
        fprintf(f, "# Vice Wars crew: id | name | model | post | tier | trait | level | xp | kills | wars | weapon | vest | hospital s\n");
        for (const Recruit& r : g_roster)
            fprintf(f, "%d | %s | %s | %s | %d | %d | %d | %d | %d | %d | %d | %d | %d\n", r.id, r.name.c_str(),
                    r.model.c_str(), r.post.c_str(), r.tier, r.trait, r.level, r.xp, r.kills, r.wars, r.weapon, r.vest,
                    r.hospital);
        fclose(f);
    }
    const std::wstring save = g_dataDir + L"\\save.ini";
    WritePrivateProfileStringW(L"crew", L"kit_weapon", std::to_wstring(g_kit.weapon).c_str(), save.c_str());
    WritePrivateProfileStringW(L"crew", L"kit_vest", std::to_wstring(g_kit.vest).c_str(), save.c_str());
    WritePrivateProfileStringW(L"crew", L"look", std::to_wstring(g_look).c_str(), save.c_str());
}
void saveCrewCount() { saveRoster(); }

std::string randomName() {
    const std::string first = pick(kFirstNames), last = pick(kLastNames);
    if (irand(3) == 0) return first + " \"" + pick(kNicknames) + "\" " + last;
    return first + " " + last;
}
std::string lookModel(int look) {
    const Look& l = kLooks[std::clamp(look, 0, kLookCount - 1)];
    return l.models[size_t(irand(int(l.models.size())))];
}

Recruit newRecruit(int tier) {
    Recruit r;
    r.id = g_nextRecruitId++;
    r.name = randomName();
    r.model = lookModel(g_look);
    r.tier = tier;
    r.trait = irand(kTraitCount);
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
            r.id = atoi(v[0].c_str()), r.name = v[1], r.model = v[2], r.post = v[3] == "follow" || guardable(v[3]) ? v[3] : "reserve";
            r.tier = std::clamp(atoi(v[4].c_str()), 0, kTierCount - 1);
            r.trait = std::clamp(atoi(v[5].c_str()), 0, kTraitCount - 1);
            r.level = std::clamp(atoi(v[6].c_str()), 1, 10), r.xp = atoi(v[7].c_str()), r.kills = atoi(v[8].c_str());
            r.wars = atoi(v[9].c_str()), r.weapon = std::clamp(atoi(v[10].c_str()), 0, kWeaponCount - 1);
            r.vest = std::clamp(atoi(v[11].c_str()), 0, kVestCount - 1), r.hospital = std::max(0, atoi(v[12].c_str()));
            g_nextRecruitId = std::max(g_nextRecruitId, r.id + 1);
            g_roster.push_back(r);
        }
        fclose(f);
    } else {  // a save from before the roster: as many rookies as the crew count
        const int n = std::clamp(int(GetPrivateProfileIntW(L"crew", L"count", 0, save.c_str())), 0, 7);
        for (int i = 0; i < n; ++i) g_roster.push_back(newRecruit(0));
        if (n) saveRoster();
    }
    logf("roster: %zu (kit %d/%d, look %s)", g_roster.size(), g_kit.weapon, g_kit.vest, kLooks[g_look].name);
}

int followersLive() {
    int n = 0;
    for (const CrewMember& c : g_crew) n += c.deadAt == 0 && c.rid >= 0;
    return n;
}
int crewWages() {
    int w = 0;
    for (const CrewMember& c : g_crew)
        if (c.deadAt == 0)
            if (const Recruit* r = recruitById(c.rid)) w += memberWage(*r);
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
        for (const CrewMember& c : g_crew) used = used || (c.deadAt == 0 && c.slot == s);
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
bool isLive(int rid) {
    for (const CrewMember& c : g_crew)
        if (c.rid == rid && c.deadAt == 0) return true;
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
void unspawn(int rid) {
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
    if (rankIndex() < t.rank) return notifyf("%s: unlocked at %s", t.name, g_eco.ranks[size_t(t.rank)].name.c_str());
    if (int(g_roster.size()) >= kRosterMax) return notifyf("Your gang is full (%d). Kick someone out first.", kRosterMax);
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
    if (post == "follow" && followersPosted() >= crewLimit())
        return notifyf("You can take %d along as %s. Send someone home first.", crewLimit(), rank().name.c_str());
    if (safeTurf(post)) return notifyf("%s is safe: no guards needed.", post.c_str());
    if (post != "follow" && post != "reserve") {
        int n = 0;
        for (const Recruit& o : g_roster) n += o.post == post;
        if (n >= kGuardsPerTurf) return notifyf("%s has %d guards already", post.c_str(), kGuardsPerTurf);
    }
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
    g_roster.erase(std::remove_if(g_roster.begin(), g_roster.end(), [rid](const Recruit& x) { return x.id == rid; }),
                   g_roster.end());
    saveRoster();
}

// Experience, and a level up (better health and aim) on the live ped too.
void addXp(Recruit& r, int xp) {
    if (r.trait == FastLearner) xp = xp * 3 / 2;
    r.xp += xp;
    while (r.level < 10 && r.xp >= xpToNext(r.level)) {
        r.xp -= xpToNext(r.level);
        ++r.level;
        notifyf("%s is now level %d.", r.name.c_str(), r.level);
        for (const CrewMember& c : g_crew)
            if (c.rid == r.id && c.deadAt == 0) applyRecruit(c.ped, r);
    }
}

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
}

// After a war, everyone who came along and is still standing gains experience.
void rosterWarEnd(bool won, int killed) {
    for (const CrewMember& c : g_crew) {
        if (c.deadAt) continue;
        if (Recruit* r = recruitById(c.rid)) ++r->wars, addXp(*r, (won ? 40 : 15) + killed * 2);
    }
    saveRoster();
}

void promote(int rid) {
    Recruit* r = recruitById(rid);
    if (!r || r->tier + 1 >= kTierCount) return;
    const Tier& next = kTiers[r->tier + 1];
    if (r->level < 5) return notifyf("%s needs level 5 to be promoted", r->name.c_str());
    if (rankIndex() < next.rank) return notifyf("%s: unlocked at %s", next.name, g_eco.ranks[size_t(next.rank)].name.c_str());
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
int kitCred(int rank) { return 5 + 5 * rank; }
void buyWeapon(int rid, int w) {
    const Gear& g = kWeapons[w];
    if (rankIndex() < g.rank) return notifyf("%s: unlocked at %s", g.name, g_eco.ranks[size_t(g.rank)].name.c_str());
    if (rid == 0) {
        if (g_kit.weapon == w) return;
        const int cred = kitCred(g.rank);
        if (g_bank.cred < cred) return notifyf("Making it standard costs %d street cred; you have %d", cred, g_bank.cred);
        g_bank.cred -= cred, g_bank.dirty = true;
        g_kit.weapon = w;
        saveRoster();
        return notifyf("Standard kit: %s (-%d cred). Every hire pays %s more for it.", g.name, cred, money(g.price).c_str());
    }
    Recruit* r = recruitById(rid);
    if (!r || r->weapon == w) return;
    if (g_bank.cash < g.price) return notifyf("%s costs %s", g.name, money(g.price).c_str());
    addCash(-g.price, "weapon");
    r->weapon = w;
    for (const CrewMember& c : g_crew)
        if (c.rid == rid && c.deadAt == 0) applyRecruit(c.ped, *r);
    saveRoster();
    notifyf("%s now carries a %s.", r->name.c_str(), g.name);
}
void buyVest(int rid, int v) {
    const Vest& g = kVests[v];
    if (rankIndex() < g.rank) return notifyf("%s: unlocked at %s", g.name, g_eco.ranks[size_t(g.rank)].name.c_str());
    if (rid == 0) {
        if (g_kit.vest == v) return;
        const int cred = kitCred(g.rank);
        if (g_bank.cred < cred) return notifyf("Making it standard costs %d street cred; you have %d", cred, g_bank.cred);
        g_bank.cred -= cred, g_bank.dirty = true;
        g_kit.vest = v;
        saveRoster();
        return notifyf("Standard kit: %s (-%d cred).", g.name, cred);
    }
    Recruit* r = recruitById(rid);
    if (!r || r->vest == v) return;
    if (g_bank.cash < g.price) return notifyf("%s costs %s", g.name, money(g.price).c_str());
    addCash(-g.price, "vest");
    r->vest = v;
    for (const CrewMember& c : g_crew)
        if (c.rid == rid && c.deadAt == 0) applyRecruit(c.ped, *r);
    saveRoster();
    notifyf("%s wears a %s.", r->name.c_str(), g.name);
}

void newLook(int rid) {
    Recruit* r = recruitById(rid);
    if (!r) return;
    r->model = lookModel(g_look);
    saveRoster();
    if (r->post == "follow") unspawn(rid), ensureFollowers();
    notifyf("%s changes clothes.", r->name.c_str());
}

// Broke: the least valuable follower walks out.
void dismissWeakest() {
    int worst = -1, worstScore = 1 << 30;
    for (const Recruit& r : g_roster) {
        if (r.post != "follow") continue;
        const int score = r.tier * 100 + r.level;
        if (score < worstScore) worstScore = score, worst = r.id;
    }
    if (worst >= 0) fire(worst);
}

// Hospital countdown, guards at their turf while you're near, and the followers you should have. Once a second.
struct Guard {
    int rid;
    Ped ped;
    size_t turf;
};
std::vector<Guard> g_guards;
void rosterTick() {
    static uint64_t next = 0;
    if (now() < next) return;
    next = now() + 1000;
    bool changed = false;
    for (Recruit& r : g_roster)
        if (r.hospital > 0 && --r.hospital == 0) notifyf("%s is out of hospital.", r.name.c_str()), changed = true;
    if (changed) saveRoster();
    if (isDead(me())) return;
    ensureFollowers();
    const Vector3 at = coords(me());
    for (size_t i = g_guards.size(); i-- > 0;) {
        Guard& gd = g_guards[i];
        if (!gd.ped.valid()) continue;  // being made
        Recruit* r = recruitById(gd.rid);
        const Turf& t = g_turfs[gd.turf];
        const bool down = exists(gd.ped) && isKilled(gd.ped);
        if (down && r) {
            r->hospital = r->trait == Lucky ? 150 : 300;
            addCash(-kHospitalBill, "hospital");
            notifyf("%s went down guarding %s: hospital, %s.", r->name.c_str(), t.name.c_str(), money(kHospitalBill).c_str());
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
            if (r.post != t.name || r.hospital > 0) continue;
            bool there = false;
            for (const Guard& gd : g_guards) there = there || gd.rid == r.id;
            if (there) continue;
            g_guards.push_back({r.id, Ped{}, ti});
            const int rid = r.id;
            post([rid, ti] {
                const Recruit* rr = recruitById(rid);
                const Turf& tt = g_turfs[ti];
                auto drop = [rid] {
                    for (size_t k = 0; k < g_guards.size(); ++k)
                        if (g_guards[k].rid == rid && !g_guards[k].ped.valid()) return void(g_guards.erase(g_guards.begin() + long(k)));
                };
                if (!rr) return drop();
                const float a = frand(0.f, 6.2831853f), d = tt.radius * frand(0.1f, 0.5f);
                Vector3 pos = vec(tt.center.x - std::sin(a) * d, tt.center.y + std::cos(a) * d, coords(me()).z);
                if (!streetLevel(&pos, pos.z)) pos = vec(tt.center.x, tt.center.y, coords(me()).z);
                Ped p;
                if (!makePed(rr->model, pos, frand(0.f, 6.2831853f), &p)) return drop();
                rr = recruitById(rid);
                for (Guard& gd : g_guards)
                    if (gd.rid == rid && !gd.ped.valid() && rr) {
                        gd.ped = p;
                        applyRecruit(p, *rr);
                        hardenCrew(p, rr->trait == Hothead);
                        makeOurs(p, false);  // not in your ped group: its follow task would pull them off their post
                        TASK::TASK_WANDER_IN_AREA(p, tt.center, tt.radius * 0.5f, 2.f, 10.f, FALSE);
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

struct Attack {
    enum Phase { None, Warning, Live, Away } phase = None;
    int turf = -1, size = 0, spawned = 0, down = 0, spotMisses = 0;
    std::string gang;
    bool raid = true;
    uint64_t startsAt = 0, endsAt = 0, holdSince = 0, nextSpawn = 0, nextOrders = 0;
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
    uint64_t orderAt = 0;  // the last driving order, and where the car was then
    Vector3 orderFrom{};
    int waysTried = 0;
    bool drives = false;  // it got going
} g_attack;
uint64_t g_nextAttackRoll = 0, g_lastAttackEnd = 0;

void loadIntel() { g_intel = std::clamp(iniInt(g_dataDir + L"\\save.ini", L"defense", L"intel", 0), 0, kIntelCount - 1); }
void buyIntel(int level) {
    const IntelLevel& l = kIntel[level];
    if (level != g_intel + 1) return;
    if (rankIndex() < l.rank) return notifyf("%s: unlocked at %s", l.name, g_eco.ranks[size_t(l.rank)].name.c_str());
    if (g_bank.cash < l.cash || g_bank.cred < l.cred)
        return notifyf("%s costs %s and %d street cred", l.name, money(l.cash).c_str(), l.cred);
    addCash(-l.cash, "intel");
    g_bank.cred -= l.cred, g_bank.dirty = true;
    g_intel = level;
    WritePrivateProfileStringW(L"defense", L"intel", std::to_wstring(g_intel).c_str(), (g_dataDir + L"\\save.ini").c_str());
    notifyf("Intel: %s. %s", l.name, l.text);
}

bool underAttack(int turf) { return g_attack.phase >= Attack::Live && g_attack.turf == turf; }

// Your guards posted to this turf and not in hospital, as a strength.
int guardPower(const std::string& turf, int* count) {
    int power = 0, n = 0;
    for (const Recruit& r : g_roster)
        if (r.post == turf && r.hospital == 0) power += 10 * (r.tier + 1) + 2 * r.level + kVests[r.vest].health / 20, ++n;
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

void endAttack(bool held) {
    Turf& t = g_turfs[size_t(g_attack.turf)];
    const Gang* g = gangById(g_attack.gang);
    const std::string who = g ? g->name : "A rival";
    removeBlip(g_attack.dot);
    dropAttackers();
    if (held) {
        const int cred = 5 + g_attack.down;
        addCred(cred, "turf held");
        notifyf("%s held against %s! +%d cred.", t.name.c_str(), who.c_str(), cred);
        for (Recruit& r : g_roster)
            if (r.post == t.name && r.hospital == 0) addXp(r, 20);
    } else if (g_attack.raid) {
        notifyf("%s took %s from you.", who.c_str(), t.name.c_str());
        t.owner = g_attack.gang;
        t.stash = 0.f;
        saveOwner(t);
        showTurf(t);
        for (Recruit& r : g_roster)
            if (r.post == t.name) r.post = "reserve";  // the guards come home
        if (g && !g->linesWon.empty()) bossSays(*g, g->linesWon, t.name);
    } else {
        const float stolen = std::floor(t.stash / 2.f);
        t.stash -= stolen;
        if (stolen >= 1.f)
            notifyf("%s's drive-by on %s: they got away with %s of the stash.", who.c_str(), t.name.c_str(), money(stolen).c_str());
        else
            notifyf("%s shot up %s and left: the stash was empty.", who.c_str(), t.name.c_str());
    }
    saveRoster();
    logf("=== %s on %s by %s: %s (%d of %d down, %d with the crew) ===", g_attack.raid ? "raid" : "drive-by", t.name.c_str(), who.c_str(),
         held ? "held" : "lost", g_attack.down, g_attack.size, g_crewKills);
    g_turfCooldown[g_attack.turf] = now() + 15 * 60000;
    g_lastAttackEnd = now();
    g_attack = Attack{};
}

// Far away: strength against strength, after a while. Guards can end up in hospital either way.
void resolveAway() {
    const Turf& t = g_turfs[size_t(g_attack.turf)];
    int guards = 0;
    const int ours = guardPower(t.name, &guards);
    const Gang* ag = gangById(g_attack.gang);  // the full raid only comes where you are: three guards have to stand a chance
    const int came = ag && g_attack.raid ? std::min(g_attack.size, std::clamp(ag->defenders / 2, 4, 8)) : g_attack.size;
    const float theirs = float(std::max(1, came - g_attack.down)) * 14.f * frand(0.7f, 1.3f);
    const bool held = guards > 0 && float(ours) >= theirs;
    for (Recruit& r : g_roster)
        if (r.post == t.name && r.hospital == 0 && frand(0.f, 1.f) < (held ? 0.25f : 0.6f)) {
            r.hospital = r.trait == Lucky ? 150 : 300;
            addCash(-kHospitalBill, "hospital");
        }
    g_attack.down += held ? g_attack.size - g_attack.down : 0;
    endAttack(held);
}

enum class Force { No, Raid, DriveBy };  // the menu's test options
void planAttack(Force want = Force::No) {
    const bool force = want != Force::No;
    std::vector<int> mine;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        const auto cd = g_turfCooldown.find(int(i));
        if (g_turfs[i].owner == kPlayerId && !g_turfs[i].safe && (force || cd == g_turfCooldown.end() || now() >= cd->second))
            mine.push_back(int(i));
    }
    if (force && !mine.empty()) {  // a test: where you are
        const Vector3 at = coords(me());
        std::sort(mine.begin(), mine.end(), [&](int a, int b) {
            return dist2d(at, g_turfs[size_t(a)].center) < dist2d(at, g_turfs[size_t(b)].center);
        });
        mine.resize(1);
    }
    if (mine.empty() || g_gangs.empty()) return;
    std::vector<const Gang*> able;
    for (const Gang& gg : g_gangs)
        for (const Turf& t : g_turfs)
            if (t.owner == gg.id) {
                able.push_back(&gg);
                break;
            }
    if (able.empty()) return;  // gangs without turfs have nobody to send
    const Gang& g = *able[size_t(irand(int(able.size())))];
    // per roll (a minute): 3 %, up to +12 % at war with you, +1 % per turf you hold
    const float chance = 0.03f + 0.12f * float(std::max(0, 50 - standing(g.id))) / 50.f + 0.01f * float(playerTurfCount());
    if (!force && frand(0.f, 1.f) >= chance) return;
    g_attack = Attack{};
    if (!g_war.on) g_crewKills = 0;
    g_attack.turf = mine[size_t(irand(int(mine.size())))];
    g_attack.gang = g.id;
    g_attack.raid = force ? want == Force::Raid : irand(3) != 0;
    g_attack.size = g_attack.raid ? g.raid : rankIndex() >= 4 ? 4 : 3;  // or a car full
    const int warn = force ? std::max(30, kIntel[g_intel].warnSeconds) : kIntel[g_intel].warnSeconds;
    const Turf& t = g_turfs[size_t(g_attack.turf)];
    g_attack.startsAt = now() + uint64_t(warn) * 1000;
    g_attack.phase = Attack::Warning;
    if (warn > 0) {
        g_attack.dot = addDotBlip(t.center, "blip_style_heat_vehicle", 1.3f);
        if (g_intel >= 2 || force)
            notifyf("Intel: %s is coming for %s in %s, %d of them (%s).", g.name.c_str(), t.name.c_str(),
                    warn < 60 ? (std::to_string(warn) + " s").c_str() : (std::to_string(warn / 60) + " min").c_str(),
                    g_attack.size, g_attack.raid ? "a raid" : "a drive-by");
        else
            notifyf("Lookouts: trouble is coming to %s in a minute.", t.name.c_str());
    }
    logf("attack planned: %s on %s by %s, %d people, in %d s", g_attack.raid ? "raid" : "drive-by", t.name.c_str(),
         g.name.c_str(), g_attack.size, warn);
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

// Where the car starts (a road 90-260 m out, you not near and preferably not looking), passes and leaves.
bool carRoute(const Turf& t, Vector3* from, float* face, Vector3* via, Vector3* out) {
    const Vector3 at = coords(me());
    const Vector3 c = vec(t.center.x, t.center.y, dist2d(at, t.center) < 200.f ? at.z : t.center.z);
    float h;
    // Past the turf; a road not quite at it will do, and near the turf the road nearest you.
    const bool atTurf = roadNode(c, via, &h);
    if (!atTurf || dist2d(*via, t.center) > t.radius + 60.f) {
        const float gap = atTurf ? dist2d(*via, t.center) : -1.f;
        if (dist2d(at, t.center) > t.radius + 60.f || !roadNode(at, via, &h) || dist2d(*via, at) > 120.f) {
            logf("drive-by: no road by %s (nearest to its centre %.0f m)", t.name.c_str(), gap);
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
int g_driveWay = 0;  // for the car that is out now
void driveTo(const Ped& driver, const Vehicle& car, const Vector3& to, float speed) {
    ENTITY::FREEZE_ENTITY_POSITION(car, FALSE);
    VEHICLE::SET_VEHICLE_HANDBRAKE(car, FALSE);
    VEHICLE::SET_VEHICLE_ENGINE_ON(car, TRUE, TRUE, FALSE);
    const BOOL pilot = g_driveWay == 1;
    if (g_driveWay > 0) {
        vh::invoke<void>(0x07E9C92EEC14D8A4ull, car, pilot);  // _ALLOW_AUTOPILOT_FOR_VEHICLE
        vh::invoke<void>(0xBA00E44BE991C666ull, car, pilot);  // _SET_AUTOPILOT_ACTIVE
    }
    if (g_driveWay == 1) {
        vh::invoke<void>(0x56E97964CDFBF2A6ull, car, TRUE);  // _REQUEST_AUTOPILOT_DRIVE_FLAG
        // _TASK_VEHICLE_AUTOPILOT_TO_COORD; mode 3 is the fast one, and any driving flags stop it
        vh::invoke<void>(0xB79C24D385DE0363ull, car, 3, to, speed, 0u);
    } else if (g_driveWay == 2) {
        TASK::_TASK_VEHICLE_DRIVE_TO_COORD_2(car, to, speed, 1, kDriveFast, 8.f, -1.f);
    } else {
        TASK::TASK_VEHICLE_DRIVE_TO_COORD(driver, car, to, speed, 1, 0, kDriveFast, 8.f, -1.f);
        TASK::SET_DRIVE_TASK_CRUISE_SPEED(driver, speed);
    }
    g_attack.orderAt = now();
    g_attack.orderFrom = coords(car);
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
            WAIT(50);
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
        g_attack.waysTried = 0, g_attack.drives = false;
        g_driveWay = 0;
        driveTo(people[0], car, via, 20.f);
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
    else if (t - a.stillSince > (a.drives ? 11000u : 18000u)) why = "stuck";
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
    if (!a.drives && a.orderAt) {
        const float moved = dist2d(cp, a.orderFrom);
        if (moved > 15.f) {
            a.drives = true;
            logf("car driving: %s works, %.0f m in %.1f s", kDriveWayNames[g_driveWay], moved, float(t - a.orderAt) / 1000.f);
        } else if (t - a.orderAt > 5000 && moved < 5.f && a.waysTried + 1 < kDriveWays) {
            logf("car driving: %s moved it %.1f m, trying the next", kDriveWayNames[g_driveWay], moved);
            ++a.waysTried;
            g_driveWay = (g_driveWay + 1) % kDriveWays;
            driveTo(driver, a.car, goal, pace);
        }
    }
    if (a.drives && t - a.stillSince > 5000 && !a.reordered) {  // held up: ask again, once a stage
        a.reordered = true;
        logf("drive-by: standing still, driving order again");
        driveTo(driver, a.car, goal, pace);
    }
    if (a.stage == Attack::In) {
        if (d < turf.radius + 35.f) {
            a.passed = true;
            setStage(Attack::Through, "at the turf");
            driveTo(driver, a.car, a.via, 10.f);
        } else if (t - a.stageAt > 75000) {
            setStage(Attack::Out, "never got there");
            driveTo(driver, a.car, a.out, 26.f);
        }
    } else if (a.stage == Attack::Through) {
        a.nearest = std::min(a.nearest, d);
        if (d < 14.f || d > a.nearest + 15.f || t - a.stageAt > 25000) {
            setStage(Attack::Out, "past the turf");
            driveTo(driver, a.car, a.out, 26.f);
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
                driveTo(driver, a.car, a.out, 26.f);
            } else {
                a.roaming = true;
                if (g_driveWay > 0) vh::invoke<void>(0xBA00E44BE991C666ull, a.car, FALSE);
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

void attackTick() {
    const uint64_t t = now();
    if (g_attack.phase == Attack::None) {
        if (g_war.on || t < g_nextAttackRoll || t - g_lastAttackEnd < 5 * 60000 || openTurfCount() == 0) return;
        g_nextAttackRoll = t + 60000;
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
        if (!g_attack.dot) g_attack.dot = addDotBlip(turf.center, "blip_style_heat_vehicle", 1.3f);
        notifyf("%s %s %s!", who.c_str(), g_attack.raid ? "is raiding" : "does a drive-by on", turf.name.c_str());
        g_attack.endsAt = t + (g_attack.raid ? 150000 : 60000);
        g_attack.phase = away < 350.f ? Attack::Live : Attack::Away;
        return;
    }
    if (g_attack.phase == Attack::Away) {
        if (away < 300.f) {  // you came: it's fought out now
            g_attack.phase = Attack::Live;
            return;
        }
        if (t >= g_attack.endsAt) resolveAway();
        return;
    }
    // Live. The dot blinks.
    if (g_attack.dot) vh::invoke<uint64_t>(id::SET_BLIP_SCALE, g_attack.dot, t / 500 % 2 ? 1.5f : 0.9f);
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
        for (const Ped& p : g_attack.people) {
            if (!exists(p) || isKilled(p)) continue;
            const Vector3 pp = coords(p);
            Ped best;
            float bd = 120.f;
            for (const Ped& o : ours)
                if (dist2d(pp, coords(o)) < bd) bd = dist2d(pp, coords(o)), best = o;
            if (!best.valid()) continue;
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
        bool defended = away < turf.radius + 30.f;
        for (const Guard& gd : g_guards)
            defended = defended || (gd.turf == size_t(g_attack.turf) && gd.ped.valid() && exists(gd.ped) && !isKilled(gd.ped));
        if (defended) g_attack.holdSince = 0;
        else if (!g_attack.holdSince) g_attack.holdSince = t;
        if (g_attack.holdSince && t - g_attack.holdSince > 120000) return endAttack(false);
    }
    const bool driving = g_attack.stage != Attack::NoCar && g_attack.stage != Attack::Stopped;  // carTick ends that one
    const bool carComing = !g_attack.onFoot && g_attack.stage == Attack::NoCar;                 // still being made
    if (!g_attack.raid && !driving && !carComing && !g_attack.spawning && t >= g_attack.endsAt) {  // the drive-by is over: they leave with what they got
        if (alive > 0) endAttack(false);
        else endAttack(true);
    }
    if (g_attack.raid && g_attack.spawned == 0 && t >= g_attack.endsAt) endAttack(true);  // nobody ever got in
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
        snprintf(b, nb, "in %d:%02d  |  %.0f m away", s / 60, s % 60, dist2d(coords(me()), t.center));
        return true;
    }
    snprintf(a, na, "%s: %s by %s", t.name.c_str(), g_attack.raid ? "raid" : "drive-by", g ? g->name.c_str() : "a rival");
    if (g_attack.holdSince) {
        const int s = std::max(0, 120 - int((n - g_attack.holdSince) / 1000));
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

bool crewFighting() { return g_war.on || g_attack.phase == Attack::Live; }

// Who the crew fights: the war's defenders, or the people attacking a turf of yours (not further than 90 m off).
Ped nearestFoe(const Vector3& pos) {
    if (g_war.on) return nearestDefender(pos);
    Ped best;
    if (g_attack.phase != Attack::Live) return best;
    float bd = 90.f;
    for (const Ped& p : g_attack.people) {
        if (!exists(p) || isKilled(p)) continue;
        const float d = dist2d(pos, coords(p));
        if (d < bd) bd = d, best = p;
    }
    return best;
}

void updateCrew() {
    const uint64_t t = now();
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
            removeBlip(c.blip);
            changed = true;
            if (Recruit* r = recruitById(c.rid)) {
                r->hospital = r->trait == Lucky ? 150 : 300;
                addCash(-kHospitalBill, "hospital");
                notifyf("%s is down: hospital for %d min, %s. (%d with you)", r->name.c_str(), r->hospital / 60,
                        money(kHospitalBill).c_str(), crewAlive());
            } else {
                notifyf("A crew member is down (%d left)", crewAlive());
            }
        }
        if (c.deadAt && t - c.deadAt > 15000) {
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
            Ped foe = c.target;
            if (!foe.valid() || !exists(foe) || isKilled(foe) || dist2d(at, coords(foe)) > 70.f) foe = nearestFoe(at);
            if (foe.valid()) {
                if (PED::IS_PED_GROUP_MEMBER(c.ped, PED::GET_PED_GROUP_INDEX(m), FALSE)) PED::REMOVE_PED_FROM_GROUP(c.ped);
                if (c.riding) TASK::TASK_LEAVE_ANY_VEHICLE(c.ped, 0, 0), c.riding = false;
                if (foe != c.target) {
                    logf("crew %d takes on a defender %.0f m away", c.rid, dist2d(at, coords(foe)));
                    PED::REMOVE_PED_DEFENSIVE_AREA(c.ped, FALSE);
                }
                c.target = foe;
                c.following = false;
                if (orderFight(c.ped, foe)) logf("crew %d: not fighting yet, order again", c.rid);
                continue;
            }
        }
        c.target = Entity{};

        // Ride along: a free seat in your vehicle.
        if (veh.valid()) {
            if (PED::GET_VEHICLE_PED_IS_USING(c.ped, FALSE) == veh) continue;
            for (int seat = 0; seat < 8; ++seat)
                if (VEHICLE::IS_VEHICLE_SEAT_FREE(veh, seat)) {
                    PED::SET_PED_INTO_VEHICLE(c.ped, veh, seat);
                    if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(veh, seat) == c.ped) {
                        c.riding = true;
                        c.following = false;
                        break;
                    }
                }
            continue;  // no seat: wait where it is, it catches up when you get out
        }
        if (c.riding) {
            TASK::TASK_LEAVE_ANY_VEHICLE(c.ped, 0, 0);
            c.riding = false;
            c.following = false;
            c.nextTask = t + 1500;
            continue;
        }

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

uint64_t g_nextCrewSide = 0;
void keepCrewOurs() {
    if (now() < g_nextCrewSide) return;
    g_nextCrewSide = now() + 2000;
    for (const CrewMember& c : g_crew)
        if (c.deadAt == 0 && exists(c.ped)) makeOurs(c.ped, !crewFighting()), PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(c.ped, TRUE);
}

// The crew you had: brought back a few seconds after the game is ready (a restart, a reload).
void restoreCrew() {
    loadRoster();
    loadIntel();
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
};

Item action(std::string label, std::string desc, std::function<void()> run, std::string value = "") {
    Item i;
    i.label = std::move(label), i.desc = std::move(desc), i.run = std::move(run), i.value = std::move(value);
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
        i.desc = "LOCKED. Opens at rank " + r.name + ": " + std::to_string(r.cred) + " street cred, you have " +
                 std::to_string(g_bank.cred) + ". " + i.desc;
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
int g_sel = 0;
volatile bool g_keyMenu = false, g_keyUp = false, g_keyDown = false, g_keyEnter = false, g_keyBack = false;

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (isUpNow) return;
    if (int(key) == g_cfg.menuKey && !wasDownBefore) g_keyMenu = true;
    if (!g_menuOpen) return;
    if (key == VK_UP) g_keyUp = true;          // repeats allowed: hold to scroll
    else if (key == VK_DOWN) g_keyDown = true;
    else if (key == VK_RETURN && !wasDownBefore) g_keyEnter = true;
    else if (key == VK_BACK && !wasDownBefore) g_keyBack = true;
}

void addTurfHere() {
    const Vector3 at = coords(me());
    const std::string owner = g_gangs.empty() ? kPlayerId : g_gangs[0].id;
    Turf t;
    t.name = "Turf " + std::to_string(g_turfs.size() + 1);
    t.center = vec(at.x, at.y, 10.f);
    t.radius = 50.f;
    t.firstOwner = t.owner = owner;
    if (FILE* f = _wfopen((g_dataDir + L"\\turfs.txt").c_str(), L"ab")) {
        fprintf(f, "%s | %.0f, %.0f | %.0f | %s\n", t.name.c_str(), at.x, at.y, t.radius, owner.c_str());
        fclose(f);
    }
    g_turfs.push_back(t);
    showTurf(g_turfs.back());
    notifyf("Added %s (%s) at %.0f, %.0f: rename it in turfs.txt", t.name.c_str(), ownerName(owner).c_str(), at.x, at.y);
}

void resetTurfs() {
    for (Turf& t : g_turfs) t.owner = t.firstOwner, saveOwner(t), showTurf(t);
    notifyf("All turfs are back with their first owners");
}

float windowAspect();
float textWidth(const std::string& s, float size);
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

// Our own colour for an owner: your crew aqua, each gang one of the brand's colours (by its place in gangs.txt).
uint32_t ownerColour(const std::string& owner) {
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
        constexpr int kStrips = 28;
        for (int k = 0; k < kStrips; ++k) {
            const float v = -1.f + (float(k) + 0.5f) * 2.f / kStrips, half = rx * std::sqrt(1.f - v * v);
            const float y0 = cy + v * ry - ry / kStrips, hh = ry * 2.f / kStrips + 0.0004f;
            drawRect(cx - half, y0, half * 2.f, hh, (c & 0xFFFFFF00u) | 0x58);
            const float edge = std::max(0.0018f, half * 0.12f);  // a brighter rim
            drawRect(cx - half, y0, edge, hh, (c & 0xFFFFFF00u) | 0xE0);
            drawRect(cx + half - edge, y0, edge, hh, (c & 0xFFFFFF00u) | 0xE0);
        }
        const bool war = g_war.on && g_war.turf == int(i);
        drawText(t.name.c_str(), cx, cy - 0.012f, 0.0135f, war ? 0xFF4747FF : 0xF5EFFFFF, 1);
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
        drawText(name.c_str(), lx + 0.014f, ly, 0.0135f, 0xF5EFFFD0, 0);
        lx += 0.024f + textWidth(name, 0.0135f);
    };
    chip(kPlayerId, g_cfg.playerGang);
    for (const Gang& g : g_gangs) chip(g.id, g.name);
}

std::vector<std::string> wrap(const std::string& text, size_t width);
int g_gangPage = -1;  // the rival whose page is open in the menu
enum Page { PageMain, PageRoster, PageMember, PageHire, PageArmory, PageLook };
int g_page = PageMain, g_memberId = 0, g_armoryFor = 0;  // g_armoryFor: a recruit's id, or 0 for the standard kit

std::string postText(const Recruit& r) {
    if (r.hospital > 0) {
        char b[32];
        snprintf(b, sizeof(b), "hospital %d:%02d", r.hospital / 60, r.hospital % 60);
        return b;
    }
    return r.post == "follow" ? "with you" : r.post == "reserve" ? "home" : "guards " + r.post;
}

std::vector<Item> crewPageItems() {
    std::vector<Item> items;
    auto back = [](int to) { return action("Back", "Back.", [to] { g_page = to; }); };
    if (g_page == PageRoster) {
        items.push_back(header("ROSTER  " + std::to_string(g_roster.size()) + "/" + std::to_string(kRosterMax)));
        if (g_roster.empty()) items.push_back(info("Nobody yet", "hire someone"));
        for (const Recruit& r : g_roster) {
            const int id = r.id;
            items.push_back(action(r.name,
                                   std::string(kTiers[r.tier].name) + ", level " + std::to_string(r.level) + ". " +
                                       kTraits[r.trait].name + ": " + kTraits[r.trait].text + ". " + std::to_string(r.kills) +
                                       " kills in " + std::to_string(r.wars) + " wars. " + kWeapons[r.weapon].name + ", " +
                                       kVests[r.vest].name + ".",
                                   [id] { g_memberId = id, g_page = PageMember; },
                                   std::string(kTiers[r.tier].name) + " Lv " + std::to_string(r.level) + "  " + postText(r)));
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
        items.push_back(info("Record", std::to_string(r->kills) + " kills, " + std::to_string(r->wars) + " wars"));
        items.push_back(info("Gear", std::string(kWeapons[r->weapon].name) + ", " + kVests[r->vest].name));
        items.push_back(info("Wage", money(memberWage(*r)) + " a minute when with you"));
        items.push_back(info("Where", postText(*r)));
        items.push_back(header("ORDERS"));
        items.push_back(action("Come with me", "Follows you and fights with you. Paid a wage every minute.",
                               [id] { setPost(id, "follow"); }));
        items.push_back(action("Go home", "Waits at home, in reserve. No wage.", [id] { setPost(id, "reserve"); }));
        for (const Turf& t : g_turfs) {
            if (t.owner != kPlayerId || t.safe) continue;
            int n = 0;
            for (const Recruit& o : g_roster) n += o.post == t.name;
            const std::string name = t.name;
            items.push_back(action("Guard " + t.name, "Stands guard there, no wage. Guards are around when you are near.",
                                   [id, name] { setPost(id, name); }, std::to_string(n) + "/" + std::to_string(kGuardsPerTurf)));
        }
        items.push_back(header("GEAR"));
        items.push_back(action("Armory", "Buy a weapon or a vest for " + r->name + ".",
                               [id] { g_armoryFor = id, g_page = PageArmory; }));
        if (r->tier + 1 < kTierCount) {
            const Tier& next = kTiers[r->tier + 1];
            items.push_back(gated(action("Promote to " + std::string(next.name),
                                   "From level 5, when your rank allows it. The level starts over, on better base stats.",
                                   [id] { promote(id); }, money(next.cost / 2)), next.rank, next.cost / 2, 0));
        }
        items.push_back(action("New clothes", std::string("A new look from your crew look (") + kLooks[g_look].name + ").",
                               [id] { newLook(id); }));
        items.push_back(action("Kick out of the gang", "Gone for good.", [id] { fire(id), g_page = PageRoster; }));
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
            items.push_back(gated(action(t.name, d, [i] { hire(i); }, money(t.cost + kitPrice())), t.rank,
                                  t.cost + kitPrice(), 0));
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
            const bool has = r ? r->weapon == w : g_kit.weapon == w;
            const std::string price = r ? money(g.price) : std::to_string(kitCred(g.rank)) + " cred";
            const Item it = action(g.name, r ? "Buy it and hand it over." : "Every new hire gets one, and pays " + money(g.price) + " for it.",
                                   [forId, w] { buyWeapon(forId, w); }, price);
            items.push_back(has ? owned(it, "equipped") : gated(it, g.rank, r ? g.price : 0, r ? 0 : kitCred(g.rank)));
        }
        items.push_back(header("VESTS"));
        for (int v = 0; v < kVestCount; ++v) {
            const Vest& g = kVests[v];
            const bool has = r ? r->vest == v : g_kit.vest == v;
            const std::string price = r ? money(g.price) : std::to_string(kitCred(g.rank)) + " cred";
            const Item it = action(g.name, "+" + std::to_string(g.health) + " health.", [forId, v] { buyVest(forId, v); }, price);
            items.push_back(has ? owned(it, "worn") : gated(it, g.rank, r ? g.price : 0, r ? 0 : kitCred(g.rank)));
        }
        items.push_back(back(r ? PageMember : PageMain));
    } else if (g_page == PageLook) {
        items.push_back(header("CREW LOOK"));
        for (int l = 0; l < kLookCount; ++l)
            items.push_back(action(kLooks[l].name, "New hires dress like this. The others too, with New clothes on their page.",
                                   [l] {
                                       g_look = l;
                                       saveRoster();
                                       notifyf("Crew look: %s", kLooks[l].name);
                                   },
                                   l == g_look ? "current" : ""));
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
    items.push_back(info("Style", kPersonalityNames[int(g.personality)]));
    items.push_back(info("Strength", std::string(forceName(g)) + ", about " + std::to_string(expectedForce(g)) + " in a war"));
    if (!g.boss.name.empty()) items.push_back(info("Boss", g.boss.name + (g.bossNick.empty() ? "" : " \"" + g.bossNick + "\"")));
    for (const Person& l : g.lieutenants) items.push_back(info("Lieutenant", l.name));
    int held = 0;
    for (const Turf& t : g_turfs) held += t.owner == g.id;
    items.push_back(header("TURFS (" + std::to_string(held) + ")"));
    const Vector3 at = coords(me());
    for (const Turf& t : g_turfs) {
        if (t.owner != g.id) continue;
        const float d = dist2d(at, t.center);
        char dist[32];
        if (d < 1000.f) snprintf(dist, sizeof(dist), "%.0f m", d);
        else snprintf(dist, sizeof(dist), "%.1f km", d / 1000.f);
        items.push_back(info(t.name, dist));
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
    if (g_page != PageMain) return crewPageItems();
    g_gangPage = -1;
    std::vector<Item> items;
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
                               "Start a war: " + std::to_string(g ? expectedForce(*g) : 0) + " soldiers of " +
                                   ownerName(t.owner) + " come for you. Take them all down to win the turf.",
                               [here] { startWar(here); }));
    } else if (here >= 0) {
        items.push_back(info(g_turfs[size_t(here)].name, "yours"));
    } else {
        items.push_back(info("Not in a turf", "find one on the map"));
    }

    items.push_back(action(g_turfMap ? "Close the turf map" : "Turf map",
                           "Every turf near you in its owner's colour, with its name. You are the white square.",
                           [] { g_turfMap = !g_turfMap; }));

    items.push_back(header("CREW"));
    char crewCount[64];
    snprintf(crewCount, sizeof(crewCount), "%d/%d with you  |  %zu in the gang", crewAlive(), crewLimit(), g_roster.size());
    items.push_back(info(g_cfg.playerGang, crewCount));
    items.push_back(action("Roster", "Everyone in your gang: level, kills, gear, where they are. Enter on a name: their page.",
                           [] { g_page = PageRoster; }));
    items.push_back(action("Hire", "Hire people. Better ones unlock as your rank goes up.", [] { g_page = PageHire; }));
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
    items.push_back(action("Reset all turfs", "Every turf goes back to its first owner from turfs.txt.", [] { resetTurfs(); }));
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
    if (g_keyMenu) {
        g_keyMenu = false;
        g_menuOpen = !g_menuOpen;
        g_sel = -1;
    }
    if (!g_menuOpen) {
        g_keyUp = g_keyDown = g_keyEnter = g_keyBack = false;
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
        else if (g_page == PageMember) g_page = PageRoster, g_sel = -1;
        else if (g_page == PageArmory && g_armoryFor) g_page = PageMember, g_sel = -1;
        else if (g_page != PageMain) g_page = PageMain, g_sel = -1;
        else g_menuOpen = false;
    }
    if (g_keyEnter && g_menuOpen) {
        g_keyEnter = false;
        const std::string picked = items[size_t(g_sel)].label;
        items[size_t(g_sel)].run();
        items = menuItems(here);
        // Keep the cursor on the same row when the list changes around it.
        for (int i = 0; i < int(items.size()); ++i)
            if (items[size_t(i)].label == picked) g_sel = i;
        if (!selectable(items[size_t(std::min(g_sel, int(items.size()) - 1))])) g_sel = -1, moveSel(items, 1);
    }
    if (!g_menuOpen) return;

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
    drawText("VICE WARS", x + 0.012f, y + 0.009f, 0.028f, kInk, 0);
    drawText(kVersion, x + w - 0.010f, y + 0.017f, 0.015f, 0x0D0A1AB0, 2);
    }
    char crew[128];
    snprintf(crew, sizeof(crew), "%s  |  %s  |  %s  |  %d cred  |  %d/%zu turfs", g_cfg.playerGang.c_str(),
             rank().name.c_str(), money(g_bank.cash).c_str(), g_bank.cred, playerTurfCount(), g_turfs.size());
    drawText(crew, x + 0.012f, y + bandH + 0.008f, 0.017f, kGrey, 0);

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
        const uint32_t col = it.mark == Item::Locked ? 0x8A7FA3FF : selectable(it) ? 0xF5EFFFFF : kGrey;
        const uint32_t marks[] = {sel ? kGold : kGrey, 0xFF8C42FF, 0xFF6B6BFF, kAqua};
        drawText(it.label.c_str(), x + 0.018f, ry + 0.007f, 0.018f, col, 0);
        if (!it.value.empty()) drawText(it.value.c_str(), x + w - 0.014f, ry + 0.007f, 0.016f, marks[it.mark], 2);
        ry += row;
    }

    // More above or below: small arrows at the right.
    if (first > 0) drawText("^ more", x + w - 0.014f, y + headH - 0.020f, 0.013f, kGrey, 2);
    if (last < items.size()) drawText("v more", x + w - 0.014f, y + h + 0.014f, 0.013f, kGrey, 2);
    drawText("Up/Down select   Enter choose   Backspace close", x + 0.012f, y + h + 0.014f, 0.014f, kGrey, 0);

    // What the selected row does: a box to the right of the menu, level with the row, kept on screen.
    if (g_gangPage >= 0) drawGangLore(x + w + 0.006f, y);
    else if (g_turfMap) drawTurfMap(x + w + 0.006f, y, 0.97f - (x + w + 0.006f), 0.88f);
    else if (!desc.empty() && selY >= 0.f) {
        const std::vector<std::string> lines = wrap(desc, 40);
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
    drawText(title, x + 0.011f, y + 0.007f, 0.019f, 0x9B8DB8FF, 0);
    drawText(l1.c_str(), x + 0.011f, y + 0.032f, 0.021f, 0xF5EFFFFF, 0);
    drawText(l2.c_str(), x + 0.011f, y + 0.058f, 0.018f, 0xF5EFFFC0, 0);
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
    if (here < 0) return;
    const Turf& t = g_turfs[size_t(here)];
    const bool mine = t.owner == kPlayerId;
    snprintf(a, sizeof(a), "%s: %s", t.name.c_str(), ownerName(t.owner).c_str());
    if (mine && t.safe) snprintf(b, sizeof(b), "Home: safe, earns %.0f%% (%d/%zu held)", g_eco.safeShare * 100.f, playerTurfCount(), g_turfs.size());
    else if (mine) snprintf(b, sizeof(b), "Your turf (%d/%zu held)", playerTurfCount(), g_turfs.size());
    else snprintf(b, sizeof(b), "Rival turf. Menu key: take it over");
    drawPanel("TURF", a, b, mine ? 0x22E5D4FF : 0xFF8C42FF);
}

// Sentries' gang name over their heads (within 60 m, on screen), so you can tell them from passers-by.
void drawSentryTags() {
    if (g_sentryTurf < 0 || g_sentries.empty()) return;
    const Gang* g = gangById(g_turfs[size_t(g_sentryTurf)].owner);
    if (!g) return;
    const Vector3 at = coords(me());
    for (const Ped& s : g_sentries) {
        if (!exists(s) || isKilled(s)) continue;
        Vector3 head = coords(s);
        if (dist2d(head, at) > 60.f) continue;
        head.z += 1.15f;
        alignas(16) float sx[4] = {}, sy[4] = {};
        if (!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(head, reinterpret_cast<Any>(sx), reinterpret_cast<Any>(sy)))
            continue;
        if (sx[0] < 0.f || sx[0] > 1.f || sy[0] < 0.f || sy[0] > 1.f) continue;
        const float w = textWidth(g->name, 0.015f) + 0.012f;
        drawRect(sx[0] - w / 2.f, sy[0] - 0.026f, w, 0.024f, 0x0D0A1AB0);
        drawRect(sx[0] - w / 2.f, sy[0] - 0.004f, w, 0.003f, 0xFF8C42FF);
        drawText(g->name.c_str(), sx[0], sy[0] - 0.023f, 0.015f, 0xF5EFFFFF, 1);
    }
}

// Messages on the right, newest at the bottom; each box as tall as its wrapped text.
void drawToasts() {
    std::vector<std::string> shown;
    {
        std::lock_guard<std::mutex> lock(g_toastLock);
        const uint64_t at = GetTickCount64();
        while (!g_toasts.empty() && g_toasts.front().until <= at) g_toasts.pop_front();
        for (const Toast& t : g_toasts) shown.push_back(t.text);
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

// ---- Fibers -------------------------------------------------------------------------------------------------------
void mainFiber() {
    bool ready = false;
    uint64_t nextTick = 0;
    for (;;) {
        const Ped p = me();
        if (!p.valid()) {
            WAIT(250);
            continue;
        }
        if (!ready) {
            ready = true;
            removeStaleBlips();
            showAllTurfs();
            restoreCrew();
            saveBlipList();
            char key[32];
            snprintf(key, sizeof(key), g_cfg.menuKey == VK_F11 ? "F11" : "key %d", g_cfg.menuKey);
            notifyf("Vice Wars %s: %zu turfs on the map. %s opens the menu.", kVersion, g_turfs.size(), key);
        }
        const int here = turfAt(coords(p));
        if (now() >= nextTick) {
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
            attackTick();
            keepTurfsShown();
            holdForAttack(g_attack.phase == Attack::Live && !g_war.on);
            keepCrewOurs();
            clearBodies(false);
            clearOldCars();
            saveBlipList();
            static uint64_t nextSave = 0;
            if (now() >= nextSave) nextSave = now() + 5000, saveBank();
            survey::tick();
            static uint64_t nextSurveySave = 0;
            if (now() >= nextSurveySave) nextSurveySave = now() + 30000, survey::save();
        }
        watchCarShooters();
        watchFighters();
        if (!g_menuOpen) drawHud(here);  // the menu shows the same, and would overlap
        drawSentryTags();
        drawToasts();
        runMenu(here);
        WAIT(0);
    }
}

void workerFiber() {
    for (;;) {
        if (!g_jobs.empty()) {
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
