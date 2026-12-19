// Districts, heat, street cred you can lose, what a turf earns and what things cost. Part of turfwar.cpp (included
// inside its namespace, after the bank).
#pragma once

int guardsPosted(const std::string& turf);  // crew code, later
int wholeGangXp(int xp);                    // the same: for guards and reserves, returns how many got it

// Big words across the top of the screen, for the moments that count (drawn by drawBanner, boss.h).
struct Banner {
    std::string title, sub;
    uint32_t colour = 0x22E5D4FF;
    uint64_t from = 0, until = 0;
} g_banner;
void banner(const std::string& title, const std::string& sub, uint32_t colour = 0x22E5D4FF, int ms = 7000) {
    g_banner.title = title, g_banner.sub = sub, g_banner.colour = colour;
    g_banner.from = now(), g_banner.until = now() + uint64_t(ms);
}
std::string upper(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = char(c - 32);
    return s;
}

// ---- The board ----------------------------------------------------------------------------------------------------
void saveBoard() {
    std::wstring all = L"version=7";
    all += L'\0';
    for (int i = 0; i < node::Count; ++i)
        if (g_board[i]) all += widen(kNodes[i].key) + L"=1", all += L'\0';
    all += L'\0';
    WritePrivateProfileSectionW(L"board", all.c_str(), (g_dataDir + L"\\save.ini").c_str());
}
void grantNode(node::Id n) {  // with everything it needs
    for (; n != node::None && !g_board[n]; n = kNodes[n].need) g_board[n] = true;
}
void loadBoard() {
    const std::wstring save = g_dataDir + L"\\save.ini";
    for (int i = 0; i < node::Count; ++i) g_board[i] = iniInt(save, L"board", widen(kNodes[i].key).c_str(), 0) != 0;
    for (int i = 0; i < node::Count; ++i)  // a step that was put in later, under what you had already: yours too
        if (g_board[i]) grantNode(kNodes[i].need);
}
int nodesOwned(int branch = -1) {
    int n = 0;
    for (int i = 0; i < node::Count; ++i) n += g_board[i] && (branch < 0 || kNodes[i].branch == branch);
    return n;
}
int nodesIn(int branch) {
    int n = 0;
    for (const NodeInfo& k : kNodes) n += k.branch == branch;
    return n;
}
void buyNode(node::Id n) {
    const NodeInfo& k = kNodes[n];
    if (g_board[n]) return;
    if (!has(k.need)) return notifyf("%s first needs %s.", k.name, kNodes[k.need].name);
    if (g_bank.cred < k.cred) return notifyf("%s costs %d street cred; you have %d.", k.name, k.cred, g_bank.cred);
    g_bank.cred -= k.cred;
    g_board[n] = true;
    saveBoard();
    saveBank(0);
    logf("board: %s for %d cred, %d left", k.key, k.cred, g_bank.cred);
    notifyf("Unlocked: %s. %s", k.name, k.text);
}

// ---- Districts ----------------------------------------------------------------------------------------------------
District* districtOf(const Turf& t) { return t.district >= 0 && t.district < int(g_districts.size()) ? &g_districts[size_t(t.district)] : nullptr; }
float turfValue(const Turf& t) {
    const District* d = districtOf(t);
    return d ? d->value : 1.f;
}
// Who has the most turfs in a district. Safe turfs don't count.
struct Power {
    std::string top;       // owner with the most; empty: nobody owns anything here
    int held = 0, of = 0;  // how many, of how many
    int tied = 0;          // how many owners have that many: 1 = a clear upper hand
    bool boss() const { return held > 0 && held == of; }
};
Power powerIn(int district) {
    Power p;
    std::map<std::string, int> count;
    for (const Turf& t : g_turfs) {
        if (t.district != district || t.safe) continue;
        ++p.of;
        if (t.owner == kPlayerId || gangById(t.owner)) ++count[t.owner];
    }
    for (const auto& c : count)
        if (c.second > p.held) p.held = c.second, p.top = c.first, p.tied = 1;
        else if (c.second == p.held) ++p.tied;
    return p;
}
std::string powerWord(const Power& p) {
    return p.held == 0 ? "Nobody's" : p.boss() ? "Absolute boss" : p.tied > 1 ? "Contested" : "Upper hand";
}
std::string powerName(const Power& p) {  // short, for the right side of a row
    if (p.held == 0) return "free for the taking";
    if (p.tied > 1) return std::to_string(p.tied) + " gangs with " + std::to_string(p.held) + " each";
    const std::string who = p.top == kPlayerId ? "you" : ownerName(p.top);
    return p.boss() ? who : who + "  " + std::to_string(p.held) + "/" + std::to_string(p.of);
}
std::string powerLine(const Power& p) {  // a whole line
    if (p.boss()) return "Absolute boss: " + powerName(p) + ", every turf";
    if (p.held && p.tied == 1) return "Upper hand: " + (p.top == kPlayerId ? std::string("you") : ownerName(p.top)) + ", " + std::to_string(p.held) + " of " + std::to_string(p.of) + " turfs";
    return powerWord(p) + ": " + powerName(p);
}

