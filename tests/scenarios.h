// What the sim plays. Part of sim.cpp.
#pragma once
static void conquer(int ti, double limit = 600) {
    go(g_turfs[size_t(ti)].center);
    g_warCooldown.clear();
    if (!g_war.on && g_turfs[size_t(ti)].owner != kPlayerId) startWar(ti);
    if (!fight(limit)) bad("a war that never ends"), endWar(false, "sim");
}
static void conquerDistrict(const std::string& name) {
    const int d = districtIndex(name, false);
    for (size_t i = 0; i < g_turfs.size(); ++i)
        if (g_turfs[i].district == d && !g_turfs[i].safe && !mine(g_turfs[i])) conquer(int(i));
}
static void calmDown() {  // no attacks while something else is tested
    g_nextAttackRoll = g_simTime + 3600000ull * 24;
}

// A save from 0.5.0: does everything come along?
static void sMigrate() {
    run(8);
    dump("loaded");
    for (int i = 0; i < node::Count; ++i) if (g_board[i]) printf("  open: %s\n", kNodes[i].name);
    for (auto& r : g_roster) printf("  %s, %s, %s, weapon %d vest %d\n", r.name.c_str(), kTiers[r.tier].name, r.post.c_str(), r.weapon, r.vest);
    for (auto& t : g_turfs) if (mine(t)) printf("  turf %s (%s) stash %.0f\n", t.name.c_str(), g_districts[size_t(t.district)].name.c_str(), t.stash);
    for (auto& t : g_turfs)
        for (auto& s : t.rackets) if (s.kind >= 0) {
            int waiting = 0;
            for (auto& u : t.stored) waiting += u.second;
            printf("  racket %s in %s: level %d, %d pieces of equipment, %d to put down, %.1f a minute\n", kRackets[s.kind].key, t.name.c_str(), s.level, unitsPlaced(t, s.kind), waiting, racketRate(t, s, true));
        }
    for (auto& d : g_districts) if (d.turfs == 0 || d.need < 3) printf("  small district %s %d/%d\n", d.name.c_str(), d.need, d.turfs);
    CHECK(g_turfs.size() >= 142);
    CHECK(g_districts.size() >= 28);
}

// A text table like the game's, to lend labels from.
static const int kWordsFn = 1;
static void* g_fakeVtable[2] = {nullptr, const_cast<int*>(&kWordsFn)};
static std::map<uint32_t, labels::Entry> g_fakeTexts;
static int g_fakeLock = 0;
static bool g_fakeCrash = false;
static void fakeTable() {
    g_fakeTexts.clear();
    for (const auto& l : labels::g_lent) g_fakeTexts[joaat(l.label)] = {g_fakeVtable, "the game's words"};
}
static std::string fakeText(labels::Which w) { return const_cast<const char*>(g_fakeTexts[joaat(labels::g_lent[w].label)].words); }
static void useFakeTable() {
    fakeTable();
    labels::g_game.textLock = &g_fakeLock;
    labels::g_game.lock = [](void* l) { ++*static_cast<int*>(l); };
    labels::g_game.unlock = [](void* l) { --*static_cast<int*>(l); };
    labels::g_game.find = [](uint64_t*, uint32_t label, bool, void*) -> labels::Entry* {
        if (g_fakeLock != 1) bad("looked up a text without the lock");
        if (g_fakeCrash) *reinterpret_cast<volatile int*>(8) = 1;
        const auto it = g_fakeTexts.find(label);
        return it == g_fakeTexts.end() ? nullptr : &it->second;
    };
    labels::g_game.getWords = g_fakeVtable[1];
    labels::g_state = labels::State::Ready;
}
static void sLabels() {
    using namespace labels;
    const std::string own = "the game's words";
    CHECK(joaat("INTERACT_GREET") == 0x914B67CFu);
    name(FavourIcon, 5, "Dre Pike wants a word with you");
    CHECK(fakeText(FavourIcon) == "Dre Pike wants a word with you" && fakeText(AttackIcon) == own);
    name(AttackIcon, 6, "Raid on Supermarket Row");
    CHECK(fakeText(AttackIcon) == "Raid on Supermarket Row");
    name(FavourIcon, 7, "Carmen Brooks wants a word with you");
    CHECK(fakeText(FavourIcon) == "Carmen Brooks wants a word with you");
    fakeTable();  // a save is loaded: the game's own again, and ours a second later
    g_simTime += 1100;
    name(FavourIcon, 7, "Carmen Brooks wants a word with you");
    CHECK(fakeText(FavourIcon) == "Carmen Brooks wants a word with you");
    name(FavourIcon, 0, ""), name(AttackIcon, 0, "");
    CHECK(fakeText(FavourIcon) == own && fakeText(AttackIcon) == own);
    g_fakeTexts.clear();  // no such text in this game
    name(FavourIcon, 8, "Nobody");
    CHECK(g_state == State::Ready && !g_lent[FavourIcon].ours);
    fakeTable();
    g_fakeCrash = true;
    name(AttackIcon, 9, "Nobody");
    CHECK(g_state == State::Off && g_fakeLock == 0);
    g_fakeCrash = false;
    useFakeTable();
}

