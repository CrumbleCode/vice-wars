// Your own words on a map icon. The game names an icon with a text label of its own (_BLIP_SET_TEXT_BY_HASH), so a label
// it hardly ever shows is lent: its entry in the loaded text table points at our words for as long as the icon is there,
// and at the game's again after that. How the table is found and changed (the byte patterns, the lock, the entry's layout)
// follows VISE's text labels (MIT, letilav0). No code of the game is changed. Anything that doesn't look as expected turns
// this off until the game restarts: icons then keep the game's own name.
// Words of our own on the game's interaction prompts (the choices on a person) are found the same way: the code patterns,
// the lock and the setter follow VISE's _SET_INTERACTION_PROMPT_TEXT (MIT, letilav0; PR #19 by keiranross).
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
    const uint8_t* at[16] = {};  // the first sixteen
    int count = 0;
};
// Every place in [from, from + n) where the pattern starts; it may read on past the end, so the caller keeps the room for that.
bool search(const uint8_t* from, size_t n, const int* p, size_t len, Hit* hit) {
    __try {
        const uint8_t *q = from, *end = from + n;
        while (q < end && (q = static_cast<const uint8_t*>(memchr(q, p[0], size_t(end - q)))) != nullptr) {
            if (matches(q, p, len)) {
                if (hit->count < 16) hit->at[hit->count] = q;
                ++hit->count;
            }
            ++q;
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool looksLike(const uint8_t* at, const int* p, size_t n) {
    __try {
        if (matches(at, p, n)) return true;
        // Another mod's hook on it (seen in larp 0.7.0-hotfix1: a jump, int3 filler, then the function's own bytes): the
        // rest must still be as expected. Calling it goes through the hook, as the game's own calls do.
        if (at[0] != 0xE9) return false;
        size_t i = 5;
        while (i < n && at[i] == 0xCC) ++i;
        if (n < i + 4) return false;
        return matches(at + i, p + i, n - i);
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
    if (to < g_image || to + 64 > g_imageEnd) {  // a runner may keep some of the game's code (or its data) apart: readable?
        MEMORY_BASIC_INFORMATION mi{};
        if (!VirtualQuery(to, &mi, sizeof(mi)) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) ||
            to + 64 > static_cast<const uint8_t*>(mi.BaseAddress) + mi.RegionSize)
            return nullptr;
    }
    if (expect) {
        const Pattern p(expect);
        if (!looksLike(to, p.bytes.data(), p.bytes.size())) return nullptr;
    }
    return to;
}
bool copyOut(uint8_t* to, const uint8_t* from, size_t n) {
    __try {
        memcpy(to, from, n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
std::string bytesAt(const uint8_t* at, int n) {  // for the log
    if (!at) return "-";
    uint8_t b[64] = {};
    n = std::min(n, 64);
    if (!copyOut(b, at, size_t(n))) return "unreadable";
    std::string s;
    char t[4];
    for (int i = 0; i < n; ++i) snprintf(t, sizeof(t), "%02X ", b[i]), s += t;
    return s;
}
void off(const char* why) {
    g_state = State::Off;
    logf("own names on the map: off (%s)", why);
}

// ---- Words on the game's interaction prompts -----------------------------------------------------------------------------
struct Talk {
    void* nativeLock = nullptr;
    void (*lock)(void*) = nullptr;
    void (*unlock)(void*) = nullptr;
    void (*setText)(int32_t, const char*) = nullptr;
} g_talk;
State g_talkState = State::Searching;
const char* const kLockStart = "41 57 41 56 56 57 55 53 48 83 EC 28 8B 69 1C 48";
const char* const kUnlockStart = "48 8B 01 FF 49 10 75 ?? 49 B8 00 00 00 00 FF FF";
void talkOff(const char* why) {
    g_talkState = State::Off;
    logf("own words on the game's prompts: off (%s)", why);
}
// The native's handler, found by its code; from it the setter (two calls on), the native lock, the lock and the unlock.
void findTalk(const Hit& handler) {
    int found = 0;
    for (int i = 0; i < std::min(handler.count, 16); ++i) {
        const uint8_t* h = handler.at[i];
        const uint8_t* impl = follow(h, 0x88, "56 48 83 EC 20 89 CE 48 89 D1 E8 ?? ?? ?? ?? 89 F1 48 89 C2 48 83 C4 20 5E E9");
        const uint8_t* set = impl ? follow(impl, 0x1A, "41 56 56 57 53 48 83 EC 38 48 89 D3 E8 ?? ?? ?? ?? 48 85 DB 0F 84") : nullptr;
        const uint8_t* lockAt = follow(h, 0x15, nullptr);
        const uint8_t* lock = follow(h, 0x1A, kLockStart);
        const uint8_t* unlock = follow(h, 0x94, kUnlockStart);
        if (!set || !lockAt || !lock || !unlock) continue;
        if (++found > 1) break;
        g_talk.nativeLock = const_cast<uint8_t*>(lockAt);
        g_talk.lock = reinterpret_cast<void (*)(void*)>(reinterpret_cast<uintptr_t>(lock));
        g_talk.unlock = reinterpret_cast<void (*)(void*)>(reinterpret_cast<uintptr_t>(unlock));
        g_talk.setText = reinterpret_cast<void (*)(int32_t, const char*)>(reinterpret_cast<uintptr_t>(set));
    }
    if (found != 1) {
        logf("own words on the game's prompts: %d handler(s) by the pattern, %d of them all there", handler.count, found);
        for (int i = 0; i < std::min(handler.count, 16); ++i) {  // what is there instead, for the next version
            const uint8_t* h = handler.at[i];
            const uint8_t* impl = follow(h, 0x88, nullptr);
            const uint8_t* lock = follow(h, 0x1A, nullptr);
            const uint8_t* unlock = follow(h, 0x94, nullptr);
            logf("  +%llX: at +0x88 %s; impl %s; lock %s; unlock %s", static_cast<unsigned long long>(h - g_image), bytesAt(h + 0x84, 12).c_str(),
                 bytesAt(impl, 28).c_str(), bytesAt(lock, 16).c_str(), bytesAt(unlock, 16).c_str());
            if (const uint8_t* set = impl ? follow(impl, 0x1A, nullptr) : nullptr) logf("    set %s", bytesAt(set, 24).c_str());
        }
        return g_talk = Talk{}, talkOff(found ? "found twice" : "not found in this version of the game");
    }
    g_talkState = State::Ready;
    logf("own words on the game's prompts: ready");
}
int callTalk(int32_t id, const char* text) {  // 1: done, -1: the game's code faulted
    bool locked = false, fault = false;
    __try {
        g_talk.lock(g_talk.nativeLock);
        locked = true;
        g_talk.setText(id, text);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        fault = true;
    }
    if (locked) {
        __try {
            g_talk.unlock(g_talk.nativeLock);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            fault = true;
        }
    }
    return fault ? -1 : 1;
}
bool (*g_promptWords)(int, const std::string&) = nullptr;  // the tests have their own
// Our words on interaction prompt `id` (from _REGISTER_STANDALONE_INTERACTION). False: not here, or it went wrong.
bool promptWords(int id, const std::string& words) {
    if (g_promptWords) return g_promptWords(id, words);
    if (g_talkState != State::Ready || words.empty() || words.size() > 255) return false;
    for (char c : words)
        if (static_cast<unsigned char>(c) < 0x20 || c == 0x7F) return false;
    if (callTalk(id, words.c_str()) < 0) return talkOff("the game's code faulted"), false;
    return true;
}
bool hasPromptWords() { return g_promptWords || g_talkState == State::Ready; }

void searchTick() {
    static const Pattern exists("56 57 53 48 83 EC 30 48 8D 3D ?? ?? ?? ?? 89 CE 48 89 F9 E8 ?? ?? ?? ?? 48 B8 00 00 00 00 FF FF FF FF");
    static const Pattern words("48 8B 41 08 C5 F8 57 C0 49 89 40 18 C4 C1 78 11 00 66 41 C7 40 10 00 00 48 83 79 08 00 0F 95 C0 C3");
    static const Pattern talk("56 48 83 EC 30 83 79 10 00 48 89 CE 0F 88 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 06 48 8B 0D ?? ?? ?? ?? 48 8B 50 08");
    struct Part { const uint8_t* at; size_t size; };
    static std::vector<Part> parts;
    static size_t part = 0, done = 0;
    static Hit a, b, c;
    if (!g_image) {
        // The game's code: in a runner such as larp it is an image mapped by the runner (ViceHook's getGameImage, 0.12),
        // not the process's own module, which is only the runner. Its executable pages, as Windows says they are.
        size_t size = 0;
        using Image = void* (*)(size_t*);
        const HMODULE vh = GetModuleHandleW(L"ViceHook.dll");
        const Image image = vh ? reinterpret_cast<Image>(reinterpret_cast<void*>(GetProcAddress(vh, "getGameImage"))) : nullptr;
        if (image) g_image = static_cast<const uint8_t*>(image(&size));
        if (g_image && size) {
            g_imageEnd = g_image + size;
            for (const uint8_t* q = g_image; q < g_imageEnd;) {
                MEMORY_BASIC_INFORMATION mi{};
                if (!VirtualQuery(q, &mi, sizeof(mi))) break;
                const uint8_t* end = std::min(static_cast<const uint8_t*>(mi.BaseAddress) + mi.RegionSize, g_imageEnd);
                const DWORD x = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
                if (mi.State == MEM_COMMIT && (mi.Protect & x) && !(mi.Protect & PAGE_GUARD)) {
                    if (!parts.empty() && parts.back().at + parts.back().size == q) parts.back().size += size_t(end - q);
                    else parts.push_back({q, size_t(end - q)});
                }
                q = end;
            }
            logf("the game's code: %zu MB in %zu parts", size >> 20, parts.size());
        } else {
            g_image = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
            const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_image);
            const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(g_image + dos->e_lfanew);
            g_imageEnd = g_image + nt->OptionalHeader.SizeOfImage;
            const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
            for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i)
                if (s[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) parts.push_back({g_image + s[i].VirtualAddress, s[i].Misc.VirtualSize});
        }
    }
    const size_t longest = std::max({exists.bytes.size(), words.bytes.size(), talk.bytes.size()});
    if (part < parts.size()) {
        const Part& p = parts[part];
        if (p.size <= longest || done >= p.size - longest) { ++part, done = 0; return; }
        const size_t n = std::min<size_t>(1u << 20, p.size - longest - done);
        if (!search(p.at + done, n, exists.bytes.data(), exists.bytes.size(), &a) ||
            !search(p.at + done, n, words.bytes.data(), words.bytes.size(), &b) ||
            !search(p.at + done, n, talk.bytes.data(), talk.bytes.size(), &c))
            return talkOff("the game's code can't be read"), off("the game's code can't be read");
        done += n;
        return;
    }
    findTalk(c);
    if (a.count != 1 || b.count != 1) return off("not found in this version of the game");
    Game g;
    g.textLock = const_cast<uint8_t*>(follow(a.at[0], 0x0A, nullptr));
    const uint8_t* lock = follow(a.at[0], 0x14, kLockStart);
    const uint8_t* wordsOf = follow(a.at[0], 0x30, "56 57 53 48 83 EC 40 45 31 C9 31 F6 E8 ?? ?? ?? ??");
    const uint8_t* unlock = follow(a.at[0], 0x3E, kUnlockStart);
    const uint8_t* find = wordsOf ? follow(wordsOf, 0x0D, "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 78 C5 F9 7F 74 24 60") : nullptr;
    if (!g.textLock || !lock || !unlock || !find) {
        logf("own names on the map: lock %d, unlock %d, words %d, find %d", lock != nullptr, unlock != nullptr, wordsOf != nullptr, find != nullptr);
        logf("  at +%llX: %s; lock %s; words %s", static_cast<unsigned long long>(a.at[0] - g_image), bytesAt(a.at[0], 64).c_str(),
             bytesAt(follow(a.at[0], 0x14, nullptr), 16).c_str(), bytesAt(follow(a.at[0], 0x30, nullptr), 20).c_str());
        return off("this version of the game does it another way");
    }
    g.lock = reinterpret_cast<void (*)(void*)>(reinterpret_cast<uintptr_t>(lock));
    g.unlock = reinterpret_cast<void (*)(void*)>(reinterpret_cast<uintptr_t>(unlock));
    g.find = reinterpret_cast<Entry* (*)(uint64_t*, uint32_t, bool, void*)>(reinterpret_cast<uintptr_t>(find));
    g.getWords = b.at[0];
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

// ---- Words for the game's own list (shopkeep.h) ------------------------------------------------------------------------
// Lent the same way, labels the game shows on a prompt now and then, for as long as its list is open.
const char* const kWordLabels[] = {"INTERACT_THREATEN", "INTERACT_LOOT", "INTERACT_ROB", "INTERACT_INSPECT",
                                   "INTERACT_SEARCH",   "INTERACT_SELL", "INTERACT_GIVE", "INTERACT_HELP"};
constexpr int kWords = int(sizeof(kWordLabels) / sizeof(kWordLabels[0]));
struct Word {
    const char *ours = nullptr, *original = nullptr;
    std::string text;
    uint64_t again = 0;
} g_words[kWords];
// Word `i` says `text` from now on (call it again every so often: loading brings the game's texts back). Its label, 0: can't.
uint32_t word(int i, const std::string& text) {
    if (g_state != State::Ready || i < 0 || i >= kWords) return 0;
    Word& w = g_words[i];
    const uint32_t label = joaat(kWordLabels[i]);
    if (w.ours && w.text == text && now() < w.again) return label;
    const char* ours = keep(text);
    if (!ours) return 0;
    const int got = swapWords(label, ours, w.ours, &w.original);
    if (got < 0) return off("changing a text failed"), 0u;
    if (got == 0) return 0;
    w.ours = ours, w.text = text, w.again = now() + 1000;
    return label;
}
void wordsBack() {  // the game has all its words back
    if (g_state != State::Ready) return;
    for (int i = 0; i < kWords; ++i) {
        Word& w = g_words[i];
        if (!w.ours) continue;
        if (swapWords(joaat(kWordLabels[i]), nullptr, w.ours, &w.original) < 0) return off("changing a text failed");
        w = Word{};
    }
}

}  // namespace labels
