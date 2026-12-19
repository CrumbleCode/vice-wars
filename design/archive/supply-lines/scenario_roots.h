// ARCHIVED 2026-12-18: the "roots" scenario of tests/scenarios.h with the supply lines (its turfs are those of the 0.7 map).
// Roots, runners and supply lines.
static void sRoots() {
    run(4);
    calmDown();
    g_bank.cash = 500000, g_bank.cred = g_bank.lifetime = 3000;
    const int home = turfNamed("Marina");
    std::vector<int> ts;
    conquer(home), calmDown();
    ts.push_back(home);
    for (size_t i = 0; i < g_turfs.size() && ts.size() < 3; ++i)
        if (!g_turfs[i].safe && int(i) != home && g_turfs[i].district == g_turfs[size_t(home)].district) conquer(int(i)), calmDown(), ts.push_back(int(i));
    CHECK(ts.size() == 3);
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
    // a supply line: one stage on each turf
    for (int n : {int(node::SupplyLines), int(node::DirtyWork)}) g_board[n] = true;
    a.rackets[0] = RacketSlot{}, b.rackets[0] = RacketSlot{}, c.rackets[0] = RacketSlot{};
    openLine(0);
    CHECK(!g_lines[0].open && lineNow(0).flow == 0.f);
    const racket::Id need[] = {racket::GrowHouse, racket::FoodTruck, racket::Bingo};
    for (int k = 0; k < 3; ++k) {
        go(g_turfs[size_t(ts[size_t(k)])].center), run(0.5), calmDown();
        openRacket(size_t(ts[size_t(k)]), need[k]);
        CHECK(g_turfs[size_t(ts[size_t(k)])].rackets[0].kind == need[k]);
    }
    go(vec(5000, 5000, 10));
    g_menuOpen = true, g_page = PageLines, g_sel = 3, run(0.2), shot(L"lines-ready");
    const double was = g_bank.cash;
    openLine(0), openLine(0);
    CHECK(g_lines[0].open && g_bank.cash == was - kLines[0].cost);
    LineNow n = lineNow(0);
    printf("  first line: %.2f crates, $%.1f a minute, held back by %s, %s\n", n.flow, n.rate, kRackets[kLines[0].stage[n.weak]].name, n.together ? "one district" : "spread");
    CHECK(n.flow > 0.f && n.flow < 1.f && n.together && n.weak != 1);
    for (int k : {0, 2}) while (unitsPlaced(g_turfs[size_t(ts[size_t(k)])], need[k]) < kRoom[1]) {
        Piece p;
        p.kind = kUnitPiece + unitOf(need[k], 1), p.id = g_nextPiece++, p.pos = g_turfs[size_t(ts[size_t(k)])].center;
        g_turfs[size_t(ts[size_t(k)])].pieces.push_back(p);
    }
    CHECK(std::fabs(lineNow(0).flow - 1.f) < 0.01f);
    const double one = lineNow(0).rate;
    minutes(31);
    CHECK(lineStep(g_lines[0]) == 1 && g_lines[0].peak == 1 && double(lineNow(0).rate) > one);
    CHECK(g_lines[0].earned > 29 * one && g_linePot < 6 * double(lineNow(0).rate));
    CHECK(a.lineLure > 0.f && moneyLure(b) > 0.f);
    g_sel = 3, run(0.2), shot(L"lines-running");
    g_sel = 6, run(0.2), shot(L"lines-missing");
    g_page = PageMain, g_sel = -1, run(0.2), shot(L"lines-main");
    go(a.center), run(0.5), calmDown();
    g_page = PageTurf, g_sel = 8, run(0.2), shot(L"roots-turf");
    g_menuOpen = false;
    go(vec(5000, 5000, 10));
    // a stage falls away: it stands still and slips back; nothing is lost for good
    const float ran = g_lines[0].minutes;
    b.rackets[0].shut = 4;
    minutes(3);
    CHECK(lineNow(0).flow == 0.f && !g_lines[0].ran && std::fabs(g_lines[0].minutes - (ran - 9.f)) < 0.01f);
    b.rackets[0].shut = 0;
    minutes(1);
    CHECK(g_lines[0].ran);
    for (RacketSlot* s : {&a.rackets[0], &b.rackets[0], &c.rackets[0]}) s->level = 5;
    b.rackets[0].level = 5;
    CHECK(lineNow(0).flow <= lineCap());
    // a boat goes along with the runner
    a.rackets[1].kind = racket::Dock, a.rackets[1].level = 1, a.rackets[1].waiting = true;
    Piece p;
    p.kind = kUnitPiece + unitOf(racket::Dock, 1), p.id = g_nextPiece++, p.pos = a.center, a.pieces.push_back(p);
    minutes(5);
    CHECK(!a.rackets[1].waiting);
    a.rackets[1] = RacketSlot{};
    // saved and back
    a.defended = 3;
    const float roots = a.roots, lm = g_lines[0].minutes;
    const double ea = a.earned;
    saveRoots();
    a.roots = 0, a.defended = 0, a.earned = 0, g_lines[0] = LineState{};
    loadRoots();
    CHECK(std::fabs(a.roots - roots) < 0.2f && a.defended == 3 && std::fabs(a.earned - ea) < 1.0 && g_lines[0].open && std::fabs(g_lines[0].minutes - lm) < 1.f);
    // junk in the file does no harm
    if (FILE* f = _wfopen((g_dataDir + L"\\roots.txt").c_str(), L"w")) fprintf(f, "Marina | nan | 99 | inf | -4\n> green | x | 9 | 1\n> none | 1\n|||\npot | nan\n"), fclose(f);
    loadRoots();
    CHECK(a.roots >= 0.f && a.rootPeak <= 5 && g_lines[0].peak <= 3 && std::isfinite(g_linePot));
    g_bank.cash = 10000;
}
