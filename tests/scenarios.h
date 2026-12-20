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
    const int dk = districtIndex("Grassrivers", false);
    District& d = g_districts[size_t(dk)];
    conquerDistrict("Grassrivers");
    CHECK(d.boss);
    CHECK(d.paid);
    CHECK(d.heat >= 35);
    dump("boss");
    calmDown();
    const int ti = turfNamed("Cottonmouth Shacks");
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
    const int ti = turfNamed("Cottonmouth Shacks");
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

    {  // down, but not dead: the medic gets one try
        static float luck = 0.f;
        g_reviveRoll = [] { return luck; };
        auto member = [](int id) -> CrewMember* { for (CrewMember& c : g_crew) if (c.rid == id) return &c; return nullptr; };
        auto again = [&] {  // everybody up and here
            g_savedAt.clear(), a.hospital = b.hospital = 0, run(25);
            if (!member(rid) || !member(rib)) ensureFollowers(), run(3);
            CHECK(member(rid) && member(rib) && member(rid)->deadAt == 0 && member(rib)->deadAt == 0);
            pedOf(a).hp = pedOf(a).maxHp, pedOf(b).hp = pedOf(b).maxHp;
            pedOf(a).pos = vec(ME().pos.x + 12, ME().pos.y, 10), pedOf(b).pos = vec(ME().pos.x - 4, ME().pos.y, 10);
        };
        const int tier = tradeSkill(a) - 1;
        again();
        luck = kMedic[tier].chance - 0.01f;
        const size_t crewed = g_crew.size();
        const double had = g_bank.cash;
        pedOf(b).hp = 8;
        run(1);
        CHECK(member(rib)->down == CrewMember::Waiting && b.hospital == 0 && member(rid)->helps == rib);
        run(12);
        CHECK(member(rib) && member(rib)->down == CrewMember::Up && member(rib)->deadAt == 0 && b.hospital == 0 && pedOf(b).revived == 1);
        CHECK(pedOf(b).hp >= int(0.55f * float(memberHealth(b))) && pedOf(b).hp < memberHealth(b));
        CHECK(member(rid)->helps < 0 && g_crew.size() == crewed && g_bank.cash >= had - 100);
        pedOf(b).hp = 8, run(1);  // not twice so soon
        CHECK(member(rib)->down == CrewMember::Up && member(rib)->deadAt != 0 && b.hospital > 0);

        again();  // no luck, and nobody else to try
        luck = kMedic[tier].chance + 0.01f;
        pedOf(b).hp = 8, run(1);
        CHECK(member(rib)->down == CrewMember::Waiting);
        run(12);
        CHECK(b.hospital > 0 && member(rid)->helps < 0);

        again();  // dead is dead
        luck = 0.f;
        pedOf(b).hp = 0, run(1);
        CHECK(b.hospital > 0);

        again();  // the medic has nobody to help them
        pedOf(a).hp = 8, run(1);
        CHECK(a.hospital > 0 && member(rib)->helps < 0);

        again();  // dies while waiting; and the game that doesn't take the kneeling
        g_kneels = false;
        pedOf(b).hp = 8, run(1), W[member(rib)->ped.a].hp = 0, run(1);
        CHECK(b.hospital > 0 && member(rid)->helps < 0);
        again();
        pedOf(b).hp = 8, run(12);
        CHECK(b.hospital == 0 && member(rib)->deadAt == 0);
        g_kneels = true;

        again();  // the medic goes down on the way: nobody left
        pedOf(b).hp = 8, run(1), pedOf(a).hp = 8, run(2);
        CHECK(a.hospital > 0 && b.hospital > 0);

        again();  // two medics: the second one tries too
        Recruit* z = nullptr;
        for (Recruit& r : g_roster) if (r.id != rid && r.id != rib && member(r.id)) z = &r;
        if (z) {
            const int was = z->spec;
            z->spec = spec::Medic, z->hospital = 0;
            static int rolls = 0;
            rolls = 0;
            g_reviveRoll = [] { return ++rolls == 1 ? 1.f : 0.f; };
            pedOf(*z).hp = pedOf(*z).maxHp, pedOf(*z).pos = ME().pos;
            pedOf(b).hp = 8, run(20);
            CHECK(rolls == 2 && b.hospital == 0 && member(rib)->deadAt == 0);
            z->spec = was;
        } else printf("  (no third one for two medics)\n");
        again();  // in a car: as before
        const uint64_t car = add(KCar, ME().pos, 0);
        pedOf(b).car = car, pedOf(b).seat = 1, pedOf(b).hp = 8;
        run(1);
        CHECK(b.hospital > 0);
        W.erase(car);
        g_reviveRoll = [] { return frand(0.f, 1.f); };
        again();
        pills = 3;
    }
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
    // the same gun from the same dealer again: free, only the ammo is paid (and kept over a save)
    CHECK(recruitById(rib) && soldBefore(*recruitById(rib), kStock[1].hash));
    g_ammo[g_given] = 12, money0 = g_bank.cash;
    buyStock(rib, 1), run(1);
    printf("  the same gun again: %.0f -> %.0f\n", money0, double(g_bank.cash));
    CHECK(std::fabs(g_bank.cash - money0 + ammoPrice(kStock[1].hash)) < 20 && g_ammo[g_given] == 200);
    saveRoster(), loadRoster();
    CHECK(recruitById(rib) && soldBefore(*recruitById(rib), kStock[1].hash));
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
    g_refuseGuns = false, g_noRoom = false, g_viseGuns = true;  // VISE's ViceHook gives nobody a gun: VISE's own way does
    g_pedGuns.clear(), g_pedHand.clear();
    Ped theirs;
    for (const CrewMember& c : g_crew) if (c.rid == rid && c.deadAt == 0) theirs = c.ped;
    applyRecruit(theirs, a), run(2);
    printf("  through VISE: the crew has %08X in hand, wants %08X\n", g_pedHand[theirs.a], kWeapons[a.weapon].hash);
    CHECK(g_pedHand[theirs.a] == kWeapons[a.weapon].hash && g_drawing.empty());
    money0 = g_bank.cash;
    buyStock(rib, 2), run(2);
    CHECK(g_given == kStock[2].hash && g_inHand == g_given && std::fabs(g_bank.cash - money0 + gearPrice(kStock[2].price)) < 50);
    CHECK(soldBefore(*recruitById(rib), kStock[2].hash));
    g_viseGuns = false;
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
    CHECK(std::abs(circles() - few) <= 4);  // the nearest ones again (a few more may stay, just out of reach)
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
        printf("  outside seats: %zu cars, %zu in the first, crew %zu\n", g_outsideSeats.size(), g_outsideSeats.empty() ? 0 : g_outsideSeats.begin()->second.size(), g_crew.size());
        CHECK(g_crew.size() < 3 || g_outsideSeats.begin()->second.size() == 2);  // with two left after the fight, nobody is outside
        {  // and the hood (a Toros, test 046)
            Ent& x = W[g_crew.back().ped.a];
            const auto car = x.car; const auto seat = x.seat;
            x.car = c, x.seat = 5;
            Vehicle v = PED::GET_VEHICLE_PED_IS_USING(me(), FALSE);
            CHECK(outsideSeat(g_crew.back().ped, me(), v, 5));
            x.car = car, x.seat = seat;
        }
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
    const int ti = turfNamed("Cousin Carlo's");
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
    const int ti = turfNamed("Cottonmouth Shacks"), other = turfNamed("Supermarket Row");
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
    const Turf& t = g_turfs[size_t(turfNamed("Cottonmouth Shacks"))];
    printf("  Cottonmouth Shacks: %s, security %d, vault %d, rackets %d, pieces %zu, landmark %d, legend %d, respect %.0f\n", t.owner.c_str(), t.security, t.vault, racketCount(t),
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
    conquer(turfNamed("Cottonmouth Shacks"));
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
        for (Recruit& r : g_roster) r.wars = int(R() % 60), r.kills = int(R() % 250), r.loyalty = rf(0, 900), r.spec = int(R() % spec::Count);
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
        if (g_typing.on && R() % 10 == 0) onKey(DWORD(R() % 4 == 0 ? VK_RETURN : R() % 4 == 0 ? VK_TAB : 'A' + R() % 26), 0, 0, FALSE, FALSE, FALSE, FALSE);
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
    g_turfs[size_t(turfNamed("Crastenburg"))].owner = kPlayerId;
    go(g_turfs[size_t(turfNamed("Crastenburg"))].center);
    g_page = PageTurf, g_sel = -1, run(0.2), shot(L"turf");
    g_bank.cash = 1e5;
    g_page = PageRackets, g_sel = -1, run(0.2), shot(L"rackets");
    for (int b : {BranchMoney, BranchServices}) g_branch = b, g_page = PageBranch, g_sel = -1, run(0.2), shot(b == BranchMoney ? L"board-money" : L"board-services");
    {
        Turf& bt = g_turfs[size_t(turfNamed("Crastenburg"))];
        openRacket(size_t(turfNamed("Crastenburg")), racket::Bingo), run(1);
        CHECK(unitsPlaced(bt, racket::Bingo) == 1);
        g_racket = 0, g_page = PageEquipment, g_sel = -1, run(1), shot(L"equipment");
        for (int i = 0; i < 12; ++i) g_keyDown = true, run(0.1);
        shot(L"equipment-end");
        g_page = PageTurf, g_sel = -1, run(0.2), shot(L"turf-money");
        closeRacket(size_t(turfNamed("Crastenburg")), 0);
        CHECK(racketCount(bt) == 0 && unitsPlaced(bt, racket::Bingo) == 0);
    }
    g_bank.cash = 1e5;
    {
        const size_t bank = size_t(turfNamed("Crastenburg"));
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
    buyPiece(size_t(turfNamed("Crastenburg")), 1), run(2);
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
    g_attack.turf = turfNamed("One Stop"), g_attack.gang = "gatorroad", g_attack.raid = true, g_attack.phase = Attack::Away;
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
    g_turfs[size_t(turfNamed("Fast Cash Corner"))].owner = "lowtide";
    CHECK(!powerIn(away).boss() && powerIn(away).held == 3);
    g_menuOpen = false;
    const Vector3 by = g_turfs[size_t(turfNamed("Food Mart Flats"))].center;
    go(vec(by.x - 160.f, by.y, 10.f)), run(3), shot(L"enter-hand");  // beside it: its sentries would start something
    go(g_turfs[size_t(turfNamed("Crastenburg"))].center);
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
    const int dk = districtIndex("Grassrivers", false);
    for (Turf& t : g_turfs) if (t.district != dk && R() % 2) t.owner = kPlayerId;
    for (Turf& t : g_turfs) if (t.district == dk) t.owner = kPlayerId, t.security = t.safe ? 0 : 3;
    g_bank.cash = 1e6, g_bank.cred = 9000, g_bank.lifetime = 9900;
    for (int r = 0; r < 4; ++r) for (int n = 0; n < node::Count; ++n) if (!g_board[n]) buyNode(node::Id(n));
    for (int i = 0; i < 20; ++i) hire(1);
    updateDistricts(false);
    const int ti = turfNamed("Cottonmouth Shacks");
    go(g_turfs[size_t(ti)].center);
    for (int k = 0; k < kPieceCount; ++k) ME().h = float(k) * 0.5f, buyPiece(size_t(ti), k);
    for (int i = 0; i < 40; ++i) add(KPed, vec(ME().pos.x + rf(-30, 30), ME().pos.y + rf(-30, 30), 10), 0);
    run(20);
    measure("late game, own district", 300);
    g_menuOpen = true, g_page = PageMain, measure("menu open", 20);
    g_page = PageDistricts, measure("district list open", 20);
    g_menuOpen = false;
    planAttack(Force::Raid);
    for (int i = 0; i < 200 && g_attack.phase != Attack::Live; ++i) run(1);
    go(g_turfs[size_t(std::max(0, g_attack.turf))].center);
    callBackup();
    measure("big fight with backup", 40);
}

// Your gang's name, tag, cars and paint, the repair bay, the ranks in the crew and their jobs.
static void typeText(const char* s) {  // past the keyboard layout
    g_typing.text = s;
    onKey(VK_RETURN, 0, 0, FALSE, FALSE, FALSE, FALSE);
}
static std::map<uint64_t, std::string> g_painted;
static void sGang() {
    run(8);
    calmDown();
    g_bank.cash = 200000, g_bank.cred = g_bank.lifetime = 3000;
    const int ti = turfNamed("Cottonmouth Shacks");
    Turf& t = g_turfs[size_t(ti)];
    conquer(ti), calmDown();
    // the name, typed
    CHECK(tidy("  a|b  c=\"d\" ", 24) == "ab cd" && tidy("abcdef", 4) == "abcd");
    g_menuOpen = true, g_page = PageGang, g_sel = -1;
    renameGang();
    CHECK(g_typing.on);
    const int sel = g_sel;
    onKey(VK_DOWN, 0, 0, FALSE, FALSE, FALSE, FALSE);  // keys don't move the menu meanwhile
    run(0.2);
    CHECK(g_typing.on && g_page == PageGang && (sel < 0 || g_sel == sel));
    shot(L"typing");
    onKey(VK_TAB, 0, 0, FALSE, FALSE, FALSE, FALSE);
    CHECK(!g_typing.text.empty());
    typeText("Neon Saints"), run(0.2);
    CHECK(!g_typing.on && g_cfg.playerGang == "Neon Saints" && gangTag() == "NS");
    CHECK(iniString(g_dir + L"\\TurfWar.ini", L"player", L"name", "") == "Neon Saints");
    renameTag(), typeText("NSX"), run(0.2);
    CHECK(gangTag() == "NSX");
    renameTag(), onKey(VK_ESCAPE, 0, 0, FALSE, FALSE, FALSE, FALSE), run(0.2);
    CHECK(gangTag() == "NSX" && !g_typing.on);
    g_menuOpen = false;
    // a crew member's name, kept with their own face
    Recruit* r = follower(0);
    CHECK(r != nullptr);
    if (!r) return;
    const int id = r->id;
    const std::string model = r->model;
    renameMember(id), g_menuOpen = true, typeText(isWoman(model) ? "Carlos" : "Carmen");
    g_menuOpen = false;
    loadRoster(), run(1);
    CHECK(recruitById(id) && recruitById(id)->model == model && recruitById(id)->name == (isWoman(model) ? "Carlos" : "Carmen"));
    // the gang's cars and their paint
    paint::g_state = paint::Ready;
    paint::put = [](const Vehicle& v, const PaintColour& c) { g_painted[v.a] = c.key; return true; };
    paint::hasIt = [](const Vehicle& v, const PaintColour& c) { return g_painted[v.a] == c.key; };
    g_cfg.paint = 3;
    grantNode(node::CrewRide), grantNode(node::Garage);
    int granger = -1, other = -1;
    for (int i = 0; i < kCarCount; ++i) {
        if (!strcmp(kCars[i].model, "granger")) granger = i;
        else if (other < 0 && canHave(i)) other = i;
    }
    CHECK(gangCar() == -1);
    pickGangCar(other), pickGangCar(granger);
    CHECK(gangCar() == other && gangCar(1) == granger);
    pickGangCar(granger);
    CHECK(gangCar() == granger && gangCar(1) == other);
    g_gangCars.clear(), loadGangCars();
    CHECK(gangCar() == granger && g_gangCars.size() == 2);
    go(t.center);
    callRide(granger), run(8);
    CHECK(g_ride.valid() && g_painted[g_ride.a] == "pink" && inGangColours());
    // a car of your own: cred once, free ever after
    const double had = g_bank.cash;
    const int credHad = g_bank.cred;
    makeCarOurs(granger), makeCarOurs(granger);
    CHECK(ownCar(granger) && g_bank.cred == credHad - ownCred(granger) && ridePrice(granger) == 0 && ridePrice(other) > 0);
    g_ownCars.clear(), loadGangCars();
    CHECK(ownCar(granger));
    g_rideAt = 0, callRide(granger), run(4);
    CHECK(g_bank.cash >= had && g_ride.valid());
    W[g_ride.a].hp = 0, run(1);
    CHECK(!g_ride.valid() && g_rideAt > now() + 300000);
    g_rideAt = 0;
    g_menuOpen = true;
    for (int page : {PageGang, PageGangCars, PagePaint}) g_page = page, g_sel = -1, run(0.2), shot((L"gang" + std::to_wstring(page)).c_str());
    g_menuOpen = false;
    pickGangCar(granger), pickGangCar(other);  // off, and the other one first: off as well
    CHECK(g_gangCars.empty() && gangCar() == -1);
    // the repair bay: next to any racket, once, and not one of the base pieces
    buyPiece(size_t(ti), kBayPiece);
    CHECK(!bayOf(t));  // not on the board yet
    grantNode(node::RepairBay);
    const int pieces = piecesPlaced(t);
    buyPiece(size_t(ti), kBayPiece), run(1);
    CHECK(bayOf(t) && piecesPlaced(t) == pieces);
    const double cash = g_bank.cash;
    buyPiece(size_t(ti), kBayPiece);
    CHECK(g_bank.cash == cash);
    if (const Piece* bay = bayOf(t)) {
        const Vector3 by = vec(bay->pos.x + 4, bay->pos.y, bay->pos.z);
        const uint64_t car = add(KCar, by, 0);
        W[car].engine = 200, W[car].body = 300;
        run(1);
        CHECK(W[car].engine < 250);  // nobody in it
        ME().car = car, ME().seat = -1, ME().pos = by, run(1);
        CHECK(W[car].engine > 999 && W[car].body > 999);
        g_menuOpen = true, g_page = PageTurf, g_sel = -1, run(0.2);
        for (int i = 0; i < 5; ++i) g_keyDown = true, run(0.1);
        shot(L"turf-bay"), g_menuOpen = false;
        W[car].pos = vec(by.x + 30, by.y, by.z), W[car].engine = 200, run(5);
        CHECK(W[car].engine < 250);
        leaveCar(ME());
    }
    saveBuilds(), loadBuilds();
    CHECK(bayOf(t) != nullptr);
    // tags
    go(t.center);
    const float before = turfRate(t);
    startTag(ti), run(1);
    ME().pos.x += 5, run(1);
    CHECK(!t.tagged && g_spray.turf < 0);  // walked off
    startTag(ti), run(3), shot(L"spraying"), run(4);
    CHECK(t.tagged && t.tagLeft == 0.f && turfRate(t) > before);
    run(0.5), shot(L"tag");
    int rival = -1;
    for (size_t i = 0; i < g_turfs.size(); ++i) if (!mine(g_turfs[i]) && gangById(g_turfs[i].owner) && !g_turfs[i].safe) rival = int(i);
    Turf& rt = g_turfs[size_t(rival)];
    g_standing[rt.owner] = 50, calmDown();
    go(vec(rt.center.x + rt.radius - 3, rt.center.y, 10));
    const int cred = g_bank.cred, full = expectedForce(*gangById(rt.owner));
    startTag(rival), run(7);
    CHECK(rt.tagged && g_bank.cred > cred && withTag(rt, full) < full);
    if (g_war.on) endWar(false, "sim");
    calmDown();
    saveTags();
    for (Turf& x : g_turfs) x.tagged = false;
    loadTags();
    CHECK(t.tagged && rt.tagged && rt.tagLeft > 1700.f);
    go(vec(5000, 5000, 10)), run(kTagLife + 10);
    CHECK(!rt.tagged && t.tagged);
    if (g_war.on) endWar(false, "sim");
    calmDown();
    // the ranks
    go(t.center), run(3);
    r = recruitById(id);
    const int health = memberHealth(*r), wage = memberWage(*r), guard = guardPower(t.name, nullptr);
    r->rank = 0, r->wars = r->kills = 0, r->loyalty = 0;
    giveRank(id);
    CHECK(recruitById(id)->rank == 0);
    while (g_roster.size() < 12) { Recruit x = *recruitById(id); x.id = 900 + int(g_roster.size()), x.post = "reserve", x.hospital = 0, x.job = -1; g_roster.push_back(x); }
    r = recruitById(id);
    r->wars = 60, r->kills = 300, r->loyalty = 900, r->tier = 2;
    g_bank.cash = 200000;
    CHECK(readyForRank(*r) && peopleReady() >= 1);
    g_memberId = id, g_menuOpen = true, g_page = PageMember, g_sel = -1, run(0.2), shot(L"member-rank"), g_menuOpen = false;
    for (int i = 0; i < 5; ++i) giveRank(id);
    r = recruitById(id);
    CHECK(r->rank == RankUnderboss && g_underboss && memberHealth(*r) > health && memberWage(*r) > wage);
    giveRank(id);
    CHECK(r->rank == RankUnderboss);
    CHECK(memberTitle(*r).find("Underboss") == 0);
    for (Recruit& x : g_roster) if (x.id >= 900) { x.wars = 60, x.kills = 300, x.loyalty = 900; for (int i = 0; i < 5; ++i) giveRank(x.id); }
    CHECK(seatsTaken(RankUnderboss) == 1 && seatsTaken(RankCaptain) == 2 && seatsTaken(RankLieutenant) == 3 && seatsTaken(RankSergeant) == 4);
    saveRoster(), loadRoster();
    r = recruitById(id);
    CHECK(r->rank == RankUnderboss);
    takeRank(id);
    CHECK(recruitById(id)->rank == RankCaptain && !g_underboss);
    setPost(id, t.name), run(2);
    CHECK(guardPower(t.name, nullptr) > guard && leaderIncome(t) > 0.15f);
    t.stash = 50;
    for (int i = 0; i < 5; ++i) captainMinute();
    CHECK(t.stash < 1.f);
    // jobs: every mood, good and bad
    setPost(id, "reserve"), run(2);
    for (Recruit& x : g_roster) if (x.id != id && x.id >= 900) x.rank = 0;
    g_menuOpen = true, g_page = PageJobs, g_sel = -1, run(0.2), shot(L"jobs"), g_menuOpen = false;
    const size_t people = g_roster.size();
    int calls = 0, paid = 0, hurt = 0;
    for (int n = 0; n < 24; ++n) {
        for (Recruit& x : g_roster) x.hospital = 0, x.rest = 0;
        g_bank.cash = 100000;
        calmDown(), startJob(id, n % kJobCount);
        CHECK(recruitById(id)->job == n % kJobCount && jobCrew(id).size() == 2);
        setPost(id, "follow");
        CHECK(recruitById(id)->post == "reserve");
        if (n == 1) saveRoster(), loadRoster();
        CHECK(recruitById(id)->job == n % kJobCount);
        double was = 0;
        for (int s = 0; s < 2000 && recruitById(id) && recruitById(id)->job >= 0; ++s) {
            if (g_call == id) {
                ++calls;
                if (n == 2) g_menuOpen = true, g_page = PageMain, g_sel = -1, run(0.2), shot(L"phone"), g_menuOpen = false;
                if (n % 4) answerCall(n % 4 == 1);
                else g_callUntil = 0;
            }
            was = g_bank.cash;
            run(1);
        }
        paid += g_bank.cash > was + 100;
        for (const Recruit& x : g_roster) hurt += x.hospital > 0;
        CHECK(recruitById(id)->job < 0 && recruitById(id)->rest > 0 && jobsRunning() == 0);
    }
    printf("  jobs: %d calls, %d paid, %d people hurt\n", calls, paid, hurt);
    CHECK(calls >= 20 && paid > 8 && hurt > 0 && g_roster.size() == people);
    // the leader leaves halfway: the others come home
    for (Recruit& x : g_roster) x.hospital = 0, x.rest = 0;
    startJob(id, 0);
    g_roster.erase(std::remove_if(g_roster.begin(), g_roster.end(), [&](const Recruit& x) { return x.id == id; }), g_roster.end());
    run(3);
    CHECK(std::none_of(g_roster.begin(), g_roster.end(), [](const Recruit& x) { return x.job >= 0; }));
    // no money: the stashes first, nobody leaves in a fight, and only after five minutes
    calmDown(), go(vec(5000, 5000, 10));
    for (Recruit& x : g_roster) x.post = "follow", x.hospital = 0, x.loyalty = 100, x.rank = 0;
    const size_t crewNow = g_roster.size();
    g_bank.cash = 0;
    for (Turf& x : g_turfs) if (mine(x)) x.stash = 100;
    for (int i = 0; i < 70 && g_bank.cash == 0; ++i) economyTick(1, -1);
    for (int i = 0; i < 60; ++i) economyTick(1, -1);
    CHECK(g_roster.size() == crewNow);
    g_war.on = true;
    for (int i = 0; i < 600; ++i) { g_bank.cash = 0; for (Turf& x : g_turfs) x.stash = 0; economyTick(1, -1); }
    g_war.on = false;
    CHECK(g_roster.size() == crewNow);
    for (int i = 0; i < 180; ++i) { g_bank.cash = 0; for (Turf& x : g_turfs) x.stash = 0; economyTick(1, -1); }
    CHECK(g_roster.size() == crewNow);
    for (int i = 0; i < 180; ++i) { g_bank.cash = 0; for (Turf& x : g_turfs) x.stash = 0; economyTick(1, -1); }
    CHECK(g_roster.size() == crewNow && std::any_of(g_roster.begin(), g_roster.end(), [](const Recruit& x) { return x.post == "reserve"; }));
    for (Recruit& x : g_roster) x.post = "reserve";
    g_bank.cash = 10000, run(3);
    // the showroom
    calmDown(), go(vec(5000, 5000, 10));
    const size_t ents = W.size();
    showCar(0), run(3);
    CHECK(g_show.car.valid());
    g_show.play = true, run(30), shot(L"showroom");
    CHECK(g_show.index > 3);
    g_menuOpen = true, g_page = PageShow, g_sel = -1, run(0.2), g_menuOpen = false;
    g_show.play = false, run(3), closeShow(), run(1);
    CHECK(g_show.index < 0 && W.size() <= ents + 1);
}

// Roots, runners and the trade.
// The real buildings of a turf: their icons near you, guards at their doors, the right building for a racket, the runner.
// ---- Talking to the people at the shops (shopkeep.h) -------------------------------------------------------------------
namespace fakewords {  // the game's text table, as labels.h sees it
void* vt[2];
labels::Entry entry;
void lock(void*) {}
void unlock(void*) {}
labels::Entry* find(uint64_t*, uint32_t, bool, void*) { return &entry; }
void words() {}
void ready() {
    vt[1] = reinterpret_cast<void*>(&words);
    entry.vtable = vt, entry.words = "the game's";
    labels::g_game.lock = lock, labels::g_game.unlock = unlock, labels::g_game.find = find, labels::g_game.getWords = vt[1];
    labels::g_game.textLock = &entry;
    labels::g_state = labels::State::Ready;
}
}  // namespace fakewords
static Ped g_keeper;
static std::map<int, std::string> g_promptSaid;
static bool promptWordsTo(int id, const std::string& w) { g_promptSaid[id] = w; return true; }
static std::vector<Ped> keeperNear(float) { return exists(g_keeper) ? std::vector<Ped>{g_keeper} : std::vector<Ped>{}; }
static void press(const char* control) { g_ctrl = joaat(control), run(0.1); }
static void sShops() {
    run(4);
    calmDown();
    fakewords::ready();
    shop::g_people = keeperNear;
    const int ti = turfNamed("Arrow Stop");
    Turf& t = g_turfs[size_t(ti)];
    CHECK(!mine(t) && gangById(t.owner) != nullptr);
    int si = -1;
    for (size_t i = 0; i < t.spots.size() && si < 0; ++i) if (t.spots[i].paying) si = int(i);
    CHECK(si >= 0);
    if (si < 0) return;
    Spot& s = t.spots[size_t(si)];
    for (Turf& o : g_turfs) if (!mine(o) && &o != &t && dist2d(o.center, t.center) < 300.f) o.owner = kPlayerId;  // no sentries about
    g_keeper.a = add(KPed, vec(s.pos.x + 1.f, s.pos.y, 10.f), 0.f), g_keeper.b = 7;
    go(vec(s.pos.x + 2.5f, s.pos.y, 10.f)), run(1), calmDown();
    CHECK(turfAt(coords(me())) == ti);
    run(1);
    printf("  prompt %d on the keeper at %s on %s (%s)\n", shop::g_prompt, shop::shopName(s).c_str(), t.name.c_str(), t.owner.c_str());
    CHECK(shop::g_prompt != 0 && shop::g_on == g_keeper && shop::g_onSpot == si);
    // pressed: the game's list, with words of ours
    g_talkDone = true, run(0.3), g_talkDone = false, run(0.5);
    printf("  list open %d, %d rows, first \"%s\"\n", int(shop::g_list.open), g_listRows, labels::g_words[0].text.c_str());
    CHECK(shop::g_list.open && g_listRows == 5 && labels::g_words[0].text == "Who runs this street?" && std::string(fakewords::entry.words) == "Never mind");
    press("INPUT_GAME_MENU_ACCEPT");  // who runs it
    CHECK(!shop::g_list.open && g_listClosed >= 1 && !labels::g_words[0].ours);
    CHECK(!g_speech.empty() && g_speech.back().ped == g_keeper);
    if (!g_speech.empty()) printf("  says: %s\n", g_speech.back().text.c_str());
    // they say no
    shop::g_roll = [] { return 1.f; };
    g_talkDone = true, run(0.3), g_talkDone = false, run(0.5);
    press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_ACCEPT");
    CHECK(!s.won && s.refusedUntil > now());
    // and yes, once they'll listen again
    s.refusedUntil = 0;
    shop::g_roll = [] { return 0.f; };
    g_talkDone = true, run(0.3), g_talkDone = false, run(0.5);
    press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_ACCEPT");
    CHECK(s.won && shop::wonAt(t) == 1 && withShops(t, 10) == 9 && withShops(t, 1) == 1);
    if (!g_speech.empty()) printf("  says: %s\n", g_speech.back().text.c_str());
    g_talkDone = true, run(0.3), g_talkDone = false, run(0.5);
    CHECK(g_listRows == 3);  // nothing more to offer them
    press("INPUT_GAME_MENU_CANCEL");
    CHECK(!shop::g_list.open);
    g_menuOpen = true, g_page = PageTurf, g_sel = -1, run(0.2), shot(L"shops-turf");
    g_menuOpen = false;
    // kept
    s.won = false, loadShops();
    CHECK(s.won);
    // walking off closes the list
    g_talkDone = true, run(0.3), g_talkDone = false, run(0.5);
    CHECK(shop::g_list.open);
    go(vec(s.pos.x + 30.f, s.pos.y, 10.f)), run(0.5);
    CHECK(!shop::g_list.open && shop::g_prompt == 0);
    // the turf changes hands: over
    conquer(ti), calmDown();
    CHECK(mine(t) && shop::wonAt(t) == 0);
    s.won = false, loadShops();
    CHECK(!s.won);
    // on your own turf: how business is
    go(vec(s.pos.x + 2.5f, s.pos.y, 10.f)), run(1), calmDown(), run(1);
    g_talkDone = true, run(0.3), g_talkDone = false, run(0.5);
    CHECK(shop::g_list.open && g_listRows == 4);  // how's business, seen anything, anything you need, never mind
    press("INPUT_GAME_MENU_ACCEPT");
    CHECK(!g_speech.empty() && g_speech.back().text.find("a minute") != std::string::npos);
    if (!g_speech.empty()) printf("  says: %s\n", g_speech.back().text.c_str());
    // the game's prompts in our words: one per choice, on the person you face (shop staff are the game's own people)
    labels::g_promptWords = promptWordsTo;
    shop::g_people = [](float) { return std::vector<Ped>{}; };
    shop::g_facing = [] { return g_keeper; };
    go(vec(s.pos.x + 30.f, s.pos.y, 10.f)), run(1);
    go(vec(s.pos.x + 2.5f, s.pos.y, 10.f)), run(1), calmDown(), run(1);
    auto words = [] {
        std::string w;
        for (const shop::Option& o : shop::g_opts) w += (w.empty() ? "" : " | ") + g_promptSaid[o.id];
        return w;
    };
    printf("  own turf, prompts: %s\n", words().c_str());
    CHECK(shop::g_opts.size() == 1 && words() == "Talk business" && shop::g_on == g_keeper);  // three things to say: the list
    g_talkPressed = shop::g_opts[0].id, run(0.3), g_talkPressed = 0, run(0.5);
    CHECK(shop::g_list.open && shop::g_list.rows.size() == 4);
    printf("  list: %s, %zu rows\n", shop::g_list.title.c_str(), shop::g_list.rows.size());
    press("INPUT_GAME_MENU_ACCEPT");
    CHECK(!shop::g_list.open && !g_speech.empty() && g_speech.back().text.find("a minute") != std::string::npos);
    CHECK(shop::g_opts.size() == 1);  // up again for the next question
    // anything you need? they ask, you pay, the street earns more for an hour
    g_bank.cash = 5000;
    const float before = turfRate(t);
    double cashBefore = 0;
    g_talkPressed = shop::g_opts[0].id, run(0.3), g_talkPressed = 0, run(0.5);
    press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_ACCEPT");
    printf("  they need: %s\n", g_speech.empty() ? "-" : g_speech.back().text.c_str());
    CHECK(s.askFor >= 50 && !shop::g_list.open);
    const int asked = s.askFor;
    g_talkPressed = shop::g_opts[0].id, run(0.3), g_talkPressed = 0, run(0.5);
    CHECK(shop::g_list.open && shop::g_list.rows.size() == 4 && shop::g_list.rows[2] == shop::Pay);
    cashBefore = g_bank.cash;
    press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_ACCEPT");
    printf("  paid %d: %.1f -> %.1f a minute\n", asked, before, turfRate(t));
    CHECK(g_bank.cash <= cashBefore - asked + 5 && s.askFor == 0 && t.goodwillUntil > now() && turfRate(t) > before * 1.05f);
    printf("  then: %s\n", words().c_str());
    CHECK(words() == "How's business? | Seen anything?");  // nothing more they need, this hour: two, side by side
    t.owner = g_gangs[0].id, saveOwner(t), calmDown(), run(1);
    printf("  rival turf, prompts: %s\n", words().c_str());
    CHECK(words() == "Talk business");  // three things to say there now: the list
    g_talkPressed = shop::g_opts[0].id, run(0.3), g_talkPressed = 0, run(0.5);
    std::string rows;
    for (const std::string& w : shop::g_list.words) rows += (rows.empty() ? "" : " | ") + w;
    printf("  rival turf, the list: %s\n", rows.c_str());
    CHECK(shop::g_list.open && rows == "Who runs this street? | Seen anything? | We'll protect you now | Empty the till | Never mind");
    // The till: alone and unarmed they laugh at you; with your crew at your side it's yours, and the gang sends a car.
    {
        dropSentries(), g_sentryNext = g_simTime + 3600000ull;  // the car is what comes for you here, not a war on the spot
        auto crew = g_crew;
        g_crew.clear();
        const double cash0 = g_bank.cash;
        press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_ACCEPT");
        printf("  alone at the till: +%.0f, said %s\n", g_bank.cash - cash0, g_speech.empty() ? "-" : g_speech.back().text.c_str());
        CHECK(std::fabs(g_bank.cash - cash0) < 1.0 && s.shakenUntil == 0);
        g_crew = crew;
        for (CrewMember& c : g_crew) W[c.ped.a].pos = vec(ME().pos.x + 2.f, ME().pos.y, ME().pos.z);
        s.refusedUntil = 0;
        const int st0 = standing(t.owner);
        hit::g_next = 0, hit::g_gangNext.clear();
        run(1);
        g_talkPressed = shop::g_opts[0].id, run(0.3), g_talkPressed = 0, run(0.5);
        press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_DOWN"), press("INPUT_GAME_MENU_ACCEPT");
        printf("  with the crew: +%.0f, standing %d -> %d, hit %d, said %s\n", g_bank.cash - cash0, st0, standing(t.owner), int(hit::going()),
               g_speech.empty() ? "-" : g_speech.back().text.c_str());
        CHECK(g_bank.cash - cash0 >= 100 && s.shakenUntil > now() && standing(t.owner) <= st0 - 8 && (hit::going() || g_war.on));
        if (hit::going()) hit::end("test", false);
        if (g_war.on) endWar(false, "sim");
        dropSentries(), g_sentryNext = g_simTime + 3600000ull;
        for (auto& st : g_standing) st.second = 50;
        if (t.owner != g_gangs[0].id) t.owner = g_gangs[0].id, saveOwner(t);
        run(1);
        printf("  the till is empty now: %s\n", words().c_str());
        CHECK(words() == "Who runs this street? | We'll protect you now");
    }
    shop::g_roll = [] { return 0.f; };
    g_talkPressed = shop::g_opts[1].id, run(0.3), g_talkPressed = 0, run(0.5);
    printf("  after yes: %s\n", words().c_str());
    CHECK(s.won && words() == "Who runs this street? | Seen anything?");
    // one prompt per person (larp 0.7.0-hotfix1): ours opens the list. The war the rival's men start here first has to be
    // over: nobody talks business in one (how long it takes is down to chance).
    // No war or sentries for what's next: whether the rival's men start one here, and how it ends, is down to chance.
    if (g_war.on) endWar(false, "sim");
    dropSentries(), g_sentryNext = g_simTime + 3600000ull;
    for (auto& st : g_standing) st.second = 50;
    if (t.owner != g_gangs[0].id) t.owner = g_gangs[0].id, saveOwner(t);
    g_talkOnePer = true;
    go(vec(s.pos.x + 30.f, s.pos.y, 10.f)), run(1);
    go(vec(s.pos.x + 2.5f, s.pos.y, 10.f)), run(1), calmDown(), run(1);
    printf("  one per person: %s\n", words().c_str());
    CHECK(shop::g_onePer && shop::g_opts.size() == 1 && words() == "Talk business");
    g_talkPressed = shop::g_opts[0].id, run(0.3), g_talkPressed = 0, run(0.5);
    printf("  list open %d, %zu rows, %zu prompts\n", int(shop::g_list.open), shop::g_list.rows.size(), shop::g_opts.size());
    CHECK(shop::g_list.open && shop::g_list.rows.size() == 3);
    press("INPUT_GAME_MENU_ACCEPT");
    printf("  then: %s; said %s\n", words().c_str(), g_speech.empty() ? "-" : g_speech.back().text.c_str());
    CHECK(shop::g_opts.size() == 1 && words() == "Talk business" && !g_speech.empty() && g_speech.back().text.find("Come for this street") != std::string::npos);
    g_talkOnePer = false, shop::g_onePer = false;
    // the words don't take: the game's one prompt again, and the list
    labels::g_promptWords = [](int, const std::string&) { return false; };
    t.owner = g_gangs[1].id, saveOwner(t), calmDown(), run(1);
    CHECK(shop::g_opts.size() == 1 && shop::g_opts[0].c == shop::Bye);
    // and no text labels to lend either (as in larp 0.7.0-hotfix1): a list of ours, drawn like the game's
    labels::g_state = labels::State::Off;
    const int opened = g_listOpen;
    g_talkDone = true, run(0.3), g_talkDone = false, run(0.5);
    printf("  drawn list: open %d, drawn %d, %zu rows, title %s\n", int(shop::g_list.open), int(shop::g_list.drawn), shop::g_list.rows.size(), shop::g_list.title.c_str());
    CHECK(shop::g_list.open && shop::g_list.drawn && g_listOpen == opened && shop::g_list.rows.size() == 4);
    press("INPUT_GAME_MENU_DOWN"), run(0.2), shot(L"shops-list");
    press("INPUT_GAME_MENU_ACCEPT");
    CHECK(!shop::g_list.open && !g_speech.empty() && g_speech.back().ped == g_keeper);
    if (!g_speech.empty()) printf("  says: %s\n", g_speech.back().text.c_str());
    labels::g_state = labels::State::Ready;
    labels::g_promptWords = nullptr, shop::g_noWords = false;
    shop::g_facing = nullptr;
    shop::g_people = passersBy;
}

// ---- Talking to everybody else through the game's prompts: your crew, a rival's people, a cop, a fence, a favour ----------
static Ped g_faced;
static std::string promptWords() {
    std::string w;
    for (const shop::Option& o : shop::g_opts) w += (w.empty() ? "" : " | ") + g_promptSaid[o.id];
    return w;
}
static void pressPrompt(size_t i = 0) {
    if (i < shop::g_opts.size()) g_talkPressed = shop::g_opts[i].id;
    run(0.3), g_talkPressed = 0, run(0.5);
}
static void pick(int row) {  // in the open list, from the top
    for (int i = 0; i < row; ++i) press("INPUT_GAME_MENU_DOWN");
    if (shop::g_list.at != row) printf("  !! list at %d, open %d, not %d\n", shop::g_list.at, int(shop::g_list.open), row);
    press("INPUT_GAME_MENU_ACCEPT");
}
static void faceNew(const Ped& p) {  // walk off and up to P, facing them
    g_faced = Ped{};
    const Vector3 at = ME().pos;
    go(vec(at.x + 40.f, at.y, at.z)), run(0.6);
    W[p.a].pos = vec(at.x + 1.5f, at.y, at.z);
    go(at), g_faced = p, run(1.2);
}
static void sTalk() {
    run(4);
    calmDown();
    fakewords::ready();
    labels::g_promptWords = promptWordsTo;
    shop::g_people = [](float) { return std::vector<Ped>{}; };
    shop::g_facing = [] { return g_faced; };
    g_bank.cash = 50000;
    int ti = -1;
    for (size_t i = 0; i < g_turfs.size() && ti < 0; ++i)
        if (mine(g_turfs[i]) && !g_turfs[i].safe && !g_turfs[i].spots.empty()) ti = int(i);
    CHECK(ti >= 0);
    if (ti < 0) return;
    Turf& t = g_turfs[size_t(ti)];
    go(t.center), calmDown(), run(1);
    // your crew: orders
    Recruit* r = follower(0);
    CHECK(r != nullptr);
    if (r) {
        const int rid = r->id;
        Ped cp;
        for (const CrewMember& c : g_crew) if (c.rid == rid) cp = c.ped;
        faceNew(cp);
        printf("  crew: %s (kind %d)\n", promptWords().c_str(), int(shop::g_kind));
        CHECK(shop::g_kind == shop::KCrew && promptWords() == "Orders");
        pressPrompt();
        printf("  crew list: %s, %zu rows\n", shop::g_list.title.c_str(), shop::g_list.rows.size());
        CHECK(shop::g_list.open && shop::g_list.rows[0] == shop::Status && shop::g_list.rows[1] == shop::GuardHere);
        pick(0);
        printf("  says: %s\n", g_speech.empty() ? "-" : g_speech.back().text.c_str());
        CHECK(!g_speech.empty() && g_speech.back().text.find("Level") != std::string::npos);
        pressPrompt(), pick(1);
        CHECK(recruitById(rid) && recruitById(rid)->post == t.name);
        setPost(rid, "follow"), ensureFollowers(), run(3);
        // one who sells weapons: their page of the menu
        const int wasSpec = recruitById(rid)->spec;
        recruitById(rid)->spec = spec::Corner;
        for (const CrewMember& c : g_crew) if (c.rid == rid) cp = c.ped;
        W[cp.a].pos = vec(ME().pos.x + 1.5f, ME().pos.y, ME().pos.z);
        faceNew(cp);
        printf("  dealer: %s\n", promptWords().c_str());
        CHECK(promptWords() == "Weapons and orders");
        pressPrompt();
        CHECK(shop::g_list.open && shop::g_list.rows[0] == shop::Stock && shop::g_list.rows[1] == shop::Status);
        const double cash = g_bank.cash;
        W[cp.a].pos = vec(ME().pos.x + 1.5f, ME().pos.y, ME().pos.z);
        pick(0);
        CHECK(g_menuOpen && g_page == PageTalk && g_talkTo == rid && !shop::g_list.open);
        g_keyEnter = true, run(0.1);  // the Enter that picked the line buys nothing
        CHECK(std::fabs(g_bank.cash - cash) < 50);
        g_menuOpen = false, g_page = PageMain;
        recruitById(rid)->spec = wasSpec;
        run(1);
    }
    // a hand for a racket of yours: somebody at a building that suits it works for it
    {
        int k = -1, si = -1;
        for (int kind = 0; kind < racket::Count && k < 0; ++kind)
            for (size_t i = 0; i < t.spots.size() && k < 0; ++i)
                if ((t.spots[i].paying) && !suitsAs(t.spots[i], kind).empty()) k = kind, si = int(i);
        printf("  hire: racket %d at spot %d\n", k, si);
        if (k >= 0) {
            const RacketSlot was = t.rackets[1];
            t.rackets[1] = RacketSlot{}, t.rackets[1].kind = k;
            Spot& s = t.spots[size_t(si)];
            const Ped keeper{add(KPed, vec(s.pos.x + 1.f, s.pos.y, 10.f), 0.f), 7};
            go(vec(s.pos.x + 2.5f, s.pos.y, 10.f)), calmDown();
            faceNew(keeper);
            CHECK(shop::g_kind == shop::KShop && promptWords() == "Talk business");
            pressPrompt();
            CHECK(shop::g_list.open && shop::g_list.rows.size() == 5 && shop::g_list.rows[3] == shop::Hire);
            printf("  row: %s\n", shop::g_list.words.size() > 3 ? shop::g_list.words[3].c_str() : "-");
            CHECK(!rightBuilding(t, k));
            pick(3);
            CHECK(s.hired && rightBuilding(t, k));
            s.hired = false, loadShops();
            CHECK(s.hired);
            t.rackets[1] = was;
        }
    }
    // a cop, where you have something to lose
    {
        const Ped cop{add(KPed, vec(t.center.x + 3.f, t.center.y, 10.f), 0.f), 7};
        g_relGroup[cop.a] = joaat("COP");
        go(t.center), calmDown();
        const int d = districtAt(t.center);
        CHECK(d >= 0);
        if (d >= 0) {
            g_districts[size_t(d)].heat = 50.f;
            faceNew(cop);
            printf("  cop: %s\n", promptWords().c_str());
            CHECK(shop::g_kind == shop::KCop && promptWords() == "Make this go away | Anything I should know?");
            const double cash = g_bank.cash;
            pressPrompt(1);
            printf("  says: %s\n", g_speech.empty() ? "-" : g_speech.back().text.c_str());
            pressPrompt(0);
            printf("  heat %.0f, paid %.0f\n", g_districts[size_t(d)].heat, cash - g_bank.cash);
            CHECK(g_districts[size_t(d)].heat <= 16.f && g_bank.cash < cash);
        }
        deleteEntity(cop);
    }
    // a fence on a turf of yours
    for (size_t fi = 0; fi < g_turfs.size(); ++fi) {
        Turf& ft = g_turfs[fi];
        int si = -1;
        for (size_t i = 0; i < ft.spots.size() && si < 0; ++i) if (mainKind(ft.spots[i]) == "fence") si = int(i);
        if (si < 0) continue;
        if (!mine(ft)) conquer(int(fi)), calmDown();
        const Spot& s = ft.spots[size_t(si)];
        const Ped fence{add(KPed, vec(s.pos.x + 1.f, s.pos.y, 10.f), 0.f), 7};
        go(vec(s.pos.x + 2.5f, s.pos.y, 10.f)), calmDown();
        faceNew(fence);
        printf("  fence on %s: %s\n", ft.name.c_str(), promptWords().c_str());
        CHECK(shop::g_kind == shop::KFence && promptWords() == "What's moving? | Keep it between us");
        if (ft.district >= 0) g_districts[size_t(ft.district)].heat = 30.f;
        pressPrompt(1);
        CHECK(ft.district < 0 || g_districts[size_t(ft.district)].heat <= 20.5f);
        printf("  then: %s\n", promptWords().c_str());
        CHECK(promptWords() == "What's moving?");
        deleteEntity(fence);
        break;
    }
    // a rival's people on their street
    {
        int ri = -1;
        for (size_t i = 0; i < g_turfs.size() && ri < 0; ++i)
            if (!mine(g_turfs[i]) && !g_turfs[i].safe && gangById(g_turfs[i].owner) && !warWait(int(i))) ri = int(i);
        CHECK(ri >= 0);
        if (ri >= 0) {
            Turf& rt = g_turfs[size_t(ri)];
            go(rt.center), calmDown();
            for (int i = 0; i < 30 && g_sentries.empty(); ++i) run(0.5);
            printf("  sentries on %s: %zu\n", rt.name.c_str(), g_sentries.size());
            CHECK(!g_sentries.empty());
            if (!g_sentries.empty()) {
                faceNew(g_sentries[0]);
                printf("  sentry: %s\n", promptWords().c_str());
                CHECK(shop::g_kind == shop::KSentry && promptWords() == "Have a word");
                pressPrompt(), pick(0);
                printf("  says: %s\n", g_speech.empty() ? "-" : g_speech.back().text.c_str());
                shop::g_roll = [] { return 0.f; };
                pressPrompt(), pick(1);
                CHECK(g_sentries.empty() && rt.scaredUntil > now() && !g_war.on);
                for (int i = 0; i < 10; ++i) run(0.5);
                CHECK(g_sentries.empty());  // none while they're scared
                rt.scaredUntil = 0;
                for (int i = 0; i < 30 && g_sentries.empty(); ++i) run(0.5);
                if (!g_sentries.empty()) {
                    shop::g_roll = [] { return 1.f; };
                    faceNew(g_sentries[0]);
                    pressPrompt(), pick(1);
                    printf("  not scared: war %d\n", int(g_war.on));
                    CHECK(g_war.on && g_war.turf == ri);
                    endWar(false, "test");
                }
            }
        }
    }
    // a favour: the answers in the game's list
    {
        const int d = districtAt(t.center);
        const Ped asks{add(KPed, vec(t.center.x + 3.f, t.center.y, 10.f), 0.f), 7};
        if (d >= 0 && !g_districts[size_t(d)].boss) conquerDistrict(g_districts[size_t(d)].name), calmDown();  // favours are asked where you run things
        go(t.center), calmDown();
        g_favour = Favour{};
        g_favour.on = true, g_favour.kind = 0, g_favour.district = d, g_favour.ped = asks, g_favour.name = "Dre Pike", g_favour.until = now() + 600000;
        faceNew(asks);
        printf("  favour: %s\n", promptWords().c_str());
        CHECK(shop::g_kind == shop::KFavour && promptWords() == "What do you need?");
        pressPrompt();
        printf("  favour list: %s, %zu rows, %s\n", shop::g_list.title.c_str(), shop::g_list.rows.size(), shop::g_list.words.empty() ? "-" : shop::g_list.words[0].c_str());
        CHECK(shop::g_list.open && shop::g_list.rows.size() == 3 && shop::g_list.rows[2] == shop::Refuse);
        const double cash = g_bank.cash;
        pick(0);
        CHECK(!g_favour.on && g_bank.cash < cash);
    }
    shop::g_roll = [] { return frand(0.f, 1.f); };
    labels::g_promptWords = nullptr;
    shop::g_facing = nullptr;
    shop::g_people = passersBy;
}

// ---- Holding up the game's shops (robbery.h) ---------------------------------------------------------------------------------
static int64_t g_simWallet = 100;
static uint32_t g_simSite = 0;
static Vector3 g_simSiteAt{};
static void sRob() {
    run(4);
    calmDown();
    rob::g_wallet = [] { return g_simWallet; };
    rob::g_siteNear = [](const Vector3& at) { return dist2d(at, g_simSiteAt) < 30.f ? g_simSite : 0u; };
    int ri = -1;
    for (size_t i = 0; i < g_turfs.size() && ri < 0; ++i)
        if (!mine(g_turfs[i]) && !g_turfs[i].safe && gangById(g_turfs[i].owner) && !g_turfs[i].spots.empty()) ri = int(i);
    CHECK(ri >= 0);
    if (ri < 0) return;
    Turf& rt = g_turfs[size_t(ri)];
    const Gang* g = gangById(rt.owner);
    g_simSiteAt = rt.spots[0].pos, g_simSite = 0x8D4614B5u;
    go(vec(g_simSiteAt.x + 3.f, g_simSiteAt.y, 10.f)), calmDown(), run(1);
    // cash up, but not armed and not wanted: shopping, or a sale
    g_armed = 0, g_stars = 0, g_simWallet += 120, run(1.5);
    CHECK(rt.scaredUntil < now());
    // a hold-up, with none of their lookouts about
    dropSentries(), g_sentryNext = now() + 600000;
    const int cred = g_bank.cred, was = standing(g->id);
    g_armed = 1, g_simWallet += 340, run(1.5);
    printf("  held up %s: scared %d, cred %d -> %d, standing %d -> %d\n", rt.name.c_str(), int(rt.scaredUntil > now()), cred, g_bank.cred, was,
           standing(g->id));
    CHECK(rt.scaredUntil > now() && g_bank.cred > cred && standing(g->id) < was);
    // the same shop again, too soon: nothing
    const int cred2 = g_bank.cred;
    g_simWallet += 200, run(1.5);
    CHECK(g_bank.cred == cred2);
    // another shop of theirs, with their lookouts out front: they open fire, the war for the turf
    g_armed = 0, rt.scaredUntil = 0, g_simSite = 0x1D2C3B4Au, g_sentryNext = 0, run(6);
    const bool posted = g_sentryTurf == ri && !g_sentries.empty();
    g_armed = 1, g_simWallet += 300, run(2);
    printf("  held up with lookouts there: %d posted, war %d\n", int(posted), int(g_war.on));
    CHECK(posted && g_war.on);
    if (g_war.on) endWar(false, "sim");
    run(1), calmDown();
    g_armed = 0, g_simSite = 0;
    // a rival hits a business of yours
    int mi = -1;
    for (size_t i = 0; i < g_turfs.size() && mi < 0; ++i)
        if (mine(g_turfs[i]) && !g_turfs[i].safe)
            for (const Spot& s : g_turfs[i].spots) if (s.paying) mi = int(i);
    CHECK(mi >= 0);
    if (mi < 0) return;
    for (size_t i = 0; i < g_turfs.size(); ++i)  // only this one can be hit
        if (int(i) != mi && mine(g_turfs[i])) g_turfs[i].robbedUntil = now() + 3600000;
    Turf& mt = g_turfs[size_t(mi)];
    mt.roots = 200.f;
    const float rate = turfRate(mt);
    rob::g_roll = [] { return 0.f; };
    rob::minute(-1);
    printf("  %s held up: rate %.0f -> %.0f, roots %.0f\n", mt.name.c_str(), rate, turfRate(mt), mt.roots);
    CHECK(mt.robbedUntil > now() && mt.roots == 170.f && std::fabs(turfRate(mt) - rate * 0.75f) < 0.5f);
    // with a guard there it doesn't happen
    mt.robbedUntil = 0, mt.roots = 200.f;
    Recruit* r = follower(0);
    CHECK(r != nullptr);
    if (r) {
        setPost(r->id, mt.name), run(1);
        rob::minute(-1);
        CHECK(mt.robbedUntil == 0 && mt.roots == 200.f);
        setPost(r->id, "follow");
    }
    rob::g_roll = [] { return frand(0.f, 1.f); };
    rob::g_wallet = wallet;
    for (Turf& t : g_turfs) t.robbedUntil = 0;
}

// ---- The map in our colours (overlay.h), with a make-believe VISE ---------------------------------------------------------
namespace fakevise {
std::map<std::string, uint32_t> styles, sprites, rows, keys;
std::map<uint32_t, std::string> rowLabel, keyText;
std::map<std::string, uint32_t> styleParent, styleFlags, styleRow;
std::map<std::string, std::vector<uint8_t>> pictures;
int removedRows = 0;
uint32_t hashOf(std::map<std::string, uint32_t>& m, const std::string& n, uint32_t base) {
    auto f = m.find(n);
    return f != m.end() ? f->second : (m[n] = base + uint32_t(m.size()));
}
vise_status_t VISE_CALL spriteAdd(void*, const vise_gameui_map_sprite_v1* s, uint32_t* out) {
    if (!s->rgba || s->width != 128 || s->height != 128) return VISE_ERR_INVALID_ARG;
    pictures[s->name].assign(s->rgba, s->rgba + 128 * 128 * 4);
    *out = hashOf(sprites, s->name, 0x4D535052);
    return VISE_OK;
}
vise_status_t VISE_CALL styleAdd(void*, const vise_gameui_map_style_v1* s, uint32_t* out) {
    if ((s->flags & VISE_GAMEUI_MAP_STYLE_SCALE) && (s->scale < 0.5f || s->scale > 2.f)) return VISE_ERR_INVALID_ARG;
    styleParent[s->name] = s->parent_style, styleFlags[s->name] = s->flags, styleRow[s->name] = s->flags & VISE_GAMEUI_MAP_STYLE_CATEGORY ? s->category : 0;
    *out = hashOf(styles, s->name, 0x4D53544C);
    return VISE_OK;
}
vise_status_t VISE_CALL rowAdd(void*, const vise_gameui_map_row_v1* r, uint32_t* out) {
    *out = hashOf(rows, r->name, 0x52000000);
    rowLabel[*out] = r->label;
    return VISE_OK;
}
vise_status_t VISE_CALL rowRemove(void*, uint32_t) { ++removedRows; return VISE_OK; }
vise_status_t VISE_CALL textKey(void*, const char* text, uint32_t* out) {
    *out = hashOf(keys, text, 0x54000000);
    keyText[*out] = text;
    return VISE_OK;
}
vise_status_t VISE_CALL textKeyRelease(void*, uint32_t) { return VISE_OK; }
int get(void* out, uint32_t size) {
    vise_gameui_api_v1 ui{};
    ui.size = sizeof(ui), ui.version = 1, ui.available = 1;
    ui.map_sprite_add = spriteAdd, ui.map_style_add = styleAdd, ui.map_row_add = rowAdd, ui.map_row_remove = rowRemove;
    ui.text_key = textKey, ui.text_key_release = textKeyRelease;
    memcpy(out, &ui, std::min<size_t>(size, sizeof(ui)));
    return 1;
}
}  // namespace fakevise
static void writePicture(const std::wstring& path, const std::vector<uint8_t>& px) {  // a PPM on grey: tests/draw_shot.py-free
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return;
    fprintf(f, "P6 128 128 255\n");
    for (size_t i = 0; i < px.size(); i += 4) {
        const int a = px[i + 3];
        for (int c = 0; c < 3; ++c) fputc((px[i + c] * a + 90 * (255 - a)) / 255, f);
    }
    fclose(f);
}
static void sOverlay() {
    overlay::g_getApi = fakevise::get;
    run(4);
    calmDown();
    CHECK(overlay::g_state == overlay::State::On);
    printf("  %zu looks, %zu styles, %zu sprites, %zu rows\n", overlay::g_looks.size(), fakevise::styles.size(), fakevise::sprites.size(), fakevise::rows.size());
    CHECK(overlay::g_looks.size() == g_gangs.size() + 1 && overlay::g_row != 0);
    for (const auto& [owner, l] : overlay::g_looks) {
        printf("  %-12s #%06X %-4s %s\n", owner.c_str(), l.colour, l.tag.c_str(), fakevise::rowLabel[l.group].c_str());
        CHECK(l.style && l.prime && l.group && l.area && !l.tag.empty());
        for (const char* size : {"", "_prime"}) {  // in its own row, and on the map outside that row too
            const std::string name = "vicewars_" + owner + size;
            CHECK(fakevise::styleRow[name] == l.group && fakevise::styleParent[name] != 0);
        }
    }
    std::set<uint32_t> colours;
    for (const auto& [owner, l] : overlay::g_looks) colours.insert(l.colour);
    CHECK(colours.size() == overlay::g_looks.size());  // every gang its own
    int badges = 0, named = 0, circles = 0;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        circles += g_turfs[i].areaBlip != 0, badges += g_turfs[i].dotBlip != 0;
        named += overlay::g_names.count(i) && overlay::g_names[i].key;
    }
    printf("  %d circles, %d badges, %d named\n", circles, badges, named);
    CHECK(circles > 0 && badges == circles && named == badges);
    for (size_t i = 0; i < g_turfs.size(); ++i)
        if (g_turfs[i].dotBlip && !mine(g_turfs[i])) { printf("  hover: %s\n", overlay::g_names[i].text.c_str()); break; }
    for (size_t i = 0; i < g_turfs.size(); ++i)
        if (g_turfs[i].dotBlip && mine(g_turfs[i])) { printf("  hover: %s\n", overlay::g_names[i].text.c_str()); break; }
    std::set<std::string> circleStyles;  // every owner a circle of the game's no other owner has, its badge in that colour
    for (const auto& [owner, l] : overlay::g_looks) {
        circleStyles.insert(l.circle);
        CHECK(l.area == joaat(l.circle.c_str()));
    }
    CHECK(circleStyles.size() == overlay::g_looks.size() && overlay::g_looks[kPlayerId].circle == g_cfg.playerStyle);
    CHECK(overlay::colourOf("lowtide") == overlay::g_looks["lowtide"].colour && (ownerColour("lowtide") >> 8) == overlay::g_looks["lowtide"].colour);
    // the legend follows what you hold
    const int ti = turfNamed("Arrow Stop");
    const int before = overlay::turfsOf(kPlayerId);
    go(g_turfs[size_t(ti)].center), run(1), calmDown();
    conquer(ti), calmDown(), run(6);
    const std::string label = fakevise::rowLabel[overlay::g_looks[kPlayerId].group];
    printf("  legend: %s\n", label.c_str());
    CHECK(label.find("(" + std::to_string(before + 1) + ")") != std::string::npos && fakevise::removedRows >= 1);
    CHECK(g_turfs[size_t(ti)].dotBlip != 0 && overlay::g_names[size_t(ti)].text.find("yours") != std::string::npos);
    // the pictures, to look at
    for (const auto& [name, px] : fakevise::pictures) writePicture(g_dataDir + L"\\badge-" + widen(name) + L".ppm", px);
    overlay::g_getApi = nullptr;
}

