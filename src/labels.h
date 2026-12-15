// Your own words on a map icon. The game names an icon with a text label of its own (_BLIP_SET_TEXT_BY_HASH), so a label
// it hardly ever shows is lent: its entry in the loaded text table points at our words for as long as the icon is there,
// and at the game's again after that. How the table is found and changed (the byte patterns, the lock, the entry's layout)
// follows VISE's text labels (MIT, letilav0). No code of the game is changed. Anything that doesn't look as expected turns
// this off until the game restarts: icons then keep the game's own name.
namespace labels {

struct Entry {
    void* const* vtable;
    const char* volatile words;
};
struct Game {
    void* textLock = nullptr;
    void (*lock)(void*) = nullptr;
    void (*unlock)(void*) = nullptr;
    Entry* (*find)(uint64_t* table, uint32_t label, bool, void*) = nullptr;
    const void* getWords = nullptr;  // the second method of a plain text entry
} g_game;
enum class State { Searching, Ready, Off } g_state = State::Searching;

// ---- Finding it, a bit each frame -----------------------------------------------------------------------------------------
struct Pattern {
    std::vector<int> bytes;  // -1: anything
    explicit Pattern(const char* s) {
        while (*s) {
            if (*s == ' ') { ++s; continue; }
            if (*s == '?') { bytes.push_back(-1), s += 2; continue; }
            bytes.push_back(int(strtoul(std::string(s, 2).c_str(), nullptr, 16))), s += 2;
        }
    }
};
bool matches(const uint8_t* at, const int* p, size_t n) {
    for (size_t i = 0; i < n; ++i)
        if (p[i] >= 0 && at[i] != uint8_t(p[i])) return false;
    return true;
}
struct Hit {
    const uint8_t* at = nullptr;
    int count = 0;
};
// Every place in [from, from + n) where the pattern starts; it may read on past the end, so the caller keeps the room for that.
bool search(const uint8_t* from, size_t n, const int* p, size_t len, Hit* hit) {
    __try {
        const uint8_t *q = from, *end = from + n;
        while (q < end && (q = static_cast<const uint8_t*>(memchr(q, p[0], size_t(end - q)))) != nullptr) {
            if (matches(q, p, len)) hit->at = q, ++hit->count;
            ++q;
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool looksLike(const uint8_t* at, const int* p, size_t n) {
    __try {
        return matches(at, p, n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

const uint8_t *g_image = nullptr, *g_imageEnd = nullptr;
// What the four bytes at `from + offset` point to, when it is in the game and (if given) starts as expected.
const uint8_t* follow(const uint8_t* from, int offset, const char* expect) {
    int32_t rel;
    memcpy(&rel, from + offset, 4);
    const uint8_t* to = from + offset + 4 + rel;
    if (to < g_image || to + 64 > g_imageEnd) return nullptr;
    if (expect) {
        const Pattern p(expect);
        if (!looksLike(to, p.bytes.data(), p.bytes.size())) return nullptr;
    }
    return to;
}
void off(const char* why) {
    g_state = State::Off;
    logf("own names on the map: off (%s)", why);
}
void searchTick() {
    static const Pattern exists("56 57 53 48 83 EC 30 48 8D 3D ?? ?? ?? ?? 89 CE 48 89 F9 E8 ?? ?? ?? ?? 48 B8 00 00 00 00 FF FF FF FF");
    static const Pattern words("48 8B 41 08 C5 F8 57 C0 49 89 40 18 C4 C1 78 11 00 66 41 C7 40 10 00 00 48 83 79 08 00 0F 95 C0 C3");
    struct Part { const uint8_t* at; size_t size; };
    static std::vector<Part> parts;
    static size_t part = 0, done = 0;
    static Hit a, b;
    if (!g_image) {
        g_image = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_image);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(g_image + dos->e_lfanew);
        g_imageEnd = g_image + nt->OptionalHeader.SizeOfImage;
        const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
        for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i)
            if (s[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) parts.push_back({g_image + s[i].VirtualAddress, s[i].Misc.VirtualSize});
    }
    const size_t longest = std::max(exists.bytes.size(), words.bytes.size());
    if (part < parts.size()) {
        const Part& p = parts[part];
        if (p.size <= longest || done >= p.size - longest) { ++part, done = 0; return; }
        const size_t n = std::min<size_t>(1u << 20, p.size - longest - done);
        if (!search(p.at + done, n, exists.bytes.data(), exists.bytes.size(), &a) ||
            !search(p.at + done, n, words.bytes.data(), words.bytes.size(), &b))
            return off("the game's code can't be read");
        done += n;
        return;
    }
    if (a.count != 1 || b.count != 1) return off("not found in this version of the game");
    Game g;
    g.textLock = const_cast<uint8_t*>(follow(a.at, 0x0A, nullptr));
    const uint8_t* lock = follow(a.at, 0x14, "41 57 41 56 56 57 55 53 48 83 EC 28 8B 69 1C 48");
    const uint8_t* wordsOf = follow(a.at, 0x30, "56 57 53 48 83 EC 40 45 31 C9 31 F6 E8 ?? ?? ?? ??");
    const uint8_t* unlock = follow(a.at, 0x3E, "48 8B 01 FF 49 10 75 ?? 49 B8 00 00 00 00 FF FF");
    const uint8_t* find = wordsOf ? follow(wordsOf, 0x0D, "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 78 C5 F9 7F 74 24 60") : nullptr;
    if (!g.textLock || !lock || !unlock || !find) return off("this version of the game does it another way");
    g.lock = reinterpret_cast<void (*)(void*)>(reinterpret_cast<uintptr_t>(lock));
    g.unlock = reinterpret_cast<void (*)(void*)>(reinterpret_cast<uintptr_t>(unlock));
    g.find = reinterpret_cast<Entry* (*)(uint64_t*, uint32_t, bool, void*)>(reinterpret_cast<uintptr_t>(find));
    g.getWords = b.at;
    g_game = g;
    g_state = State::Ready;
    logf("own names on the map: ready");
}

// ---- The words ------------------------------------------------------------------------------------------------------------
// Never freed, not even when the mod is unloaded: the game may still be reading them.
constexpr size_t kStore = 64 * 1024;
char* g_store = nullptr;
size_t g_used = 0;
const char* keep(const std::string& words) {
    for (size_t at = 0; at < g_used; at += strlen(g_store + at) + 1)
        if (words == g_store + at) return g_store + at;
    if (words.empty() || words.size() > 120 || g_used + words.size() + 1 > kStore) return nullptr;
    if (!g_store) g_store = static_cast<char*>(VirtualAlloc(nullptr, kStore, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    if (!g_store) return nullptr;
    char* to = g_store + g_used;
    memcpy(to, words.c_str(), words.size() + 1);
    g_used += words.size() + 1;
    return to;
}

enum Which { FavourIcon, AttackIcon, Count };
struct Lent {
    const char* label;
    int blip;
    const char *ours, *original;  // ours: null when the label is the game's
    std::string text;
} g_lent[Count] = {{"INTERACT_DEFUSE", 0, nullptr, nullptr, ""}, {"INTERACT_INTIMIDATE", 0, nullptr, nullptr, ""}};

// With the game's lock held. 1: changed, 0: no such label now, -1: it went wrong. `ours` null: give it back.
int swapWords(uint32_t label, const char* ours, const char* was, const char** original) {
    int result = 0;
    bool locked = false;
    __try {
        g_game.lock(g_game.textLock);
        locked = true;
        uint64_t anyTable = 0xFFFFFFFF00000000ull;
        Entry* e = g_game.find(&anyTable, label, true, nullptr);
        if (e && e->vtable && e->vtable[1] == g_game.getWords) {
            const char* now = e->words;
            if (ours) {
                if (now != ours) {
                    if (!was || now != was) *original = now;  // the game loaded its texts again
                    e->words = ours;
                }
            } else if (was && now == was && *original) {
                e->words = *original;
            }
            result = 1;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        result = -1;
    }
    if (locked) {
        __try {
            g_game.unlock(g_game.textLock);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            result = -1;
        }
    }
    return result;
}

// What this icon should be called now; call it every tick. No icon: the game has its label back.
void name(Which which, int blip, const std::string& text) {
    if (g_state != State::Ready) return;
    Lent& l = g_lent[which];
    const bool want = blip != 0 && !text.empty();
    if (!want && !l.ours) return;
    static uint64_t again[Count] = {};
    const bool same = want && l.ours && l.blip == blip && l.text == text;
    if (same && now() < again[which]) return;
    again[which] = now() + 1000;  // loading a save brings the game's own texts back
    const char* ours = want ? keep(text) : nullptr;
    if (want && !ours) return;
    const uint32_t label = joaat(l.label);
    const int got = swapWords(label, ours, l.ours, &l.original);
    if (got < 0) return off("changing a text failed");
    if (!want) {
        l.blip = 0, l.ours = nullptr, l.original = nullptr, l.text.clear();
        return;
    }
    if (got == 0) {
        static bool told[Count] = {};
        if (!told[which]) told[which] = true, logf("own names on the map: the game has no text %s", l.label);
        return;
    }
    if (l.blip != blip || !l.ours) {
        vh::invoke<void>(id::BLIP_SET_TEXT, blip, label);
        logf("map icon %d is called \"%s\"", blip, text.c_str());
    }
    l.blip = blip, l.ours = ours, l.text = text;
}

}  // namespace labels
