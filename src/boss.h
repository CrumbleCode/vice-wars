// Being the boss of a district, as you notice it on the street: people who greet you, favours they ask, the envelope, neighbours
// who fight along, cops who look away, the local legend and your landmark. Part of turfwar.cpp (included inside its
// namespace, after the backup).
#pragma once

int g_cityHere = -1;  // the district you're in: that of the nearest turf within 350 m of its edge
int districtAt(const Vector3& at) {
    int best = -1;
    float bd = 350.f;
    for (const Turf& t : g_turfs) {
        const float d = dist2d(at, t.center) - t.radius;
        if (t.district >= 0 && d < bd) bd = d, best = t.district;
    }
    return best;
}
uint32_t ownerColour(const std::string& owner);  // turfwar.cpp
uint32_t powerColour(const Power& p) {  // readable on the dark boxes
    return p.held && p.tied == 1 ? (ownerColour(p.top) | 0xFFu) : 0xF5EFFFFF;
}
bool fighting() { return g_war.on || g_attack.phase == Attack::Live; }
bool calm() { return !g_war.on && g_attack.phase != Attack::Live; }

// ---- The people of the neighbourhood --------------------------------------------------------------------------------
const std::vector<std::string> kNeighbours = {
    "a_m_y_aa_genpop_casual_mixed_mid_00",   "a_f_y_aa_genpop_casual_mixed_mid_00",          "a_m_y_aa_genpopcuban_casual_mixed_mid_00",
    "a_m_y_aa_hiphop_casual_mixed_mid_00",   "a_f_y_aa_hiphop_casual_mixed_mid_00",          "a_m_y_aa_streetwear_casual_mixed_mid_00",
    "a_m_o_aa_genpopcuban_mixed_mixed_mid_00"};
const std::vector<std::string> kElders = {"a_f_o_aa_genpopcuban_mixed_mixed_mid_00", "a_m_o_aa_genpopcuban_mixed_mixed_mid_00",
                                          "a_f_o_aa_genpopretireecasual_mixed_mixed_mid_00",
                                          "a_m_o_aa_genpopretireecasual_mixed_mixed_mid_00"};
const std::vector<std::string> kWidows = {"a_f_o_aa_genpopcuban_mixed_mixed_mid_00", "a_f_o_aa_genpopretireecasual_mixed_mixed_mid_00"};
const std::string& anyOf(const std::vector<std::string>& v) { return v[size_t(irand(int(v.size())))]; }

