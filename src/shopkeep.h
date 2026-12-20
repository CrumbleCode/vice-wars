// Talking to the people at the real businesses of a turf, through the game's own interaction prompts: face somebody who
// works at a shop (or stands by one) and the choices come up beside the game's own, as "HAIR" does at a barber, in our
// words (labels.h, after VISE's _SET_INTERACTION_PROMPT_TEXT). Where the game's prompts can't take our words, one prompt
// of the game's opens the choices: in the game's own list when its text labels can be lent (labels.h), else in a list
// drawn like it. How a prompt is put on a person, and the list filled and read, follows ViceNET (trevaun23, MIT). On your turf they tell you how business is and what they have seen; on a rival's, who protects
// them, and they may take your protection instead: each business that does means one defender fewer when you come for
// the turf. Kept in TurfWar\shops.txt, until the turf changes hands.
namespace shop {

constexpr uint64_t REG_INTERACTION = 0x80354D9FD1E3C19Full, GRANT_INTERACTION = 0x1E2183CFA8476A5Bull,
                   INTERACTION_DONE = 0xBBCAC00C33D6CC3Cull, UNREG_INTERACTION = 0x00F6E2618E1D85F7ull,
                   INTERACTION_VALID = 0xBF3072E0CFFAE89Eull, LIST_CLEAR = 0x868B9264EC2C9BAAull,
                   LOC_TEXT = 0x2383CE86E9D52467ull, LIST_INSERT = 0x3D12B03B73A11760ull, LIST_OPEN = 0x99E3B31A96BBCDB7ull,
                   LIST_HIGHLIGHT = 0x2C6E0E183E98C78Full, LIST_CLOSE = 0x147BAA06E0592E15ull,
                   CONTROL_JUST = 0xE224B6D0A7FBE8EFull,
                   TARGET_ENTITY = 0x3CD0DB1EC11E0857ull;  // GET_PLAYER_INTERACTION_TARGET_ENTITY: who you face or focus on
constexpr uint32_t kTalk = 0x86466347u;                    // the game's own interaction for talking to somebody
constexpr float kAtShop = 25.f, kReach = 3.5f, kLeave = 5.f;
constexpr uint64_t kRefusedFor = 10 * 60000;

std::vector<Ped> (*g_people)(float) = passersBy;  // who is near you; the tests have their own
Ped (*g_facing)() = nullptr;                       // who you face; the tests have their own

bool can(uint64_t n) { return nativeExists(n) != FALSE; }

// ---- Kept ------------------------------------------------------------------------------------------------------------
void saveShops() {
    const std::wstring path = g_dataDir + L"\\shops.txt", tmp = path + L".tmp";
    FILE* f = _wfopen(tmp.c_str(), L"w");
    if (!f) return logf("shops.txt not saved");
    fputs("# Businesses that are with you: turf | x | y, on a rival's turf (took your protection); turf | x | y | hired, on\n"
          "# yours (works for a racket of yours there)\n", f);
    for (const Turf& t : g_turfs)
        for (const Spot& s : t.spots) {
            if (s.won) fprintf(f, "%s|%.1f|%.1f\n", t.name.c_str(), s.pos.x, s.pos.y);
            if (s.hired) fprintf(f, "%s|%.1f|%.1f|hired\n", t.name.c_str(), s.pos.x, s.pos.y);
        }
    const bool ok = !ferror(f);
    if (fclose(f) != 0 || !ok || !MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) logf("shops.txt not saved");
}
int wonAt(const Turf& t) {
    int n = 0;
    for (const Spot& s : t.spots) n += s.won;
    return n;
}

}  // namespace shop

void loadShops() {
    int n = 0;
    for (const std::string& l : readLines(g_dataDir + L"\\shops.txt")) {
        if (l.empty() || l[0] == '#') continue;
        const auto f = split(l, '|');
        if (f.size() < 3) continue;
        const float x = float(atof(f[1].c_str())), y = float(atof(f[2].c_str()));
        for (Turf& t : g_turfs) {
            if (t.name != f[0] && t.name != newName(f[0])) continue;
            const bool hired = f.size() > 3 && f[3] == "hired";
            for (Spot& s : t.spots)
                if (dist2d(s.pos, vec(x, y, 0.f)) < 1.f && !(hired ? s.hired : s.won)) (hired ? s.hired : s.won) = true, ++n;
        }
    }
    if (n) logf("%d businesses are with you", n);
}
void shopsChangedHands(Turf& t) {  // whoever has the turf now, what was agreed with them before is over
    bool any = false;
    for (Spot& s : t.spots) any |= s.won || s.hired, s.won = s.hired = false, s.refusedUntil = 0, s.askFor = 0;
    if (any) shop::saveShops();
}
int withShops(const Turf& t, int force) {  // one defender fewer for each business that is with you, at most half of them
    return std::max((force + 1) / 2, force - shop::wonAt(t));
}

