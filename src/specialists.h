// People with a trade: a medic who hands you pills when you get close, dealers who sell you weapons, a mechanic, a smooth
// talker. (Spotters, bookkeepers and coaches need no telling: specSkill is asked where they count.) Part of turfwar.cpp
// (included inside its namespace). The tables are in data.h, loyalty is with the roster.
#pragma once

int g_talkTo = 0, g_facing = 0;       // the Talk page: with whom; and who you stand in front of now (0: nobody)
Vehicle g_lastCar;                    // the one you drove last: what a mechanic looks at
std::map<int, uint64_t> g_specReady;  // by recruit: when they can do their thing again
constexpr float kTalkRange = 15.f;    // how far off the menu still reaches them

bool hasStock(int s) { return s == spec::Corner || s == spec::Backwoods || s == spec::Army || s == spec::Fireworks; }
int waitLeft(int rid) {
    const auto f = g_specReady.find(rid);
    return f == g_specReady.end() || f->second <= now() ? 0 : int((f->second - now()) / 1000) + 1;
}
std::string mmss(int s) {
    char b[16];
    snprintf(b, sizeof(b), "%d:%02d", s / 60, s % 60);
    return b;
}
// Someone with you, up and within DIST metres; null otherwise.
const CrewMember* withYou(int rid, float dist) {
    for (const CrewMember& c : g_crew)
        if (c.rid == rid && c.deadAt == 0 && exists(c.ped) && !isKilled(c.ped) && dist2d(coords(c.ped), coords(me())) < dist) return &c;
    return nullptr;
}
// The nearest one with this trade who is ready for it, within DIST metres.
const CrewMember* readyNear(int trade, float dist) {
    const CrewMember* best = nullptr;
    const Vector3 at = coords(me());
    for (const CrewMember& c : g_crew) {
        const Recruit* r = recruitById(c.rid);
        if (!r || r->spec != trade || waitLeft(c.rid) || !withYou(c.rid, dist)) continue;
        if (!best || dist2d(coords(c.ped), at) < dist2d(coords(best->ped), at)) best = &c;
    }
    return best;
}

int carDiscount(int price) { return int(std::lround(float(price) * (1.f - 0.1f * float(specSkill(spec::Mechanic))) / 5.f)) * 5; }

// ---- Learning a trade --------------------------------------------------------------------------------------------------
void learnTrade(int rid, int s) {
    Recruit* r = recruitById(rid);
    if (!r || r->spec == s) return;
    const SpecInfo& k = kSpecs[s];
    if (!has(k.need)) return notifyf("%s: first on the unlock board, under Specialists.", k.name);
    if (loyaltyLevel(*r) < 1) return notifyf("%s doesn't know you well enough yet. Take them along for a while.", r->name.c_str());
    if (!pay(k.cost, "trade")) return;
    r->spec = s;
    saveRoster();
    logf("%s is now a %s (skill %d)", r->name.c_str(), k.key, tradeSkill(*r));
    notifyf("%s is your %s now. %s", r->name.c_str(), k.lower, r->post == "follow" ? k.how : "Take them along to have any use of it.");
}

void healPed(const Ped& p, float share) {
    const int hp = ENTITY::GET_ENTITY_HEALTH(p), full = ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE);
    if (full > 0 && hp > 0 && hp < full) ENTITY::SET_ENTITY_HEALTH(p, std::min(full, hp + int(std::lround(float(full) * share))), Entity{}, FALSE, FALSE);
}

// ---- The game's own Zombix -----------------------------------------------------------------------------------------------
// The pills that heal, kept in your loadout. Their key in the game's item list was read from an inventory when two were bought
// in a shop (test 042).
namespace zombix {
uint32_t g_item = 0x2D06662E;

int inventory() { return INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(me()); }
int countOf(uint32_t item) {
    const int inv = inventory();
    return inv == -1 ? 0 : INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, item, FALSE);
}
bool known(uint32_t item) { return ITEMDATABASE::_ITEMDATABASE_IS_KEY_VALID(item, 0) != FALSE; }