// From nothing to the boss of Key Lento, and everything a boss gets.
static void sBoss() {
    run(5);
    calmDown();
    for (int i = 0; i < 400 && labels::g_state == labels::State::Searching; ++i) run(1);
    CHECK(labels::g_state == labels::State::Off);  // this program is not the game
    useFakeTable();
    sLabels();
    for (const Recruit& r : g_roster) CHECK(nameSays(r.name) == 0 || (nameSays(r.name) > 0) == isWoman(r.model));
    g_playerDps = 150;
    g_bank.cash = 600000, g_bank.cred = g_bank.lifetime = 20000;
    for (int r = 0; r < 6; ++r) for (int n = 0; n < node::Count; ++n) if (!g_board[n]) buyNode(node::Id(n));
    CHECK(nodesOwned() == node::Count);
    const int dk = districtIndex("Key Lento", false);
    District& d = g_districts[size_t(dk)];
    conquerDistrict("Key Lento");
    CHECK(d.boss);
    CHECK(d.paid);
    CHECK(d.heat >= 35);
    dump("boss");
    calmDown();
    const int ti = turfNamed("Marina");
    Turf& t = g_turfs[size_t(ti)];
    go(t.center);
    CHECK(managed(turfAt(ME().pos)));
    const float before = turfRate(t);
    openRacket(size_t(ti), racket::Dock);
    ME().h = 2.f;
    openRacket(size_t(ti), racket::DrugLab);
    ME().h = 3.f;
    openRacket(size_t(ti), racket::Press);  // no room
    CHECK(racketCount(t) == 2);
    CHECK(turfRate(t) > before);
    CHECK(unitsPlaced(t, racket::DrugLab) == 1 && unitsPlaced(t, racket::Dock) == 1);  // the first one comes with it
    const auto putUnits = [&](int slot, int n) {  // round and round the turf, out of each other's way
        const float a = float(R() % 628) / 100.f, out = rf(4, 40);
        go(vec(t.center.x + std::cos(a) * out, t.center.y + std::sin(a) * out, t.center.z));
        buyUnit(size_t(ti), slot, unitOf(t.rackets[slot].kind, n % kGearTiers + 1));
    };
    for (int n = 0; n < 40; ++n) putUnits(1, n);
    CHECK(unitsPlaced(t, racket::DrugLab) == kRoom[1]);  // full
    const float lab1 = racketRate(t, t.rackets[1], true);
    for (int l = 0; l < 5; ++l) upgradeRacket(size_t(ti), 1), buySecurity(size_t(ti)), buyVault(size_t(ti));
    CHECK(t.rackets[1].level == kRacketLevels && t.security == 3 && t.vault == 2);
    CHECK(racketRate(t, t.rackets[1], true) == lab1);  // room alone makes nothing
    for (int n = 0; n < 120; ++n) putUnits(1, n);
    CHECK(unitsPlaced(t, racket::DrugLab) == kRoom[kRacketLevels]);
    CHECK(unitKinds(t, racket::DrugLab) == kGearTiers);
    CHECK(racketRate(t, t.rackets[1], true) > lab1 * 2.f);
    CHECK(moneyLure(t) > 0.f);
    printf("  lab: %.0f a minute, lure %.0f (%s)\n", racketRate(t, t.rackets[1], true), moneyLure(t), lureWord(moneyLure(t)));
    {  // selling one, robbers, and what is in storage costs nothing
        const int have = unitsPlaced(t, racket::DrugLab);
        double cash = g_bank.cash;
        for (const Piece& p : t.pieces) if (isUnit(p.kind) && kUnits[p.kind - kUnitPiece].racket == racket::DrugLab) { go(p.pos); break; }
        sellUnit(size_t(ti), 1);
        CHECK(unitsPlaced(t, racket::DrugLab) == have - 1 && g_bank.cash > cash);
        t.stored[unitOf(racket::DrugLab, 1)] = 1;
        cash = g_bank.cash;
        for (int n = 0; n < 60 && unitsPlaced(t, racket::DrugLab) < have; ++n) putUnits(1, 0);
        CHECK(t.stored[unitOf(racket::DrugLab, 1)] == 0 && std::abs(g_bank.cash - cash) < 50);
        robEquipment(t, "The test gang");
        CHECK(unitsPlaced(t, racket::DrugLab) < have && unitsPlaced(t, racket::DrugLab) > 0 && unitsPlaced(t, racket::Dock) == 1);
    }
    go(t.center);
    for (int k = 0; k < kPieceCount; ++k) ME().h = float(k) * 0.5f, buyPiece(size_t(ti), k);
    CHECK(piecesPlaced(t) == std::min(kPieceCount, 16));
    run(15);
    int shown = 0;
    for (auto& p : t.pieces) shown += p.obj.valid();
    CHECK(shown == int(t.pieces.size()));
    int men = 0;
    for (auto& g : g_guards) men += g.muscle >= 0 && g.ped.valid();
    CHECK(men == 4);
    sellPiece(size_t(ti));
    CHECK(piecesPlaced(t) == std::min(kPieceCount, 16) - 1);
    // a container bought while walking: it must not close round you, and comes when you are out of its spot
    int box = 0;
    while (std::string(kPieces[box].key) != "container") ++box;
    go(t.center);
    ME().h = 0.f;
    while (piecesPlaced(t) > 4)
        for (size_t k = 0; k < t.pieces.size(); ++k)
            if (isPiece(t.pieces[k].kind)) {
                deleteEntity(t.pieces[k].obj), t.pieces.erase(t.pieces.begin() + long(k));
                break;
            }
    buyPiece(size_t(ti), box);
    CHECK(t.pieces.back().kind == box);
    const float y0 = ME().pos.y;
    ME().pos.y += 3.f;
    run(3);
    CHECK(pieceGap(t.pieces.back(), ME().pos) < 0.1f && !t.pieces.back().obj.valid());
    ME().pos.y = y0;
    run(3);
    CHECK(t.pieces.back().obj.valid());
    // the ghost: there while its row is selected, where the piece would land; and moving one
    const int before3 = int(W.size());
    g_menuOpen = true, g_page = PagePieces, g_gangPage = -1, g_sel = -1;
    run(2);
    CHECK(g_ghost.kind >= 0 && g_ghost.obj.valid());
    const Vector3 was = g_ghost.pos;
    ME().pos.x += 4.f;
    g_keyLeft = true;
    run(1);
    CHECK(dist2d(g_ghost.pos, was) > 2.f && g_ghost.turn > 0.2f);
    CHECK(dist2d(coords(g_ghost.obj), g_ghost.pos) < 0.05f);
    ME().pos.x -= 4.f;
    const int id = t.pieces.back().id;
    const Vector3 old = t.pieces.back().pos;
    startMoving(size_t(ti));
    CHECK(g_moving != 0);
    g_sel = -1;
    run(1);
    CHECK(g_ghost.kind == findPiece(size_t(ti), g_moving)->kind);
    g_menuOpen = false;  // called off
    run(3);
    CHECK(!g_moving && g_ghost.kind < 0 && !g_ghost.obj.valid());
    CHECK(dist2d(findPiece(size_t(ti), id)->pos, old) < 0.01f && findPiece(size_t(ti), id)->obj.valid());
    CHECK(int(W.size()) <= before3 + 3);
    // the neighbourhood
    const uint64_t p0 = add(KPed, vec(t.center.x + 4, t.center.y, 10), 0);
    const uint64_t p1 = add(KPed, vec(t.center.x - 4, t.center.y, 10), 0);
    run(40);
    CHECK(!g_speech.empty() || W.count(p0));
    (void)p1;
    for (int k = 0; k < 3 * kFavourCount; ++k) {
        g_favourAt = 0, g_bank.cash = std::max(g_bank.cash, 50000.0);
        go(t.center);
        for (int s = 0; s < 120 && !g_favour.on; ++s) run(1);
        if (!g_favour.on) { bad("no favour came"); break; }
        const int kind = g_favour.kind;
        {
            bool woman = false;
            for (const auto* list : {&kNeighbours, &kElders, &kWidows})
                for (const std::string& m : *list) woman |= isWoman(m) && modelKey(m) == g_lastPedModel;
            CHECK(nameSays(g_favour.name) == 0 || (nameSays(g_favour.name) > 0) == woman);
            CHECK(woman || !kFavours[kind].widow);
        }
        ME().pos = W[g_favour.ped.a].pos, ME().pos.x += 2.f;
        run(1);
        CHECK(fakeText(labels::FavourIcon) == g_favour.name + " wants a word with you");
        CHECK(favourClose());
        g_keyMenu = true;
        run(0.2);
        if (g_page != PageFavour) bad("menu didn't open on the favour");
        const float r = d.respect;
        answerFavour(size_t(k % 3));
        if (g_favour.on && !(k % 3 < 2 && kFavours[kind].answers[size_t(k % 3)].extra)) bad("favour still on");
        g_menuOpen = false;
        if (g_favour.on) endFavour(false);
        printf("   favour %d answer %d: respect %.0f -> %.0f\n", kind, k % 3, r, d.respect);
        if (g_attack.phase != Attack::None) {
            for (int s = 0; s < 400 && g_attack.phase != Attack::None; ++s) { go(g_turfs[size_t(std::max(0, g_attack.turf))].center); fight(20); }
            CHECK(g_attack.phase == Attack::None);
        }
    }
    addRespect(dk, 100.f, "sim");
    run(5);
    CHECK(d.hero || int(g_roster.size()) >= rosterMax());
    go(t.center);
    run(2);
    while (racketCount(t) == 0) break;
    ME().h = 1.f;
    raiseLandmark(size_t(ti));
    CHECK(d.landmark);
    addHeat(dk, 100.f);
    CHECK(d.heat <= kLandmarkHeat);
    for (int i = 0; i < kRuleCount; ++i) d.ruleAt = 0, setRule(dk, i);
    CHECK(d.rule == kRuleCount - 1);
    g_stars = 2;
    for (int i = 0; i < 20 && g_stars; ++i) run(20);  // at most once in 4 minutes
    CHECK(g_stars == 0);
    run(13 * 60);  // an envelope, loans
    dump("ruled");
    // a raid with neighbours
    planAttack(Force::Raid);
    CHECK(g_attack.phase == Attack::Warning);
    run(60);
    for (int s = 0; s < 60 && g_attack.phase != Attack::None; ++s) { if (g_attack.turf >= 0) go(g_turfs[size_t(g_attack.turf)].center); fight(30); }
    CHECK(g_attack.phase == Attack::None);
    CHECK(d.boss);
    run(90);
    CHECK(g_backups.empty());
    // they take it back, you don't show up
    d.landmark = false;
    go(vec(5000, 5000, 10));
    for (auto& x : g_turfs) x.security = 0;
    d.rule = 0;
    for (auto& r : g_roster) if (r.post != "follow") r.post = "reserve";
    startReclaim(dk);
    for (int s = 0; s < 60 && d.boss; ++s) run(30);
    CHECK(!d.boss);
    CHECK(g_reclaim.district < 0);
    dump("lost");
}