static void sSpots() {
    run(4);
    calmDown();
    g_bank.cash = 500000, g_bank.cred = g_bank.lifetime = 3000;
    const int ti = turfNamed("Propane Yard"), si = turfNamed("Arrow Stop");
    conquer(ti), calmDown(), conquer(si), calmDown();
    Turf& t = g_turfs[size_t(ti)];
    Turf& u = g_turfs[size_t(si)];  // a hotel, a corner store and a gas station
    int paying = 0;
    for (const Spot& s : u.spots) paying += s.paying;
    printf("  %s: %zu buildings, %d that pay; %s: %zu\n", u.name.c_str(), u.spots.size(), paying, t.name.c_str(), t.spots.size());
    CHECK(u.spots.size() >= 2 && paying >= 2 && !t.spots.empty());
    CHECK(g_turfs[size_t(turfNamed("Home Block"))].spots.empty());  // your own street has none
    // a guard's door
    go(u.center), run(0.5), calmDown();
    Vector3 pos{}, hang{};
    CHECK(doorSpot(u, coords(me()).z, &pos, &hang) && dist2d(pos, hang) <= 5.5f);
    // the icons of the businesses that pay you, only near
    run(3);
    const size_t icons = g_shopIcons.size();
    printf("  %zu icons near %s\n", icons, u.name.c_str());
    CHECK(icons >= 2);
    g_menuOpen = true, g_page = PageTurf, g_sel = -1, run(0.2), shot(L"spots-turf");
    g_menuOpen = false;
    go(vec(5000, 5000, 10)), run(2);
    CHECK(g_shopIcons.empty());
    // the right building: a grow house by the warehouse earns 10% more
    g_board[node::DirtyWork] = true;
    t.rackets[0] = RacketSlot{}, t.rackets[1] = RacketSlot{};
    t.pieces.clear();
    go(t.center), run(0.5), calmDown();
    openRacket(size_t(ti), racket::GrowHouse);
    CHECK(t.rackets[0].kind == racket::GrowHouse);
    const Spot* s = suitedSpot(t, racket::GrowHouse, t.center);
    CHECK(s != nullptr);
    if (!s) return;
    t.pieces.clear();
    Piece p;
    p.kind = kUnitPiece + unitOf(racket::GrowHouse, 1), p.id = g_nextPiece++, p.pos = vec(s->pos.x + 400.f, s->pos.y, 10.f);
    t.pieces.push_back(p);
    const float away = racketRate(t, t.rackets[0], true, false);
    t.pieces.back().pos = vec(s->pos.x + 10.f, s->pos.y, 10.f);
    const float by = racketRate(t, t.rackets[0], true, false);
    printf("  grow house by the %s: %.2f -> %.2f $/min\n", spotWords(suitsAs(*s, racket::GrowHouse)), away, by);
    CHECK(rightBuilding(t, racket::GrowHouse) && std::fabs(by - away * (1.f + kRightBuilding)) < 0.01f);
    // what the ghost shows while you put one down, and the mark on the building
    go(vec(s->pos.x + 5.f, s->pos.y, 10.f)), run(0.5);
    g_menuOpen = true, g_page = PageEquipment, g_racket = 0;
    for (int row = 0; row < 24 && g_ghostRow != kUnitPiece + unitOf(racket::GrowHouse, 1); ++row) g_sel = row, run(0.1);
    run(1);
    CHECK(g_hasSuited && g_suitedBlip != 0 && ghostNote().find("10%") != std::string::npos);
    shot(L"spots-ghost");
    g_menuOpen = false, run(0.5);
    CHECK(!g_hasSuited && g_suitedBlip == 0);
    // the runner: when the money comes, near a turf with roots
    u.roots = 120.f;
    go(u.center), run(0.5), calmDown();
    g_runnerDue = true;
    run(3);
    CHECK(g_runner.ped.valid() && exists(g_runner.ped) && g_runner.stops.size() >= 1);
    for (int i = 0; i < 150 && g_runner.ped.valid(); ++i) calmDown(), run(1);
    CHECK(!g_runner.ped.valid() && !g_runner.making);  // gone again after its round
    g_runnerDue = true;
    go(vec(5000, 5000, 10)), run(65);
    CHECK(!g_runner.ped.valid() && !g_runnerDue);  // nobody near: no runner, and it waits for the next round
}