void start() {
    g_item = uint32_t(strtoul(iniString(g_dataDir + L"\\..\\TurfWar.ini", L"crew", L"zombix_item", "0x2D06662E").c_str(), nullptr, 0));
    logf("zombix: item %08X %s, you have %d", g_item, known(g_item) ? "is in the game's list" : "is NOT in the game's list", countOf(g_item));
}

// [debug] test_attacks=1: writes down what goes into and out of your inventory, so the key can be read from the log when
// you buy or use one. The record of an item, after Kerosene (MIT): +0x00 its id, +0x10 item, +0x14 its parent's id,
// +0x24 slot, +0x30 how many, +0x38 how many things hang under it.
struct Record {
    alignas(16) uint8_t b[256] = {};
    uint32_t u32(int o) const {
        uint32_t v;
        memcpy(&v, b + o, 4);
        return v;
    }
};
void watchTick() {
    static uint64_t next = 0;
    static std::map<uint32_t, int> had;
    static int had_inv = -1;
    if (!g_cfg.testAttacks || now() < next) return;
    next = now() + 2000;
    const int inv = inventory();
    if (inv == -1) return;
    alignas(16) uint64_t zero[8] = {}, id[8] = {};
    if (!INVENTORY::INVENTORY_GET_GUID_FROM_ITEMID(inv, reinterpret_cast<Any>(zero), 0x7C407083u, 0xF8248DC6u, reinterpret_cast<Any>(id))) return;  // your wallet
    Record r;
    for (int up = 0; up < 8; ++up) {  // and from there to what holds everything
        r = Record{};
        if (!INVENTORY::INVENTORY_GET_INVENTORY_ITEM(inv, reinterpret_cast<Any>(id), reinterpret_cast<Any>(r.b), FALSE)) return;
        if (!(r.u32(0x14) | r.u32(0x18) | r.u32(0x1C) | r.u32(0x20))) break;
        memcpy(id, r.b + 0x14, 16);
    }
    std::map<uint32_t, int> has_;
    std::vector<Record> open{r};
    int looked = 0;
    for (size_t k = 0; k < open.size() && looked < 600; ++k) {
        if (open[k].u32(0x10) == 0x350BCC77u) continue;  // the wardrobe: hundreds of clothes
        const int kids = int(std::min(open[k].u32(0x38), 300u));
        for (int c = 0; c < kids && looked < 600; ++c, ++looked) {
            Record q;
            if (!INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_CHILD(inv, reinterpret_cast<Any>(open[k].b), c, reinterpret_cast<Any>(q.b))) continue;
            has_[q.u32(0x10)] += int(q.u32(0x30));
            if (q.u32(0x38) && open.size() < 200) open.push_back(q);
        }
    }
    const bool same = inv == had_inv;
    if (!same) logf("inventory: %d kinds of things, %d looked at", int(has_.size()), looked);
    int told = 0;
    for (const auto& h : has_) {
        const auto f = had.find(h.first);
        const int before = f == had.end() ? 0 : f->second;
        if ((!same && h.second > 0 && h.second < 100) || (same && before != h.second))
            if (++told < 80) logf("inventory: %08X  %d -> %d", h.first, same ? before : 0, h.second);
    }
    if (same)
        for (const auto& h : had)
            if (!has_.count(h.first)) logf("inventory: %08X  %d -> 0", h.first, h.second);
    had = std::move(has_), had_inv = inv;
}
}  // namespace zombix

