// Runs the whole plugin outside the game: ViceHook and the natives it uses are played by a small flat world, time runs as
// fast as the computer can. Finds crashes, stuck states and broken saves, not how things look or feel.
//   tests\build_sim.bat && build\sim.exe <data folder> <scenario> [seed]
// The data folder is a copy of mods\ (TurfWar.ini and TurfWar\): it is written to.
#include <windows.h>
#include <cstdint>
#include <cstdio>
static uint64_t g_simTime = 1000000;
static uint64_t simTick() { return g_simTime; }
#define GetTickCount64 simTick
#define VICEHOOK_BUILDING
#include "../src/turfwar.cpp"
#include <set>
#include <array>
#include <exception>
#include <crtdbg.h>
#include <csignal>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")

// ---- The world ----------------------------------------------------------------------------------------------------------
enum Kind { KPed, KCar, KObj };
struct Ent {
    Kind kind = KPed;
    Vector3 pos{}, goal{};
    float h = 0, speed = 0;
    int hp = 200, maxHp = 200;
    bool mission = false, shooting = false, civ = false, fists = false;
    uint64_t car = 0, target = 0;
    int seat = -2;
    uint64_t leaveAt = 0;  // getting out takes a moment, and another order meanwhile calls it off
    std::set<uint64_t> hitBy;
    uint64_t walkTo = 0;  // told to go to somebody
    int revived = 0;
    float engine = 1000.f, body = 1000.f;  // of a car
    uint64_t model = 0;
};
static std::map<uint64_t, Ent> W;
static uint64_t g_nextEnt = 100;
static const uint64_t kMe = 1;
static std::map<int, Vector3> B;  // blips
static int g_nextBlip = 1, g_maxBlips = 100000, g_stars = 0, g_maxStars = 5;
static int g_armed = 0;
static bool g_god = true, g_roads = true;
static float g_playerDps = 0;
static int g_refuseModels = 0;  // percent
static bool g_noBones = false;  // where a head is can't be had
static bool g_kneels = true;    // the game takes the kneeling
static int g_carRoom = 3;       // seats besides the driver's in every new car
static bool g_loading = false;  // a save is being loaded
static int g_busyOrders = 0;    // calls into the world meanwhile
static std::map<std::pair<int, uint64_t>, int> g_busyBy;  // by which fiber, which native
static int g_cur;
static std::mt19937 R{1};
static float rf(float a, float b) { return std::uniform_real_distribution<float>(a, b)(R); }
static uint64_t add(Kind k, Vector3 p, float h) {
    Ent e;
    e.kind = k, e.pos = p, e.h = h;
    W[g_nextEnt] = e;
    return g_nextEnt++;
}
static Ent* ent(uint64_t i) { auto f = W.find(i); return f == W.end() ? nullptr : &f->second; }

static std::map<uint32_t, int> g_ammo;  // the player's, by type (here: the weapon itself)
static uint32_t g_inHand = 0, g_given = 0;
static bool g_refuseGuns = false;
static bool g_viseGuns = false;  // VISE's ViceHook: giveWeapon refuses everybody, VISE's own native gives, half a second later
struct Giving { uint64_t ped, at; uint32_t weapon; };
static std::vector<Giving> g_giving;
static std::map<uint64_t, std::set<uint32_t>> g_pedGuns;
static std::map<uint64_t, uint32_t> g_pedHand;
static uint32_t g_itemKnown = 0x2D06662E;       // an item in the game's list, besides weapons
static std::map<uint32_t, int> g_bag;  // what the player has
static bool g_noRoom = false;
static uint64_t g_id, g_arg[40], g_ret[16];
static int g_n;
static std::map<uint64_t, int> g_unknown;
static int g_talkIds = 0, g_listRows = 0, g_listOpen = 0, g_listClosed = 0;  // the game's prompt on a person and its list
static bool g_talkDone = false;  // every prompt pressed
static int g_talkPressed = 0;     // just this one
static std::map<uint64_t, uint32_t> g_relGroup;  // who is in which relationship group (none: 0)
static bool g_talkOnePer = false;  // as larp 0.7.0-hotfix1: a second prompt on the person comes back with the first one's id
static std::set<int> g_talkLive;
static uint32_t g_ctrl = 0;  // a control pressed once
static float F(int i) { float f; memcpy(&f, &g_arg[i], 4); return f; }
static int I(int i) { return int(g_arg[i]); }
static Vector3 V(int i) { Vector3 v; memcpy(&v, &g_arg[i], 16); return v; }
static void rv(Vector3 v) { memcpy(g_ret, &v, 16); }
static void rfv(float f) { g_ret[0] = 0; memcpy(g_ret, &f, 4); }
static void re(uint64_t i) { g_ret[0] = i, g_ret[1] = i ? 7 : 0; }
static void leaveCar(Ent& e) { e.car = 0, e.seat = -2, e.leaveAt = 0; }
static uint64_t inSeat(uint64_t car, int seat) {
    for (auto& w : W) if (w.second.kind == KPed && w.second.car == car && w.second.seat == seat) return w.first;
    return 0;
}