// ---- Speech over somebody's head --------------------------------------------------------------------------------------
struct Speech {
    Ped ped;
    std::string text;
    uint64_t until = 0;
};
std::vector<Speech> g_speech;
void say(const Ped& p, const std::string& text, int ms = 4500) {
    for (Speech& s : g_speech)
        if (s.ped == p) {
            s.text = text, s.until = now() + uint64_t(ms);
            return;
        }
    g_speech.push_back({p, text, now() + uint64_t(ms)});
}
bool speaks(const Ped& p) {
    return std::any_of(g_speech.begin(), g_speech.end(), [&](const Speech& s) { return s.ped == p && now() < s.until; });
}
void drawSpeech() {  // every frame
    for (size_t i = g_speech.size(); i-- > 0;)
        if (now() >= g_speech[i].until || !exists(g_speech[i].ped) || isKilled(g_speech[i].ped)) g_speech.erase(g_speech.begin() + long(i));
    if (g_speech.empty()) return;
    const Vector3 at = coords(me());
    for (const Speech& s : g_speech) {
        Vector3 head = coords(s.ped);
        if (dist2d(head, at) > 30.f) continue;
        head.z += 1.15f;
        alignas(16) float sx[4] = {}, sy[4] = {};
        if (!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(head, reinterpret_cast<Any>(sx), reinterpret_cast<Any>(sy))) continue;
        if (sx[0] < 0.f || sx[0] > 1.f || sy[0] < 0.f || sy[0] > 1.f) continue;
        const std::vector<std::string> lines = wrap(s.text, 34);
        float w = 0.f;
        for (const std::string& l : lines) w = std::max(w, textWidth(l, 0.016f));
        w += 0.016f;
        const float lh = 0.021f, h = lh * float(lines.size()) + 0.010f, top = sy[0] - h;
        drawRect(sx[0] - w / 2.f, top, w, h, 0x0D0A1AD0);
        drawRect(sx[0] - w / 2.f, top + h - 0.003f, w, 0.003f, 0x22E5D4FF);
        for (size_t i = 0; i < lines.size(); ++i) drawText(lines[i].c_str(), sx[0], top + 0.0023f + lh * float(i), 0.016f, 0xF5EFFFFF, 1);
    }
}
void drawBanner(bool menu) {  // every frame
    static uint64_t before = now();
    const uint64_t t = now(), gone = t - before;
    before = t;
    if (menu) {  // it would run into the menu: it waits until that is closed
        if (t < g_banner.until) g_banner.from += gone, g_banner.until += gone;
        return;
    }
    if (t >= g_banner.until || g_banner.title.empty()) return;
    const float in = std::min(1.f, float(t - g_banner.from) / 350.f), out = std::min(1.f, float(g_banner.until - t) / 600.f);
    const uint32_t a = uint32_t(255.f * std::min(in, out));
    const float w = std::max(textWidth(g_banner.title, 0.050f), textWidth(g_banner.sub, 0.022f)) + 0.06f, y = 0.13f;
    auto fade = [a](uint32_t rgba) { return (rgba & 0xFFFFFF00u) | ((rgba & 0xFFu) * a / 255u); };
    drawRect(0.5f - w / 2.f, y, w, 0.108f, fade(0x0D0A1AC8));
    drawRect(0.5f - w / 2.f * in, y, w * in, 0.004f, fade(g_banner.colour));
    drawRect(0.5f - w / 2.f * in, y + 0.104f, w * in, 0.004f, fade(g_banner.colour));
    drawText(g_banner.title.c_str(), 0.5f, y + 0.002f, 0.050f, fade(g_banner.colour), 1);
    drawText(g_banner.sub.c_str(), 0.5f, y + 0.062f, 0.022f, fade(0xF5EFFFFF), 1);
}

// ---- Passers-by ---------------------------------------------------------------------------------------------------------
// The game's own list of who is near you. The call writes a pointer to a managed array: {type, ?, count, ?, element type, then
// 16-byte references from the sixth cell}. As Kerosene (ACDevkit, MIT) found and checks it.
bool readable(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) ||
            !(mi.Protect & 0xEE))
            return false;
    return true;
}
std::vector<Ped> passersBy(float radius, bool all, bool cars = false) {  // all: mission people too; cars: those in a car too
    std::vector<Ped> out;
    const Ped m = me();
    alignas(16) uint64_t buf[8] = {};
    PED::GET_PED_NEARBY_PEDS(m, reinterpret_cast<Any>(buf), -1);
    const uint64_t arr = buf[0];
    if (!readable(arr, 0x30)) return out;
    const uint64_t* q = reinterpret_cast<const uint64_t*>(arr);
    const uint64_t count = q[2];
    if (!count || count > 512 || !readable(arr + 0x28, size_t(count) * 16)) return out;
    const Vector3 at = coords(m);
    for (uint64_t i = 0; i < count; ++i) {
        Ped p;
        p.a = q[5 + i * 2], p.b = q[6 + i * 2];
        if (!exists(p) || p == m || !vh::invoke<bool>(id::IS_ENTITY_A_PED, p) || isKilled(p)) continue;
        if ((!all && ENTITY::IS_ENTITY_A_MISSION_ENTITY(p)) || !PED::IS_PED_HUMAN(p)) continue;  // ours, the gangs', or somebody the story needs
        if ((!cars && PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) || dist2d(coords(p), at) > radius) continue;
        out.push_back(p);
    }
    return out;
}