// Loyalty, the trades and the tiers of the defence, on any save.
static Recruit* follower(size_t n) {
    for (CrewMember& c : g_crew) if (!c.deadAt && n-- == 0) return recruitById(c.rid);
    return nullptr;
}
static Ent& pedOf(const Recruit& r) {
    for (CrewMember& c : g_crew) if (c.rid == r.id && !c.deadAt) return W[c.ped.a];
    bad("not with you");
    return W[kMe];
}
static void sCrew() {
    run(8);
    calmDown();
    for (Turf& t : g_turfs) if (!mine(t) && dist2d(t.center, ME().pos) < 400.f) t.owner = kPlayerId;  // no sentries about
    for (bool& b : g_board) b = false;
    g_bank.cash = 100000, g_bank.lifetime = 5000, g_bank.cred = 0;
    // the tiers
    const int ti = turfNamed("Marina");
    Turf& t = g_turfs[size_t(ti)];
    t.owner = kPlayerId, t.pieces.clear();
    go(t.center);
    int open = 0, pieces = 0;
    for (const PieceInfo& p : kPieces) open += has(p.need), pieces += p.need != node::None;
    CHECK(open == 3 && pieces == kPieceCount - 3);
    for (int k = 0; k < kPieceCount; ++k) ME().h = float(k) * 0.5f, buyPiece(size_t(ti), k);
    CHECK(piecesPlaced(t) == 3);
    buyNode(node::Checkpoint);
    CHECK(!has(node::Checkpoint));
    g_bank.cred = 3000;
    buyNode(node::Fortify);
    CHECK(!has(node::Fortify));  // in order
    buyNode(node::Checkpoint), buyNode(node::Barricades), buyNode(node::Fortify);
    CHECK(has(node::Fortify) && g_bank.cred == 3000 - 110);
    for (bool& b : g_board) b = false;  // a save from before the tiers that has Fortify
    g_board[node::Fortify] = true, saveBoard(), loadBoard();
    CHECK(has(node::Checkpoint) && has(node::Barricades) && !has(node::Strongholds));

    // loyalty
    while (int(g_roster.size()) > 0) fire(g_roster.back().id);
    for (int i = 0; i < 3; ++i) hire(0);
    run(10);
    const int most = std::min(3, crewLimit());
    CHECK(int(g_crew.size()) == most && most >= 2);
    Recruit &a = *follower(0), &b = *follower(1);
    const int rid = a.id, rib = b.id;
    a.trait = SteadyHands, b.trait = Loyal;
    CHECK(loyaltyLevel(a) == 0 && a.spec < 0);
    learnTrade(rid, spec::Medic);
    CHECK(a.spec < 0);  // the board first
    buyNode(node::StreetMedic), buyNode(node::CornerDealer), buyNode(node::Gearhead), buyNode(node::Spotter), buyNode(node::CookedBooks), buyNode(node::SmoothTalker), buyNode(node::Coach);
    CHECK(has(node::SmoothTalker) && has(node::Coach));
    learnTrade(rid, spec::Medic);
    CHECK(a.spec < 0);  // then loyalty
    const int hp = memberHealth(a);
    run(31 * 60);
    printf("  after 31 minutes: %.0f and, loyal by nature, %.0f\n", a.loyalty, b.loyalty);
    CHECK(a.loyalty >= 30 && a.loyalty < 33 && b.loyalty > 44 && b.loyalty < 49);
    CHECK(memberHealth(a) > hp && pedOf(a).maxHp == memberHealth(a));
    g_bank.cash = 100000;
    const double cash = g_bank.cash;
    learnTrade(rid, spec::Medic);
    CHECK(a.spec == spec::Medic && g_bank.cash == cash - 400 && tradeSkill(a) == 1);

    // the medic
    pedOf(a).pos = vec(ME().pos.x + 6, ME().pos.y, 10), pedOf(b).pos = vec(ME().pos.x - 6, ME().pos.y, 10);
    pocket::add = [](const Ped& p, uint32_t item, int n) {
        if (p.a != kMe) return pocket::NotReady;
        if (g_noRoom) return pocket::Refused;
        g_bag[item] += n;
        return pocket::Taken;
    };
    CHECK(pocket::gameAdd(me(), zombix::g_item, 1) == pocket::Unsupported);  // no game here
    int& pills = g_bag[zombix::g_item];
    CHECK(zombix::g_item == 0x2D06662E);
    pills = 0, run(3);
    CHECK(pills == 0);  // too far
    pedOf(a).pos = vec(ME().pos.x + 2, ME().pos.y, 10);
    ME().hp = 50, run(2);
    CHECK(pills == 1 && waitLeft(rid) > 350 && ME().hp == 50);
    run(400);
    CHECK(pills == 1);  // one at a time at this skill
    pills = 0, run(2);
    CHECK(pills == 1);
    ME().hp = 200;
    a.loyalty = 600, pedOf(b).hp = pedOf(b).maxHp / 2;
    for (int n = 1; n <= 4; ++n) g_specReady.clear(), pedOf(b).pos = ME().pos, run(2);
    CHECK(pills == 3);
    CHECK(pedOf(b).hp == pedOf(b).maxHp);
    pills = 0, g_specReady.clear(), g_noRoom = true, run(5);  // the game doesn't do it
    CHECK(pills == 0 && waitLeft(rid) > 50 && waitLeft(rid) < 61);
    g_noRoom = false, pills = 3;
    CHECK(tradeSkill(a) == 3 && specSkill(spec::Medic) == 3);
    b.hospital = 0;
    toHospital(b);
    printf("  hospital with a great medic: %d s\n", b.hospital);
    CHECK(b.hospital <= 150);
    b.hospital = 0;

    // a dealer
    learnTrade(rib, spec::Corner);
    CHECK(b.spec == spec::Corner);
    g_menuOpen = false;
    ME().h = 0.f, ME().speed = 0.f;  // looking north
    pedOf(b).pos = vec(ME().pos.x, ME().pos.y + 2.f, 10);
    run(0.5);
    CHECK(g_facing == rib);
    ME().h = 3.f;
    run(0.5);
    CHECK(g_facing == 0);
    ME().h = 0.f;
    run(0.5);
    g_keyMenu = true, run(0.2);
    CHECK(g_menuOpen && g_page == PageTalk && g_talkTo == rib);
    double money0 = g_bank.cash;
    buyStock(rib, 1), run(1);
    CHECK(g_given == kStock[1].hash && g_inHand == g_given && g_ammo[g_given] == 200 && std::fabs(g_bank.cash - money0 + gearPrice(300)) < 50);
    money0 = g_bank.cash;
    buyAmmo(rib);
    CHECK(g_bank.cash == money0);  // full
    g_ammo[g_given] = 12;
    buyAmmo(rib);
    CHECK(g_bank.cash == money0 - 30 && g_ammo[g_given] == 200);
    money0 = g_bank.cash;
    buyStock(rib, 6);  // skill 3
    buyStock(rib, 20);  // somebody else's
    CHECK(g_bank.cash == money0 && g_given == kStock[1].hash);
    g_refuseGuns = true;
    buyStock(rib, 2);
    CHECK(g_bank.cash == money0);
    g_refuseGuns = false, g_noRoom = true;
    buyStock(rib, 2), run(3);
    CHECK(std::fabs(g_bank.cash - money0) < 50);  // paid back (wages go on)
    g_noRoom = false;
    pedOf(b).pos = vec(ME().pos.x, ME().pos.y + 40.f, 10);
    run(0.3);
    CHECK(g_page != PageTalk);  // gone
    g_menuOpen = false;

    // the big map: all turfs on it, and off again afterwards
    auto circles = [] { int n = 0; for (const Turf& x : g_turfs) n += x.areaBlip != 0; return n; };
    run(5);
    const int few = circles();
    CHECK(few < 40);
    onKey('M', 0, 0, FALSE, FALSE, FALSE, FALSE), run(0.1);
    CHECK(circles() == int(g_turfs.size()));
    run(6);
    CHECK(circles() == few);
    // an attack, and you drive there with them: they get out when you do, and fight
    planAttack(Force::Raid);
    for (int s = 0; s < 200 && g_attack.phase == Attack::Warning; ++s) run(1);
    g_attack.phase = Attack::Live, go(g_turfs[size_t(g_attack.turf)].center);
    { const uint64_t c = add(KCar, ME().pos, 0); ME().car = c, ME().seat = -1; }
    run(3);
    for (int s = 0; s < 60 && g_attack.people.empty(); ++s) run(1);
    for (CrewMember& c : g_crew) W[c.ped.a].hp = W[c.ped.a].maxHp = 5000;
    run(2);
    int in = 0;
    for (CrewMember& c : g_crew) in += W[c.ped.a].car != 0;
    CHECK(in > 0);
    for (CrewMember& c : g_crew) CHECK(W[c.ped.a].car == 0 || W[c.ped.a].seat < 3);  // nobody on the roof
    leaveCar(ME());
    run(3);
    for (CrewMember& c : g_crew) in -= W[c.ped.a].car == 0;
    CHECK(in <= 0);
    for (bool blind : {false, true}) {  // without a fight too, and from the outside of a car (Keisha stayed on it, test 043)
        g_noBones = blind, g_outsideSeats.clear();
        fight(300), run(5), calmDown();
        const uint64_t c = add(KCar, ME().pos, 0);
        ME().car = c, ME().seat = -1, run(4);
        CHECK(!g_crew.empty());
        CrewMember& last = g_crew.back();
        int seated = 0;
        for (CrewMember& m : g_crew) seated += W[m.ped.a].car == c;
        CHECK(seated == std::min(3, int(g_crew.size())));
        W[last.ped.a].car = c, W[last.ped.a].seat = 4;
        leaveCar(ME()), run(6);
        for (CrewMember& m : g_crew) CHECK(W[m.ped.a].car == 0);
        const uint64_t stranger = add(KPed, ME().pos, 0);  // one seat less inside: the third one is put on the roof, and taken off it
        W[stranger].car = c, W[stranger].seat = 0;
        ME().car = c, ME().seat = -1, run(5);
        seated = 0;
        for (CrewMember& m : g_crew) { seated += W[m.ped.a].car == c; CHECK(W[m.ped.a].car == 0 || W[m.ped.a].seat < 3); }
        CHECK(seated == std::min(2, int(g_crew.size())));
        CHECK(g_outsideSeats.begin()->second.size() == 2);
        leaveCar(ME()), leaveCar(W[stranger]), run(4);
        W.erase(stranger), W[c].model = modelKey("bison");  // a pickup: the bed is fine, for everybody
        ME().car = c, ME().seat = -1;
        const uint64_t other = add(KPed, ME().pos, 0);
        W[other].car = c, W[other].seat = 0;
        run(5);
        seated = 0;
        for (CrewMember& m : g_crew) seated += W[m.ped.a].car == c;
        CHECK(seated == std::min(4, int(g_crew.size())));
        leaveCar(W[other]), W.erase(other), leaveCar(ME()), run(6);
        for (CrewMember& m : g_crew) CHECK(W[m.ped.a].car == 0);
        g_noBones = false;
    }
    fight(300), run(5), calmDown();
    for (CrewMember& c : g_crew) if (const Recruit* q = recruitById(c.rid)) W[c.ped.a].hp = W[c.ped.a].maxHp, (void)q;
    g_menuOpen = false;

    // a mechanic
    g_bank.cash = 100000;
    learnTrade(rid, spec::Mechanic);
    CHECK(ridePrice(1) == 105 && carBill(1) == 100);
    const uint64_t car = add(KCar, vec(ME().pos.x + 3, ME().pos.y, 10), 0);
    ME().car = car, ME().seat = -1, run(1);
    CHECK(g_lastCar.a == car);
    leaveCar(ME());
    for (auto* r : {&a, &b}) leaveCar(pedOf(*r));
    W[car].engine = 300, W[car].body = 500;
    pedOf(a).pos = ME().pos;
    g_specReady.clear();
    run(2);
    CHECK(W[car].engine < 400);
    run(4);
    CHECK(W[car].engine > 999 && waitLeft(rid) > 40);

    // the others
    learnTrade(rid, spec::Talker);
    g_specReady.clear();
    pedOf(a).pos = ME().pos, g_stars = 5;
    talkAway(rid);
    CHECK(g_stars == 5);
    g_stars = 4, money0 = g_bank.cash;
    talkAway(rid);
    CHECK(g_stars == 0 && g_bank.cash == money0 - 5000);
    g_stars = 1;
    talkAway(rid);
    CHECK(g_stars == 1);
    g_stars = 0;
    learnTrade(rid, spec::Coach);
    b.trait = SteadyHands, b.xp = 0, b.level = 1;
    addXp(b, 40);
    CHECK(b.xp == 70);
    learnTrade(rid, spec::Books);
    go(g_turfs[size_t(ti)].center);
    run(2);
    t.stash = 100.f, money0 = g_bank.cash;
    run(0.4);
    CHECK(g_bank.cash >= money0 + 120 && g_bank.cash < money0 + 125);

    // unpaid: they mind, but family stays
    const float was = b.loyalty;
    b.loyalty = 30;
    g_bank.cash = 0;
    for (Turf& x : g_turfs) x.stash = 0.f;
    go(vec(5000, 5000, 10));
    run(65);
    CHECK(recruitById(rid) != nullptr);
    printf("  unpaid: %.0f was 600; the other one is %s\n", recruitById(rid)->loyalty, recruitById(rib) ? "still here" : "gone");
    (void)was;

    // and it all comes back
    saveRoster();
    const std::vector<Recruit> kept = g_roster;
    loadRoster();
    CHECK(g_roster.size() == kept.size());
    for (size_t i = 0; i < std::min(kept.size(), g_roster.size()); ++i)
        CHECK(g_roster[i].spec == kept[i].spec && std::fabs(g_roster[i].loyalty - kept[i].loyalty) < 0.06f);
}