void nativeInit(uint64_t i) { g_id = i, g_n = 0; memset(g_arg, 0, sizeof(g_arg)); }
void nativePush64(uint64_t c) { if (g_n < 40) g_arg[g_n++] = c; }
BOOL nativeExists(uint64_t) { return TRUE; }
static uint64_t g_calls = 0;
uint64_t* nativeCall() {
    ++g_calls;
    memset(g_ret, 0, sizeof(g_ret));
    if (g_loading && g_cur >= 0 && g_id != id::PLAYER_PED_ID && g_id != 0x6F9A64F38E2B40A7ull && g_id != 0x20D007B80AB8D37Full) ++g_busyOrders, ++g_busyBy[{g_cur, g_id}];
    Ent* e = ent(g_arg[0]);
    switch (g_id) {
        case id::PLAYER_PED_ID: re(kMe); break;
        case id::GET_ENTITY_COORDS: if (e) { Vector3 p = e->car && ent(e->car) ? ent(e->car)->pos : e->pos; rv(p); } break;  // in a car you are where the car is, as in the game
        case 0x41A551CEC0BD72F7ull: g_ret[0] = g_noBones ? uint64_t(uint32_t(-1)) : 7; break;  // a ped's head
        case 0xCB97E35A7D305AF1ull:
            if (e) {  // two in front, two behind them, the rest on the roof or in the bed, 5 on the hood
                const bool in = e->car && ent(e->car);
                Vector3 p = in ? ent(e->car)->pos : e->pos, o = vec(0, 0, 0.6f);
                if (in) o = e->seat == 5 ? vec(0.1f, 1.5f, 0.85f) : e->seat >= 3 ? vec(0, -2.f, 1.4f) : vec(e->seat == 0 || e->seat == 2 ? 0.4f : -0.4f, e->seat > 0 ? -0.6f : 0.3f, 0.6f);
                const float h = in ? ent(e->car)->h : 0.f;
                p.x += o.x * std::cos(h) - o.y * std::sin(h), p.y += o.x * std::sin(h) + o.y * std::cos(h), p.z += o.z;
                rv(p);
            }
            break;
        case id::GET_ENTITY_HEADING: if (e) rfv(e->h); break;
        case id::DOES_ENTITY_EXIST: g_ret[0] = e != nullptr; break;
        case id::IS_ENTITY_DEAD: g_ret[0] = !e || e->hp <= 0; break;
        case id::IS_ENTITY_A_PED: g_ret[0] = e && e->kind == KPed; break;
        case id::IS_ENTITY_A_VEHICLE: g_ret[0] = e && e->kind == KCar; break;
        case 0x5C8A0210F5D85AB9ull: g_ret[0] = e && e->kind == KObj; break;
        case id::SET_ENTITY_AS_MISSION_ENTITY: if (e) e->mission = true; break;
        case 0xB24B442EEC7E6F09ull: g_ret[0] = e && e->mission; break;
        case id::DELETE_PED: case id::DELETE_VEHICLE: case id::DELETE_ENTITY: {
            Entity* r = reinterpret_cast<Entity*>(g_arg[0]);
            if (r->a == kMe) { printf("!! DELETED THE PLAYER\n"); exit(3); }
            for (auto& w : W) if (w.second.car == r->a) { if (w.first == kMe) printf("!! deleted the car the player sits in\n"); leaveCar(w.second); }
            W.erase(r->a); *r = Entity{};
            break;
        }
        case id::HAS_MODEL_LOADED: g_ret[0] = 1; break;
        case id::GET_GROUND_Z_AND_NORMAL: *reinterpret_cast<float*>(g_arg[2]) = 10.f; g_ret[0] = 1; break;
        case id::TASK_COMBAT_PED: if (e) e->target = g_arg[2], e->leaveAt = 0; break;
        case id::GET_MAX_WANTED_LEVEL: g_ret[0] = uint64_t(g_maxStars); break;
        case id::SET_MAX_WANTED_LEVEL: g_maxStars = I(0); break;
        case 0xF6740262543ACD06ull: g_ret[0] = uint64_t(g_stars); break;
        case 0xF5C1568E3496F097ull: g_ret[0] = g_arg[0] == kMe || !e ? g_armed : !e->fists; break;  // IS_PED_ARMED
        case 0x6D738559B1B46693ull: g_stars = 0; break;
        case 0x88C97E5E37D82C5Full: g_stars = I(2); break;
        case id::BLIP_ADD_FOR_RADIUS: case id::BLIP_ADD_FOR_COORDS:
            if (int(B.size()) >= g_maxBlips) break;
            B[g_nextBlip] = V(1); g_ret[0] = uint64_t(g_nextBlip++); break;
        case id::DOES_BLIP_EXIST: g_ret[0] = B.count(I(0)); break;
        case id::REMOVE_BLIP: B.erase(int(*reinterpret_cast<uint64_t*>(g_arg[0]))); break;
        case 0x684259FCDFE3CE68ull: if (B.count(I(0))) rv(B[I(0)]); break;
        case id::BLIP_SET_ATTACHED: g_ret[0] = 0; break;
        case 0x773266317275327Cull: if (e) ++e->revived; break;
        case 0x7F07AEBCA854B5CFull: g_ret[0] = g_kneels; break;
        case 0xE9500D321E10C3EDull: if (e) e->target = 0, e->walkTo = 0; break;                                   // CLEAR_PED_TASKS
        case 0x3D4E6E6637D30DF7ull: g_ret[0] = (g_simTime / 120000) % 24; break;                   // clock
        case 0x34DBCCABDC3002B3ull: {                                                              // road node: a grid of streets
            if (!g_roads) break;
            Vector3 p = V(0); float* o = reinterpret_cast<float*>(g_arg[2]); float* h = reinterpret_cast<float*>(g_arg[3]);
            o[0] = std::round(p.x / 40.f) * 40.f + 3.f, o[1] = p.y, o[2] = 10.f, h[0] = 0.f; g_ret[0] = 1; break;
        }
        case 0x158C3F087DC97878ull: g_ret[0] = e ? uint64_t(std::max(0, e->hp)) : 0; break;
        case 0x92E8F3C3EA28A89Full: g_ret[0] = e ? uint64_t(e->maxHp) : 0; break;
        case 0x742054EA53D89812ull: if (e) e->hp = I(2); break;
        case 0x7A68274AE9918309ull: if (e) e->maxHp = I(2); break;
        case 0x5ACC207E04945AEFull: if (e) rfv(e->car && ent(e->car) ? ent(e->car)->speed : e->speed); break;
        case 0x8F49AC9944BF22DDull: re(inSeat(g_arg[0], I(2))); break;
        case 0x355B131B1FAD3E4Eull: g_ret[0] = I(2) < 5 && !inSeat(g_arg[0], I(2)); break;
        case 0x61E3F9C208A4F29Dull: if (e && ent(g_arg[2]) && I(4) < 5 && !inSeat(g_arg[2], I(4))) e->car = g_arg[2], e->seat = I(4), e->leaveAt = 0; break;  // 3 and 4: on the outside
        case 0xE5D157829F6B52FEull: if (e) re(e->car); break;
        case 0xE2DA35F466854298ull: g_ret[0] = e && e->car; break;
        case 0xD86446245C11B5F8ull: g_ret[0] = e && e->car == g_arg[2]; break;
        case 0xC090DDB8AFB2AB20ull: if (e && e->car && e->seat < 3) e->leaveAt = g_simTime + 900; break;  // from the outside it doesn't work
        case 0xCA847381CFB51BD1ull: if (e) e->leaveAt = 0; break;                                  // told to follow: stays in
        case 0x834CDF67555CB075ull: if (e) leaveCar(*e); break;
        case 0x6DEF2C9A2589560Cull: g_ret[0] = e ? e->model ? e->model : uint64_t(e->kind) : 0; break;
        case 0xEA19D1F9563AA0E3ull: g_ret[0] = uint64_t(g_carRoom); break;
        case 0x187C68171888220Cull: g_ret[0] = 6; break;
        case 0x8173B594DC070A03ull: {
            static std::vector<uint64_t> arr;
            arr.assign(5, 0);
            for (auto& w : W) if (w.second.kind == KPed && w.first != kMe && arr.size() < 60) arr.push_back(w.first), arr.push_back(7);
            arr[2] = (arr.size() - 5) / 2;
            *reinterpret_cast<uint64_t*>(g_arg[2]) = uint64_t(arr.data());
            break;
        }
        case 0x566D8862467FF9E2ull: g_ret[0] = e && e->kind == KPed; break;
        case 0x9D26A0FB82422FB7ull: g_ret[0] = g_arg[0] == kMe ? 99 : g_relGroup.count(g_arg[0]) ? g_relGroup[g_arg[0]] : 0; break;  // you and your own: 99
        case 0x7D62226D37F58B53ull: g_relGroup[g_arg[0]] = uint32_t(g_arg[2]); break;
        case 0x4B18598A0E9D1ECCull: re(55); break;
        case 0x3374F13934AF2850ull: *reinterpret_cast<float*>(g_arg[2]) = 0.5f, *reinterpret_cast<float*>(g_arg[3]) = 0.5f; g_ret[0] = 1; break;
        case 0x6EAD60F401AD0CBBull: rfv(45.f); break;
        case 0xEEBC537984918413ull: g_ret[0] = e && e->hitBy.count(g_arg[2]); break;
        case 0xB23102F044E65382ull: if (e) e->hitBy.clear(); break;
        case 0x32F80E5ECB9E97D7ull: g_ret[0] = e && e->shooting; break;
        case 0x05D67639D16BE4A0ull: g_ret[0] = R() % 2; break;
        case 0xF09D8C864792D64Eull: g_ret[0] = e && e->hp > 0; break;
        case 0x53E25C7ADC65CCAEull: if (e) e->pos = V(2); break;
        case 0xBA3B9AE430D463F9ull: if (e) e->h = F(2); break;
        case 0x14F2E77D95F8EDBAull: if (e && ent(g_arg[2])) e->goal = ent(g_arg[2])->pos, e->speed = 4.f, e->target = 0, e->walkTo = g_arg[2]; break;
        case 0x9A6288581D5D55D0ull: if (Ent* c = ent(g_arg[2])) c->goal = V(4), c->speed = F(6); break;
        case 0x62CC82FFB7FEBD6Aull: if (Ent* c = ent(g_arg[2])) c->goal = vec(1e6f, 1e6f, 10.f), c->speed = 25.f; break;
        case 0xD88C5E8ED0750F17ull: if (e) e->target = g_arg[2]; break;
        case 0xCB98EE6E644FE1C7ull: g_ret[0] = 1; break;
        case 0x6F9A64F38E2B40A7ull: g_ret[0] = g_loading; break;
        case 0x20D007B80AB8D37Full: break;
        case 0xBC4DDF7E6F240053ull: if (e) rfv(e->engine); break;
        case 0x81CC3E91BDEEC47Aull: if (e) rfv(e->body); break;
        case 0x562E51A9867EED7Dull: if (e) e->engine = e->body = 1000.f; break;
        case 0x5C09919CEC2DCB5Dull: g_ret[0] = e ? 5 : uint64_t(-1); break;
        case 0x0368842118780FA2ull: g_ret[0] = uint64_t(g_bag[uint32_t(g_arg[1])]); break;
        case 0x77CCC02E92A2AE4Eull: g_ret[0] = uint32_t(g_arg[0]) == 0x63701876 || (g_itemKnown && uint32_t(g_arg[0]) == g_itemKnown); break;
        case 0x5649534547495631ull: {  // VISE::_GIVE_ITEM_TO_PED: ped, item, count, fit
            if (!g_viseGuns || !e) break;
            if (g_n != 5 || g_arg[3] != 1 || g_arg[4] != (g_arg[0] == kMe ? 0u : 2u)) printf("!! VISE's give called wrong\n");
            g_giving.push_back({g_arg[0], now() + 500, uint32_t(g_arg[2])});
            g_ret[0] = 1;
            break;
        }
        case 0x770BD74372134FD0ull:
            for (size_t i = g_giving.size(); i-- > 0;) {
                const Giving v = g_giving[i];
                if (now() < v.at) continue;
                if (v.ped == kMe) { if (!g_noRoom) g_given = v.weapon, ++g_bag[v.weapon]; }
                else g_pedGuns[v.ped] = {v.weapon};
                g_giving.erase(g_giving.begin() + ptrdiff_t(i));
            }
            g_ret[0] = g_arg[0] == kMe ? g_bag[uint32_t(g_arg[2])] > 0 : g_pedGuns[g_arg[0]].count(uint32_t(g_arg[2])) > 0;
            break;
        case id::GET_CURRENT_PED_WEAPON: *reinterpret_cast<uint64_t*>(g_arg[2]) = g_inHand; g_ret[0] = g_inHand != 0; break;
        case id::SET_CURRENT_PED_WEAPON: if (g_arg[0] == kMe) g_inHand = uint32_t(g_arg[2]); else if (g_pedGuns[g_arg[0]].count(uint32_t(g_arg[2]))) g_pedHand[g_arg[0]] = uint32_t(g_arg[2]); break;
        case id::GET_MAX_AMMO: *reinterpret_cast<int*>(g_arg[2]) = 200; g_ret[0] = 1; break;
        case 0xCD94608B80152C74ull: g_ret[0] = uint32_t(g_arg[2]); break;
        case 0xAA86B93EC62DDFCEull: g_ret[0] = uint64_t(g_ammo[uint32_t(g_arg[2])]); break;
        case 0xEE189281A02E1E0Full: g_ammo[uint32_t(g_arg[2])] = I(3); break;
        case shop::REG_INTERACTION:
            if (g_talkOnePer && !g_talkLive.empty()) g_ret[0] = uint64_t(*g_talkLive.begin());
            else g_ret[0] = uint64_t(++g_talkIds), g_talkLive.insert(g_talkIds);
            break;
        case shop::INTERACTION_DONE: g_ret[0] = g_talkDone || (g_talkPressed && int(g_arg[0]) == g_talkPressed); break;
        case shop::INTERACTION_VALID: g_ret[0] = 1; break;
        case shop::UNREG_INTERACTION: g_talkLive.erase(int(g_arg[0])); break;
        case shop::GRANT_INTERACTION: case shop::TARGET_ENTITY: case shop::LIST_HIGHLIGHT: break;
        case shop::LIST_CLEAR: g_listRows = 0; break;
        case shop::LIST_INSERT: ++g_listRows; break;
        case shop::LIST_OPEN: ++g_listOpen; break;
        case shop::LIST_CLOSE: ++g_listClosed; break;
        case shop::LOC_TEXT: g_ret[0] = g_arg[1]; break;
        case shop::CONTROL_JUST: g_ret[0] = g_ctrl && uint32_t(g_arg[1]) == g_ctrl; if (g_ret[0]) g_ctrl = 0; break;
        default: ++g_unknown[g_id];
    }
    return g_ret;
}
static BOOL spawn(Kind k, Vector3 p, float h, Entity* out) {
    if (int(R() % 100) < g_refuseModels) return FALSE;
    const uint64_t i = add(k, p, h);
    out->a = i, out->b = 7;
    return TRUE;
}
BOOL spawnObject(uint64_t, Vector3 p, Object* o) { return spawn(KObj, p, 0, o); }
BOOL spawnVehicle(uint64_t m, Vector3 p, float h, Vehicle* o) { return spawn(KCar, p, h, o) && (W[o->a].model = m, TRUE); }
static uint64_t g_lastPedModel = 0;
BOOL spawnPed(uint64_t m, Vector3 p, float h, Ped* o) { g_lastPedModel = m; return spawn(KPed, p, h, o); }
BOOL giveWeapon(Ped p, uint32_t w) {
    if (g_viseGuns) return FALSE;
    if (p.a == kMe) { if (g_refuseGuns) return FALSE; g_given = w; if (!g_noRoom) ++g_bag[w]; }
    return ent(p.a) != nullptr;
}