float perkPower(perk::Id p) { return g_perkPower[p]; }

const char* heatName(float h) { return h >= 80.f ? "Boiling" : h >= 60.f ? "Hot" : h >= 35.f ? "Warm" : h >= 12.f ? "Simmering" : "Quiet"; }
uint32_t heatColour(float h) { return h >= 70.f ? 0xFF4747FF : h >= 35.f ? 0xFF8C42FF : 0x22E5D4FF; }
constexpr float kLandmarkHeat = 60.f;  // with your landmark up it doesn't get hotter than this
constexpr float kLabHeat = 60.f;  // from here on a drug lab can blow up
constexpr float kReclaimHeat = 70.f;  // a district you run this hot: its old owners come for all of it

void addHeat(int district, float v) {
    if (district < 0 || district >= int(g_districts.size())) return;
    District& d = g_districts[size_t(district)];
    const float before = d.heat;
    d.heat = std::clamp(d.heat + v, 0.f, d.boss && d.landmark ? kLandmarkHeat : 100.f);
    if (d.boss && before < kReclaimHeat && d.heat >= kReclaimHeat)
        notifyf("%s is about to blow: its old owners are getting together. Cool it down, or get ready.", d.name.c_str());
}

const HouseRule& ruleOf(const District* d) { return kRules[d && d->boss ? d->rule : 0]; }
int respectLevel(const District& d) {
    int l = 0;
    for (int i = 0; i < kRespectLevels; ++i)
        if (d.respect >= kRespect[i].from) l = i;
    return l;
}
// What the neighbourhood thinks of you only grows while you run it, and half as fast from Boss of the block on. Returns
// what it became.
float addRespect(int district, float v, const char* why) {
    if (district < 0 || district >= int(g_districts.size())) return 0.f;
    District& d = g_districts[size_t(district)];
    if (v > 0.f && !d.boss) return 0.f;
    if (v > 0.f && d.respect >= 60.f) v *= 0.5f;
    const int before = respectLevel(d);
    d.respect = std::clamp(d.respect + v, 0.f, 100.f);
    if (std::fabs(v) >= 1.f) logf("respect in %s %+.0f (%s) -> %.0f", d.name.c_str(), v, why, d.respect);
    const int after = respectLevel(d);
    if (after > before) {
        const RespectLevel& l = kRespect[after];
        banner(upper(l.name), d.name + ": " + l.unlock);
        notifyf("%s: %s. %s: %s.", d.name.c_str(), l.name, l.unlock, l.text);
    } else if (after < before) {
        notifyf("People in %s think less of you now: %s. %s is gone.", d.name.c_str(), kRespect[after].name, kRespect[before].unlock);
    }
    return v;
}