// Backup cars, with and without roads.
static void sBackup() {
    run(5);
    calmDown();
    g_bank.cash = 100000, g_bank.cred = g_bank.lifetime = 5000;
    for (int round = 0; round < 3; ++round)
        for (int n = 0; n < node::Count; ++n) if (kNodes[n].branch == BranchCars || kNodes[n].branch == BranchCrew) buyNode(node::Id(n));
    for (int i = 0; i < 6; ++i) hire(1);
    for (auto& r : g_roster) if (r.post == "follow") setPost(r.id, "reserve");
    const int ti = turfNamed("Supermarket Row");
    go(g_turfs[size_t(ti)].center);
    callBackup();
    CHECK(g_backups.empty());  // no fight
    startWar(ti);
    g_war.total += 60, g_war.toSpawn += 60;  // long enough to see the car come
    run(2);
    callBackup();
    CHECK(g_backups.size() == 1);
    run(40);
    CHECK(!g_backups.empty() && (g_backups[0].stage == Backup::Here || g_backups[0].stage == Backup::Coming));
    run(30);
    CHECK(!g_backups.empty() && g_backups[0].stage == Backup::Here);
    const int rid = g_backups.empty() || g_backups[0].people.empty() ? -1 : g_backups[0].people[0].rid;
    if (rid > 0) setPost(rid, "follow");
    g_roads = false;
    callBackup();
    run(20);
    CHECK(g_backups.size() == 2);
    g_playerDps = 300;
    fight(600);
    CHECK(!g_war.on);
    CHECK(g_turfs[size_t(ti)].owner == kPlayerId);
    run(120);
    CHECK(g_backups.empty());
    callRide(0);
    run(5);
    CHECK(!g_ride.valid());
    g_roads = true;
    callRide(0);
    run(5);
    CHECK(g_ride.valid());
    // chop shop
    Turf& t = g_turfs[size_t(ti)];
    grantNode(node::GreaseMonkeys);
    go(t.center);
    openRacket(size_t(ti), racket::ChopShop);
    CHECK(racketCount(t) == 1);
    grantNode(node::SecondRacket);
    openRacket(size_t(ti), racket::Bingo);  // this turf is for services now
    CHECK(racketCount(t) == 1);
    const uint64_t car = add(KCar, t.center, 0);
    ME().car = car, ME().seat = -1;
    const double cash = g_bank.cash;
    chopCar(size_t(ti));
    run(5);
    CHECK(!W.count(car));
    CHECK(g_bank.cash > cash);
    ME().car = g_ride.a, ME().seat = -1;
    W[g_ride.a].pos = t.center;
    chopCar(size_t(ti));
    run(5);
    CHECK(W.count(g_ride.a) == 1);  // not your own
}