// ---- The medic ---------------------------------------------------------------------------------------------------------
bool g_handing = false;
void handed(int rid) {  // they got it across
    const Recruit* r = recruitById(rid);
    const CrewMember* c = withYou(rid, 30.f);
    if (!r || !c) return;
    const MedicInfo& k = kMedic[tradeSkill(*r) - 1];
    if (k.crew > 0.f)
        for (const CrewMember& o : g_crew)
            if (withYou(o.rid, 10.f)) healPed(o.ped, k.crew);
    g_specReady[rid] = now() + uint64_t(k.wait) * 1000;
    static const char* const lines[] = {"Here. Swallow, don't chew.", "For when it hurts. It will.", "Don't ask where I got these.", "One at a time, boss."};
    say(c->ped, pick(lines), 3500);
    notifyf("%s gave you Zombix: it's in your loadout, under Items.", r->name.c_str());
}
void medicTick() {  // on foot, every 250 ms
    static int by = 0;
    static uint64_t since = 0;
    if (g_handing) return;
    const CrewMember* c = readyNear(spec::Medic, 2.5f);
    const Recruit* r = c ? recruitById(c->rid) : nullptr;
    if (!r || zombix::countOf(zombix::g_item) >= kMedic[tradeSkill(*r) - 1].carry) return void(by = 0);  // you have enough
    if (by != c->rid) by = c->rid, since = now();
    if (now() - since < 700) return;  // not in passing
    const int rid = by;
    by = 0;
    g_handing = true;
    post([rid] {
        const int before = zombix::countOf(zombix::g_item);
        const pocket::Answer got = zombix::inventory() == -1 || !zombix::known(zombix::g_item) ? pocket::NotReady : pocket::add(me(), zombix::g_item, 1);
        for (int i = 0; got == pocket::Taken && i < 60 && zombix::countOf(zombix::g_item) <= before; ++i) jobWait(50);
        const int after = zombix::countOf(zombix::g_item);
        g_handing = false;
        logf("zombix: %s, had %d, now %d", pocket::kAnswers[got], before, after);
        if (after > before) return handed(rid);
        static int failed = 0;
        g_specReady[rid] = now() + (++failed < 3 ? 60000 : 3600000);  // nothing came of it: not again and again
        const Recruit* q = recruitById(rid);
        if (q && failed == 1) notifyf("%s couldn't hand you the Zombix.", q->name.c_str());
    });
}

// ---- The mechanic ------------------------------------------------------------------------------------------------------
bool carHurt(const Vehicle& v) { return VEHICLE::GET_VEHICLE_ENGINE_HEALTH(v) < 960.f || VEHICLE::GET_VEHICLE_BODY_HEALTH(v) < 960.f; }
void mechanicTick(const Ped& m) {  // you on foot by your damaged car, and the mechanic there too
    static int by = 0;
    static uint64_t since = 0;
    const bool work = calm() && exists(g_lastCar) && !isDead(g_lastCar) && dist2d(coords(m), coords(g_lastCar)) < 6.f && carHurt(g_lastCar);
    const CrewMember* c = work ? by && withYou(by, 12.f) ? withYou(by, 12.f) : readyNear(spec::Mechanic, 12.f) : nullptr;
    const Recruit* r = c ? recruitById(c->rid) : nullptr;
    if (!r || r->spec != spec::Mechanic) return void(by = 0);
    const MechanicInfo& k = kMechanic[tradeSkill(*r) - 1];
    if (by != c->rid) {
        by = c->rid, since = now();
        say(c->ped, "Give me a moment with that car.", 3500);
    }
    if (now() - since < uint64_t(k.work) * 1000) return;
    logf("mechanic %d: engine %.0f, body %.0f", by, VEHICLE::GET_VEHICLE_ENGINE_HEALTH(g_lastCar), VEHICLE::GET_VEHICLE_BODY_HEALTH(g_lastCar));
    VEHICLE::SET_VEHICLE_FIXED(g_lastCar);
    VEHICLE::SET_VEHICLE_ENGINE_HEALTH(g_lastCar, 1000.f);
    VEHICLE::SET_VEHICLE_BODY_HEALTH(g_lastCar, 1000.f);
    for (int t = 0; t < 8; ++t) VEHICLE::SET_VEHICLE_TYRE_FIXED(g_lastCar, t);
    g_specReady[by] = now() + uint64_t(k.wait) * 1000;
    say(c->ped, "Good as new.", 3500);
    notifyf("%s fixed your car. Again in %s.", r->name.c_str(), mmss(k.wait).c_str());
    by = 0;
}