// One of them says something now and then. What, goes with what they think of you. They are left alone: only words.
std::vector<Ped> passersBy(float radius) { return passersBy(radius, false); }
void greetTick() {
    static uint64_t next = 0;
    static std::deque<Ped> had;  // everyone greets once
    if (now() < next) return;
    next = now() + 1500;
    if (PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE) || PED::IS_PED_SHOOTING(me())) return;
    const District& d = g_districts[size_t(g_cityHere)];
    static const std::vector<std::string> lines[kRespectLevels] = {
        {"Is that the new one?", "I don't want any trouble.", "So you run things now, huh?", "Let's hope this one is better."},
        {"Hey, I know you.", "Morning, boss.", "All quiet on my street.", "Good to see you around."},
        {"Respect, boss.", "My kids sleep again. Thank you.", "Anything you need, you say so.", "Boss! Looking sharp."},
        {"There goes the boss!", "Coffee's on the house, boss.", "Nobody bothers us any more.", "Tell the crew hi from my mother."},
        {"I saw nothing, boss. As always.", "We named the cat after you.", "The whole block is behind you.", "If you need a door to knock on: mine."},
        {"It's really you!", "They'll write songs about you.", "My grandson wants to be you.", "Long live the boss!"}};
    static const std::vector<std::string> squeezed = {"We're already paying double...", "My shop can't take much more of this.", "Yes boss. Here boss. Sure boss."};
    for (const Ped& p : passersBy(9.f)) {
        if (std::find(had.begin(), had.end(), p) != had.end()) continue;
        had.push_back(p);
        if (had.size() > 40) had.pop_front();
        const bool sore = std::string(kRules[d.rule].key) == "squeeze" && irand(2) == 0;
        say(p, anyOf(sore ? squeezed : lines[respectLevel(d)]));
        next = now() + uint64_t(frand(9000.f, 18000.f));
        return;
    }
}

// ---- Favours ------------------------------------------------------------------------------------------------------------
// Every few minutes somebody in a district you run stands waiting for you with a question. Walk up to them and press the
// menu key. Help costs something and is what makes a neighbourhood yours.
struct Answer {
    const char *label, *text;
    int cash;  // what it costs you; negative: what you get
    float respect, heat;
    int cred;
    enum Extra { Nothing, Recruit_, Thugs, Loan } extra;
    const char* reply;
};
struct FavourInfo {
    const char* ask;
    std::vector<Answer> answers;
    bool widow = false;  // asked by an old woman, not by just anybody
};
const FavourInfo kFavours[] = {
    {"They raised my rent again, boss. I don't know who else to ask.",
     {{"Pay the rent", "A small thing for you, a roof for them.", 150, 8.f, 0.f, 3, Answer::Nothing, "I won't forget this, boss."},
      {"Talk to the landlord", "Free, but landlords talk too: a bit of heat.", 0, 5.f, 4.f, 0, Answer::Nothing, "Whatever you told that man: thank you."}}},
    {"The kids have nowhere to play. The court is all broken glass.",
     {{"Pay for a new court", "The whole district sees who did this.", 500, 14.f, -8.f, 6, Answer::Nothing, "Your name is going on the wall, boss."},
      {"Send someone to sweep it", "A broom and an afternoon.", 50, 4.f, 0.f, 0, Answer::Nothing, "It's a start. Thanks."}}},
    {"My nephew won't stop talking about you. Can't you use somebody?",
     {{"Give them a chance", "A Rookie joins your gang, for free.", 0, 5.f, 0.f, 0, Answer::Recruit_, "Look after the kid, boss."},
      {"Tell them to stay in school", "Not what they hoped for. Good advice though.", 0, 4.f, -3.f, 2, Answer::Nothing, "...You're right. Thank you for that."}}},
    {"Those guys are coming back for my shop. Any minute now!",
     {{"Let them come", "A drive-by on your nearest turf in half a minute. Stop it and the whole street knows.", 0, 4.f, 0.f, 0, Answer::Thugs, "You're staying? Bless you, boss."},
      {"Pay them off", "No shooting today.", 250, 4.f, -5.f, 0, Answer::Nothing, "I wish it was different. Thanks."}}},
    {"I hear things behind my counter, boss. About you. It costs a little.",
     {{"Buy what they know", "You find out who is stirring things up: the district cools down.", 120, 4.f, -15.f, 0, Answer::Nothing, "You didn't hear it from me."},
      {"People here tell me for free", "Half of it, and an annoyed shopkeeper.", 0, -2.f, -7.f, 0, Answer::Nothing, "Fine. Fine! For free."}}},
    {"My late husband's car. It only stands there. I want you to have it.",
     {{"Accept it", "Worth something for parts.", -300, 4.f, 0.f, 0, Answer::Nothing, "He would have liked you."},
      {"Sell it and give them the money", "Nothing for you. Everything for your name.", 0, 11.f, 0.f, 4, Answer::Nothing, "Who does that? You do, boss."}},
     true},
    {"The neighbours play music until four. You decide, boss: who's right?",
     {{"Quiet after midnight", "The old people will love you.", 0, 7.f, -4.f, 0, Answer::Nothing, "Finally, some sleep!"},
      {"Let them play", "The young people will love you, and tell everyone.", 0, 4.f, 3.f, 4, Answer::Nothing, "Hm. Then I want earplugs."}}},
    {"Lend me $400 for a food cart, boss. You get double back. On my mother!",
     {{"Lend it", "Back in six minutes: usually double, sometimes nothing.", 400, 7.f, 0.f, 0, Answer::Loan, "You won't regret it!"},
      {"No loans", "Business is business.", 0, 0.f, 0.f, 0, Answer::Nothing, "I get it. No hard feelings."}}},
};
constexpr int kFavourCount = int(sizeof(kFavours) / sizeof(kFavours[0]));