static void loadSave();
// The car of a turf: bought, taken, left behind, wrecked, lost with the turf, sold, and all of it through a reload.
static void sCars() {
    run(5);
    calmDown();
    g_bank.cash = 100000, g_bank.cred = g_bank.lifetime = 5000;
    const int ti = turfNamed("Marina"), other = turfNamed("Supermarket Row");
    conquer(ti), conquer(other), calmDown();
    Turf& t = g_turfs[size_t(ti)];
    TurfCar& c = t.car;
    go(t.center);
    int granger = -1, toros = -1;
    for (int i = 0; i < kCarCount; ++i) {
        if (!strcmp(kCars[i].model, "granger")) granger = i;
        if (!strcmp(kCars[i].model, "toros")) toros = i;
        CHECK(modelKey(kCars[i].model) != 0 && (i == 0 || kCars[i].group >= kCars[i - 1].group));
        CHECK(kCars[i].price >= 8 * kCars[i].call && kCars[i].price <= 12 * kCars[i].call);
    }
    buyTurfCar(size_t(ti), granger);
    CHECK(c.kind < 0);  // nothing unlocked
    grantNode(node::CrewRide), grantNode(node::Garage);
    buyTurfCar(size_t(ti), toros);
    CHECK(c.kind < 0);
    double cash = g_bank.cash;
    buyTurfCar(size_t(ti), granger);
    CHECK(c.kind == granger && std::lround(cash - g_bank.cash) == carPrice(granger));
    run(3);
    CHECK(c.veh.valid() && exists(c.veh) && c.blip);
    CHECK(carStatus(t) == "parked here");
    cash = g_bank.cash;
    buyTurfCar(size_t(ti), granger);  // one for each turf
    CHECK(cash == g_bank.cash);
    // out of sight and back: the same place, for free
    go(vec(t.center.x + 2000, t.center.y, 10)), run(3);
    CHECK(!c.veh.valid() && c.wait == 0.f);
    go(t.center), run(3);
    CHECK(c.veh.valid());
    // taken along, and left somewhere
    const size_t parked = W.size();
    ME().car = c.veh.a, ME().seat = -1;
    run(2);
    CHECK(!c.blip);
    go(vec(t.center.x + 2000, t.center.y, 10)), run(5);
    CHECK(c.veh.valid() && carStatus(t) == "out");
    leaveCar(ME()), run(2);
    CHECK(c.blip);
    const uint64_t left = c.veh.a;
    go(vec(t.center.x + 2600, t.center.y, 10)), run(3);
    CHECK(!c.veh.valid() && c.wait > 200.f && c.bill == 0);
    CHECK(!W.count(left));
    go(t.center), run(30);
    CHECK(!c.veh.valid());
    run(220);
    CHECK(c.veh.valid() && c.wait == 0.f);
    (void)parked;
    // a wreck: ten minutes and a bill
    W[c.veh.a].hp = 0;
    run(2);
    CHECK(!c.veh.valid() && c.wait > 590.f && c.bill == carBill(granger));
    saveBuilds();
    const TurfCar was = c;
    c = TurfCar{};
    for (Turf& x : g_turfs) x.pieces.clear(), x.rackets[0] = x.rackets[1] = RacketSlot{};
    loadBuilds();
    CHECK(c.kind == was.kind && std::fabs(c.wait - was.wait) < 1.1f && c.bill == was.bill && dist2d(c.pos, was.pos) < 0.02f && std::fabs(c.heading - was.heading) < 0.002f);
    go(vec(t.center.x + 2000, t.center.y, 10));
    for (Turf& x : g_turfs) x.stash = 0.f;
    run(300);
    g_bank.cash = 0;
    for (int n = 0; n < 320; ++n) run(1), g_bank.cash = 0;
    CHECK(c.wait == 0.f && c.bill > 0 && carStatus(t).rfind("waits for", 0) == 0);
    g_bank.cash = 1000;
    run(1);
    CHECK(c.bill == 0 && g_bank.cash <= 1000 - carBill(granger) + 60);
    go(t.center), run(3);
    CHECK(c.veh.valid());
    // another spot
    const Vector3 old = c.pos;
    ME().pos = vec(t.center.x + 12, t.center.y + 5, 10), run(1);
    moveTurfCar(size_t(ti));
    run(3);
    CHECK(dist2d(old, c.pos) > 5.f && c.veh.valid() && dist2d(coords(c.veh), c.pos) < 1.f);
    // a save is loaded: one car, at home
    loadSave();
    go(t.center), run(4);
    int cars = 0;
    for (auto& w : W) cars += w.second.kind == KCar;
    CHECK(c.veh.valid() && cars == 1);
    // the turf is lost, with you in the car: it's an ordinary one, and the turf has a wreck to repair
    ME().car = c.veh.a, ME().seat = -1, run(1);
    const uint64_t mine_ = c.veh.a;
    t.owner = t.firstOwner == kPlayerId ? g_gangs[0].id : t.firstOwner;
    wreckTurf(t), updateDistricts(false);
    run(2);
    CHECK(!c.veh.valid() && c.kind == granger && c.wait == kCarWrecked && W.count(mine_));
    leaveCar(ME());
    go(vec(t.center.x + 2000, t.center.y, 10)), run(3);
    CHECK(!W.count(mine_));
    t.owner = kPlayerId, updateDistricts(false);
    g_bank.cash = 5000;
    run(605);
    go(t.center), run(3);
    CHECK(c.veh.valid());
    // sold
    cash = g_bank.cash;
    sellTurfCar(size_t(ti));
    CHECK(c.kind < 0 && std::lround(g_bank.cash - cash) == carPrice(granger) / 2);
    run(2);
    cars = 0;
    for (auto& w : W) cars += w.second.kind == KCar;
    CHECK(cars == 0);
    // one that turns out to be a two-seater: money back, and not offered again
    g_carRoom = 1;
    cash = g_bank.cash;
    const size_t rows = turfCarPageItems(size_t(ti)).size();
    buyTurfCar(size_t(ti), granger);
    run(3);
    CHECK(c.kind < 0 && std::fabs(g_bank.cash - cash) < 60 && turfCarPageItems(size_t(ti)).size() == rows - 1);
    g_carRoom = 3;
    // every ghost in the list, and none left behind
    g_page = PageTurfCar, g_menuOpen = true;
    for (size_t row = 0; row < rows; ++row) g_sel = int(row), run(0.6);
    g_menuOpen = false, g_page = PageMain, run(1);
    cars = 0;
    for (auto& w : W) cars += w.second.kind == KCar;
    CHECK(cars == 0);
}