// ---- The smooth talker -------------------------------------------------------------------------------------------------
int starPrice(int stars) {
    static const int price[] = {0, 300, 800, 2000, 5000, 12000};
    return price[std::clamp(stars, 0, 5)];
}
void talkAway(int rid) {
    const Recruit* r = recruitById(rid);
    const CrewMember* c = withYou(rid, kTalkRange);
    if (!r || !c || r->spec != spec::Talker) return;
    const TalkerInfo& k = kTalker[tradeSkill(*r) - 1];
    const int stars = PLAYER::GET_PLAYER_WANTED_LEVEL(me());
    if (stars < 1) return notifyf("Nobody is looking for you.");
    if (!calm()) return notifyf("Not while the bullets are flying.");
    if (const int left = waitLeft(rid)) return notifyf("%s has called in enough favours for now: %s.", r->name.c_str(), mmss(left).c_str());
    if (stars > k.stars) return notifyf("%d stars is more than %s can talk away (%d).", stars, r->name.c_str(), k.stars);
    if (!pay(starPrice(stars), "smooth talk")) return;
    PLAYER::CLEAR_PLAYER_WANTED_LEVEL(me());
    g_specReady[rid] = now() + uint64_t(k.wait) * 1000;
    say(c->ped, "It was somebody else, officer. I'll send you a fruit basket.", 5000);
    notifyf("%s made a call: nobody is looking for you any more.", r->name.c_str());
    logf("smooth talker: %d stars cleared", stars);
}