static void sRoots() {
    run(4);
    calmDown();
    g_bank.cash = 500000, g_bank.cred = g_bank.lifetime = 3000;
    std::vector<int> ts = {turfNamed("Propane Yard"), turfNamed("Tiki Point"), turfNamed("Boat Works")};
    for (int i : ts) {
        CHECK(i >= 0);
        if (i >= 0) conquer(i), calmDown();
    }
    go(vec(5000, 5000, 10));
    g_roster.clear(), g_bank.cash = 500000;
    Turf& a = g_turfs[size_t(ts[0])];
    Turf& b = g_turfs[size_t(ts[1])];
    Turf& c = g_turfs[size_t(ts[2])];
    const auto minutes = [](int n) { for (int i = 0; i < n; ++i) { calmDown(); economyTick(60, -1); } };
    // from before roots.txt: an hour for what is yours, and no street cred for it
    _wremove((g_dataDir + L"\\roots.txt").c_str());
    loadRoots();
    CHECK(rootStep(a) == 2 && a.rootPeak == 2);
    // growing
    for (Turf* x : {&a, &b, &c}) x->roots = 0, x->rootPeak = 0, x->stash = 0;
    const float fresh = turfRate(a);
    CHECK(carriedCut(a) < 0.f);
    minutes(14);
    CHECK(rootStep(a) == 0 && a.stash > 0.f);
    const int cred = g_bank.cred;
    minutes(2);
    CHECK(rootStep(a) == 1 && g_bank.cred > cred && turfRate(a) > fresh * 1.15f);
    const double cash = g_bank.cash;
    minutes(5);  // the runner has been
    CHECK(g_bank.cash > cash && a.earned > 0 && a.stash < turfRate(a) * 5.f);
    CHECK(rootPace(a, true) == rootPace(a, false) + 1.f);
    for (int s = 0; s < kRootSteps; ++s) {
        a.roots = kRoots[s].from;
        printf("  %-18s %5.1f $/min, defence %d, runner keeps %.0f%%\n", kRoots[s].name, turfRate(a), turfDefence(a), 100.f * carriedCut(a));
        CHECK(rootStep(a) == s);
    }
    const int paid = a.rootPeak;
    a.roots = 599.5f, minutes(1);
    CHECK(rootStep(a) == 5 && a.rootPeak == 5 && paid < 5);
    const int after = g_bank.cred;
    rootsLost(a);
    CHECK(rootStep(a) == 4);
    a.roots = 599.5f, minutes(1);
    CHECK(g_bank.cred == after);  // not twice
    // what stands there: a yard, a bar, and a boatyard where a fence does business
    printf("  %s: %s, %d shops, %d/5, %s\n  %s: %s, %d shops, %d/5, %s\n  %s: %s, %d shops, %d/5, %s%s\n", a.name.c_str(), kTurfTypes[a.type].name, a.shops, a.stars,
           a.about.c_str(), b.name.c_str(), kTurfTypes[b.type].name, b.shops, b.stars, b.about.c_str(), c.name.c_str(), kTurfTypes[c.type].name, c.shops, c.stars,
           c.about.c_str(), c.fence ? ", fence" : "");
    CHECK(a.type == ttype::Yard && fits(a, racket::GrowHouse) && !fits(a, racket::ChopShop) && !fits(a, racket::Laundromat));
    CHECK(b.type == ttype::Nightlife && streetRoom(b) > 0.f && streetRoom(a) == 0.f && !b.about.empty());
    CHECK(c.fence && c.water && fits(c, racket::Dock) && c.stars >= 4);
    // the trade: a grow house in the yard sells in the bar, the rest through the fence
    g_board[node::DirtyWork] = true;
    for (Turf& x : g_turfs)
        if (mine(x) && !x.safe && &x != &a && &x != &b && &x != &c) x.owner = "lowtide";  // only these three
    for (Turf* x : {&a, &b, &c}) x->rackets[0] = RacketSlot{}, x->rackets[1] = RacketSlot{};
    go(a.center), run(0.5), calmDown();
    const int nearTurf = ts[0];
    openRacket(size_t(nearTurf), racket::ChopShop);  // no garage here
    CHECK(a.rackets[0].kind < 0);
    g_menuOpen = true, g_page = PageRackets, g_sel = -1, run(0.2), shot(L"trade-rackets");
    g_menuOpen = false;
    openRacket(size_t(nearTurf), racket::GrowHouse);
    CHECK(a.rackets[0].kind == racket::GrowHouse);
    while (unitsPlaced(a, racket::GrowHouse) < kRoom[1]) {
        Piece p;
        p.kind = kUnitPiece + unitOf(racket::GrowHouse, 1), p.id = g_nextPiece++, p.pos = a.center;
        a.pieces.push_back(p);
    }
    go(vec(5000, 5000, 10));
    tradeUpdate();
    const float base = racketRate(a, a.rackets[0], true, false), with = racketRate(a, a.rackets[0], true);
    printf("  trade: made %.1f, room %.1f, %.0f%% on the street, grow house %.1f -> %.1f $/min, +%.1f\n", g_trade.made, g_trade.room, 100.f * g_trade.share, base, with, tradeRate());
    CHECK(g_trade.made > 0.f && g_trade.room > 0.f && g_trade.fence && with > base * 1.2f && std::fabs(tradeRate() - (with - base)) < 0.05f);
    const int shops = b.shops;
    b.shops = 0, tradeUpdate();  // no street: all of it through the fence
    CHECK(g_trade.share == 0.f && std::fabs(tradeBonus() - kFencePrice) < 0.001f);
    c.fence = false, tradeUpdate();
    CHECK(tradeBonus() == 0.f);
    c.fence = true, b.shops = shops;
    const float heat = g_districts[size_t(b.district)].heat;
    minutes(1);
    CHECK(b.streetLure > 0.f && moneyLure(b) > 0.f && g_districts[size_t(b.district)].heat >= heat - 1.f);
    g_menuOpen = true, g_page = PageBusiness, g_sel = 2, run(0.2), shot(L"trade-page");
    g_page = PageMain, g_sel = -1, run(0.2), shot(L"trade-main");
    go(b.center), run(0.5), calmDown();
    g_page = PageTurf, g_sel = 6, run(0.2), shot(L"trade-turf");
    g_menuOpen = false;
    go(vec(5000, 5000, 10));
    // a boat goes along with the runner
    c.rackets[1].kind = racket::Dock, c.rackets[1].level = 1, c.rackets[1].waiting = true;
    Piece p;
    p.kind = kUnitPiece + unitOf(racket::Dock, 1), p.id = g_nextPiece++, p.pos = c.center, c.pieces.push_back(p);
    c.roots = 20.f;
    minutes(5);
    CHECK(!c.rackets[1].waiting);
    c.rackets[1] = RacketSlot{};
    // saved and back
    a.defended = 3;
    const float roots = a.roots;
    const double ea = a.earned;
    saveRoots();
    a.roots = 0, a.defended = 0, a.earned = 0;
    loadRoots();
    CHECK(std::fabs(a.roots - roots) < 0.2f && a.defended == 3 && std::fabs(a.earned - ea) < 1.0);
    // junk in the file, and the supply lines of an older 0.8, do no harm
    if (FILE* f = _wfopen((g_dataDir + L"\\roots.txt").c_str(), L"w")) fprintf(f, "Propane Yard | nan | 99 | inf | -4\n> green | x | 9 | 1\n> none | 1\n|||\npot | nan\n"), fclose(f);
    loadRoots();
    CHECK(a.roots >= 0.f && a.rootPeak <= 5 && std::isfinite(g_trade.made));
    g_bank.cash = 10000;
}