// The save comes back as it was: run "boss" first, then this on the same folder.
static void sReload() {
    run(6);
    dump("reloaded");
    const Turf& t = g_turfs[size_t(turfNamed("Marina"))];
    printf("  Marina: %s, security %d, vault %d, rackets %d, pieces %zu, landmark %d, legend %d, respect %.0f\n", t.owner.c_str(), t.security, t.vault, racketCount(t),
           t.pieces.size(), g_districts[size_t(t.district)].landmark, g_districts[size_t(t.district)].hero, g_districts[size_t(t.district)].respect);
    CHECK(nodesOwned() == node::Count);
    CHECK(t.pieces.size() > 4);
}

// A save is loaded in the middle of a war: the old world goes while the loading screen is up.
static void loadSave() {
    g_simTime += 11000;  // the pause menu
    g_loading = true;
    run(4);
    leaveCar(ME());
    for (auto i = W.begin(); i != W.end();) i = i->first == kMe ? std::next(i) : W.erase(i);
    B.clear();
    run(6);
    g_loading = false;
    run(8);
}
static void sLoad() {
    run(6);
    calmDown();
    conquer(turfNamed("Marina"));
    run(5);
    const int ti = turfNamed("Supermarket Row");
    ME().pos = g_turfs[size_t(ti)].center;
    const int cred = g_bank.cred;
    startWar(ti);
    run(6);
    CHECK(g_war.on);
    const size_t before = W.size();
    g_simTime += 11000;
    run(3);
    CHECK(g_war.on);  // only the pause menu: the war goes on
    loadSave();
    printf("  %zu in the world before, %zu after; war %d, crew %zu, circles %zu\n", before, W.size(), g_war.on, g_crew.size(), B.size());
    CHECK(!g_war.on);
    CHECK(g_bank.cred >= cred);
    int fit = 0;
    for (auto& m : g_roster) fit += m.post == "follow" && m.hospital == 0;
    CHECK(int(g_crew.size()) == std::min(fit, crewLimit()) || g_crewPending > 0);
    for (auto& c : g_crew) CHECK(exists(c.ped));
    CHECK(g_busyOrders == 0);
    run(20);
    startWar(ti);
    run(6);
    CHECK(g_war.on);  // and a new one can start
}

