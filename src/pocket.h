// Puts an ordinary item (not a weapon) in the player's pockets, the way the game itself does when you buy or find one: through
// its own inventory transaction. giveWeapon only knows weapons (seen in test 044: "given 1, had 0, now 0").
//
// The addresses, the first bytes they are checked by and how the call is made come from Kerosene's src/wallet.cpp (MIT, ACDevkit
// and its contributors), which pays cash in with it. What keeps it from doing harm:
//  - nothing is called unless this is the game build the addresses are for and every function starts with the bytes it should;
//  - the game decides whether there is room, makes the item and files it. Nothing is written into the inventory by hand;
//  - a fault switches it off until the game is started again.
#pragma once

namespace pocket {
enum Answer { Taken, NotReady, Refused, Unsupported, Fault };
const char* const kAnswers[] = {"taken", "inventory not ready", "refused", "not for this game build", "fault"};

constexpr uint32_t kBuild = 0x6AF783D4;             // the time stamp in the game's header
constexpr uint32_t kPedEntity = 0x0526E340;         // entity* (const 16-byte ped reference*)
constexpr uint32_t kInventoryOf = 0x050AB0D0;       // inventory* (uint32 the entity's handle, at +0x9C)
constexpr uint32_t kReady = 0x00129270;             // uint32 (uint32 at inventory +0x0C, uint64 at +0x10)
constexpr uint32_t kAdd = 0x011FC930;               // void (query* at inventory +0x198, uint32* transaction, item, int64 how many, reason, const uint8* flags)
constexpr uint32_t kNoTransaction = 0x0AB3CD80;     // the number the game uses for "none"
constexpr uint32_t kReason = 0xBC9403C8;
struct Start {
    uint32_t at;
    uint8_t b[12];
};
const Start kStarts[] = {
    {kPedEntity, {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x86, 0x8F, 0x1C, 0xFB, 0x48, 0x85}},
    {kInventoryOf, {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0}},
    {kReady, {0x48, 0x89, 0xD0, 0x48, 0x85, 0xD2, 0x74, 0x0A, 0x89, 0xCA, 0x48, 0x89}},
    {kAdd, {0x4D, 0x85, 0xC9, 0x0F, 0x8F, 0xA7, 0x7E, 0xCC, 0x01, 0x8B, 0x05, 0x41}},
};
bool g_off = false;  // after a fault

// The game's image, or null when it isn't the build this is for. No C++ objects in these: they catch faults.
uint8_t* image() {
    uint8_t* base = static_cast<uint8_t*>(getGameBase());
    if (!base) return nullptr;
    __try {
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.TimeDateStamp != kBuild) return nullptr;
        for (const Start& s : kStarts)
            if (memcmp(base + s.at, s.b, sizeof(s.b)) != 0) return nullptr;
        return base;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

Answer addNow(uint8_t* base, const Ped& who, uint32_t item, int count) {
    alignas(16) const Ped ref = who;
    __try {
        const uint64_t entity = reinterpret_cast<uint64_t(__fastcall*)(const Ped*)>(base + kPedEntity)(&ref);
        if (!entity) return NotReady;
        const uint32_t handle = *reinterpret_cast<const uint32_t*>(entity + 0x9C);
        const uint64_t inv = handle ? reinterpret_cast<uint64_t(__fastcall*)(uint32_t)>(base + kInventoryOf)(handle) : 0;
        if (!inv) return NotReady;
        const uint64_t query = *reinterpret_cast<const uint64_t*>(inv + 0x198);
        if (!query || !reinterpret_cast<uint32_t(__fastcall*)(uint32_t, uint64_t)>(base + kReady)(*reinterpret_cast<const uint32_t*>(inv + 0x0C),
                                                                                                 *reinterpret_cast<const uint64_t*>(inv + 0x10)))
            return NotReady;
        const uint32_t none = *reinterpret_cast<const uint32_t*>(base + kNoTransaction);
        uint32_t transaction = none;
        const uint8_t flags = 0;
        reinterpret_cast<void(__fastcall*)(uint64_t, uint32_t*, uint32_t, int64_t, uint32_t, const uint8_t*)>(base + kAdd)(query, &transaction, item, count,
                                                                                                                        kReason, &flags);
        return transaction != none ? Taken : Refused;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Fault;
    }
}

Answer gameAdd(const Ped& who, uint32_t item, int count) {
    static uint8_t* const base = image();
    if (!base || g_off) return Unsupported;
    const Answer a = addNow(base, who, item, count);
    g_off = a == Fault;
    return a;
}
Answer (*add)(const Ped& who, uint32_t item, int count) = gameAdd;  // the simulation puts its own here
}  // namespace pocket