// Who runs what, after a turf changed hands. loud: say it, and pay (not at the start of a game).
void updateDistricts(bool loud) {
    for (District& d : g_districts) d.need = d.held = d.turfs = 0, d.landmark = false;
    for (const Turf& t : g_turfs)
        if (District* d = districtOf(t)) {
            ++d->turfs;
            for (const Piece& p : t.pieces) d->landmark = d->landmark || p.kind >= kLandmarkPiece;
            if (t.safe) continue;
            ++d->need;
            d->held += t.owner == kPlayerId;
        }
    g_bosses = 0;
    int count[perk::Count] = {};
    for (District& d : g_districts) {
        const bool was = d.boss;
        d.boss = d.need >= 3 && d.held == d.need;
        if (d.boss) ++g_bosses, ++count[d.perk];
        if (!loud || was == d.boss) continue;
        if (d.boss) {
            notifyf("YOU RUN %s! %s: %s. But everyone you threw out wants it back.", d.name.c_str(), kPerks[d.perk].name, kPerks[d.perk].text);
            banner("YOU RUN " + upper(d.name), std::string(kPerks[d.perk].name) + ": " + kPerks[d.perk].text);
            d.heat = std::max(d.heat, 40.f);
            if (!d.paid) {
                d.paid = true;
                const double cash = std::floor(250.0 * d.need * double(d.value));
                const int cred = addCred(10 * d.need, "district");
                addCash(cash, "district");
                notifyf("The whole of %s pays its respects: +%d cred, +%s.", d.name.c_str(), cred, money(cash).c_str());
            }
        } else {
            const int lost = loseCred(20, "district lost");
            d.respect *= 0.5f;
            banner(upper(d.name) + " IS LOST", "Take back every turf to run it again", 0xFF4747FF);
            notifyf("You no longer run %s. %s is gone%s.", d.name.c_str(), kPerks[d.perk].name,
                    lost ? (", and " + std::to_string(lost) + " street cred with it").c_str() : "");
        }
        logf("district %s: %s", d.name.c_str(), d.boss ? "yours" : "lost");
    }
    for (int i = 0; i < perk::Count; ++i) g_perkPower[i] = count[i] == 0 ? 0.f : std::min(2.f, 0.5f + 0.5f * float(count[i]));
}

// ---- Prices -------------------------------------------------------------------------------------------------------
float bestRacket(racket::Id kind) {  // the level of your best one
    int best = 0;
    for (const Turf& t : g_turfs)
        if (t.owner == kPlayerId)
            for (const RacketSlot& s : t.rackets)
                if (s.kind == kind && s.shut == 0) best = std::max(best, s.level);
    return float(best);
}
int gearPrice(int price) {  // weapons and vests
    float f = has(node::BulkDeals) ? 0.75f : 1.f;
    f *= 1.f - 0.20f * perkPower(perk::BlackMarket);
    f *= 1.f - 0.06f * bestRacket(racket::Workshop);
    return int(std::lround(float(price) * f / 5.f)) * 5;
}
int buildPrice(const Turf& t, float price) {  // rackets, security, stash and base pieces
    float f = turfValue(t) * g_eco.priceShare * (1.f - 0.15f * perkPower(perk::Builders));
    if (has(node::Legend)) f *= 0.9f;
    return std::max(10, int(std::lround(price * f / 10.f)) * 10);
}
// The next level (a money racket: size) of this racket on this turf. Every further turf with the same kind makes a new one 15%
// dearer.
int racketPrice(const Turf& t, int kind, int toLevel) {
    const int l = std::clamp(toLevel, 1, kRacketLevels) - 1;
    float f = kRackets[kind].money ? kRoomCost[l] : kLevelCost[l];
    if (toLevel <= 1) {
        int same = 0;
        for (const Turf& o : g_turfs)
            if (o.owner == kPlayerId)
                for (const RacketSlot& s : o.rackets) same += s.kind == kind;
        f *= 1.f + 0.15f * float(std::min(same, 20));
    }
    return buildPrice(t, float(kRackets[kind].cost) * f);
}
int unitPrice(const Turf& t, int unit) { return buildPrice(t, float(kUnits[unit].cost)); }