// ---- The dealers -------------------------------------------------------------------------------------------------------
uint32_t weaponInHand() {
    alignas(16) uint64_t out[2] = {};
    vh::invoke<uint64_t>(id::GET_CURRENT_PED_WEAPON, me(), out, 0, FALSE);
    return uint32_t(out[0]);
}
// As much as you can carry for this weapon. False when it made no difference: you're full, or it takes none.
bool fillAmmo(uint32_t weapon) {
    const Ped m = me();
    const uint32_t kind = WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON(m, weapon);
    if (!kind) return false;
    alignas(16) int most[4] = {};
    vh::invoke<uint64_t>(id::GET_MAX_AMMO, m, most, weapon);
    const int before = WEAPON::GET_PED_AMMO_BY_TYPE(m, kind);
    if (most[0] > before) WEAPON::SET_PED_AMMO_BY_TYPE(m, kind, most[0], 0);
    const int after = WEAPON::GET_PED_AMMO_BY_TYPE(m, kind);
    logf("ammo for %08X: had %d, now %d of %d", weapon, before, after, most[0]);
    return after > before;
}
const StockInfo* stockOf(uint32_t weapon) {
    for (const StockInfo& s : kStock)
        if (s.hash == weapon) return &s;
    return nullptr;
}
int ammoPrice(uint32_t weapon) {  // a tenth of what the weapon costs
    const StockInfo* s = stockOf(weapon);
    return s ? std::clamp(gearPrice(s->price) / 10, 30, 1500) : 100;
}
// Bought from this dealer before: free from them from then on. Only the ammo costs each time.
bool soldBefore(const Recruit& r, uint32_t weapon) { return std::find(r.sold.begin(), r.sold.end(), weapon) != r.sold.end(); }
void buyStock(int rid, int i) {
    const Recruit* r = recruitById(rid);
    const CrewMember* c = withYou(rid, kTalkRange);
    const StockInfo& s = kStock[i];
    if (!r || !c || r->spec != s.dealer || isDead(me())) return;
    if (tradeSkill(*r) < s.skill) return notifyf("%s can't get hold of that yet.", r->name.c_str());
    const bool again = soldBefore(*r, s.hash);
    const int price = again ? 0 : gearPrice(s.price);
    if (price && !pay(price, "dealer")) return;
    if (!giveGun(me(), s.hash)) {
        if (price) addCash(price, "dealer refund");
        logf("dealer: the game refused %s", s.name);
        return notifyf(price ? "You can't take the %s now. You keep your money." : "You can't take the %s now.", s.name);
    }
    post([rid, i, price, again] {  // it lands some frames later, or not at all: you carry two long guns and two handguns at most
        const StockInfo& g = kStock[i];
        const auto got = [&g] { return WEAPON::HAS_PED_GOT_WEAPON(me(), g.hash, 0, FALSE) || zombix::countOf(g.hash) > 0; };
        for (int k = 0; k < 30 && !got(); ++k) jobWait(50);
        if (!got()) {
            if (price) addCash(price, "dealer refund");
            logf("dealer: %s never arrived", g.name);
            return notifyf(price ? "No room for the %s: you carry two long guns and two handguns at most. You keep your money."
                                 : "No room for the %s: you carry two long guns and two handguns at most.", g.name);
        }
        if (Recruit* d = recruitById(rid); d && !again) d->sold.push_back(g.hash), saveRoster();
        if (again) {  // the gun is free; the ammo for it isn't
            const int ammo = ammoPrice(g.hash);
            const bool broke = g_bank.cash < ammo;
            const bool full = !broke && fillAmmo(g.hash);
            if (full) addCash(-ammo, "ammo");
            if (!PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE)) vh::invoke<void>(id::SET_CURRENT_PED_WEAPON, me(), g.hash, TRUE, 0, FALSE, FALSE, 0);
            logf("dealer: %s again, free; ammo %s", g.name, full ? money(ammo).c_str() : "not bought");
            if (const CrewMember* d = withYou(rid, 60.f)) say(d->ped, "Kept it for you.", 3000);
            return full ? notifyf("%s, yours again for free. All the ammo you can carry: -%s.", g.name, money(ammo).c_str())
                 : broke ? notifyf("%s, yours again for free. Ammo costs %s; you have %s.", g.name, money(ammo).c_str(), money(g_bank.cash).c_str())
                         : notifyf("%s, yours again for free. You already carry all the ammo you can.", g.name);
        }
        fillAmmo(g.hash);
        if (!PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE)) {
            vh::invoke<void>(id::SET_CURRENT_PED_WEAPON, me(), g.hash, TRUE, 0, FALSE, FALSE, 0);
            for (int k = 0; k < 40 && weaponInHand() != g.hash; ++k) jobWait(50);
        }
        logf("dealer: %s for you, in your hand: %08X", g.name, weaponInHand());
        static const char* const lines[] = {"Pleasure doing business.", "You didn't get it from me.", "Looks good on you.", "Point it the other way."};
        if (const CrewMember* d = withYou(rid, 60.f)) say(d->ped, pick(lines), 3500);
        notifyf("%s, with all the ammo you can carry: -%s. From now on it's free from them; only ammo costs.", g.name, money(price).c_str());
    });
}
void buyAmmo(int rid) {
    const Recruit* r = recruitById(rid);
    const CrewMember* c = withYou(rid, kTalkRange);
    if (!r || !c || !hasStock(r->spec)) return;
    const uint32_t w = weaponInHand();
    if (!w) return notifyf("Take the weapon you want ammo for in your hand first.");
    const int price = ammoPrice(w);
    if (g_bank.cash < price) return notifyf("That costs %s; you have %s.", money(price).c_str(), money(g_bank.cash).c_str());
    if (!fillAmmo(w)) return notifyf("You can't carry any more for what you're holding.");
    addCash(-price, "ammo");
    say(c->ped, "Make them count.", 3000);
    notifyf("All the ammo you can carry: -%s.", money(price).c_str());
}