// Anything goes: keys at random, anywhere on the map, dying now and then, models that don't load.
static void sMonkey(bool rich, double minutes) {
    run(5);
    g_refuseModels = 5;
    if (rich) {
        g_bank.cash = 5000000, g_bank.cred = 8000, g_bank.lifetime = 9500;
        for (int i = 0; i < 12; ++i) {  // whole districts
            const int d = int(R() % g_districts.size());
            for (Turf& t : g_turfs)
                if (t.district == d && !t.safe) t.owner = kPlayerId, saveOwner(t);
        }
        updateDistricts(true);
        for (Recruit& r : g_roster) r.loyalty = rf(0, 900), r.spec = int(R() % spec::Count);
    }
    const uint64_t end = g_simTime + uint64_t(minutes * 60000);
    uint64_t nextMove = 0, nextDump = 0;
    int loads = 0;
    while (g_simTime < end) {
        if (g_simTime >= nextMove) {
            nextMove = g_simTime + uint64_t(rf(5, 60) * 1000);
            g_god = R() % 5 != 0, g_roads = R() % 6 != 0, g_playerDps = R() % 3 ? 200.f : 0.f;
            ME().h = rf(-3, 3);
            if (R() % 8 == 0) go(vec(rf(-7000, 3000), rf(-7000, 4000), 10));
            else if (R() % 3 == 0 && g_attack.turf >= 0) go(g_turfs[size_t(g_attack.turf)].center);
            else if (R() % 2 || !g_favour.on) {
                std::vector<int> own;
                for (size_t i = 0; i < g_turfs.size(); ++i) if (mine(g_turfs[i])) own.push_back(int(i));
                const int ti = R() % 3 ? own[R() % own.size()] : int(R() % g_turfs.size());
                go(g_turfs[size_t(ti)].center);
            } else if (ent(g_favour.ped.a)) go(W[g_favour.ped.a].pos);
            if (R() % 6 == 0) { const uint64_t c = add(KCar, ME().pos, 0); ME().car = c, ME().seat = -1; }
            else if (R() % 2) leaveCar(ME());
            if (R() % 10 == 0) g_stars = int(R() % 5);
            if (R() % 25 == 0 && ME().hp > 0) loadSave(), ++loads;
            if (R() % 12 == 0) ME().shooting = true;
            if (R() % 4 == 0 && ME().hp > 0) ME().hp = int(20 + R() % 180);
            for (CrewMember& c : g_crew) if (R() % 3 == 0 && ent(c.ped.a)) W[c.ped.a].pos = vec(ME().pos.x + rf(-3, 3), ME().pos.y + rf(-3, 3), 10);
            g_inHand = R() % 3 ? kStock[R() % kStockCount].hash : 0;
            g_ammo.clear(), g_refuseGuns = R() % 6 == 0;
            if (R() % 4 == 0) add(KPed, vec(ME().pos.x + rf(-6, 6), ME().pos.y + rf(-6, 6), 10), 0);
        }
        if (g_sure == "give up every turf" && R() % 20) g_sure.clear();  // not all the time
        if (R() % 60 == 0) g_keyMenu = true;
        if (R() % 4 == 0) g_keyDown = true;
        if (R() % 12 == 0) g_keyUp = true;
        if (R() % 7 == 0) g_keyEnter = true;
        if (R() % 40 == 0) g_keyBack = true;
        if (R() % 90 == 0) onKey(R() % 2 ? 'M' : 'W', 0, 0, FALSE, FALSE, FALSE, FALSE);
        if (ME().hp <= 0) { run(6); ME().hp = 200, leaveCar(ME()); ME().pos = vec(rf(-3000, 0), rf(-6000, 2000), 10); }
        frame();
        if (rich && g_bank.cash < 20000) g_bank.cash = 500000;
        if (g_simTime >= nextDump) nextDump = g_simTime + 30 * 60000, dump("monkey");
    }
    printf("  %d saves loaded, %d calls into the world meanwhile\n", loads, g_busyOrders);
    for (auto& b : g_busyBy) printf("   fiber %d native %016llX x%d\n", b.first.first, (unsigned long long)b.first.second, b.second);
    CHECK(g_busyOrders == 0);
}

