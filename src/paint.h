// Painting a car in your gang's colour. GTA VI has no call for "this colour": paint is an item out of the game's own list of car
// parts (some 4,000 paints), taken off and put on as a mod shop does. Part of turfwar.cpp, after pocket.h.
//
// How it works, the natives, the layout of the list and the addresses come from Kerosene's src/vehmods.cpp and src/vehcustom.cpp
// (MIT, ACDevkit and contributors; the paint list by Marek-Codex, on research by letilav0/VISE, MIT). The same care as there:
// only on the game build the addresses are for, only reading, every read under a fault handler, and a fault switches it off.
#pragma once

namespace paint {
constexpr uint32_t kItems = 0x0AB83EC0, kCatalog = 0x0AB83EB8;  // the item database; the list of car parts in it
constexpr uint32_t kCarOf = 0x00D35050;      // car* (const 16-byte reference*)
constexpr uint32_t kPartsOf = 0x04E681D0;    // its parts* (uint32 the car's handle, at +0x9C)
constexpr uint32_t kPartIn = 0x01244DC0;     // void (uint32* item, uint32 handle, uint32 slot)
constexpr uint64_t kSlotOf = 0xAC7E989CA0303B7Aull, kColourOf = 0xCC9674C536710C5Cull;  // natives: (item) -> slot; (item, r*, g*, b*) -> is a paint
constexpr uint64_t kPutOn = 0xF8D9720AB9633C40ull, kTakeOff = 0xBAF45734DD937C4Eull;    // natives: (car, item, false); (car, item)
constexpr uint32_t kSlots[2] = {0xFDB508CB, 0x96853611};  // the body, and its second colour

struct Paint {
    uint32_t item;
    int slot, r, g, b;
};
std::vector<Paint> g_paints;
enum State { Unread, Reading, Ready, Off } g_state = Unread;

bool sane(uint64_t p) { return p >= 0x10000ull && (p >> 47) == 0; }
// The parts that say they go in one of the two slots. No C++ objects in these: they catch faults. -1: couldn't be read.
int readCatalog(const uint8_t* base, uint32_t* out, int room) {
    __try {
        const uint64_t cat = *reinterpret_cast<const uint64_t*>(base + kCatalog), items = *reinterpret_cast<const uint64_t*>(base + kItems);
        if (!sane(cat) || !sane(items)) return -1;
        const uint32_t count = *reinterpret_cast<const uint32_t*>(cat + 0x14);
        const uint64_t at = *reinterpret_cast<const uint64_t*>(cat + 0x18);
        if (!count || count > 262144 || !sane(at)) return -1;
        int n = 0;
        for (uint32_t i = 0; i < count && n < room; ++i) {
            const uint32_t off = reinterpret_cast<const uint32_t*>(at)[i];
            if (!off) continue;
            const uint8_t* e = reinterpret_cast<const uint8_t*>(items + off);
            if (e[0x19] != 1) continue;  // not a car part
            const uint64_t meta = *reinterpret_cast<const uint64_t*>(e + 0x10);
            if (!sane(meta)) continue;
            const uint32_t slot = *reinterpret_cast<const uint32_t*>(meta + 0x0C);
            if (slot == kSlots[0] || slot == kSlots[1]) out[n++] = *reinterpret_cast<const uint32_t*>(e + 0x20);
        }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
// What is in a slot of this car now: 0 nothing, -1 can't tell, -2 a fault.
int64_t partIn(const uint8_t* base, const Vehicle& car, uint32_t slot) {
    alignas(16) const Vehicle ref = car;
    __try {
        const uint64_t c = reinterpret_cast<uint64_t(__fastcall*)(const Vehicle*)>(base + kCarOf)(&ref);
        if (!sane(c)) return -1;
        const uint32_t handle = *reinterpret_cast<const uint32_t*>(c + 0x9C);
        if (!handle || !reinterpret_cast<uint64_t(__fastcall*)(uint32_t)>(base + kPartsOf)(handle)) return -1;
        uint32_t item = 0;
        reinterpret_cast<void(__fastcall*)(uint32_t*, uint32_t, uint32_t)>(base + kPartIn)(&item, handle, slot);
        return item;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -2;
    }
}

void readPaints() {  // worker fiber: a bit at a time
    const uint8_t* base = pocket::image();
    if (!base || !nativeExists(kSlotOf) || !nativeExists(kColourOf) || !nativeExists(kPutOn) || !nativeExists(kTakeOff)) {
        g_state = Off;
        return logf("paint: not for this game build, cars keep their own");
    }
    std::vector<uint32_t> items(32768);
    const int n = readCatalog(base, items.data(), int(items.size()));
    for (int i = 0; i < n; ++i) {
        alignas(16) int r = 0, g = 0, b = 0;
        if (i % 150 == 149) WAIT(0);
        if (!vh::invoke<bool>(kColourOf, items[size_t(i)], &r, &g, &b)) continue;
        const uint32_t slot = vh::invoke<uint32_t>(kSlotOf, items[size_t(i)]);
        for (int s = 0; s < 2; ++s)
            if (slot == kSlots[s]) g_paints.push_back({items[size_t(i)], s, r & 255, g & 255, b & 255});
    }
    g_state = g_paints.empty() ? Off : Ready;
    logf("paint: %d in the game's list, %zu usable%s", n, g_paints.size(), g_state == Off ? ": cars keep their own" : "");
}
const Paint* nearest(int slot, const PaintColour& c) {
    const Paint* best = nullptr;
    int bd = 1 << 30;
    for (const Paint& p : g_paints) {
        const int d = (p.r - c.r) * (p.r - c.r) + (p.g - c.g) * (p.g - c.g) + (p.b - c.b) * (p.b - c.b);
        if (p.slot == slot && d < bd) bd = d, best = &p;
    }
    return best;
}

// Cars waiting for their paint. A new one has to be in the world for a moment first, and it is looked at afterwards.
struct Wait {
    Vehicle car;
    int colour, tries;
    uint64_t at;
    bool put;
    std::function<void(bool)> then;
};
std::vector<Wait> g_queue;
std::vector<Vehicle> g_done;  // cars that wear your colour

bool gamePut(const Vehicle& car, const PaintColour& c) {  // false: can't be done at all
    const uint8_t* base = pocket::image();
    if (!base) return false;
    for (int s = 0; s < 2; ++s) {
        const Paint* p = nearest(s, c);
        if (!p) continue;
        const int64_t now_ = partIn(base, car, kSlots[s]);
        if (now_ == -2) return g_state = Off, logf("paint: a fault, switched off"), false;
        if (now_ == int64_t(p->item)) continue;
        if (now_ > 0) vh::invoke<void>(kTakeOff, car, uint32_t(now_));
        vh::invoke<void>(kPutOn, car, p->item, FALSE);
    }
    return true;
}
bool gameHas(const Vehicle& car, const PaintColour& c) {
    const uint8_t* base = pocket::image();
    const Paint* p = nearest(0, c);
    return base && p && partIn(base, car, kSlots[0]) == int64_t(p->item);
}
bool (*put)(const Vehicle& car, const PaintColour& c) = gamePut;  // the simulation puts its own here
bool (*hasIt)(const Vehicle& car, const PaintColour& c) = gameHas;

void order(const Vehicle& car, int colour, std::function<void(bool)> then = nullptr) {
    if (colour <= 0 || colour >= kPaintCount || !car.valid()) return;
    g_queue.push_back({car, colour, 0, now() + 250, false, std::move(then)});
}
void tick() {  // four times a second
    g_done.erase(std::remove_if(g_done.begin(), g_done.end(), [](const Vehicle& v) { return !exists(v); }), g_done.end());
    if (g_queue.empty() || g_state == Reading) return;
    if (g_state == Unread) {
        g_state = Reading;
        return post([] { readPaints(); });
    }
    for (size_t i = g_queue.size(); i-- > 0;) {
        if (now() < g_queue[i].at) continue;
        Wait w = g_queue[i];
        const PaintColour& c = kPaints[w.colour];
        bool over = !exists(w.car) || g_state == Off, good = false;
        if (!over && w.put) good = over = hasIt(w.car, c);
        if (!over && ++w.tries > 3) over = true;
        if (!over) over = !put(w.car, c);
        if (!over) {
            w.put = true, w.at = now() + 600;
            g_queue[i] = w;
            continue;
        }
        g_queue.erase(g_queue.begin() + long(i));
        logf("paint: %s %s", c.name, good ? "is on" : "didn't take");
        if (good && std::find(g_done.begin(), g_done.end(), w.car) == g_done.end()) g_done.push_back(w.car);
        if (w.then) w.then(good);
    }
}
bool inColours() {  // you, or a painted car close by
    const Vector3 at = coords(me());
    return std::any_of(g_done.begin(), g_done.end(), [&](const Vehicle& v) { return exists(v) && dist2d(coords(v), at) < 60.f; });
}
}  // namespace paint