void* getGameBase() { return nullptr; }

static uint64_t g_draws = 0;
static FILE* g_shot = nullptr;  // one frame's drawing goes here: see tests/draw_shot.py
void drawRect(float x, float y, float w, float h, uint32_t c) { ++g_draws; if (g_shot) fprintf(g_shot, "R\t%f\t%f\t%f\t%f\t%08X\n", x, y, w, h, c); if (!std::isfinite(x + y + w + h)) printf("!! drawRect not finite\n"); }
void drawText(const char* t, float x, float y, float s, uint32_t c, int al) { ++g_draws; if (g_shot && t) fprintf(g_shot, "T\t%f\t%f\t%f\t%d\t%08X\t%s\n", x, y, s, al, c, t); if (!t || !std::isfinite(x + y)) printf("!! drawText bad: %s\n", t ? t : "null"); }
int createTexture(const char*) { return 1; }
void drawImage(int, float, float, float, float, float) {}
void showNotification(const char*) {}
void blockGameKey(int) {}
void blockGameInput(uint32_t) {}
uint32_t getHookVersion() { return 0x700; }
static std::vector<void (*)()> g_scripts;
void scriptRegister(HMODULE, void (*f)()) { g_scripts.push_back(f); }
void scriptUnregister(HMODULE) {}
void keyboardHandlerRegister(KeyboardHandler) {}
void keyboardHandlerUnregister(KeyboardHandler) {}