struct Favour {
    bool on = false;
    int kind = 0, district = -1, blip = 0;
    Ped ped;
    std::string name;
    uint64_t until = 0;
    bool met = false;
} g_favour;
bool g_favourMaking = false;
uint64_t g_favourAt = 0;  // when the next one can come
std::vector<std::pair<uint64_t, int>> g_loans;  // when it comes back, how much

int favourPrice(int cash) {  // in proportion to what the district is worth
    const float f = g_favour.district >= 0 ? g_districts[size_t(g_favour.district)].value : 1.f;
    return int(std::lround(float(cash) * f / 10.f)) * 10;
}
bool favourClose() {
    return g_favour.on && calm() && exists(g_favour.ped) && dist2d(coords(me()), coords(g_favour.ped)) < 4.f &&
           !PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE);
}
void endFavour(bool wait) {  // they walk on, and are gone when you don't look
    removeBlip(g_favour.blip);
    if (exists(g_favour.ped) && !isKilled(g_favour.ped)) TASK::TASK_WANDER_STANDARD(g_favour.ped, 10.f, 10);
    g_bodies.push_back({g_favour.ped, now() + (wait ? 25000 : 3000)});
    const int district = g_favour.district;
    g_favour = Favour{};
    const bool open = district >= 0 && std::string(ruleOf(&g_districts[size_t(district)]).key) == "open";
    g_favourAt = now() + uint64_t(frand(5.f, 8.f) * 60000.f * (open ? 0.5f : 1.f));
}
void askFavour(int district) {
    g_favourMaking = true;
    post([district] {
        struct Done { ~Done() { g_favourMaking = false; } } done;  // only now: making somebody takes a few frames
        const Vector3 at = coords(me());
        Vector3 pos{};
        bool found = false;
        for (int i = 0; i < 30 && !found; ++i) {
            const float a = frand(0.f, 6.2831853f), r = frand(22.f, 45.f);
            pos = vec(at.x - std::sin(a) * r, at.y + std::cos(a) * r, at.z);
            if (districtAt(pos) != district || !streetLevel(&pos, at.z)) continue;
            if (PATHFIND::IS_POINT_ON_ROAD(vec(pos.x, pos.y, pos.z + 0.5f), Entity{})) continue;  // not in the middle of it
            alignas(16) float wz[4] = {};
            if (WATER::GET_WATER_HEIGHT(vec(pos.x, pos.y, pos.z + 5.f), reinterpret_cast<Any>(wz)) && wz[0] > pos.z + 0.3f) continue;
            found = i >= 15 || !CAM::IS_SPHERE_VISIBLE(vec(pos.x, pos.y, pos.z + 1.f), 1.f);
        }
        Ped p;
        static int last = -1;  // not the same question twice in a row
        const int kind = last < 0 ? irand(kFavourCount) : (last + 1 + irand(kFavourCount - 1)) % kFavourCount;
        const std::string model = anyOf(kFavours[kind].widow ? kWidows : irand(3) ? kElders : kNeighbours);
        if (!found || !makePed(model, pos, headingTo(pos, at), &p)) {
            g_favourAt = now() + 45000;
            return;
        }
        if (g_favour.on || !calm() || !g_districts[size_t(district)].boss) return void(deleteEntity(p));
        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, TRUE);
        PED::SET_PED_KEEP_TASK(p, TRUE);
        TASK::TASK_STAND_STILL(p, -1);
        last = kind;
        g_favour = Favour{};
        g_favour.on = true, g_favour.kind = kind, g_favour.district = district, g_favour.ped = p;
        g_favour.name = std::string(firstName(model)) + " " + pick(kLastNames);
        g_favour.until = now() + 4 * 60000;
        // The game's own mission icon, with the person's name on the big map (nameIcons).
        g_favour.blip = addPedBlip(p, g_cfg.missionStyle.c_str(), g_cfg.missionIcon.empty() ? nullptr : g_cfg.missionIcon.c_str(), 1.2f);
        if (!g_favour.blip) g_favour.blip = addPedBlip(p, "blip_style_objective_minor", "blip_npc_large", 1.2f);
        logf("favour %d: %s, %.0f m from you", kind, g_favour.name.c_str(), dist2d(pos, at));
        notifyf("%s, from the neighbourhood, wants to ask you something. Look for the mission icon on the map and the name over their head.", g_favour.name.c_str());
    });
}
void answerFavour(size_t which) {
    if (!g_favour.on || !exists(g_favour.ped)) return;
    const FavourInfo& f = kFavours[g_favour.kind];
    const int district = g_favour.district;
    if (which >= f.answers.size()) {  // sent away
        addRespect(district, -3.f, "favour refused");
        say(g_favour.ped, "And I thought you were different.");
        return endFavour(true);
    }
    const Answer& a = f.answers[which];
    const int price = favourPrice(a.cash);
    if (a.extra == Answer::Recruit_ && int(g_roster.size()) >= rosterMax()) return notifyf("Your gang is full (%d).", rosterMax());
    if (a.extra == Answer::Thugs && (g_attack.phase != Attack::None || g_reclaim.district >= 0))
        return notifyf("You have enough on your hands already.");
    if (price > 0 && g_bank.cash < price) return notifyf("That costs %s; you have %s.", money(price).c_str(), money(g_bank.cash).c_str());
    if (price) addCash(-price, "favour");
    if (a.heat != 0.f) addHeat(district, a.heat);
    const int cred = addCred(a.cred, "favour");
    say(g_favour.ped, a.reply, 6000);
    std::string got;
    if (price < 0) got += " +" + money(-price) + ".";
    if (cred) got += " +" + std::to_string(cred) + " street cred.";
    const float liked = addRespect(district, a.respect, "favour");
    notifyf("%s: %+.0f respect in %s.%s", a.label, liked, g_districts[size_t(district)].name.c_str(), got.c_str());
    if (a.extra == Answer::Recruit_) {
        Recruit r = newRecruit(0);
        r.level = std::max(r.level, 2);
        r.post = followersPosted() < crewLimit() ? "follow" : "reserve";
        g_roster.push_back(r);
        saveRoster();
        notifyf("%s joined %s (%s).", memberTitle(r).c_str(), g_cfg.playerGang.c_str(), r.post == "follow" ? "with you" : "in reserve");
        ensureFollowers();
    } else if (a.extra == Answer::Loan) {
        g_loans.push_back({now() + 6 * 60000, irand(100) < 72 ? price * 2 : 0});
    }
    endFavour(true);
    if (a.extra == Answer::Thugs) planAttack(Force::DriveBy);
}
void loanTick() {
    for (size_t i = g_loans.size(); i-- > 0;) {
        if (now() < g_loans[i].first) continue;
        const int back = g_loans[i].second;
        g_loans.erase(g_loans.begin() + long(i));
        if (back) addCash(back, "loan"), notifyf("The food cart is doing great: your money back, twice. +%s.", money(back).c_str());
        else notifyf("About that loan: the food cart fell in the canal. Nobody has your money.");
    }
}
void favourTick() {
    if (g_favour.on) {
        const Ped p = g_favour.ped;
        if (!exists(p)) return endFavour(false);
        if (isKilled(p)) {
            if (ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(p, me(), TRUE, FALSE)) {
                addRespect(g_favour.district, -20.f, "killed who came for help");
                notifyf("They came to you for help. The whole neighbourhood knows.");
            }
            return endFavour(false);
        }
        const float d = dist2d(coords(p), coords(me()));
        if (!calm() || d > 220.f || now() > g_favour.until || !g_districts[size_t(g_favour.district)].boss) return endFavour(false);
        static uint64_t turn = 0;
        if (d < 12.f && now() >= turn) {
            turn = now() + 4000;
            TASK::TASK_TURN_PED_TO_FACE_ENTITY(p, me(), 3000, 0.f, 0.f, 0.f);
            if (!g_favour.met) g_favour.met = true, say(p, kFavours[g_favour.kind].ask, 12000);
        }
        return;
    }
    if (!calm()) g_favourAt = std::max(g_favourAt, now() + 45000);  // nobody asks a favour with the bodies still warm
    if (g_favourMaking || now() < g_favourAt || g_attack.phase != Attack::None || ENTITY::GET_ENTITY_SPEED(me()) > 8.f) return;
    askFavour(g_cityHere);
}