// ---- Every 250 ms -----------------------------------------------------------------------------------------------------
// Who got closer to you since the last look: one message a step, as a whole crew can get there in the same minute.
void loyaltyNews() {
    if (g_loyaltyUp.empty()) return;
    for (int level = kLoyaltyLevels - 1; level > 0; --level) {
        std::string who;
        int n = 0;
        for (const auto& u : g_loyaltyUp)
            if (u.second == level)
                if (const Recruit* r = recruitById(u.first)) ++n, who = r->name;
        if (!n) continue;
        if (n > 1) who += n == 2 ? " and one other" : " and " + std::to_string(n - 1) + " others";
        notifyf("%s: %s. %s", who.c_str(), kLoyalty[level].name, kLoyalty[level].news);
    }
    g_loyaltyUp.clear();
    saveRoster();
}
void specialistTick() {
    loyaltyNews();
    g_facing = 0;
    const Ped m = me();
    zombix::watchTick();
    if (isDead(m)) return;
    if (PED::IS_PED_IN_ANY_VEHICLE(m, FALSE, FALSE, FALSE)) {
        const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(m, FALSE);
        if (v.valid()) g_lastCar = v;
        return;
    }
    medicTick();
    mechanicTick(m);
    // Who you stand in front of and has something to offer. They walk behind you, so turning to them is meant.
    if (!calm() || ENTITY::GET_ENTITY_SPEED(m) > 0.6f) return;
    const Vector3 at = coords(m);
    const float h = heading(m);
    float best = 2.8f;
    for (const CrewMember& c : g_crew) {
        const Recruit* r = recruitById(c.rid);
        if (!r || !(hasStock(r->spec) || r->spec == spec::Talker) || !withYou(c.rid, best)) continue;
        const Vector3 p = coords(c.ped);
        const float d = dist2d(p, at);
        if (d > 0.1f && ((at.x - p.x) * std::sin(h) + (p.y - at.y) * std::cos(h)) / d > 0.82f) best = d, g_facing = c.rid;
    }
}
void drawTag(const Ped& p, const std::string& text, uint32_t colour, const Vector3& from);
// "Medic: Dre" over their head, and how long until they can do it again.
void drawTrades() {
    if (PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE)) return;
    for (const CrewMember& c : g_crew) {
        const Recruit* r = recruitById(c.rid);
        if (!r || r->spec < 0 || !withYou(c.rid, 14.f) || speaks(c.ped)) continue;
        const int left = waitLeft(c.rid);
        drawTag(c.ped, std::string(kSpecs[r->spec].brief) + ": " + r->name.substr(0, r->name.find(' ')) + (left ? "  " + mmss(left) : ""),
                left ? 0x9B8DB8FF : 0x22E5D4FF, coords(me()));
    }
}

// ---- The pages --------------------------------------------------------------------------------------------------------
std::string tradeValue(const Recruit& r) {
    if (r.spec < 0) return loyaltyLevel(r) < 1 ? std::string("once ") + kLoyalty[1].name : "none yet";
    return std::string(kSpecs[r.spec].brief) + ", skill " + std::to_string(tradeSkill(r));
}
std::string loyaltyValue(const Recruit& r) {
    const int l = loyaltyLevel(r);
    if (l + 1 >= kLoyaltyLevels) return kLoyalty[l].name;
    return std::string(kLoyalty[l].name) + "  (" + std::to_string(int(r.loyalty)) + "/" + std::to_string(kLoyalty[l + 1].from) + ")";
}
const char* levelForSkill(int skill) { return kLoyalty[skill + 1].name; }  // 2: Ride or die, 3: Family

Item nodeGated(Item i, node::Id need, double cash);  // pages.h
Item backTo(int page);
std::vector<Item> tradePageItems() {
    std::vector<Item> items;
    const Recruit* r = recruitById(g_memberId);
    if (!r || loyaltyLevel(*r) < 1) return items;
    const int rid = r->id;
    items.push_back(header("A TRADE FOR " + upper(r->name)));
    items.push_back(info("Loyalty", loyaltyValue(*r)));
    for (int s = 0; s < spec::Count; ++s) {
        const SpecInfo& k = kSpecs[s];
        const std::string d = std::string(k.text) + " Skill 1: " + k.skill[0] + ". 2: " + k.skill[1] + ". 3: " + k.skill[2] + ".";
        const Item it = action(k.name, d, [rid, s] {
            learnTrade(rid, s);
            if (const Recruit* q = recruitById(rid); q && q->spec == s) g_page = PageMember;
        }, money(k.cost));
        items.push_back(r->spec == s ? owned(it, "their trade") : nodeGated(it, k.need, k.cost));
    }
    items.push_back(backTo(PageMember));
    return items;
}