std::string lowerFirst(std::string s) {  // in the middle of a sentence
    if (s.rfind("The ", 0) == 0) s = s.substr(4);
    if (!s.empty() && s[0] >= 'A' && s[0] <= 'Z') s[0] = char(s[0] + 32);
    return s;
}
// ---- The equipment of a money racket -----------------------------------------------------------------------------------
int unitsPlaced(const Turf& t, int kind) {
    int n = 0;
    for (const Piece& p : t.pieces) n += isUnit(p.kind) && kUnits[p.kind - kUnitPiece].racket == kind;
    return n;
}
int unitKinds(const Turf& t, int kind) {
    unsigned tiers = 0;
    for (const Piece& p : t.pieces)
        if (isUnit(p.kind) && kUnits[p.kind - kUnitPiece].racket == kind) tiers |= 1u << kUnits[p.kind - kUnitPiece].tier;
    int n = 0;
    for (; tiers; tiers >>= 1) n += tiers & 1u;
    return n;
}
float varietyBonus(const Turf& t, int kind) { return (kind == racket::DrugLab ? kLabVariety : kVariety) * float(std::max(0, unitKinds(t, kind) - 1)); }
float unitIncome(const Turf& t, int kind) {
    float v = 0.f;
    for (const Piece& p : t.pieces)
        if (isUnit(p.kind) && kUnits[p.kind - kUnitPiece].racket == kind) v += kUnits[p.kind - kUnitPiece].income;
    return v * (1.f + varietyBonus(t, kind));
}

// ---- Income -------------------------------------------------------------------------------------------------------
int g_hour = 12;  // the game's clock
int racketSlots() { return has(node::SecondRacket) ? 2 : 1; }
bool mine(const Turf& t) { return t.owner == kPlayerId; }
float bossBonus() { return has(node::Kingpin) ? 0.5f : 0.25f; }

// ---- The trade: what your grow houses, labs, presses and docks make sells on your own streets for more (roots.h works it
// out every minute). What the streets can't take goes to wholesale: for nothing extra, or more through a fence.
bool productRacket(int kind) { return kind == racket::GrowHouse || kind == racket::DrugLab || kind == racket::Press || kind == racket::Dock; }
struct Trade {
    float made = 0.f, room = 0.f, sold = 0.f;  // $ a minute, before the trade's own share
    float share = 0.f;                         // of what is made, what sells on your streets
    bool fence = false;                        // a fence does business on a turf of yours
} g_trade;
bool rightBuilding(const Turf& t, int kind);  // spots.h
float wholesalePrice() { return has(node::Wholesale) ? (g_trade.fence ? 0.5f : 0.25f) : g_trade.fence ? kFencePrice : 0.f; }
float tradeBonus() { return kStreetPrice * g_trade.share + wholesalePrice() * (1.f - g_trade.share); }
bool fits(const Turf& t, int kind) { return !t.fits || (t.fits >> kind & 1u); }