// What you read when you point at them on the big map.
void nameIcons() {
    labels::name(labels::FavourIcon, g_favour.on ? g_favour.blip : 0, g_favour.on ? g_favour.name + " wants a word with you" : "");
    const bool attack = g_attack.phase != Attack::None && g_attack.dot && size_t(g_attack.turf) < g_turfs.size();
    labels::name(labels::AttackIcon, attack ? g_attack.dot : 0,
                 attack ? (g_attack.raid ? "Raid on " : "Drive-by on ") + g_turfs[size_t(g_attack.turf)].name : "");
}

// ---- What each step of respect does -------------------------------------------------------------------------------------
// The neighbours: two or three of them run up with whatever they had in a drawer, once for each attack you are there for.
void callNeighbours(int count) {
    Backup b;
    b.id = g_nextBackup++;
    b.local = true;
    b.stageAt = now();
    const int bid = b.id;
    g_backups.push_back(b);
    post([bid, count] {
        std::vector<Backup::Ally> people;
        Turf here;
        here.center = coords(me()), here.radius = 60.f;
        for (int i = 0; i < count; ++i) {
            Vector3 pos;
            if (!defenderSpot(here, here.center, &pos)) continue;
            Backup::Ally a;
            if (!makePed(anyOf(kNeighbours), pos, headingTo(pos, here.center), &a.ped)) continue;
            Recruit r;
            r.name = "neighbour", r.level = 3, r.trait = Tough, r.weapon = irand(3) ? 1 : 2;
            applyRecruit(a.ped, r);
            hardenCrew(a.ped);
            PED::SET_PED_FLEE_ATTRIBUTES(a.ped, 0, FALSE);
            makeOurs(a.ped, false);
            people.push_back(a);
        }
        Backup* k = backupById(bid);
        if (k && !people.empty() && fightHere()) {
            for (Backup::Ally& a : people) a.blip = addPedBlip(a.ped, "blip_style_companion");
            k->people = people;
            k->stage = Backup::Here;
            k->stageAt = now();
            static const std::vector<std::string> lines = {"Not on my street!", "We're with you, boss!", "Get out of our neighbourhood!"};
            for (const Backup::Ally& a : people) say(a.ped, anyOf(lines), 5000);
            return notifyf("The neighbourhood stands up for you: %zu of them come out to fight.", people.size());
        }
        for (const Backup::Ally& a : people) deleteEntity(a.ped);
        for (size_t i = 0; i < g_backups.size(); ++i)
            if (g_backups[i].id == bid) return void(g_backups.erase(g_backups.begin() + long(i)));
    });
}
bool localLegend(District& d) {  // true when they joined
    if (int(g_roster.size()) >= rosterMax()) return false;
    Recruit r = newRecruit(std::min(2, kTierCount - 1));
    r.name = std::string(firstName(r.model)) + " \"" + kLandmarks[d.perk].legend + "\" " + pick(kLastNames);
    r.level = 6, r.trait = irand(2) ? Tough : Lucky;
    r.vest = std::max(r.vest, 1);
    r.post = followersPosted() < crewLimit() ? "follow" : "reserve";
    g_roster.push_back(r);
    d.hero = true;
    saveRoster();
    banner("THE LEGEND OF " + upper(d.name), r.name + " joins you");
    notifyf("%s, the best fighter in %s, wants to work for you. Not for the money: for you.", memberTitle(r).c_str(), d.name.c_str());
    ensureFollowers();
    return true;
}