// ---- Key Lento for learners, and hits (hit.h) ------------------------------------------------------------------------------
// The police, while you're wanted: the crew fights them, and stops once you aren't.
static void sLaw() {
    run(4);
    calmDown();
    while (!g_roster.empty()) fire(g_roster.back().id);
    for (int i = 0; i < 3; ++i) hire(0);
    run(10);
    CHECK(g_crew.size() >= 2);
    const Vector3 at = coords(me());
    const uint64_t cop = add(KPed, vec(at.x + 25.f, at.y, at.z), 0);
    W[cop].hp = 1000000, W[cop].target = kMe, g_relGroup[cop] = law::kPolice;  // it lives through the test
    run(3);
    CHECK(!law::on());  // no stars: they're left alone
    for (const CrewMember& c : g_crew) CHECK(W[c.ped.a].target != cop);
    g_stars = 1, W[cop].target = 0, W[cop].shooting = false;
    run(3);
    CHECK(!law::on());  // one star, and they only want a word
    W[cop].target = kMe;  // it opens fire now and then
    for (int i = 0; i < 90 && !law::on(); ++i) run(1);
    W[cop].target = 0, run(3);
    CHECK(law::on());  // and counts for the rest of it, firing or not
    g_stars = 0, run(2);
    CHECK(!law::on());
    g_stars = 2, W[cop].target = kMe;
    run(3);
    int onIt = 0;
    for (const CrewMember& c : g_crew) onIt += W[c.ped.a].target == cop || W[c.ped.a].walkTo == cop;  // at it, or on the way
    printf("  wanted: police near %zu, crew on the cop %d of %zu, groups hostile %d\n", law::g_cops.size(), onIt, g_crew.size(), int(law::g_was.on));
    CHECK(law::on() && onIt >= 1 && law::g_was.on);
    g_stars = 0;
    W[cop].target = 0;
    run(4);
    int back = 0;  // told to follow you again (in the game that ends their fight; here it only moves them)
    for (const CrewMember& c : g_crew) back += c.following;
    printf("  not wanted: %d of %zu back with you, groups as they were %d\n", back, g_crew.size(), int(!law::g_was.on));
    CHECK(!law::on() && !law::g_was.on && back == int(g_crew.size()));
}