namespace shop {

// Who you talk to. The prompt and the list are the same for all of them; what you can say depends on who it is.
enum Kind { KShop, KFence, KCrew, KGuard, KSentry, KCop, KFavour };
enum Choice {
    Business, Seen, Who, Protect, Need, Pay, Hire,  // at a business
    Shake,                                          // a business on a rival's street: the till, or else
    Moving, Quiet,                                  // a fence
    Stock, Status, GuardHere, Follow, GoHome, Promote,  // your crew (Stock: one who sells weapons)
    Boss, Scram, Take,                              // a rival's people on their street
    Palm, Word,                                     // a cop
    Fav0, Fav1, Refuse,                             // somebody from the neighbourhood with a favour to ask
    Open,                                           // a prompt of ours that opens the list
    Bye                                             // the game's own prompt that opens the list; in the list: never mind
};
Kind g_kind = KShop;
int g_onTurf = -1, g_onSpot = -1, g_onRid = -1, g_onDistrict = -1;
int g_hireKind = -1;      // the racket a worker here could work for (Hire)
uint64_t g_quietAt = 0;   // a fence keeps things quiet once in a while

const Turf* onTurf() { return g_onTurf >= 0 && size_t(g_onTurf) < g_turfs.size() ? &g_turfs[size_t(g_onTurf)] : nullptr; }
Spot* onSpot() {
    if (g_onTurf < 0 || size_t(g_onTurf) >= g_turfs.size()) return nullptr;
    Turf& t = g_turfs[size_t(g_onTurf)];
    return g_onSpot >= 0 && size_t(g_onSpot) < t.spots.size() ? &t.spots[size_t(g_onSpot)] : nullptr;
}
std::string lowerAll(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
int favourCost(int which) {
    if (!g_favour.on || which >= int(kFavours[g_favour.kind].answers.size())) return 0;
    return favourPrice(kFavours[g_favour.kind].answers[size_t(which)].cash);
}
std::string wordsFor(Choice c) {
    switch (c) {
        case Business: return "How's business?";
        case Seen: return "Seen anything?";
        case Who: return "Who runs this street?";
        case Protect: return "We'll protect you now";
        case Shake: return "Empty the till";
        case Need: return "Anything you need?";
        case Pay: {
            const Spot* s = onSpot();
            return "Here, take care of it (" + money(s ? s->askFor : 0) + ")";
        }
        case Hire: return g_hireKind >= 0 ? "Work for our " + lowerAll(kRackets[g_hireKind].name) : "Work for us";
        case Moving: return "What's moving?";
        case Quiet: return "Keep it between us";
        case Stock: return "What are you selling?";
        case Status: return "How are you holding up?";
        case GuardHere: return "Guard this turf";
        case Follow: return "Come with me";
        case GoHome: return "Go home for now";
        case Promote: {
            const Recruit* r = recruitById(g_onRid);
            return r && r->rank + 1 < kCrewRankCount ? std::string("You've earned it: ") + kCrewRanks[r->rank + 1].name : "You've earned it";
        }
        case Boss: return "Who's your boss?";
        case Scram: return "Get off this street";
        case Take: return "We're taking this street";
        case Palm: return "Make this go away";
        case Word: return "Anything I should know?";
        case Fav0: case Fav1: {
            const int i = c == Fav0 ? 0 : 1;
            if (!g_favour.on || i >= int(kFavours[g_favour.kind].answers.size())) return "Sure";
            const int cost = favourCost(i);
            return std::string(kFavours[g_favour.kind].answers[size_t(i)].label) + (cost > 0 ? " (" + money(cost) + ")" : "");
        }
        case Refuse: return "Not my problem";
        case Open:
            switch (g_kind) {
                case KShop: case KFence: return "Talk business";
                case KCrew: {
                    const Recruit* r = recruitById(g_onRid);
                    return r && hasStock(r->spec) ? "Weapons and orders" : "Orders";
                }
                case KGuard: return "Orders";
                case KFavour: return "What do you need?";
                default: return "Have a word";
            }
        default: return "Never mind";
    }
}
// What the list is called: who you talk to, in the game's capitals.
std::string titleFor() {
    std::string s;
    switch (g_kind) {
        case KShop: case KFence: if (const Spot* p = onSpot()) s = spotWords(mainKind(*p)); break;
        case KCrew: case KGuard: if (const Recruit* r = recruitById(g_onRid)) s = r->name; break;
        case KSentry: if (const Turf* t = onTurf()) if (const Gang* g = gangById(t->owner)) s = g->name; break;
        case KCop: s = "Police"; break;
        case KFavour: s = g_favour.name; break;
    }
    return upper(s.empty() ? "Talk" : s);
}

// What you can say to them now.
std::vector<Choice> choicesFor() {
    std::vector<Choice> v;
    switch (g_kind) {
        case KShop: {
            const Turf* t = onTurf();
            Spot* s = onSpot();
            if (!t || !s) break;
            if (!mine(*t)) {
                v = {Who, s->won ? Seen : Protect};
                if (!s->won && now() >= s->shakenUntil) v.push_back(Shake);
                break;
            }
            v = {Business, Seen};
            if (now() >= s->helpedUntil) v.push_back(s->askFor > 0 && now() < s->askUntil ? Pay : Need);
            g_hireKind = -1;
            if (!s->hired)
                for (const RacketSlot& r : t->rackets)
                    if (r.kind >= 0 && !rightBuilding(*t, r.kind) && !suitsAs(*s, r.kind).empty()) {
                        g_hireKind = r.kind;
                        v.push_back(Hire);
                        break;
                    }
            break;
        }
        case KFence: {
            const Turf* t = onTurf();
            v = {Moving};
            if (t && mine(*t) && now() >= g_quietAt) v.push_back(Quiet);
            break;
        }
        case KCrew: {
            const Recruit* r = recruitById(g_onRid);
            if (!r) break;
            if (hasStock(r->spec)) v.push_back(Stock);
            v.push_back(Status);
            const Turf* t = onTurf();
            if (t && mine(*t) && !t->safe) v.push_back(GuardHere);
            if (r->rank + 1 < kCrewRankCount && earned(*r, r->rank + 1) && seatFree(r->rank + 1)) v.push_back(Promote);
            v.push_back(GoHome);
            break;
        }
        case KGuard:
            if (!recruitById(g_onRid)) break;
            v = {Status, Follow, GoHome};
            break;
        case KSentry: v = {Boss, Scram, Take}; break;
        case KCop: v = {Palm, Word}; break;
        case KFavour:
            if (!g_favour.on) break;
            v = {Fav0};
            if (kFavours[g_favour.kind].answers.size() > 1) v.push_back(Fav1);
            v.push_back(Refuse);
            break;
    }
    return v;
}

struct Option {
    int id = 0;
    Choice c = Bye;
    bool was = false;
    std::string words;
};
std::vector<Option> g_opts;  // the prompts on g_on
Ped g_on;
int g_prompt = 0;        // the first of them (0: none up)
bool g_noWords = false;  // the game's prompt didn't take our words: its own words and the list from now on
bool g_onePer = false;   // the game gives one of these prompts per person (a second one came back with the same id)
void unregister(int id) {
    if (id && can(UNREG_INTERACTION) && (!can(INTERACTION_VALID) || vh::invoke<bool>(INTERACTION_VALID, id))) vh::invoke<void>(UNREG_INTERACTION, id);
}
void promptOff() {
    for (const Option& o : g_opts) unregister(o.id);
    g_opts.clear(), g_on = Ped{}, g_prompt = 0;
}
int addPrompt(const Ped& p, const char* words) {  // 0: the game made none, or wouldn't take our words
    const int id = vh::invoke<int>(REG_INTERACTION, int32_t(kTalk), vec(0, 0, 0), p, vec(0, 0, 0), FALSE, FALSE, 0, FALSE);
    if (!id) return 0;
    if (words && !labels::promptWords(id, words)) return unregister(id), 0;
    vh::invoke<void>(GRANT_INTERACTION, id);
    return id;
}
// The prompts on P: one for each thing to say where there are two at most and the game gives more than one per person,
// else one of ours that opens the list (or the game's own, where ours can't have words).
void promptOn(const Ped& p) {
    const std::vector<Choice> all = choicesFor();
    if (all.empty()) return promptOff();
    std::vector<Choice> want = all;
    if (!labels::hasPromptWords() || g_noWords) want = {Bye};
    else if (all.size() > 2 || (all.size() > 1 && g_onePer)) want = {Open};
    std::vector<std::string> words;
    for (Choice c : want) words.push_back(c == Bye ? "" : wordsFor(c));
    if (g_prompt && p == g_on && g_opts.size() == want.size()) {
        bool same = true;
        for (size_t i = 0; i < want.size(); ++i) same = same && g_opts[i].c == want[i] && g_opts[i].words == words[i];
        if (same) return;
    }
    promptOff();
    if (!can(REG_INTERACTION) || !can(GRANT_INTERACTION) || !exists(p)) return;
    for (size_t i = 0; i < want.size(); ++i) {
        const Choice c = want[i];
        const int id = addPrompt(p, c == Bye ? nullptr : words[i].c_str());
        if (!id && c != Bye && g_opts.empty()) {  // our words didn't take: the game's prompt and the list
            g_noWords = true;
            logf("talk: the game's prompt didn't take our words; its own prompt opens the choices");
            if (const int one = addPrompt(p, nullptr)) g_opts.push_back({one, Bye, false, ""});
            break;
        }
        if (id && std::any_of(g_opts.begin(), g_opts.end(), [id](const Option& o) { return o.id == id; })) {
            g_onePer = true;  // one per person in this version: ours opens the list
            logf("talk: one prompt per person; it opens the list");
            promptOff();
            return promptOn(p);
        }
        if (id) g_opts.push_back({id, c, false, words[i]});
    }
    if (g_opts.empty()) {
        static bool told = false;
        if (!told) told = true, logf("talk: the game gave no prompt");
        return;
    }
    g_on = p, g_prompt = g_opts[0].id;
    static bool told[2] = {};  // once in the game's words (before our words are found, or without them), once in ours
    const bool ours = g_opts[0].c != Bye;
    if (!told[ours])
        told[ours] = true, logf("talk: the first prompts are up (%zu, %s)", g_opts.size(),
                                ours ? "in our words" : "the game's words, the choices in a list");
}
// The spot on turf `t` this person works at: the business that pays (or the fence) nearest to them, if they are at one.
int spotOf(const Turf& t, const Vector3& at) {
    int best = -1;
    float d = kAtShop;
    for (size_t i = 0; i < t.spots.size(); ++i) {
        const float e = dist2d(at, t.spots[i].pos);
        if ((t.spots[i].paying || mainKind(t.spots[i]) == "fence") && e < d) d = e, best = int(i);
    }
    return best;
}

// ---- The list, where there is more to say than one prompt has room for ------------------------------------------------------
struct List {
    bool open = false, drawn = false;  // drawn: ours, looking like the game's (its own needs lent labels)
    std::vector<Choice> rows;
    std::vector<std::string> words;
    std::string title;
    int at = 0;
    uint64_t quietUntil = 0;
} g_list;

void closeList() {
    if (g_list.open && !g_list.drawn && can(LIST_CLOSE)) vh::invoke<void>(LIST_CLOSE);
    g_list = List{};
    labels::wordsBack();
}
std::string shopName(const Spot& s, bool first = false) { return std::string(first ? "The " : "the ") + spotWords(mainKind(s)); }
bool fillList() {  // the words, lent again now and then; false: they can't be had
    if (g_list.drawn) return true;
    if (labels::g_state != labels::State::Ready || !can(LIST_CLEAR) || !can(LOC_TEXT) || !can(LIST_INSERT) || !can(LIST_OPEN)) return false;
    std::vector<uint32_t> label;
    for (size_t i = 0; i < g_list.words.size(); ++i) {
        const uint32_t l = labels::word(int(i), g_list.words[i]);
        if (!l) return false;
        label.push_back(l);
    }
    if (g_list.open) return true;
    vh::invoke<void>(LIST_CLEAR);
    for (uint32_t l : label) vh::invoke<void>(LIST_INSERT, vh::invoke<uint64_t>(LOC_TEXT, 0, l, uint64_t(0)), TRUE, TRUE, TRUE, -1);
    if (can(LIST_HIGHLIGHT)) vh::invoke<void>(LIST_HIGHLIGHT, 0);
    vh::invoke<void>(LIST_OPEN, vec(0, 0, 0), 0.f, 0);
    return true;
}
void openList() {
    g_list = List{};
    g_list.rows = choicesFor();  // a list has room for all of it
    if (g_kind == KShop && onTurf() && !mine(*onTurf()) && onSpot() && !onSpot()->won) {  // where the prompts had no room for it
        g_list.rows = {Who, Seen, Protect};
        if (now() >= onSpot()->shakenUntil) g_list.rows.push_back(Shake);
    }
    if (g_kind != KFavour) g_list.rows.push_back(Bye);  // a favour has its own no
    if (int(g_list.rows.size()) > labels::kWords) g_list.rows.resize(size_t(labels::kWords));
    for (Choice c : g_list.rows) g_list.words.push_back(wordsFor(c));
    g_list.title = titleFor();
    if (!fillList()) {
        labels::wordsBack();
        g_list.drawn = true;  // the game's list needs words it can't have here: ours, drawn the same way
        static bool told = false;
        if (!told) told = true, logf("talk: the choices in a list of ours (the game's text labels can't be lent here)");
    } else {
        static bool told = false;
        if (!told) told = true, logf("talk: the choices in the game's own list");
    }
    g_list.open = true;
    g_list.quietUntil = now() + 350;  // the press that opened it isn't a pick
}
// Drawn like the game's own list: the title in tall capitals, the rows under it, the chosen one on a white bar.
void (*g_drawFont)(const char*, float, float, float, uint32_t, int, int) = nullptr;
void drawList() {
    static bool looked = false;
    if (!looked) {
        looked = true;
        if (const HMODULE m = GetModuleHandleW(L"ViceHook.dll"))
            g_drawFont = reinterpret_cast<void (*)(const char*, float, float, float, uint32_t, int, int)>(
                reinterpret_cast<void*>(GetProcAddress(m, "drawTextFont")));
    }
    const float x = 0.025f, w = 0.25f, rowH = 0.046f, top = 0.13f;
    drawRect(0.f, 0.f, 0.32f, 1.f, 0x10121C99);  // the game darkens the left of the screen behind its list
    if (g_drawFont) g_drawFont(g_list.title.c_str(), x, 0.045f, 0.052f, 0xF2F2F2FF, 0, 2);
    else drawText(g_list.title.c_str(), x, 0.045f, 0.046f, 0xF2F2F2FF, 0);
    for (size_t i = 0; i < g_list.words.size(); ++i) {
        const float y = top + rowH * float(i);
        const bool on = int(i) == g_list.at;
        if (on) drawRect(x, y, w, rowH - 0.004f, 0xF2F2F2F0);
        else drawRect(x, y + rowH - 0.0035f, w * 0.92f, 0.0012f, 0xFFFFFF30);
        drawText(g_list.words[i].c_str(), x + 0.012f, y + 0.008f, 0.024f, on ? 0x14161EFF : 0xF2F2F2FF, 0);
    }
}

// The nearest turf of another gang, for "seen anything?"
const Turf* rivalNear(const Turf& from) {
    const Turf* best = nullptr;
    float d = 900.f;
    for (const Turf& t : g_turfs) {
        if (&t == &from || mine(t) || t.safe || !gangById(t.owner)) continue;
        const float e = dist2d(t.center, from.center);
        if (e < d) d = e, best = &t;
    }
    return best;
}
std::string seenLine(const Turf& t) {
    if (g_attack.phase == Attack::Warning && g_attack.turf >= 0) {
        const Turf& goal = g_turfs[size_t(g_attack.turf)];
        if (goal.district == t.district || dist2d(goal.center, t.center) < 600.f)
            if (const Gang* g = gangById(g_attack.gang))
                return "Word is " + g->name + " are getting ready to hit " + (&goal == &t ? std::string("this street") : goal.name) + ".";
    }
    if (!mine(t))
        if (const Gang* g = gangById(t.owner)) return g->name + " come round on Fridays. Same as always.";
    if (const Turf* r = rivalNear(t))
        if (const Gang* g = gangById(r->owner))
            return g->name + " hang around " + r->name + ". Quiet here, though.";
    return "Quiet. Nobody's been round.";
}
float protectChance(const Turf& t) {
    float c = 0.4f + (t.tagged ? 0.1f : 0.f) - (t.hot ? 0.1f : 0.f);
    for (const Turf& o : g_turfs) c += mine(o) && o.district == t.district ? 0.05f : 0.f;  // they know you run things nearby
    return std::clamp(c, 0.1f, 0.85f);
}
float (*g_roll)() = [] { return frand(0.f, 1.f); };  // the tests have their own

// What they say: on the game's subtitle line where ViceHook has it (0.14), else over their head.
uint32_t (*g_subtitle)(const char*, int) = nullptr;
void reply(const std::string& line, int ms) {
    static bool looked = false;
    if (!looked) {
        looked = true;
        if (const HMODULE m = GetModuleHandleW(L"ViceHook.dll"))
            g_subtitle = reinterpret_cast<uint32_t (*)(const char*, int)>(reinterpret_cast<void*>(GetProcAddress(m, "hudSubtitle")));
    }
    if (g_subtitle && g_subtitle(line.c_str(), ms)) return;
    say(g_on, line, ms);
}


// ---- What they say --------------------------------------------------------------------------------------------------------
const char* const kNeeds[] = {"The roof leaks every time it rains.", "Somebody put a brick through the window again.",
                              "The cooler died. Everything in it goes off.", "The sign came down in the last storm.",
                              "The back door doesn't lock any more."};
int needPrice(const Turf& t) { return std::max(50, int(std::lround(turfRate(t) * 0.6f)) * 10); }
float scramChance(const Turf& t) {
    return std::clamp(0.2f + 0.08f * float(crewAlive()) + 0.04f * float(rankIndex()) + (t.tagged ? 0.1f : 0.f), 0.1f, 0.8f);
}
int copPrice(const District& d) { return std::max(50, palmPrice(d) * 3 / 4 / 10 * 10); }  // in person, a quarter off

// The till of a business on a rival's street: what it holds goes with the street (its stars, what it makes). Nothing to do with
// the game's own hold-ups (robbery.h): you lean on the person behind the counter. The gang that protects it comes for you:
// its lookouts, if they're out front, or else a car with its people.
constexpr uint64_t kShakenFor = 60 * 60000ull;  // a till takes this long to fill again
int tillHolds(const Turf& t) {
    const float v = (150.f + 75.f * float(std::clamp(t.stars, 0, 5)) + 20.f * turfRate(t)) * frand(0.85f, 1.15f);
    return std::max(100, int(v / 10.f) * 10);
}
bool backedUp() {  // a gun in your hand, or some of your people at your side
    const Ped m = me();
    if (WEAPON::IS_PED_ARMED(m, 7)) return true;
    for (const CrewMember& c : g_crew)
        if (!c.deadAt && exists(c.ped) && dist2d(coords(c.ped), coords(m)) < 15.f) return true;
    return false;
}
void shakeDown(Turf& t, Spot& s, const Gang* g) {
    if (!backedUp()) {
        s.refusedUntil = now() + 2 * 60000;
        return reply("You? Alone, with empty hands? Get out of my shop.", 5000);
    }
    const int took = tillHolds(t);
    s.shakenUntil = now() + kShakenFor;
    addCash(took, "emptied a till");
    if (t.district >= 0) addHeat(t.district, 8.f);
    static const char* const kLines[] = {"Okay, okay! Take it. Just take it.", "Here, all of it. They'll hear about this, you know.",
                                         "Fine! But you're a dead man walking.", "Take it and go. Please."};
    reply(kLines[irand(4)], 5500);
    if (!g) return (void)notifyf("+%s from the till on %s.", money(took).c_str(), t.name.c_str());
    changeStanding(g->id, -8, "emptied one of their tills");
    const int ti = int(&t - g_turfs.data());
    const bool lookouts = g_sentryTurf == ti && std::any_of(g_sentries.begin(), g_sentries.end(), [](const Ped& p) {
        return exists(p) && !isKilled(p) && dist2d(coords(p), coords(me())) < 80.f;
    });
    logf("shakedown: %s on %s, $%d; %s", shopName(s, true).c_str(), t.name.c_str(), took,
         lookouts ? "their lookouts saw it" : hit::going() || g_war.on ? "they'll get you later" : "they send a car");
    if (lookouts) {
        g_sentryAlarm = true;  // turfwar.cpp, sentries: they open fire, and it's the war for this street
        return (void)notifyf("+%s from the till. %s's lookouts saw it!", money(took).c_str(), g->name.c_str());
    }
    if (!hit::going() && !g_war.on && g_attack.phase == Attack::None) hit::start(*g, false);
    notifyf("+%s from the till on %s. %s won't let that go: watch your back.", money(took).c_str(), t.name.c_str(), g->name.c_str());
}

void answerShop(Choice c) {
    Turf& t = g_turfs[size_t(g_onTurf)];
    Spot& s = t.spots[size_t(g_onSpot)];
    const Gang* g = gangById(t.owner);
    char line[240];
    switch (c) {
        case Business:
            snprintf(line, sizeof(line), "Business is good. This street brings in $%d a minute%s", int(std::lround(turfRate(t))),
                     t.stash >= 1.f ? (", and $" + std::to_string(int(t.stash)) + " waits for your runner.").c_str() : ".");
            reply(line, 6500);
            break;
        case Seen: reply(seenLine(t), 6500); break;
        case Who: {
            if (!g) break;
            static const char* kHow[] = {"They hit first and ask later", "They don't let go of what's theirs", "It's all money with them",
                                         "They always want the next block", "Nobody knows what they'll do next"};
            snprintf(line, sizeof(line), "%s. Come for this street and about %d of them turn out. %s.%s", g->name.c_str(),
                     withShops(t, withTag(t, expectedForce(*g))) + std::max(0, t.stars - 3), kHow[int(g->personality) % 5],
                     wonAt(t) ? (" " + std::to_string(wonAt(t)) + (wonAt(t) == 1 ? " of us here is with you." : " of us here are with you.")).c_str() : "");
            reply(line, 7000);
            break;
        }
        case Protect:
            if (now() < s.refusedUntil) {
                reply("I told you already. Not now.", 4500);
                break;
            }
            if (g_roll() < protectChance(t)) {
                s.won = true;
                saveShops();
                if (g) changeStanding(g->id, -3, "took a business");
                reply("Alright. We're with you. They'll find out the hard way.", 6000);
                notifyf("%s on %s is with you: one defender fewer when you take the turf (%d with you there).",
                        shopName(s, true).c_str(), t.name.c_str(), wonAt(t));
            } else {
                s.refusedUntil = now() + kRefusedFor;
                if (g) changeStanding(g->id, -1, "leaned on a business");
                reply(g ? "Not a chance. " + g->name + " would burn us out." : std::string("Not a chance."), 6000);
            }
            break;
        case Shake: shakeDown(t, s, g); break;
        case Need:
            s.askFor = needPrice(t), s.askUntil = now() + 5 * 60000;
            reply(std::string(kNeeds[irand(int(sizeof(kNeeds) / sizeof(kNeeds[0])))]) + " " + money(s.askFor) + " and it's fixed.", 6500);
            break;
        case Pay:
            if (!pay(s.askFor, "a favour on your street")) break;
            s.askFor = 0, s.helpedUntil = t.goodwillUntil = now() + 60 * 60000;
            reply("You're alright. People on this street will hear about it.", 6000);
            notifyf("%s on %s is fixed. The street likes you for it: %s earns 10%% more for an hour.", shopName(s, true).c_str(),
                    t.name.c_str(), t.name.c_str());
            break;
        case Hire:
            if (g_hireKind < 0) break;
            s.hired = true;
            saveShops();
            reply("Sure. Better than what they pay me here.", 5500);
            notifyf("Your %s on %s works through %s now: 10%% more, as if it stood right by it.", lowerAll(kRackets[g_hireKind].name).c_str(),
                    t.name.c_str(), shopName(s).c_str());
            break;
        case Moving:
            reply(mine(t) ? "Whatever your corners can't move comes to me. I pay 30% over the street."
                          : "Take this street and I'll work for you. 30% over what the corners pay.", 6500);
            break;
        case Quiet:
            if (t.district >= 0) addHeat(t.district, -10.f);
            g_quietAt = now() + 20 * 60000;
            reply("Nobody hears a thing from me. Or from the people I know.", 6000);
            if (t.district >= 0) notifyf("%s cools down a little: %s.", g_districts[size_t(t.district)].name.c_str(), heatName(g_districts[size_t(t.district)].heat));
            break;
        default: break;
    }
}
void answerCrew(Choice c) {
    Recruit* r = recruitById(g_onRid);
    if (!r) return;
    const int rid = r->id;
    switch (c) {
        case Stock: talkMenu(rid); break;
        case Status: {
            const int l = loyaltyLevel(*r);
            char line[200];
            snprintf(line, sizeof(line), "%s, boss. Level %d, %d of %d to the next. %s.", r->hospital > 0 ? "Still sore" : l >= 3 ? "Always" : "Doing alright",
                     r->level, r->xp, xpToNext(r->level), kLoyalty[l].name);
            reply(line, 6000);
            break;
        }
        case GuardHere:
            if (const Turf* t = onTurf()) setPost(rid, t->name);
            reply("Got it. Nobody gets past me.", 4500);
            break;
        case Follow: setPost(rid, "follow"), reply("Right behind you.", 4000); break;
        case GoHome: setPost(rid, "reserve"), reply("Call me when you need me.", 4500); break;
        case Promote: giveRank(rid); break;
        default: break;
    }
}
void answerStreet(Choice c) {  // a rival's people, a cop
    switch (c) {
        case Boss: {
            const Turf* t = onTurf();
            const Gang* g = t ? gangById(t->owner) : nullptr;
            if (!g) break;
            reply(bossTag(*g) + ". You want them, you go through us. Right now they say you're " + lowerFirst(standingName(standing(g->id))) + ".", 6500);
            break;
        }
        case Scram: {
            if (!onTurf()) break;
            Turf& t = g_turfs[size_t(g_onTurf)];
            const Gang* g = gangById(t.owner);
            if (g_roll() < scramChance(t)) {
                for (const Ped& s : g_sentries)
                    if (exists(s) && !isKilled(s)) TASK::TASK_WANDER_STANDARD(s, 10.f, 10), g_bodies.push_back({s, now() + 20000});
                for (int& b : g_sentryBlips) removeBlip(b);
                g_sentries.clear(), g_sentryBlips.clear(), g_sentryTurf = -1;
                t.scaredUntil = now() + 10 * 60000;
                if (g) changeStanding(g->id, -2, "ran off their people");
                const int cred = addCred(5, "ran them off");
                reply("Alright, alright. It's your call today.", 4500);
                notifyf("They walk. %s has two defenders fewer for ten minutes. +%d street cred.", t.name.c_str(), cred);
            } else {
                reply("Wrong street. Wrong day.", 3500);
                startWar(g_onTurf);
            }
            break;
        }
        case Take:
            if (onTurf()) startWar(g_onTurf);
            break;
        case Palm: {
            if (g_onDistrict < 0) break;
            District& d = g_districts[size_t(g_onDistrict)];
            if (d.heat < 5.f) {
                reply("Quiet around here. Keep it that way.", 4500);
                break;
            }
            if (!pay(copPrice(d), "a cop")) break;
            addHeat(g_onDistrict, -35.f);
            reply("I didn't see anything. Nobody did.", 4500);
            notifyf("Palms greased in person: %s is %s now.", d.name.c_str(), heatName(d.heat));
            break;
        }
        case Word: {
            if (g_onDistrict < 0) break;
            const District& d = g_districts[size_t(g_onDistrict)];
            std::string line = "In " + d.name + "? " + heatName(d.heat) + ".";
            if (d.boss && d.heat >= kReclaimHeat - 15.f) line += " Its old owners ask around about you. I'd cool it.";
            else if (d.heat >= 5.f) line += " For " + money(copPrice(d)) + " it could be quieter.";
            else line += " Nobody's asking about you.";
            reply(line, 6500);
            break;
        }
        default: break;
    }
}
void answer(Choice c) {
    switch (g_kind) {
        case KShop: case KFence: if (onSpot()) answerShop(c); break;
        case KCrew: case KGuard: answerCrew(c); break;
        case KSentry: case KCop: answerStreet(c); break;
        case KFavour:
            if (!g_favour.on) break;
            if (c == Refuse) answerFavour(kFavours[g_favour.kind].answers.size());  // sent away
            else answerFavour(c == Fav0 ? 0 : 1);
            break;
    }
}

// Who you talk to stops and turns to you, for as long as the talk goes on and a little after; then back to what they did.
// Your own people and the game's own shop staff are left alone (their own orders and the game's scripts look after them).
Ped g_held;
uint64_t g_heldUntil = 0;
bool g_heldSentry = false;
void holdStill(const Ped& p) {
    if (!exists(p) || isKilled(p) || g_kind == KCrew || g_kind == KGuard || g_war.on) return;
    const bool sentry = std::find(g_sentries.begin(), g_sentries.end(), p) != g_sentries.end();
    if (g_kind == KSentry && !sentry) return;  // ran off: they have somewhere to be
    if (!sentry && g_kind != KCop && ENTITY::IS_ENTITY_A_MISSION_ENTITY(p)) return;
    if (!(g_held == p) || now() > g_heldUntil) {
        TASK::TASK_TURN_PED_TO_FACE_ENTITY(p, me(), -1, 0.f, 0.f, 0.f);
        logf("talk: they stop for you");
    }
    g_held = p, g_heldSentry = sentry;
    g_heldUntil = now() + 7000;
}
void heldTick() {
    if (!g_held.valid()) return;
    if (g_list.open && g_on == g_held) g_heldUntil = std::max(g_heldUntil, now() + 4000);
    // A war, or a sentry who was sent off: they have their orders now.
    const bool ordered = g_war.on || (g_heldSentry && std::find(g_sentries.begin(), g_sentries.end(), g_held) == g_sentries.end());
    if (!ordered && now() < g_heldUntil && exists(g_held) && !isKilled(g_held)) return;
    if (!ordered && exists(g_held) && !isKilled(g_held)) {
        TASK::CLEAR_PED_TASKS(g_held, FALSE, FALSE);
        if (g_heldSentry && g_sentryTurf >= 0) {
            const Turf& t = g_turfs[size_t(g_sentryTurf)];
            TASK::TASK_WANDER_IN_AREA(g_held, t.center, t.radius * 0.6f, 2.f, 8.f, FALSE);
        }
    }
    g_held = Ped{};
}
// The game's own controls under the keys a list is worked with: Space would jump, Enter get in a car, and so on.
void quietKeys() {
    static const uint32_t keys[] = {joaat("INPUT_JUMP"), joaat("INPUT_ENTER"), joaat("INPUT_SPRINT"), joaat("INPUT_ATTACK"), joaat("INPUT_AIM"),
                                    joaat("INPUT_MELEE_ATTACK_LIGHT"), joaat("INPUT_MELEE_ATTACK_HEAVY"), joaat("INPUT_COVER"), joaat("INPUT_RELOAD"),
                                    joaat("INPUT_DUCK")};
    for (const uint32_t k : keys) PAD::DISABLE_CONTROL_ACTION(0, k, TRUE);
}

void pressTick();
void listTick() {  // every frame
    pressTick();
    heldTick();
    if (!g_list.open) return;
    quietKeys();
    const bool gone = !exists(g_on) || isKilled(g_on) || dist2d(coords(me()), coords(g_on)) > kLeave;
    if (gone || !calm() || g_menuOpen) return closeList();
    fillList();  // keeps its words lent
    if (g_list.drawn) drawList();
    if (now() < g_list.quietUntil || !can(CONTROL_JUST)) return;
    static const uint32_t up = joaat("INPUT_GAME_MENU_UP"), down = joaat("INPUT_GAME_MENU_DOWN"),
                          ok = joaat("INPUT_GAME_MENU_ACCEPT"), back = joaat("INPUT_GAME_MENU_CANCEL");
    const int n = int(g_list.rows.size());
    if (vh::invoke<bool>(CONTROL_JUST, 0, up)) g_list.at = (g_list.at + n - 1) % n;
    else if (vh::invoke<bool>(CONTROL_JUST, 0, down)) g_list.at = (g_list.at + 1) % n;
    else if (vh::invoke<bool>(CONTROL_JUST, 0, back)) closeList();
    else if (vh::invoke<bool>(CONTROL_JUST, 0, ok)) {
        const Choice c = g_list.rows[size_t(g_list.at)];
        const Ped p = g_on;
        closeList();
        logf("talk: picked \"%s\"", wordsFor(c).c_str());
        if (c != Bye) answer(c), holdStill(p);  // while they answer
        promptOff();
        promptOn(p);  // what there is to say now
    }
}

// ---- Who is there -----------------------------------------------------------------------------------------------------
// The person you face or focus on, as the game's own prompts go by (shop staff are the game's own mission entities, which
// passersBy leaves out), your own people too.
Ped facingAny() {
    if (g_facing) return g_facing();
    if (!can(TARGET_ENTITY)) return Ped{};
    alignas(16) uint64_t out[2] = {};
    if (!vh::invoke<bool>(TARGET_ENTITY, 0, reinterpret_cast<Any>(out), FALSE, FALSE)) return Ped{};
    Ped p;
    p.a = out[0], p.b = out[1];
    if (!p.valid() || p == me() || !exists(p) || !vh::invoke<bool>(id::IS_ENTITY_A_PED, p) || isKilled(p) || !PED::IS_PED_HUMAN(p)) return Ped{};
    if (PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) return Ped{};
    return p;
}
bool ourSide(const Ped& p) {
    const Hash side = PED::GET_PED_RELATIONSHIP_GROUP_HASH(me());
    return side && PED::GET_PED_RELATIONSHIP_GROUP_HASH(p) == side;
}
bool isCop(const Ped& p) {  // the game's police relationship group (as in GTA V)
    static const Hash cop = joaat("COP");
    return PED::GET_PED_RELATIONSHIP_GROUP_HASH(p) == cop;
}
// Who P is to Vice Wars, with everything that goes with it; false: nobody to talk to.
bool whoIs(const Ped& p, int here, const Vector3& at, bool faced) {
    g_onRid = -1, g_onDistrict = -1;
    if (g_favour.on && p == g_favour.ped) return g_kind = KFavour, true;
    for (const CrewMember& c : g_crew)
        if (c.ped == p && c.deadAt == 0 && c.rid >= 0) return g_kind = KCrew, g_onRid = c.rid, g_onTurf = here, true;
    for (const Guard& gd : g_guards)
        if (gd.ped == p && gd.rid >= 0) return g_kind = KGuard, g_onRid = gd.rid, g_onTurf = int(gd.turf), true;
    for (const Ped& s : g_sentries)
        if (s == p && g_sentryTurf >= 0) return g_kind = KSentry, g_onTurf = g_sentryTurf, true;
    if (faced && ourSide(p)) return false;  // somebody else on your side (backup, the game's own company)
    if (isCop(p)) {
        const int d = districtAt(at);
        if (d < 0 || !g_districts[size_t(d)].held) return false;  // only where you have something to lose
        return g_kind = KCop, g_onDistrict = d, true;
    }
    if (here < 0) return false;
    const int s = spotOf(g_turfs[size_t(here)], coords(p));
    if (s < 0) return false;
    g_onTurf = here, g_onSpot = s;
    g_kind = mainKind(g_turfs[size_t(here)].spots[size_t(s)]) == "fence" ? KFence : KShop;
    return true;
}
// Right in front of you: within 2.5 m, and no more than 45 degrees off where you look. The game hardly ever focuses on
// your own crew, so they are found this way too.
bool inFront(const Ped& p, const Vector3& at) {
    if (!exists(p) || isKilled(p)) return false;
    const Vector3 q = coords(p);
    const float d = dist2d(q, at);
    if (d > 2.5f || d < 0.1f) return false;
    const float h = heading(me());  // radians: 0 faces north (+Y), +pi/2 west (-X)
    const float fx = -std::sin(h), fy = std::cos(h);
    return ((q.x - at.x) * fx + (q.y - at.y) * fy) / d > 0.7f;
}
// The one to talk to: who you face, else one of yours (or a rival's sentry) right in front of you, else the one waiting
// with a favour, else the nearest person at a business here.
Ped whoHere(int here, const Vector3& at) {
    const Ped f = facingAny();
    if (f.valid() && dist2d(coords(f), at) < kReach + 1.f && whoIs(f, here, at, true)) return f;
    if (!g_facing) {
        std::vector<Ped> ours;
        for (const CrewMember& c : g_crew) if (c.deadAt == 0) ours.push_back(c.ped);
        for (const Guard& gd : g_guards) if (gd.rid >= 0) ours.push_back(gd.ped);
        for (const Ped& s : g_sentries) ours.push_back(s);
        for (const Ped& p : ours)
            if (inFront(p, at) && whoIs(p, here, at, false)) return p;
    }
    if (g_favour.on && exists(g_favour.ped) && dist2d(coords(g_favour.ped), at) < kReach && whoIs(g_favour.ped, here, at, false)) return g_favour.ped;
    if (here < 0) return Ped{};
    Ped best;
    float d = kReach;
    for (const Ped& p : g_people(kReach + 1.f)) {
        const float e = dist2d(coords(p), at);
        if (e < d && spotOf(g_turfs[size_t(here)], coords(p)) >= 0) d = e, best = p;
    }
    if (best.valid() && whoIs(best, here, at, false)) return best;
    return Ped{};
}
// Pressed? Every frame: the game's "done" can be up for a moment only.
void pressTick() {
    if (g_list.open || g_opts.empty() || !can(INTERACTION_DONE)) return;
    for (Option& o : g_opts) {
        const bool pressed = vh::invoke<bool>(INTERACTION_DONE, o.id);
        if (pressed && !o.was) {
            const Ped p = g_on;
            const Choice c = o.c;
            logf("talk: \"%s\"", c == Bye ? "(the game's prompt)" : o.words.c_str());
            promptOff();  // the game can leave a used one "done": fresh ones for the next time
            g_on = p;     // who answers
            holdStill(p);
            if (c == Bye || c == Open) openList();
            else answer(c);
            if (!g_list.open) promptOn(p);  // what is left to say (one more of them may be with you now)
            return;
        }
        o.was = pressed;
    }
}
void tick(int here) {  // every 250 ms; listTick every frame
    if (g_list.open) return;
    const Ped m = me();
    const bool busy = !calm() || g_menuOpen || PED::IS_PED_IN_ANY_VEHICLE(m, FALSE, FALSE, FALSE) || isKilled(m);
    if (busy) return promptOff();
    for (Option& o : g_opts)
        if (can(INTERACTION_VALID) && !vh::invoke<bool>(INTERACTION_VALID, o.id)) {  // the game dropped it: new ones
            static int dropped = 0;
            if (++dropped <= 3) logf("talk: the game dropped prompt %d; new ones", o.id);
            const Ped p = g_on;
            promptOff();
            promptOn(p);
            return;
        }
    static uint64_t next = 0;
    if (now() < next) return;
    next = now() + 500;
    const Vector3 at = coords(m);
    const Kind wasKind = g_kind;
    const int wasTurf = g_onTurf, wasSpot = g_onSpot, wasRid = g_onRid, wasDistrict = g_onDistrict;
    const Ped best = whoHere(here, at);
    if (!best.valid()) {
        g_kind = wasKind, g_onTurf = wasTurf, g_onSpot = wasSpot, g_onRid = wasRid, g_onDistrict = wasDistrict;
        if (g_prompt && exists(g_on) && dist2d(coords(g_on), at) < kLeave) return promptOn(g_on);  // still by them
        return promptOff();
    }
    promptOn(best);
}
void forget() {  // another world
    g_list = List{};
    labels::wordsBack();
    g_opts.clear(), g_prompt = 0, g_on = Ped{};
}

}  // namespace shop