// What the menu looks like: shot-*.tsv in the data folder, drawn by tests/draw_shot.py.
static void shot(const wchar_t* name) {
    g_shot = _wfopen((g_dir + L"\\shot-" + name + L".tsv").c_str(), L"w");
    frame();
    fclose(g_shot), g_shot = nullptr;
}
static void sLook() {
    run(12);
    g_keyMenu = true, run(0.2);
    for (int i = 0; i < 2; ++i) g_keyDown = true, run(0.1);
    shot(L"main");
    for (int page : {PageBoard, PageBranch, PageDistricts}) g_page = page, g_sel = -1, run(0.2), shot((L"page" + std::to_wstring(page)).c_str());
    g_turfs[size_t(turfNamed("Bank Corner"))].owner = kPlayerId;
    go(g_turfs[size_t(turfNamed("Bank Corner"))].center);
    g_page = PageTurf, g_sel = -1, run(0.2), shot(L"turf");
    g_bank.cash = 1e5;
    g_page = PageRackets, g_sel = -1, run(0.2), shot(L"rackets");
    for (int b : {BranchMoney, BranchServices}) g_branch = b, g_page = PageBranch, g_sel = -1, run(0.2), shot(b == BranchMoney ? L"board-money" : L"board-services");
    {
        Turf& bt = g_turfs[size_t(turfNamed("Bank Corner"))];
        openRacket(size_t(turfNamed("Bank Corner")), racket::Bingo), run(1);
        CHECK(unitsPlaced(bt, racket::Bingo) == 1);
        g_racket = 0, g_page = PageEquipment, g_sel = -1, run(1), shot(L"equipment");
        for (int i = 0; i < 12; ++i) g_keyDown = true, run(0.1);
        shot(L"equipment-end");
        g_page = PageTurf, g_sel = -1, run(0.2), shot(L"turf-money");
        closeRacket(size_t(turfNamed("Bank Corner")), 0);
        CHECK(racketCount(bt) == 0 && unitsPlaced(bt, racket::Bingo) == 0);
    }
    g_bank.cash = 1e5;
    {
        const size_t bank = size_t(turfNamed("Bank Corner"));
        g_page = PageRides, g_sel = -1, run(0.2), shot(L"rides");
        grantNode(node::CrewRide), grantNode(node::Garage), grantNode(node::WorkTrucks);
        g_page = PageTurfCar, g_sel = -1, run(1), shot(L"cars");
        for (int i = 0; i < 12; ++i) g_keyDown = true, run(0.1);
        shot(L"cars-end");
        buyTurfCar(bank, 1), run(2);
        g_page = PageTurfCar, g_sel = -1, run(0.5), shot(L"car");
        g_page = PageTurf, g_sel = -1, run(0.2);
        for (int i = 0; i < 4; ++i) g_keyDown = true, run(0.1);
        shot(L"turf-car");
        sellTurfCar(bank), run(1);
    }
    g_page = PagePieces, g_sel = -1, run(1), shot(L"pieces");
    buyPiece(size_t(turfNamed("Bank Corner")), 1), run(2);
    ME().pos.y += 1.f;
    for (int i = 0; i < 40 && !g_pointRow; ++i) g_keyDown = true, run(0.1);
    CHECK(g_pointRow != 0);
    shot(L"pieces-end");
    if (Recruit* r = follower(0)) {  // a dealer who has been with you for a while
        g_memberId = r->id, r->loyalty = 40;
        g_page = PageMember, g_sel = -1, run(0.2), shot(L"member");
        g_page = PageTrade, g_sel = -1, run(0.2), shot(L"trade");
        r->spec = spec::Corner, r->loyalty = 250;
        W[g_crew[0].ped.a].pos = vec(ME().pos.x, ME().pos.y + 2, 10), ME().h = 0.f;
        g_inHand = kStock[1].hash;
        g_menuOpen = false, run(0.5), shot(L"facing");
        g_keyMenu = true, run(0.2), shot(L"talk");
        g_page = PageMain, g_sel = -1, run(0.2);
        for (int i = 0; i < 18; ++i) g_keyDown = true, run(0.1);
        shot(L"main-crew");
        g_branch = BranchSpecialists, g_page = PageBranch, g_sel = -1, run(0.2), shot(L"board-specialists");
    }
    g_menuOpen = false;
    g_favour.on = true, g_favour.name = "Dre Pike", g_favour.ped = Ped{add(KPed, vec(ME().pos.x + 20, ME().pos.y, 10), 0), 7};
    shot(L"favour");
    g_favour = Favour{};
    g_attack.turf = turfNamed("Strip Mall"), g_attack.gang = "gatorroad", g_attack.raid = true, g_attack.phase = Attack::Away;
    g_attack.endsAt = now() + 100000;
    shot(L"away");
    g_attack = Attack{};
    const int away = districtIndex("Little Cuba", false);
    for (Turf& t : g_turfs) if (t.district == away) t.owner = "manglares";
    g_menuOpen = false;
    go(g_turfs[size_t(turfNamed("Calle Grande"))].center), run(2.5), shot(L"enter-boss");
    CHECK(powerIn(away).boss());
    g_keyMenu = true, run(0.2), shot(L"district-menu");
    g_district = away, g_page = PageDistrict, g_sel = -1, run(0.2), shot(L"district-page");
    g_turfs[size_t(turfNamed("Sunny Condos"))].owner = "lowtide";
    CHECK(!powerIn(away).boss() && powerIn(away).held == 3);
    g_menuOpen = false;
    const Vector3 by = g_turfs[size_t(turfNamed("Station Square"))].center;
    go(vec(by.x - 160.f, by.y, 10.f)), run(3), shot(L"enter-hand");  // beside it: its sentries would start something
    go(g_turfs[size_t(turfNamed("Bank Corner"))].center);
    g_menuOpen = false;
    const Vector3 at = ME().pos;
    say(Ped{add(KPed, vec(at.x + 2, at.y, 10), 0), 7}, "Coffee's on the house, boss.");
    banner("YOU RUN KEY LENTO", "Smugglers' coast: every racket earns 15% more");
    run(1);
    shot(L"banner");
}

// What a frame costs (build it with /O2). The natives are make-believe here: their own cost in the game isn't in it.
static void measure(const char* what, double seconds) {
    LARGE_INTEGER hz;
    QueryPerformanceFrequency(&hz);
    g_cost.clear(), g_perf = true, run(seconds), g_perf = false;
    std::vector<double> ms;
    double sum[3] = {}, calls = 0;
    for (auto& c : g_cost) ms.push_back(c[0] * 1000.0 / double(hz.QuadPart)), sum[0] += ms.back(), sum[1] += c[1], sum[2] += c[2], calls = std::max(calls, c[1]);
    std::sort(ms.begin(), ms.end());
    const double n = double(ms.size());
    printf("%-28s avg %.3f ms  median %.3f  99%% %.3f  worst %.2f | natives avg %.0f worst %.0f | draws %.0f\n", what, sum[0] / n, ms[ms.size() / 2],
           ms[size_t(n * 0.99)], ms.back(), sum[1] / n, calls, sum[2] / n);
}
static void sPerf() {
    run(10);
    calmDown();
    go(vec(5000, 5000, 10));
    measure("far from everything", 120);
    const int dk = districtIndex("Key Lento", false);
    for (Turf& t : g_turfs) if (t.district != dk && R() % 2) t.owner = kPlayerId;
    for (Turf& t : g_turfs) if (t.district == dk) t.owner = kPlayerId, t.security = t.safe ? 0 : 3;
    g_bank.cash = 1e6, g_bank.cred = 9000, g_bank.lifetime = 9900;
    for (int r = 0; r < 4; ++r) for (int n = 0; n < node::Count; ++n) if (!g_board[n]) buyNode(node::Id(n));
    for (int i = 0; i < 20; ++i) hire(1);
    updateDistricts(false);
    const int ti = turfNamed("Marina");
    go(g_turfs[size_t(ti)].center);
    for (int k = 0; k < kPieceCount; ++k) ME().h = float(k) * 0.5f, buyPiece(size_t(ti), k);
    for (int i = 0; i < 40; ++i) add(KPed, vec(ME().pos.x + rf(-30, 30), ME().pos.y + rf(-30, 30), 10), 0);
    run(20);
    measure("late game, own district", 300);
    g_menuOpen = true, g_page = PageMain, measure("menu open", 20);
    g_page = PageDistricts, measure("district list open", 20);
    g_page = PageMain, g_turfMap = true, measure("turf map open", 20), g_turfMap = false, g_menuOpen = false;
    planAttack(Force::Raid);
    for (int i = 0; i < 200 && g_attack.phase != Attack::Live; ++i) run(1);
    go(g_turfs[size_t(std::max(0, g_attack.turf))].center);
    callBackup();
    measure("big fight with backup", 40);
}

static void scenario(const std::string& name) {
    if (name == "perf") return sPerf();
    if (name == "look") return sLook();
    if (name == "migrate") return sMigrate();
    if (name == "boss") return sBoss();
    if (name == "crew") return sCrew();
    if (name == "backup") return sBackup();
    if (name == "cars") return sCars();
    if (name == "reload") return sReload();
    if (name == "load") return sLoad();
    if (name == "monkey") return sMonkey(true, 180);
    if (name == "poor") return sMonkey(false, 180);
    if (name == "quick") return sMonkey(true, 40);
    printf("no such scenario\n");
}