static void sTrouble() {
    run(4);
    calmDown();
    while (!g_roster.empty()) fire(g_roster.back().id);
    for (int i = 0; i < 3; ++i) hire(0);
    run(10);
    CHECK(g_crew.size() >= 2);
    const Vector3 at = coords(me());
    auto onHim = [](uint64_t who) {
        int n = 0;
        for (const CrewMember& c : g_crew) n += W[c.ped.a].target == who || W[c.ped.a].walkTo == who;
        return n;
    };
    const uint64_t owner = add(KPed, vec(at.x + 20.f, at.y, at.z), 0);  // you took his car
    W[owner].hp = 1000000, W[owner].civ = true;
    run(3);
    CHECK(!trouble::on() && onHim(owner) == 0);  // he only stands there
    W[owner].fists = true, W[owner].target = kMe;
    run(15);
    CHECK(!trouble::on() && onHim(owner) == 0);  // no weapon in hand
    ME().hitBy.clear();
    for (const CrewMember& c : g_crew) W[c.ped.a].hitBy.clear();
    W[owner].target = 0, W[owner].fists = false;
    run(2);
    CHECK(!trouble::on());  // armed, and leaves you alone
    W[owner].target = kMe;
    for (int i = 0; i < 60 && !trouble::on(); ++i) run(1);
    run(3);
    printf("  he shoots: foes %zu, crew on him %d of %zu\n", trouble::g_foes.size(), onHim(owner), g_crew.size());
    CHECK(trouble::on() && onHim(owner) >= 1);
    W[owner].target = 0;
    for (const CrewMember& c : g_crew) W[c.ped.a].target = 0;
    run(26);
    CHECK(!trouble::on());  // he stopped
    W[owner].target = kMe;
    for (int i = 0; i < 60 && !trouble::on(); ++i) run(1);
    CHECK(trouble::on());  // and starts again
    W[owner].hp = 0;
    run(4);
    int back = 0;
    for (const CrewMember& c : g_crew) back += c.following;
    printf("  he is down: %d of %zu back with you\n", back, g_crew.size());
    CHECK(!trouble::on() && back == int(g_crew.size()));
    const uint64_t other = add(KPed, vec(at.x + 20.f, at.y, at.z), 0), prey = add(KPed, vec(at.x + 45.f, at.y, at.z), 0);
    W[other].hp = W[prey].hp = 1000000, W[other].target = prey, W[prey].civ = true;
    run(20);
    CHECK(!trouble::on());  // shoots at somebody else, the other way
    W.erase(other), W.erase(prey);
    const uint64_t cop = add(KPed, vec(at.x + 20.f, at.y, at.z), 0);  // an officer is law.h's
    W[cop].hp = 1000000, W[cop].target = kMe, g_relGroup[cop] = law::kPolice;
    run(20);
    CHECK(!trouble::on());
    W.erase(cop);
}

