// ARCHIVED 2026-12-18: the tables (src/data.h) and the menu page and card (src/gang_pages.h) of the supply lines.
// See README.md here. Not built: nothing includes this file.

// ---- src/data.h ----
// The two nodes (in kNodes, branch Money; ids node::SupplyLines, node::LongHaul at the end of the money nodes):
//    {"lines", BranchMoney, "Supply lines", 45, node::None, "Let your rackets feed each other: three of them, on any of your turfs, make one line of business that pays by itself."},
//    {"haul", BranchMoney, "Long haul", 240, node::SupplyLines, "Supply lines move up to 10 crates a minute instead of 4."},

// ---- Supply lines (roots.h) ------------------------------------------------------------------------------------------------
struct SupplyLine {
    const char *key, *name, *text;
    int stage[3];
    float worth;  // $ for a crate
    int cost;     // to set it up, once
};
const SupplyLine kLines[] = {
    {"green", "Special brownies", "Nana's secret ingredient, sold to people who have been losing all night", {racket::GrowHouse, racket::FoodTruck, racket::Bingo}, 10.f, 800},
    {"muscle", "Fixed fights", "the fighters get patched up, the losers get a bill, and you knew the score", {racket::FightClub, racket::Clinic, racket::Insurance}, 12.f, 2000},
    {"iron", "Ghost guns", "stolen cars go in, guns nobody ever made come out, and leave by boat", {racket::ChopShop, racket::Workshop, racket::Dock}, 18.f, 4000},
    {"white", "Party powder", "in by boat, better after the lab, gone before sunrise", {racket::Dock, racket::DrugLab, racket::BackRoom}, 26.f, 8000},
    {"ghost", "Phantom coin", "a coin that doesn't exist, praised on the radio and washed until it does", {racket::Crypto, racket::Radio, racket::Laundromat}, 32.f, 12000},
    {"paper", "Funny money", "fresh from the press, lost at your own tables, and clean by Monday", {racket::Press, racket::Bingo, racket::Laundromat}, 40.f, 18000},
};
constexpr int kLineCount = int(sizeof(kLines) / sizeof(kLines[0]));
struct LineStep {
    float from;  // minutes
    const char* name;
    float bonus;
    int cred;
};
const LineStep kLineStep[] = {{0.f, "Just started", 0.f, 0}, {30.f, "Regular customers", 0.15f, 5}, {120.f, "Known all over town", 0.30f, 10}, {300.f, "Household name", 0.50f, 20}};
constexpr int kLineSteps = int(sizeof(kLineStep) / sizeof(kLineStep[0]));
constexpr float kLineNear = 0.25f, kLineHeat = 0.03f;  // all three in one district; heat a minute for every crate