// ---- Fibers ---------------------------------------------------------------------------------------------------------------
static LPVOID g_sched, g_fib[2];
static uint64_t g_wake[2];
void scriptWait(DWORD ms) { g_wake[g_cur] = g_simTime + ms; SwitchToFiber(g_sched); }
static void WINAPI fib(LPVOID p) { reinterpret_cast<void (*)()>(p)(); }

static Ent& ME() { return W[kMe]; }
static const uint64_t kStep = 50;
static void worldStep() {
    const float dt = float(kStep) / 1000.f;
    for (auto& w : W) {
        Ent& e = w.second;
        e.shooting = false;
        if (e.hp <= 0) continue;
        if (e.leaveAt && g_simTime >= e.leaveAt) { if (ent(e.car)) e.pos = ent(e.car)->pos; leaveCar(e); }
        if (e.kind == KCar && e.speed > 0 && w.first != ME().car) {
            const float d = dist2d(e.pos, e.goal), s = std::min(d, e.speed * dt);
            if (d > 1.f) e.pos.x += (e.goal.x - e.pos.x) / d * s, e.pos.y += (e.goal.y - e.pos.y) / d * s;
            else e.speed = 0;
        }
        if (e.kind == KPed && w.first != kMe && e.walkTo && !e.target && !e.car) {
            if (Ent* to = ent(e.walkTo)) {
                const float d = dist2d(e.pos, to->pos);
                if (d > 1.2f) e.pos.x += (to->pos.x - e.pos.x) / d * 4.f * dt, e.pos.y += (to->pos.y - e.pos.y) / d * 4.f * dt;
            }
        }
        if (e.kind != KPed || w.first == kMe || !e.target) continue;
        Ent* t = ent(e.target);
        if (!t || t->hp <= 0) { e.target = 0; continue; }
        const Vector3 tp = t->car && ent(t->car) ? ent(t->car)->pos : t->pos;
        const Vector3 ep = e.car && ent(e.car) ? ent(e.car)->pos : e.pos;
        const float d = dist2d(ep, tp);
        if (d > 25.f && !e.car) e.pos.x += (tp.x - ep.x) / d * 5.f * dt, e.pos.y += (tp.y - ep.y) / d * 5.f * dt;
        else if (R() % 12 == 0) {
            e.shooting = true;
            e.h = std::atan2(-(tp.x - ep.x), tp.y - ep.y);
            if (R() % 3 == 0) {
                t->hitBy.insert(w.first);
                if (e.target != kMe || !g_god) t->hp -= 30;
            }
        }
    }
    if (g_playerDps > 0 && ME().hp > 0) {  // the player shoots the nearest foe
        uint64_t best = 0; float bd = 60.f;
        auto look = [&](const Ped& p) { Ent* e = ent(p.a); if (e && e->hp > 0) { const float d = dist2d(coords(p), ME().pos); if (d < bd) bd = d, best = p.a; } };
        for (auto& d : g_war.defenders) look(d.ped);
        for (auto& p : g_attack.people) look(p);
        if (best && rf(0, 1) < g_playerDps * dt / 100.f) W[best].hp -= 100, W[best].hitBy.insert(kMe);
    }
}
static uint64_t g_frames = 0;
static int g_bad = 0;
static void bad(const char* what) { if (++g_bad < 40) printf("!! t=%llu %s\n", (unsigned long long)(g_simTime / 1000), what); }
static size_t g_maxEnts = 0, g_maxBl = 0;
static void check() {
    if (g_bank.cash < -0.5) bad("cash below zero");
    if (g_bank.cred < 0) bad("cred below zero");
    if (g_bank.lifetime < g_bank.cred) { static bool once; if (!once) once = true, bad("more cred than ever earned"); }
    if (!std::isfinite(g_bank.cash)) bad("cash not finite");
    std::set<int> ids;
    for (auto& r : g_roster) {
        if (!ids.insert(r.id).second) bad("recruit twice in the roster");
        if (r.post != "follow" && r.post != "reserve" && !guardable(r.post)) bad("post that doesn't exist");
    }
    if (int(g_roster.size()) > rosterMax()) bad("roster too big");
    std::map<int, int> live;
    for (auto& c : g_crew) if (!c.deadAt) ++live[c.rid];
    for (auto& g : g_guards) if (g.rid > 0 && g.ped.valid()) ++live[g.rid];
    for (auto& b : g_backups) for (auto& a : b.people) if (a.rid > 0 && !a.down) ++live[a.rid];
    for (auto& l : live)
        if (l.second > 1) {
            bad("somebody is in two places");
            const Recruit* r = recruitById(l.first);
            printf("   %s, post %s:", r ? r->name.c_str() : "?", r ? r->post.c_str() : "?");
            for (auto& c : g_crew) if (c.rid == l.first && !c.deadAt) printf(" crew");
            for (auto& g : g_guards) if (g.rid == l.first) printf(" guard(%s)", g_turfs[g.turf].name.c_str());
            for (auto& b : g_backups) for (auto& a : b.people) if (a.rid == l.first && !a.down) printf(" backup(%d)", b.stage);
            printf("\n");
        }
    for (auto& t : g_turfs) {
        if (!std::isfinite(t.stash) || t.stash < -0.01f) bad("stash broken");
        if (t.owner != kPlayerId && !gangById(t.owner)) bad("turf without a known owner");
        if (piecesPlaced(t) > 16) bad("too many pieces");
        if (t.safe && t.owner != kPlayerId) bad("safe turf lost");
    }
    for (auto& d : g_districts) {
        if (d.heat < 0 || d.heat > 100 || !std::isfinite(d.heat)) bad("heat out of range");
        if (d.respect < 0 || d.respect > 100 || !std::isfinite(d.respect)) bad("respect out of range");
        if (d.boss != (d.need >= 3 && d.held == d.need)) bad("boss flag wrong");
    }
    g_maxEnts = std::max(g_maxEnts, W.size()), g_maxBl = std::max(g_maxBl, B.size());
}
static bool g_perf = false;
static std::vector<std::array<double, 3>> g_cost;  // of each frame: ticks, native calls, draw calls
static void frame() {
    g_simTime += kStep, ++g_frames;
    worldStep();
    LARGE_INTEGER t0, t1;
    QueryPerformanceCounter(&t0);
    const uint64_t calls = g_calls, draws = g_draws;
    for (int i = 0; i < 2; ++i)
        if (g_simTime >= g_wake[i]) g_cur = i, SwitchToFiber(g_fib[i]);
    g_cur = -1;  // what this host itself asks doesn't count
    QueryPerformanceCounter(&t1);
    if (g_perf) g_cost.push_back({double(t1.QuadPart - t0.QuadPart), double(g_calls - calls), double(g_draws - draws)});
    if (g_frames % 20 == 0) check();
}
static void run(double seconds) { for (uint64_t end = g_simTime + uint64_t(seconds * 1000); g_simTime < end;) frame(); }
static void go(const Vector3& p) { if (ME().car && ent(ME().car)) W[ME().car].pos = p; ME().pos = p; run(1.0); }
static int turfNamed(const std::string& n) { for (size_t i = 0; i < g_turfs.size(); ++i) if (g_turfs[i].name == n) return int(i); printf("!! no turf %s\n", n.c_str()); exit(2); }
static void dump(const char* tag) {
    printf("[%s] t=%.0f min  $%.0f cred %d (life %d, %s) turfs %d bosses %d nodes %d gang %zu ents %zu blips %zu of %zu turfs, backups %zu bodies %zu guards %zu speech %zu jobs %zu\n", tag, double(g_simTime) / 60000.0, g_bank.cash,
           g_bank.cred, g_bank.lifetime, rank().name.c_str(), playerTurfCount(), g_bosses, nodesOwned(), g_roster.size(), W.size(), B.size(), g_turfs.size(), g_backups.size(), g_bodies.size(), g_guards.size(), g_speech.size(), g_jobs.size());
}
static bool fight(double limit) {
    const uint64_t t0 = g_simTime;
    while ((g_war.on || g_attack.phase == Attack::Live) && g_simTime - t0 < uint64_t(limit * 1000)) frame();
    return !g_war.on && g_attack.phase != Attack::Live;
}
#define CHECK(c) do { if (!(c)) ++g_bad, printf("!! line %d: %s\n", __LINE__, #c); else printf("ok  %s\n", #c); } while (0)