static void sHit() {
    run(4);
    calmDown();
    // Key Lento: the two strongest gangs hold nothing there (an old turfs.txt and save are turned around when they load)
    int starters = 0, strong = 0;
    for (const Turf& t : g_turfs)
        if (starterTurf(t)) ++starters, strong += strongGang(t.owner) || strongGang(t.firstOwner);
    printf("  Key Lento: %d turfs, %d of the strongest gangs; strong: sangre %d, bellacqua %d, lowtide %d\n", starters, strong,
           int(strongGang("sangre")), int(strongGang("bellacqua")), int(strongGang("lowtide")));
    CHECK(starters >= 25 && strong == 0 && strongGang("sangre") && strongGang("bellacqua") && !strongGang("lowtide"));
    Turf* lt = nullptr;
    for (Turf& t : g_turfs)
        if (!lt && starterTurf(t) && !t.safe && !mine(t)) lt = &t;
    CHECK(lt != nullptr);
    if (!lt) return;
    const std::string first = lt->owner;
    lt->owner = "sangre";
    keepStarterEasy();
    CHECK(lt->owner == lt->firstOwner && !strongGang(lt->owner));
    // nor do they come for one of yours there
    for (auto& s : g_standing) s.second = 0;
    lt->owner = kPlayerId;
    go(lt->center), calmDown();
    int byStrong = 0, planned = 0;
    for (int i = 0; i < 30; ++i) {
        planAttack(Force::Raid);
        if (g_attack.phase != Attack::None) ++planned, byStrong += strongGang(g_attack.gang);
        removeBlip(g_attack.dot);
        g_attack = Attack{};
    }
    printf("  attacks planned on %s: %d, by the strongest %d\n", lt->name.c_str(), planned, byStrong);
    CHECK(planned == 30 && byStrong == 0);
    lt->owner = first;
    for (auto& s : g_standing) s.second = 50;
    // A hit: bad blood with Low Tide, you driving, in Vice City
    const Turf* vc = nullptr;
    for (const Turf& t : g_turfs)
        if (!vc && !starterTurf(t) && districtOf(t) && districtOf(t)->region == "Vice City") vc = &t;
    CHECK(vc != nullptr);
    if (!vc) return;
    { const uint64_t c = add(KCar, vc->center, 0); ME().car = c, ME().seat = -1; }
    go(vec(vc->center.x + 300.f, vc->center.y, 10.f)), calmDown();
    g_standing["lowtide"] = 5;
    hit::g_roll = [] { return 0.f; };
    hit::g_next = 0, hit::g_gangNext.clear();
    hit::minute();
    run(3);
    CHECK(hit::g_hit.stage == hit::Hit::Tail && hit::g_hit.gang == "lowtide" && hit::g_hit.people.size() >= 2);
    if (hit::g_hit.stage != hit::Hit::Tail) return;
    const float gap0 = dist2d(coords(hit::g_hit.car), coords(me()));
    run(25);
    const float gap1 = exists(hit::g_hit.car) ? dist2d(coords(hit::g_hit.car), coords(me())) : -1.f;
    printf("  the hit car: %.0f m -> %.0f m, way %d (%s), stage %d\n", gap0, gap1, hit::g_hit.way, hit::kWayNames[hit::g_hit.way], int(hit::g_hit.stage));
    CHECK(gap1 >= 0.f && gap1 < gap0 - 40.f);
    // all of them down: it pays
    const double cash = g_bank.cash;
    const int cred = g_bank.cred, size = hit::g_hit.size;
    for (const Ped& p : hit::g_hit.people) W[p.a].hp = 0;
    run(1);
    printf("  beaten: cash +%.0f (expected %d), cred %d -> %d\n", g_bank.cash - cash, hit::cashFor(size), cred, g_bank.cred);
    CHECK(!hit::going() && std::fabs(g_bank.cash - cash - hit::cashFor(size)) < 1.0 && g_bank.cred > cred);
    // not again so soon
    hit::minute(), run(1);
    CHECK(!hit::going());
    // on foot: none
    hit::g_next = 0, hit::g_gangNext.clear();
    const uint64_t car = ME().car;
    ME().car = 0, ME().seat = -2;
    hit::minute(), run(1);
    CHECK(!hit::going());
    ME().car = car, ME().seat = -1;
    // gone without a fight (a load): no pay
    hit::minute(), run(3);
    CHECK(hit::going());
    const double cash2 = g_bank.cash;
    for (const Ped& p : hit::g_hit.people) deleteEntity(p);
    deleteEntity(hit::g_hit.car);
    run(2);
    CHECK(!hit::going() && std::fabs(g_bank.cash - cash2) < 1.0);
    // Key Lento: the strongest send nobody there, the others still may
    g_standing["lowtide"] = 50, g_standing["sangre"] = 0;
    hit::g_next = 0, hit::g_gangNext.clear();
    go(vec(lt->center.x, lt->center.y, 10.f)), calmDown();
    hit::minute(), run(1);
    CHECK(!hit::going());
    g_standing["manglares"] = 10;
    hit::minute(), run(3);
    CHECK(hit::going() && hit::g_hit.gang == "manglares");
    if (hit::going()) hit::end("test", false);
    for (auto& s : g_standing) s.second = 50;
    hit::g_roll = [] { return 1.f; };
    ME().car = 0, ME().seat = -2;
    // The menu key, chosen in the menu: Enter won't do (the menu needs it), F12 will
    const int key0 = g_cfg.menuKey;
    g_menuOpen = true, g_page = PageMain;
    g_pickedKey = 0, g_pickKey = true;
    onKey(VK_RETURN, 0, 0, FALSE, FALSE, FALSE, FALSE), run(0.3);
    CHECK(g_pickKey && g_cfg.menuKey == key0 && g_menuOpen);
    onKey(VK_F12, 0, 0, FALSE, FALSE, FALSE, FALSE), run(0.3);
    const int saved = int(GetPrivateProfileIntW(L"keys", L"menu", 0, (g_dir + L"\\TurfWar.ini").c_str()));
    printf("  menu key %s, in TurfWar.ini %d, menu open %d\n", keyName(g_cfg.menuKey).c_str(), saved, int(g_menuOpen));
    CHECK(!g_pickKey && g_cfg.menuKey == VK_F12 && saved == VK_F12 && g_menuOpen);
    onKey(VK_F12, 0, 0, FALSE, FALSE, FALSE, FALSE), run(0.3);  // and it closes the menu
    CHECK(!g_menuOpen);
    setMenuKey(key0);
}