// $ a minute. AVERAGE: over a day, and with what is paid out now and then: the den and the dock have nothing in between.
// TRADE: with what the trade adds to a grow house, lab, press or dock.
float racketRate(const Turf& t, const RacketSlot& s, bool average = false, bool trade = true) {
    if (s.kind < 0 || (s.shut > 0 && !average)) return 0.f;
    const Racket& r = kRackets[s.kind];
    float v = r.money ? unitIncome(t, s.kind) : r.income;
    if (!average && (s.kind == racket::Bingo || s.kind == racket::Dock)) return 0.f;
    if (s.kind == racket::Dock) v *= 1.25f;
    if (s.kind == racket::Insurance) v += 2.f * float(guardsPosted(t.name));
    if (s.kind == racket::BackRoom) v *= average ? 1.4f : g_hour >= 20 || g_hour < 6 ? 2.f : 1.f;
    if (s.kind == racket::Crypto && !average) v *= s.rate;
    if (!r.money) v *= kLevelIncome[std::clamp(s.level, 0, kRacketLevels)];
    v *= turfValue(t) * g_eco.racketShare;
    v *= 1.f + 0.15f * perkPower(perk::Smugglers);
    if (s.kind != racket::Laundromat && t.district >= 0) {
        int wash = 0;
        for (const Turf& o : g_turfs)
            if (o.district == t.district && mine(o))
                for (const RacketSlot& l : o.rackets)
                    if (l.kind == racket::Laundromat) wash = std::max(wash, l.level);
        v *= 1.f + 0.08f * float(wash);
    }
    if (s.kind == t.op) v *= 1.f + kOpBonus;  // the game's own operation was there: its customers stay
    if (rightBuilding(t, s.kind)) v *= 1.f + kRightBuilding;  // set up in the building that suits it (spots.h)
    if (trade && productRacket(s.kind)) v *= 1.f + tradeBonus();
    return v;
}
// What rivals see there: what its money rackets make on average, and half of what sells on its corners.
float moneyLure(const Turf& t) {
    float v = t.streetLure;
    for (const RacketSlot& s : t.rackets)
        if (s.kind >= 0 && kRackets[s.kind].money) v += racketRate(t, s, true);
    return has(node::HiddenRooms) ? v * 0.5f : v;
}
const char* lureWord(float v) { return v < 5.f ? "Hardly any" : v < 30.f ? "Some" : v < 80.f ? "High" : v < 160.f ? "Very high" : "They dream of it"; }
int coverDefence(const Turf& t) {
    int n = 0;
    for (const Piece& p : t.pieces) n += isPiece(p.kind) ? kPieces[p.kind].defence : 0;
    return std::min(n, kMaxCover);
}
int comfortPieces(const Turf& t) {
    int n = 0;
    for (const Piece& p : t.pieces) n += isPiece(p.kind) && kPieces[p.kind].group == Comfort;
    return std::min(n, kMaxComfort);
}
int rootStep(const Turf& t) {
    int s = 0;
    for (int i = 0; i < kRootSteps; ++i)
        if (t.roots >= kRoots[i].from) s = i;
    return s;
}
// $ a minute of product a turf of yours can sell: a strip or the nightlife, for every business there.
float streetRoom(const Turf& t) {
    if (!mine(t) || t.safe || (t.type != ttype::Strip && t.type != ttype::Nightlife)) return 0.f;
    return kStreetRoom * float(t.shops) * turfValue(t) * g_eco.racketShare * kRoots[rootStep(t)].own * (has(node::CornerBoys) ? 1.5f : 1.f);
}
// Protection: every business there pays. An average turf has four; a street of homes pays 0.6 of that, a busy one up to 1.8.
float shopShare(const Turf& t) { return 0.6f + 0.1f * float(std::clamp(t.shops, 0, 12)); }
float turfRate(const Turf& t) {  // everything it brings in, $ a minute
    if (t.safe) return g_eco.turfIncome * g_eco.safeShare;
    const District* d = districtOf(t);
    const RootStep& root = kRoots[rootStep(t)];
    float v = g_eco.turfIncome * turfValue(t) * root.own * shopShare(t);
    if (d && d->boss) v *= 1.f + bossBonus() + (d->landmark ? 0.1f : 0.f);
    else if (d && d->need >= 3 && 2 * d->held >= d->need) v *= 1.1f;  // half of it: a foothold
    v *= 1.f + 0.15f * perkPower(perk::Nightlife) + 0.02f * float(comfortPieces(t));
    for (const RacketSlot& s : t.rackets) v += racketRate(t, s) * root.rackets;
    v *= ruleOf(d).income * (1.f + leaderIncome(t));
    if (d && d->heat >= 80.f) v *= 0.8f;  // people stay indoors
    if (now() < t.goodwillUntil) v *= 1.1f;  // you helped one of its businesses out (shopkeep.h)
    if (now() < t.robbedUntil) v *= 0.75f;   // a rival held one up (robbery.h)
    return v;
}
float stashRoom(const Turf& t) {
    float rate = std::max(1.f, turfRate(t));
    for (const RacketSlot& s : t.rackets)
        if (s.kind == racket::Bingo) rate += racketRate(t, s, true);  // its pots go in there too
    return rate * g_eco.stashMinutes * kVaults[t.vault].minutes;
}
float totalRate() {
    float v = 0.f;
    for (const Turf& t : g_turfs)
        if (mine(t)) v += turfRate(t);
    return v;
}
int turfDefence(const Turf& t) { return kSecurity[t.security].defence + coverDefence(t) + ruleOf(districtOf(t)).defence + kRoots[rootStep(t)].defence; }