#include "scenarios.h"

static void trace() {
    static bool init = SymInitialize(GetCurrentProcess(), nullptr, TRUE) != FALSE;
    void* st[40];
    const USHORT n = CaptureStackBackTrace(0, 40, st, nullptr);
    for (USHORT i = 0; init && i < n; ++i) {
        IMAGEHLP_LINE64 l{};
        l.SizeOfStruct = sizeof(l);
        DWORD off = 0;
        if (SymGetLineFromAddr64(GetCurrentProcess(), DWORD64(st[i]), &off, &l) && strstr(l.FileName, "turfwar")) printf("  %s:%lu\n", l.FileName, l.LineNumber);
    }
}
static LONG WINAPI crash(EXCEPTION_POINTERS* x) {
    printf("!! CRASH %08lX at %p (base %p), t=%llu s, page %d\n", x->ExceptionRecord->ExceptionCode, x->ExceptionRecord->ExceptionAddress, (void*)GetModuleHandleW(nullptr),
           (unsigned long long)(g_simTime / 1000), g_page);
    trace();
    ExitProcess(9);
}
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    SetUnhandledExceptionFilter(crash);
    for (int k : {_CRT_WARN, _CRT_ERROR, _CRT_ASSERT}) _CrtSetReportMode(k, _CRTDBG_MODE_FILE), _CrtSetReportFile(k, _CRTDBG_FILE_STDOUT);
    _set_abort_behavior(0, _WRITE_ABORT_MSG);
    signal(SIGABRT, [](int) { printf("!! ABORT, t=%llu s, page %d\n", (unsigned long long)(g_simTime / 1000), g_page); trace(); ExitProcess(8); });
    if (argc < 3) return printf("sim <data folder> <scenario> [seed]\n"), 1;
    const unsigned seed = argc > 3 ? unsigned(atoi(argv[3])) : 1;
    R.seed(seed), g_rng.seed(seed);
    ME().pos = vec(-2320.f, -5520.f, 10.f), ME().kind = KPed;
    g_dir = widen(argv[1]), g_dataDir = g_dir + L"\\TurfWar";
    g_log = _wfopen((g_dir + L"\\TurfWar.log").c_str(), L"w");
    takeSaveAlong();
    selfTest(), loadConfig(), loadGangs(), loadTurfs(), loadEconomy(), loadBank(), loadBuilds(), loadRoots(), updateDistricts(false);
    g_sched = ConvertThreadToFiber(nullptr);
    g_fib[0] = CreateFiberEx(1 << 20, 4 << 20, FIBER_FLAG_FLOAT_SWITCH, fib, reinterpret_cast<LPVOID>(&mainFiber));
    g_fib[1] = CreateFiberEx(1 << 20, 4 << 20, FIBER_FLAG_FLOAT_SWITCH, fib, reinterpret_cast<LPVOID>(&workerFiber));
    scenario(argv[2]);
    run(6);  // the save
    dump("end");
    printf("%s: %d problems, most entities %zu, most blips %zu, %llu frames\n", argv[2], g_bad, g_maxEnts, g_maxBl, (unsigned long long)g_frames);
    fclose(g_log);
    return g_bad ? 1 : 0;
}