// A save from 0.7 with turfs far off that the map of 1.0.0 doesn't have, and a TurfWar.ini without a menu key.
static void sUpgrade() {
    run(4);
    int mineN = 0;
    for (auto& t : g_turfs)
        if (mine(t)) printf("  turf %s (%s) stash %.0f\n", t.name.c_str(), g_districts[size_t(t.district)].name.c_str(), t.stash), ++mineN;
    printf("  moved %d, menu key %d, mine %d\n", g_movedTurfs, g_cfg.menuKey, mineN);
    CHECK(g_movedTurfs == 4);
    CHECK(g_cfg.menuKey == VK_F11);
    CHECK(mineN == 15);  // Home Block, the 10 of Key Lento and the 4 that moved
    const std::wstring save = g_dataDir + L"\\save.ini";
    CHECK(iniString(save, L"owners", L"Glassworks", "").empty());
    moveLostTurfs();  // once only
    CHECK(g_movedTurfs == 4);
}

static void scenario(const std::string& name) {
    rob::g_roll = [] { return 1.f; };  // no rivals' hold-ups but in "rob", and the random numbers as they were
    hit::g_roll = [] { return 1.f; };  // and no hits but in "hit"
    if (name == "upgrade") return sUpgrade();
    if (name == "hit") return sHit();
    if (name == "moved") {  // started in plugins\ beside a mods\ that has the save: it came along
        CHECK(!g_saveFrom.empty());
        CHECK(GetFileAttributesW((g_dataDir + L"\\save.ini").c_str()) != INVALID_FILE_ATTRIBUTES);
        CHECK(GetFileAttributesW((g_dir + L"\\TurfWar.ini").c_str()) != INVALID_FILE_ATTRIBUTES);
        int mine = 0;
        for (const Turf& t : g_turfs) mine += t.owner == kPlayerId;
        printf("moved: %d turfs yours after the move\n", mine);
        CHECK(mine > 0);  // the base save has 5
        run(10);
        return;
    }
    if (name == "law") return sLaw();
    if (name == "trouble") return sTrouble();
    if (name == "roots") return sRoots();
    if (name == "spots") return sSpots();
    if (name == "shops") return sShops();
    if (name == "talk") return sTalk();
    if (name == "rob") return sRob();
    if (name == "overlay") return sOverlay();
    if (name == "gang") return sGang();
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