// Once a minute. Being around is what makes you known; people you never see forget nothing, but don't warm to you either.
void bossMinute() {
    for (size_t i = 0; i < g_districts.size(); ++i) {
        const District& d = g_districts[i];
        if (!d.boss) continue;
        const bool here = int(i) == g_cityHere && !isDead(me());
        float v = ruleOf(&d).respect + (here ? 0.4f : 0.f);
        if (v > 0.f && !here && d.respect >= 60.f) v = 0.f;  // the last steps take you
        if (v != 0.f) addRespect(int(i), v, "time");
    }
    static std::map<int, int> minutes;  // there, since the last envelope
    if (g_cityHere < 0 || isDead(me())) return;
    const District& d = g_districts[size_t(g_cityHere)];
    if (!d.boss || d.respect < kRespect[1].from || ++minutes[g_cityHere] < 12) return;
    minutes[g_cityHere] = 0;
    const double cash = std::floor(40.0 * d.need * double(d.value) * double(g_eco.racketShare));
    addCash(cash, "envelope");
    notifyf("The shops of %s send you an envelope: +%s.", d.name.c_str(), money(cash).c_str());
}

// You come into a district: its name, and who is in charge. Again after a while, or when somebody else took over.
void enterTick() {
    static int said = -1, seen = -1;
    static uint64_t since = 0;
    static std::map<int, std::pair<uint64_t, std::string>> last;  // when, and what it said
    if (g_cityHere != seen) seen = g_cityHere, since = now();
    if (seen < 0) {
        if (now() - since > 20000) said = -1;  // well out of it: coming back counts
        return;
    }
    if (seen == said || now() - since < 1500 || !calm() || now() < g_banner.until) return;  // not while you skirt the edge
    said = seen;
    const District& d = g_districts[size_t(seen)];
    const Power p = powerIn(seen);
    const std::string line = d.boss ? std::string("Your streets. ") + kRespect[respectLevel(d)].name + "." : powerLine(p);
    auto& l = last[seen];
    if (l.first && now() - l.first < 3 * 60000 && l.second == line) return;
    l = {now(), line};
    banner(upper(d.name), line, d.boss ? 0x22E5D4FF : powerColour(p), 4500);
    logf("in %s: %s", d.name.c_str(), line.c_str());
}