// ---- src/gang_pages.h ----
std::string linesTag() {
    if (!has(node::SupplyLines)) return "unlock board";
    int n = 0;
    for (int i = 0; i < kLineCount; ++i) n += lineRuns(i);
    return n ? perMinute(linesRate()) : "none yet";
}
std::vector<Item> linesPage() {
    std::vector<Item> items;
    items.push_back(header("SUPPLY LINES"));
    items.push_back(info("They make", perMinute(has(node::SupplyLines) ? linesRate() : 0.f)));
    items.push_back(info("Street cred, once for each", "5, 10 and 20"));
    for (int i = 0; i < kLineCount; ++i) {
        const SupplyLine& l = kLines[i];
        const LineNow n = lineNow(i);
        const bool open = g_lines[i].open;
        Item it = action(l.name, "Set it up once, and it pays for as long as all three run.", [i] { openLine(i); }, n.flow > 0.f ? money(l.cost) : "not complete");
        if (open) it = owned(it, ""), it.value = n.flow > 0.f ? perMinute(n.rate) : "stands still";
        else it = nodeGated(it, node::SupplyLines, l.cost);
        items.push_back(it);
    }
    items.push_back(backTo(PageMain));
    return items;
}
// Beside it: the selected line, stage by stage.
void drawLineCard(float bx, float by) {
    const int line = std::clamp(g_sel - 3, 0, kLineCount - 1);
    const SupplyLine& l = kLines[line];
    const LineState& st = g_lines[line];
    const LineNow n = lineNow(line);
    const uint32_t good = 0x22E5D4FF, bad = 0xFF8C42FF, plain = 0xF5EFFFE0, dim = 0x9B8DB8FF;
    const float bw = 0.24f, lh = 0.021f;
    const std::vector<std::string> text = wrap(upper(std::string(l.text).substr(0, 1)) + std::string(l.text).substr(1) + ".", 40);
    std::vector<std::pair<std::string, uint32_t>> foot;
    char b[160];
    if (n.flow > 0.f) {
        snprintf(b, sizeof(b), "%.1f crates a minute, %s each: %s.", n.flow, money(l.worth).c_str(), perMinute(n.rate).c_str());
        foot.push_back({b, good});
        if (n.flow >= lineCap()) foot.push_back({has(node::LongHaul) ? "As much as a line can move." : "More than 4 takes Long haul, on the board.", plain});
        else foot.push_back({std::string("Held back by the ") + lowerFirst(kRackets[l.stage[n.weak]].name) + ".", bad});
    } else {
        foot.push_back({std::string("Still needs: ") + lowerFirst(kRackets[l.stage[n.weak]].name) + ".", bad});
        if (kRackets[l.stage[n.weak]].money) foot.push_back({"With equipment put down.", bad});
    }
    foot.push_back({n.together ? "All in one district: 25% more." : "All three in one district: 25% more.", n.together ? good : dim});
    if (st.open) {
        const int s = lineStep(st);
        foot.push_back({std::string(kLineStep[s].name) + (s ? ": " + std::to_string(int(kLineStep[s].bonus * 100.f + 0.5f)) + "% more." : "."), good});
        if (s + 1 < kLineSteps) foot.push_back({std::string("In ") + span(kLineStep[s + 1].from - st.minutes) + ": " + kLineStep[s + 1].name + ", " + std::to_string(int(kLineStep[s + 1].bonus * 100.f + 0.5f)) + "%.", plain});
        foot.push_back({"Made so far: " + money(st.earned), plain});
    }
    foot.push_back({"It brings heat, and rivals to its turfs.", bad});
    const float row = 0.052f, bh = 0.022f + lh * float(text.size() + foot.size()) + row * 3.f + 0.030f;
    drawRect(bx, by, bw, bh, 0x0D0A1AEB);
    drawRect(bx, by, 0.003f, bh, st.open && n.flow > 0.f ? good : 0xFF2E88FF);
    float y = by + 0.010f;
    for (const std::string& s : text) drawText(s.c_str(), bx + 0.012f, y, 0.0145f, plain, 0), y += lh;
    y += 0.008f;
    for (int k = 0; k < 3; ++k) {
        const bool on = n.crates[k] > 0.f;
        drawRect(bx + 0.012f, y, bw - 0.024f, row - 0.008f, 0x2C2650FF);
        drawRect(bx + 0.012f, y, 0.003f, row - 0.008f, on ? k == n.weak && n.flow < lineCap() ? 0xFFC94AFF : good : bad);
        snprintf(b, sizeof(b), "%d  %s", k + 1, kRackets[l.stage[k]].name);
        drawText(b, bx + 0.020f, y + 0.004f, 0.0145f, plain, 0);
        if (on) snprintf(b, sizeof(b), "%.1f/min", n.crates[k]);
        else snprintf(b, sizeof(b), "missing");
        drawText(b, bx + bw - 0.018f, y + 0.004f, 0.0145f, on ? good : bad, 2);
        drawText(on ? g_turfs[size_t(n.best[k])].name.c_str() : has(kRackets[l.stage[k]].need) ? "open one on a turf of yours" : (std::string("on the board: ") + kNodes[kRackets[l.stage[k]].need].name).c_str(),
                 bx + 0.020f, y + 0.024f, 0.0125f, dim, 0);
        y += row;
    }
    y += 0.006f;
    for (const auto& f : foot) drawText(f.first.c_str(), bx + 0.012f, y, 0.0145f, f.second, 0), y += lh;
}