// ---- Once a minute: heat and what the rackets get up to -----------------------------------------------------------
bool underAttack(int turf);
void districtMinute() {
    std::vector<float> change(g_districts.size(), 0.f);
    std::vector<bool> present(g_districts.size(), false);
    int radio[3] = {};
    for (Turf& t : g_turfs) {
        if (!mine(t)) continue;
        const bool hit = underAttack(int(&t - g_turfs.data()));
        if (t.district >= 0) present[size_t(t.district)] = true;
        for (RacketSlot& s : t.rackets) {
            if (s.kind < 0) continue;
            const Racket& r = kRackets[s.kind];
            if (s.shut > 0) {
                if (--s.shut == 0) notifyf("%s in %s is open again.", r.name, t.name.c_str());
                continue;
            }
            if (t.district >= 0)  // next to a police station it shows half again as much
                change[size_t(t.district)] += r.heat * (r.money ? float(unitsPlaced(t, s.kind)) : 1.f + 0.5f * float(s.level - 1)) *
                                              (r.heat > 0.f ? g_eco.heatShare * (t.hot ? 1.5f : 1.f) : 1.f);
            if (hit) continue;
            s.clock += 1.f;
            const District* d = districtOf(t);
            const bool running = !r.money || unitsPlaced(t, s.kind) > 0;
            if (s.kind == racket::Bingo && s.clock >= 10.f) {
                s.clock = 0.f;
                const float pot = std::min(std::floor(frand(0.f, 2.f) * 10.f * racketRate(t, s, true)), std::max(0.f, stashRoom(t) - t.stash));  // what fits
                t.stash += pot;
                logf("gambling den in %s: %.0f", t.name.c_str(), pot);
            } else if (s.kind == racket::Dock && s.clock >= 12.f && !s.waiting && running) {
                s.waiting = true;
                notifyf("A boat is in at the dock in %s. %s", t.name.c_str(), rootStep(t) > 0 || has(node::Bagman) ? "What it brought is on its way to you." : "Come and get what it brought.");
            } else if (s.kind == racket::Crypto && s.clock >= 10.f) {
                s.clock = 0.f;
                s.rate = frand(0.2f, 1.8f);
            } else if (s.kind == racket::DrugLab && running && d && d->heat >= kLabHeat && irand(100) < 2) {
                s.shut = 10;
                notifyf("The lab in %s blew up! Shut for 10 minutes. It can happen again as long as %s is hot (%.0f, safe under %.0f).", t.name.c_str(), d->name.c_str(), d->heat, kLabHeat);
            } else if (s.kind == racket::Radio) {
                for (int k = 0, l = s.level; k < 3; ++k)  // the best three
                    if (l > radio[k]) std::swap(l, radio[k]);
            }
        }
    }
    static int radioClock = 0;
    const int listeners = radio[0] + radio[1] + radio[2];
    if (listeners && ++radioClock >= 15) {
        radioClock = 0;
        notifyf("Your name on the radio: +%d street cred.", addCred(listeners, "radio"));
    }
    if (const int l = int(bestRacket(racket::FightClub))) wholeGangXp(l);
    const float cool = 0.5f * (has(node::CityFixer) ? 1.6f : 1.f) * (1.f + 0.5f * perkPower(perk::Quiet));
    for (size_t i = 0; i < g_districts.size(); ++i) {
        District& d = g_districts[i];
        float c = change[i] - cool;
        // A district you run never goes quiet: the ones you threw out keep stirring. Spread over all you run.
        if (d.boss) c += (0.5f + 0.8f / float(1 + std::max(1, g_bosses))) * g_eco.heatShare + ruleOf(&d).heat;
        if (d.heat <= 0.f && c <= 0.f) continue;
        const float floor = d.boss ? std::min(20.f, d.heat) : 0.f;
        addHeat(int(i), std::max(c, floor - d.heat));
    }
}

// Paying the right people in a district, from anywhere: 30 less heat.
int palmPrice(const District& d) {
    const float p = 300.f * float(std::max(1, d.held)) * d.value * g_eco.priceShare * (has(node::CityFixer) ? 0.5f : 1.f);
    return std::max(50, int(std::lround(p / 10.f)) * 10);
}
void greasePalms(int district) {
    District& d = g_districts[size_t(district)];
    if (d.heat < 5.f) return notifyf("%s is quiet already.", d.name.c_str());
    const int price = palmPrice(d);
    if (g_bank.cash < price) return notifyf("The right people in %s want %s.", d.name.c_str(), money(price).c_str());
    addCash(-price, "palms");
    addHeat(district, -30.f);
    notifyf("Palms greased: %s is %s now.", d.name.c_str(), heatName(d.heat));
}