void bossTick() {
    static uint64_t next = 0;
    if (now() < next) return;
    next = now() + 500;
    const Ped m = me();
    const Vector3 at = coords(m);
    const int before = g_cityHere;
    g_cityHere = districtAt(at);
    if (isDead(m)) return;
    const bool run = g_cityHere >= 0 && g_districts[size_t(g_cityHere)].boss;
    loanTick();
    enterTick();
    if (run) favourTick();
    else if (g_favour.on) endFavour(false);
    if (!run) return;
    District& d = g_districts[size_t(g_cityHere)];
    static std::map<int, uint64_t> welcomed;
    if (g_cityHere != before && calm()) {
        uint64_t& w = welcomed[g_cityHere];
        if (now() >= w) {
            if (g_favourAt < now()) g_favourAt = now() + 40000;  // not the moment you drive in
        }
        w = now() + 10 * 60000;
    }
    if (calm()) greetTick();
    // neighbours, once for each attack on a turf here while you're fighting it
    if (g_attack.phase == Attack::Live && g_attack.showedUp && !g_attack.neighbours && d.respect >= kRespect[2].from &&
        g_turfs[size_t(g_attack.turf)].district == g_cityHere && !(g_attack.people.empty() && g_attack.spawned == 0)) {
        g_attack.neighbours = true;
        callNeighbours(d.respect >= kRespect[4].from ? 3 : 2);
    }
    // blind eyes: one or two stars are gone after a while. More than that they can't ignore.
    static uint64_t starsSince = 0, blindAt = 0;
    const int stars = d.respect >= kRespect[3].from && calm() && !g_attackHold ? PLAYER::GET_PLAYER_WANTED_LEVEL(m) : 0;
    if (stars < 1 || stars > 2) starsSince = 0;
    else if (!starsSince) starsSince = now();
    else if (now() - starsSince > 10000 && now() >= blindAt) {
        starsSince = 0, blindAt = now() + 4 * 60000;
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(m);
        notifyf("The cops of %s didn't see a thing. They never do, with you.", d.name.c_str());
        logf("blind eyes: %d stars cleared", stars);
    }
    if (!d.hero && d.respect >= kRespect[4].from && calm()) localLegend(d);
}