std::vector<Item> talkPageItems() {
    const Recruit* r = recruitById(g_talkTo);
    if (!r || r->spec < 0 || !withYou(g_talkTo, kTalkRange)) return {};
    std::vector<Item> items;
    const SpecInfo& k = kSpecs[r->spec];
    const int rid = r->id, skill = tradeSkill(*r), left = waitLeft(rid);
    items.push_back(header(upper(r->name)));
    items.push_back(info(k.name, "skill " + std::to_string(skill) + "/3"));
    if (skill < 3) items.push_back(info("Next skill", std::string("once ") + levelForSkill(skill + 1)));
    if (hasStock(r->spec)) {
        items.push_back(info("Your money", money(g_bank.cash)));
        if (const uint32_t w = weaponInHand()) {
            const StockInfo* held = stockOf(w);
            items.push_back(nodeGated(action("Ammo", std::string("All you can carry for ") + (held ? std::string("the ") + held->name : std::string("what you're holding")) + ".",
                                             [rid] { buyAmmo(rid); }, money(ammoPrice(w))), node::None, ammoPrice(w)));
        }
        for (int i = 0; i < kStockCount; ++i) {
            const StockInfo& s = kStock[i];
            if (s.dealer != r->spec) continue;
            const bool again = soldBefore(*r, s.hash);
            const int price = gearPrice(s.price), ammo = ammoPrice(s.hash);
            Item it = again ? action(s.name, "Bought from " + r->name + " before: free whenever you want it. Only the ammo costs: " + money(ammo) + ".",
                                     [rid, i] { buyStock(rid, i); }, "free, ammo " + money(ammo))
                            : action(s.name, "For yourself, with all the ammo you can carry. Pay once: after that " + r->name + " gives it to you for free; only ammo costs.",
                                     [rid, i] { buyStock(rid, i); }, money(price));
            if (again) it.mark = Item::Owned;
            if (skill < s.skill) {
                it.mark = Item::Locked;
                it.value = std::string("once ") + levelForSkill(s.skill);
                it.desc = "LOCKED. The longer " + r->name + " walks with you, the better they know who to call. This one comes at skill " + std::to_string(s.skill) + ".";
            } else if (!again) {
                it = nodeGated(it, node::None, price);
            }
            items.push_back(it);
        }
    } else if (r->spec == spec::Talker) {
        const int stars = PLAYER::GET_PLAYER_WANTED_LEVEL(me());
        items.push_back(nodeGated(action("Make the stars go away", "Up to " + std::to_string(kTalker[skill - 1].stars) +
                                                                       " stars, not during a fight. Costs more the more they want you.",
                                         [rid] { talkAway(rid); }, left ? "in " + mmss(left) : stars ? money(starPrice(stars)) : std::string("no stars")),
                                  node::None, left ? 0 : starPrice(stars)));
    } else {
        items.push_back(action("What they do for you", std::string(k.how) + " Now: " + k.skill[skill - 1] + ".", readOnly, left ? "in " + mmss(left) : "ready"));
    }
    items.push_back(action("Their page", "Loyalty, level, gear and orders.", [rid] { g_memberId = rid, g_page = PageMember; }));
    items.push_back(action("Main menu", "The rest of the menu.", [] { g_page = PageMain; }));
    return items;
}

void talkMenu(int rid) {  // asked in a talk: the same page as the menu key gives
    if (!withYou(rid, kTalkRange)) return;
    g_talkTo = rid, g_page = PageTalk, g_gangPage = -1, g_sel = -1;
    g_menuOpen = true, g_enterFrom = now() + 400;
}
void specialistRows(std::vector<Item>& items) {  // on the main menu: at hand without turning to them
    for (const CrewMember& c : g_crew) {
        const Recruit* r = c.deadAt ? nullptr : recruitById(c.rid);
        if (!r || r->spec < 0) continue;
        const int rid = r->id, left = waitLeft(rid);
        items.push_back(action(r->name, std::string(kSpecs[r->spec].how) + " Enter: talk to them.", [rid] {
            if (!withYou(rid, kTalkRange)) return notifyf("Too far away: wait until they're with you.");
            g_talkTo = rid, g_page = PageTalk;
        }, std::string(kSpecs[r->spec].brief) + (left ? "  " + mmss(left) : "")));
    }
}