// ---- The landmark -------------------------------------------------------------------------------------------------------
int landmarkPrice(const District& d) {
    return int(std::lround(8000.f * d.value * g_eco.priceShare * (has(node::Legend) ? 0.9f : 1.f) / 100.f)) * 100;
}
constexpr int kLandmarkCred = 80;
void raiseLandmark(size_t ti) {
    Turf& t = g_turfs[ti];
    District* d = districtOf(t);
    if (!d || !canBuild(t)) return;
    const Landmark& l = kLandmarks[d->perk];
    if (d->landmark) return notifyf("%s has its landmark already.", d->name.c_str());
    if (!d->boss || d->respect < kRespect[5].from) return notifyf("First be a legend here: %.0f respect.", kRespect[5].from);
    if (g_bank.cred < kLandmarkCred) return notifyf("That takes %d street cred; you have %d.", kLandmarkCred, g_bank.cred);
    Vector3 pos;
    float face;
    if (!takeSpot(t, kLandmarkPiece + d->perk, &pos, &face) || !pay(landmarkPrice(*d), "landmark")) return;
    g_bank.cred -= kLandmarkCred;
    putPiece(t, kLandmarkPiece + d->perk, pos, face);
    d->landmark = true;
    d->heat = std::min(d->heat, kLandmarkHeat);
    saveBuilds();
    banner(upper(l.name), "Your mark on " + d->name, 0xFFC94AFF, 9000);
    notifyf("%s stands in %s for good. Turfs here earn 10%% more, and the old owners never dare to come for all of it again.", l.name, d->name.c_str());
}

// Changing the house rule, from anywhere, at most every 10 minutes.
void setRule(int district, int rule) {
    District& d = g_districts[size_t(district)];
    if (!d.boss || d.rule == rule) return;
    if (now() < d.ruleAt) return notifyf("They just got used to the last rule. Wait %d min.", int((d.ruleAt - now()) / 60000) + 1);
    d.rule = rule, d.ruleAt = now() + 10 * 60000;
    notifyf("From now on in %s: %s.", d.name.c_str(), kRules[rule].name);
    logf("rule in %s: %s", d.name.c_str(), kRules[rule].key);
}
