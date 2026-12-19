// The menu pages of 0.6: the turf you stand on, the unlock board, the districts, rides and colours. Part of turfwar.cpp
// (included inside its namespace, with the menu).
#pragma once

int g_district = 0, g_branch = 0, g_racket = 0;  // whose page is open

// What can't be undone takes a second Enter within 5 seconds.
std::string g_sure;
uint64_t g_sureUntil = 0;
bool sure(const std::string& what) {
    if (g_sure == what && now() < g_sureUntil) {
        g_sure.clear();
        return true;
    }
    g_sure = what, g_sureUntil = now() + 5000;
    notifyf("Press Enter again to %s.", what.c_str());
    return false;
}

// A row for something the unlock board opens, for money.
Item nodeGated(Item i, node::Id need, double cash) {
    if (!has(need)) {
        const NodeInfo& k = kNodes[need];
        i.mark = Item::Locked;
        i.value = std::string("Board: ") + k.name;
        i.desc = std::string("LOCKED. Opens with ") + k.name + " on the unlock board (" + kBranches[k.branch].name + ", " +
                 std::to_string(k.cred) + " street cred). " + i.desc;
    } else if (g_bank.cash < cash) {
        i.mark = Item::TooDear;
        i.desc = "You can't pay for this yet. " + i.desc;
    }
    return i;
}
Item backTo(int page) {
    return action("Back", "Back.", [page] { g_page = page; });
}
std::string perMinute(float v) { return money(double(v)) + "/min"; }
std::string distanceText(const Vector3& to) {
    const float d = dist2d(coords(me()), to);
    char b[32];
    if (d < 1000.f) snprintf(b, sizeof(b), "%.0f m", d);
    else snprintf(b, sizeof(b), "%.1f km", d / 1000.f);
    return b;
}
bool managed(int here) {  // a turf of yours that can be built out, and you are on it
    return here >= 0 && here < int(g_turfs.size()) && mine(g_turfs[size_t(here)]) && !g_turfs[size_t(here)].safe;
}
std::string districtLine(const District& d) {
    if (d.boss) return "YOU RUN IT";
    return std::to_string(d.held) + "/" + std::to_string(d.need);
}

Item powerRow(int district) {  // who is in charge, in that gang's colour
    const Power p = powerIn(district);
    Item it = info(powerWord(p), powerName(p));
    if (p.held && p.tied == 1) it.tint = powerColour(p);
    return it;
}

void bayRows(std::vector<Item>& items, size_t ti);  // gang_pages.h
void tagRow(std::vector<Item>& items, int here);
void rootRows(std::vector<Item>& items, const Turf& t);
std::vector<Item> tradePage();
void whatsThere(std::vector<Item>& items, const Turf& t);
std::vector<Item> turfPageItems(size_t ti) {
    std::vector<Item> items;
    const Turf& t = g_turfs[ti];
    const District* d = districtOf(t);
    items.push_back(header(t.name + (d ? "  -  " + d->name : "")));
    items.push_back(info("Brings in", perMinute(turfRate(t))));
    if (now() < t.robbedUntil)
        items.push_back(info("Held up", "a quarter less for " + std::to_string((t.robbedUntil - now()) / 60000 + 1) + " more min"));
    items.push_back(info("Room in the stash", money(stashRoom(t))));
    if (d) {
        items.push_back(info("District", districtLine(*d)));
        const Power p = powerIn(t.district);
        if (p.top != kPlayerId || p.tied > 1) items.push_back(powerRow(t.district));  // you: the row above says it
        items.push_back(info("Heat", std::string(heatName(d->heat)) + "  " + std::to_string(int(d->heat)) + "/100"));
    }
    whatsThere(items, t);

    rootRows(items, t);
    const int sort = turfSort(t);
    items.push_back(header((sort == 1 ? "MONEY RACKETS  " : sort == 2 ? "SERVICES  " : "RACKETS  ") + std::to_string(racketCount(t)) + "/" + std::to_string(racketSlots())));
    for (int i = 0; i < 2; ++i) {
        const RacketSlot& s = t.rackets[i];
        if (s.kind < 0) continue;
        const Racket& r = kRackets[s.kind];
        const std::string shut = s.shut > 0 ? "SHUT for " + std::to_string(s.shut) + " min. " : "";
        if (r.money) {
            int waiting = 0;
            for (const auto& u : t.stored) waiting += kUnits[u.first].racket == s.kind ? u.second : 0;
            const int placed = unitsPlaced(t, s.kind);
            items.push_back(action(r.name, shut + (waiting ? std::to_string(waiting) + " pieces of equipment are yours and wait to be put down. " : "") +
                                               "Put down equipment, or make it bigger. Now about " + perMinute(racketRate(t, s, true)) + ".",
                                   [i] { g_racket = i, g_page = PageEquipment; },
                                   std::to_string(placed) + "/" + std::to_string(kRoom[s.level]) + (waiting ? "  !" : "")));
            continue;
        }
        if (s.kind == racket::ChopShop)
            items.push_back(action("Sell the car you're in",
                                   "For parts, every 4 minutes. Fast cars pay best, and a higher level pays more. Not for your own cars.",
                                   [ti] { chopCar(ti); }));
        const std::string name = std::string(r.name) + "  Lv " + std::to_string(s.level);
        const std::string desc = shut + r.text + " Now " + perMinute(racketRate(t, s)) + ".";
        if (s.level < kRacketLevels) {
            const int price = racketPrice(t, s.kind, s.level + 1);
            items.push_back(nodeGated(action(name, desc + " Enter: to level " + std::to_string(s.level + 1) + ".",
                                             [ti, i] { upgradeRacket(ti, i); }, "up: " + money(price)),
                                      levelNeed(s.kind, s.level + 1), price));
        } else {
            items.push_back(owned(action(name, desc + " Nothing left to improve.", readOnly), "full"));
        }
    }
    if (racketCount(t) < racketSlots())
        items.push_back(action(sort == 1 ? "Open another money racket" : sort == 2 ? "Open another service" : "Open a racket",
                               sort ? "Of the same sort as what is here."
                                    : "For money, with equipment you put down and rivals who want it, or a service that helps you out. A turf is for one of the two.",
                               [] { g_page = PageRackets; }, "choose"));
    else if (!has(node::SecondRacket))
        items.push_back(info("Second racket", "on the unlock board"));
    if (sort == 1 || t.streetLure >= 5.f) items.push_back(info("Rivals' interest", lureWord(moneyLure(t))));

    items.push_back(header("SECURITY"));
    if (t.security + 1 < kSecurityCount) {
        const SecurityLevel& l = kSecurity[t.security + 1];
        const int price = buildPrice(t, float(l.cost));
        items.push_back(nodeGated(action(std::string("Build: ") + l.name, std::string("Now: ") + kSecurity[t.security].name + ". " + l.text,
                                         [ti] { buySecurity(ti); }, money(price)),
                                  l.need, price));
    } else {
        items.push_back(info("Security", kSecurity[t.security].name));
    }
    if (t.vault + 1 < kVaultCount) {
        const VaultLevel& l = kVaults[t.vault + 1];
        const int price = buildPrice(t, float(l.cost));
        items.push_back(nodeGated(action(std::string("Build: ") + l.name, std::string("Now: ") + kVaults[t.vault].name + ". " + l.text,
                                         [ti] { buyVault(ti); }, money(price)),
                                  node::None, price));
    } else {
        items.push_back(info("Stash", kVaults[t.vault].name));
    }
    int posted = 0;
    for (const Recruit& r : g_roster) posted += r.post == t.name;
    items.push_back(action("Guards", "Who stands guard here. People in reserve, or with you, can be posted.", [] { g_page = PageGuards; },
                           std::to_string(posted) + "/" + std::to_string(guardSlots())));

    items.push_back(header("CAR"));
    if (t.car.kind >= 0)
        items.push_back(action(kCars[t.car.kind].name, "Yours, and it belongs here: take it where you like. Left behind it's back in 4 minutes; wrecked in 10, for a tenth of its price.",
                               [] { g_page = PageTurfCar; }, carStatus(t)));
    else
        items.push_back(nodeGated(action("Put a car here", "Buy a car that waits for you on this turf, and comes back to it when you lose it.", [] { g_page = PageTurfCar; }, "choose"),
                                  node::Garage, 0));

    bayRows(items, ti);
    tagRow(items, int(ti));

    items.push_back(header("BASE"));
    items.push_back(action("Build your base",
                           "Cover, walls, strong points and a hang-out. You see where a piece will stand before you pay, and can move it later.",
                           [] { g_page = PagePieces; },
                           std::to_string(piecesPlaced(t)) + "/" + std::to_string(kSecurity[t.security].pieces)));
    if (d && d->boss && !d->landmark && d->respect >= kRespect[5].from) {
        const int price = landmarkPrice(*d);
        Item it = action(std::string("Raise ") + kLandmarks[d->perk].name,
                         "Your landmark, for good: turfs in this district earn 10% more, and its old owners never come for all of it again. It lands "
                         "in front of you.",
                         [ti] { raiseLandmark(ti); }, money(price) + " + " + std::to_string(kLandmarkCred) + " cred");
        it.ghost = kLandmarkPiece + d->perk;
        items.push_back(gated(it, 0, price, kLandmarkCred));
    }
    if (has(node::BlockParty)) {
        const int price = partyPrice(t);
        items.push_back(nodeGated(action("Throw a block party",
                                         "25 less heat in the district, and street cred: more with a nice hang-out. Once every 20 minutes.",
                                         [ti] { throwParty(ti); }, money(price)),
                                  node::None, price));
    }
    for (int i = 0; i < 2; ++i) {
        if (t.rackets[i].kind < 0) continue;
        const std::string what = std::string("close ") + kRackets[t.rackets[i].kind].name;
        items.push_back(action(std::string("Close ") + kRackets[t.rackets[i].kind].name,
                               "Makes room for another one. You get " + money(closingPays(t, i)) + " for it: 30% of what it cost, and half the price of its equipment.", [ti, i, what] {
                                   if (sure(what)) closeRacket(ti, i);
                               }));
    }
    items.push_back(action("Main menu", "Crew, the unlock board, districts, rivals.", [] { g_page = PageMain; }));
    return items;
}

extern int g_moveBack;
std::vector<Item> racketPageItems(size_t ti) {
    std::vector<Item> items;
    const Turf& t = g_turfs[ti];
    const int sort = turfSort(t);
    items.push_back(header("OPEN A RACKET"));
    items.push_back(info("Cash", money(g_bank.cash)));
    for (const bool gold : {true, false}) {
        if (sort && sort != (gold ? 1 : 2)) continue;
        items.push_back(header(gold ? "FOR MONEY" : "SERVICES"));
        if (!sort) items.push_back(info(gold ? "You put down equipment" : "They help you out", gold ? "rivals come for it" : "only improved"));
        for (int k = 0; k < racket::Count; ++k) {
            const Racket& r = kRackets[k];
            if (r.money != gold || t.rackets[0].kind == k || t.rackets[1].kind == k) continue;
            if ((k == racket::Dock && !t.water && !(t.fits >> k & 1u)) || !fits(t, k)) continue;  // only what its buildings are good for
            const int price = racketPrice(t, k, 1);
            std::string d = r.text;
            if (gold) {
                const UnitInfo& u = kUnits[unitOf(k, 1)];
                d += std::string(" Comes with its first ") + lowerFirst(u.name) + ", room for " + std::to_string(kRoom[1]) + ".";
                d += r.heat >= 0.04f ? " Heat: high." : r.heat >= 0.015f ? " Heat: some." : " Heat: hardly any.";
            } else {
                RacketSlot first;
                first.kind = k, first.level = 1;
                d += " Starts at " + perMinute(racketRate(t, first)) + ".";
                d += r.heat >= 0.05f ? " Heat: some." : r.heat > 0.f ? " Heat: hardly any." : r.heat < 0.f ? " Takes heat away." : " No heat.";
            }
            if (productRacket(k)) d += " What it makes sells for more on your own streets.";
            if (k == t.op) d += " The old operation here: it earns half again as much.";
            if (const Spot* s = suitedSpot(t, k, coords(me())))
                d += std::string(" Set up by the ") + spotWords(suitsAs(*s, k)) + " it earns 10% more: it is marked while you put it down.";
            items.push_back(nodeGated(action(r.name, d,
                                             [ti, k] {
                                                 openRacket(ti, k);
                                                 for (int i = 0; i < 2; ++i)
                                                     if (g_turfs[ti].rackets[i].kind == k) g_racket = i, g_page = kRackets[k].money ? PageEquipment : PageTurf;
                                             },
                                             money(price)),
                                      r.need, price));
            items.back().ghost = racketGhost(k);
        }
    }
    items.push_back(backTo(PageTurf));
    return items;
}

// A money racket: its equipment, and its size.
std::vector<Item> equipmentPageItems(size_t ti) {
    std::vector<Item> items;
    const Turf& t = g_turfs[ti];
    const int i = g_racket;
    const RacketSlot& s = t.rackets[i];
    if (s.kind < 0 || !kRackets[s.kind].money) return turfPageItems(ti);
    const Racket& r = kRackets[s.kind];
    const int placed = unitsPlaced(t, s.kind), kinds = unitKinds(t, s.kind);
    std::string title = r.name;
    for (char& c : title) c = char(std::toupper(static_cast<unsigned char>(c)));
    items.push_back(header(title + "  " + std::to_string(placed) + "/" + std::to_string(kRoom[s.level])));
    items.push_back(info("Cash", money(g_bank.cash)));
    items.push_back(info(s.shut > 0 ? "Shut for" : s.kind == racket::Bingo || s.kind == racket::Dock || s.kind == racket::Crypto || s.kind == racket::BackRoom ? "Makes, on average" : "Makes",
                         s.shut > 0 ? std::to_string(s.shut) + " min" : perMinute(racketRate(t, s, true))));
    if (s.kind == racket::Crypto) items.push_back(info("The rate now", std::to_string(int(s.rate * 100.f)) + "%"));
    if (const District* d = districtOf(t); d && s.kind == racket::DrugLab)
        items.push_back(info("District heat", std::to_string(int(d->heat)) + (d->heat >= kLabHeat ? ": it can blow up" : ", blows up from " + std::to_string(int(kLabHeat)))));
    items.push_back(info("Different kinds", std::to_string(kinds) + "  (+" + std::to_string(int(std::lround(varietyBonus(t, s.kind) * 100.f))) + "%)"));
    items.push_back(info("Rivals' interest", lureWord(moneyLure(t))));
    items.push_back(header("EQUIPMENT"));
    for (int tier = 1; tier <= kGearTiers; ++tier) {
        const int u = unitOf(s.kind, tier);
        const UnitInfo& k = kUnits[u];
        const int price = unitPrice(t, u);
        const auto own = t.stored.find(u);
        const int stored = own == t.stored.end() ? 0 : own->second;
        int here = 0;
        for (const Piece& p : t.pieces) here += p.kind == kUnitPiece + u;
        const std::string d = "Tier " + std::to_string(tier) + ". Makes " + perMinute(k.income * turfValue(t) * g_eco.racketShare) + ", you have " + std::to_string(here) +
                              ". Every different kind adds " + std::to_string(int(std::lround((s.kind == racket::DrugLab ? kLabVariety : kVariety) * 100.f))) +
                              "% to all of it. Walk around to place it, Left and Right turn it, Enter puts it down.";
        Item it = stored ? action(k.name, "These are yours already. " + d, [ti, i, u] { buyUnit(ti, i, u); }, std::to_string(stored) + " free")
                         : nodeGated(action(k.name, d, [ti, i, u] { buyUnit(ti, i, u); }, money(price)), kGearNeed[tier - 1], price);
        it.ghost = kUnitPiece + u;
        items.push_back(it);
    }
    items.push_back(header("SIZE"));
    if (s.level < kRacketLevels) {
        const int price = racketPrice(t, s.kind, s.level + 1);
        items.push_back(nodeGated(action("Make it bigger", std::string("Now ") + kRoomName[s.level] + ", with room for " + std::to_string(kRoom[s.level]) + ". Next: " + kRoomName[s.level + 1] +
                                                               ", room for " + std::to_string(kRoom[s.level + 1]) + ".",
                                         [ti, i] { upgradeRacket(ti, i); }, money(price)),
                                  levelNeed(s.kind, s.level + 1), price));
    } else {
        items.push_back(info("As big as it gets", kRoomName[s.level]));
    }
    if (const int n = nearestUnit(t, s.kind); n >= 0) {
        const Piece& p = t.pieces[size_t(n)];
        const char* name = pieceName(p.kind);
        items.push_back(header("CLOSE TO YOU"));
        if (nearestPiece(t, true) == n) {
            Item it = action("Move it", std::string("Pick up the ") + name + " and put it down somewhere else on this turf, for free.",
                             [ti] {
                                 startMoving(ti);
                                 if (g_moving) g_moveBack = PageEquipment, g_page = PagePieces;
                             }, name);
            it.points = p.id;
            items.push_back(it);
        }
        Item it = action("Sell it", std::string("The ") + name + ", for half its price.", [ti, i] { sellUnit(ti, i); }, money(unitPrice(t, p.kind - kUnitPiece) / 2));
        it.points = p.id;
        items.push_back(it);
    }
    items.push_back(backTo(PageTurf));
    return items;
}

int g_moveBack = -1;  // the page you started moving something from
void movedPage() {
    if (g_moving) return;  // it can't stand there
    if (g_moveBack >= 0) g_page = g_moveBack;
    g_moveBack = -1;
}
std::vector<Item> piecePageItems(size_t ti) {
    std::vector<Item> items;
    const Turf& t = g_turfs[ti];
    if (const Piece* p = g_moving ? findPiece(size_t(g_movingTurf), g_moving) : nullptr) {
        items.push_back(header(std::string("MOVING: ") + pieceName(p->kind)));
        Item it = action("Put it down here", "Where you see it now. Walk around to place it; Left and Right turn it.", [] { stopMoving(true), movedPage(); });
        it.ghost = p->kind;
        items.push_back(it);
        items.push_back(action("Leave it where it was", "As if you never touched it.", [] { stopMoving(false), movedPage(); }));
        return items;
    }
    items.push_back(header("BASE  " + std::to_string(piecesPlaced(t)) + "/" + std::to_string(kSecurity[t.security].pieces) + " PIECES"));
    items.push_back(info("Defence from the base", std::to_string(coverDefence(t)) + "/" + std::to_string(kMaxCover)));
    for (const PieceTier& tier : kPieceTiers) {
        items.push_back(header(tier.name));
        for (int k = 0; k < kPieceCount; ++k) {
            const PieceInfo& p = kPieces[k];
            if (p.need != tier.need) continue;
            const int price = buildPrice(t, float(p.cost));
            std::string d = kPieceGroup[p.group];
            if (p.defence) d += " +" + std::to_string(p.defence) + " defence when you're away.";
            Item it = nodeGated(action(p.name, d + " Walk around to place it, Left and Right turn it, Enter puts it down.",
                                       [ti, k] { buyPiece(ti, k); }, money(price)),
                                p.need, price);
            it.ghost = k;
            items.push_back(it);
        }
    }
    const int any = nearestPiece(t, true), own = nearestPiece(t);
    if (any >= 0) {
        items.push_back(header("CLOSE TO YOU"));
        const char* name = pieceName(t.pieces[size_t(any)].kind);
        Item it = action("Move it", std::string("Pick up the ") + name + " and put it down somewhere else on this turf, for free.", [ti] { startMoving(ti); }, name);
        it.points = t.pieces[size_t(any)].id;
        items.push_back(it);
    }
    if (own >= 0) {
        const char* name = pieceName(t.pieces[size_t(own)].kind);
        Item it = action("Take it away", std::string("The ") + name + ". You get half its price back.", [ti] { sellPiece(ti); }, name);
        it.points = t.pieces[size_t(own)].id;
        items.push_back(it);
    }
    items.push_back(backTo(PageTurf));
    return items;
}

std::string carText(const CarInfo& k);
// The car of a turf: pick one, or what to do with the one it has.
std::vector<Item> turfCarPageItems(size_t ti) {
    std::vector<Item> items;
    const Turf& t = g_turfs[ti];
    const TurfCar& c = t.car;
    if (c.kind >= 0) {
        std::string title = kCars[c.kind].name;
        for (char& ch : title) ch = char(std::toupper(static_cast<unsigned char>(ch)));
        items.push_back(header(title));
        items.push_back(info("Now", carStatus(t)));
        if (c.bill > 0) items.push_back(info("Repairs", money(c.bill)));
        Item it = action("Park it somewhere else", "From now on it stands where you see it. Walk around to place it, Left and Right turn it.", [ti] {
            if (sure("park it here from now on")) moveTurfCar(ti);
        }, "free");
        it.ghost = kCarPiece + c.kind;
        items.push_back(it);
        items.push_back(action("Sell it", "For half its price, less what its repairs cost. Then there's room for another one.", [ti] {
            if (sure("sell the car")) sellTurfCar(ti);
        }, money(carSellPrice(t))));
        items.push_back(backTo(PageTurf));
        return items;
    }
    items.push_back(header("A CAR FOR THIS TURF"));
    items.push_back(info("Cash", money(g_bank.cash)));
    for (int g = 0; g < kCarGroups; ++g) {
        items.push_back(header(kCarGroup[g]));
        for (int i = 0; i < kCarCount; ++i) {
            if (kCars[i].group != g || g_smallCars.count(i)) continue;
            Item it = nodeGated(action(kCars[i].name, carText(kCars[i]) + " You see where it will stand. Walk around to place it, Left and Right turn it, Enter buys it.",
                                       [ti, i] { buyTurfCar(ti, i); }, money(carPrice(i))),
                                kCarNeed[g], carPrice(i));
            it.ghost = kCarPiece + i;
            items.push_back(it);
        }
    }
    items.push_back(backTo(PageTurf));
    return items;
}

float restGap(int kind) {  // how far the next one has to be from the one just put down
    return std::clamp(thinSide(kind), 0.3f, 1.f);
}
// Every frame, after the menu. KIND: what the selected row would put down, -1 nothing.
void ghostTick(int turf, int kind) {
    constexpr float kStep = 0.2617994f;  // 15 degrees
    if (g_moving && (!g_menuOpen || g_page != PagePieces || turf != g_movingTurf)) stopMoving(false), g_moveBack = -1;
    if (kind < 0 || turf < 0 || !mine(g_turfs[size_t(turf)])) {
        if (g_ghost.kind >= 0) endGhost();
        return;
    }
    if (g_ghost.kind != kind) endGhost(), g_ghost.kind = kind, g_ghost.since = now();
    if (g_keyLeft || g_keyRight) g_ghost.turn += (g_keyLeft ? kStep : 0.f) - (g_keyRight ? kStep : 0.f), g_ghost.rests = false;
    g_keyLeft = g_keyRight = false;
    g_ghost.why.clear();
    float face = 0.f;
    g_ghost.ok = spotAhead(g_turfs[size_t(turf)], kind, g_ghost.turn, &g_ghost.pos, &face, &g_ghost.why);
    if (isUnit(kind) && !g_moving)
        for (const RacketSlot& s : g_turfs[size_t(turf)].rackets)
            if (s.kind == kUnits[kind - kUnitPiece].racket && unitsPlaced(g_turfs[size_t(turf)], s.kind) >= kRoom[s.level]) g_ghost.ok = false, g_ghost.why = "It's full";
    if (g_ghost.rests && dist2d(g_ghost.pos, g_ghost.restAt) > restGap(g_ghost.kind)) g_ghost.rests = false;  // the last one stands there
    if (g_ghost.obj.valid() && !exists(g_ghost.obj)) g_ghost.obj = Object{}, g_baseDirty = true;
    if (!g_ghost.obj.valid()) {
        if (!g_ghost.making && g_ghost.fails < 2 && now() - g_ghost.since > 150) makeGhost();  // not for every row you scroll past
        return;
    }
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(g_ghost.obj, g_ghost.pos, FALSE, FALSE, FALSE, 0.f);
    ENTITY::SET_ENTITY_HEADING(g_ghost.obj, face);
    const int alpha = g_ghost.rests ? 0 : g_ghost.ok ? 170 : 70;
    if (alpha == g_ghost.alpha) return;
    g_ghost.alpha = alpha;
    ENTITY::SET_ENTITY_ALPHA(g_ghost.obj, alpha, FALSE);
    static bool told = false;
    if (!told) told = true, logf("ghost of %s: alpha %d, reads %d", pieceModel(kind), alpha, ENTITY::GET_ENTITY_ALPHA(g_ghost.obj));
}

std::vector<Item> guardPageItems(size_t ti) {
    std::vector<Item> items;
    const Turf& t = g_turfs[ti];
    const std::string name = t.name;
    items.push_back(header("GUARDS IN " + t.name));
    if (kSecurity[t.security].muscle) items.push_back(info("Men of the turf's own", std::to_string(kSecurity[t.security].muscle)));
    int posted = 0, others = 0;
    for (const Recruit& r : g_roster) {
        if (r.post != name) continue;
        const int rid = r.id;
        ++posted;
        items.push_back(action(r.name, "Sends them home, in reserve.", [rid] { setPost(rid, "reserve"); },
                               r.hospital > 0 ? "in hospital" : std::string(kTiers[r.tier].name) + " Lv " + std::to_string(r.level)));
    }
    if (!posted) items.push_back(info("Nobody posted", "no wage for guards"));
    items.push_back(header("POST SOMEONE"));
    for (const Recruit& r : g_roster) {
        if (r.post != "reserve" && r.post != "follow") continue;
        const int rid = r.id;
        ++others;
        items.push_back(action(r.name, "Stands guard here from now on. Guards get no wage, and are around when you are near.",
                               [rid, name] { setPost(rid, name); },
                               std::string(kTiers[r.tier].name) + " Lv " + std::to_string(r.level) + (r.post == "follow" ? "  with you" : "  home")));
    }
    if (!others) items.push_back(info("Nobody free", "hire someone"));
    items.push_back(backTo(PageTurf));
    return items;
}

int nodesToBuy(int branch = -1) {  // open, and you have the street cred
    int n = 0;
    for (int i = 0; i < node::Count; ++i)
        n += (branch < 0 || kNodes[i].branch == branch) && !g_board[i] && has(kNodes[i].need) && g_bank.cred >= kNodes[i].cred;
    return n;
}
std::vector<Item> boardPageItems() {
    std::vector<Item> items;
    items.push_back(header("UNLOCK BOARD  " + std::to_string(nodesOwned()) + "/" + std::to_string(int(node::Count))));
    items.push_back(info("Street cred to spend", std::to_string(g_bank.cred)));
    for (int b = 0; b < kBranchCount; ++b) {
        const int open = nodesToBuy(b);
        std::string d = kBranches[b].text;
        if (open) d += " You have the street cred for " + std::to_string(open) + " of these now.";
        items.push_back(action(kBranches[b].name, d, [b] { g_branch = b, g_page = PageBranch; },
                               std::to_string(nodesOwned(b)) + "/" + std::to_string(nodesIn(b)) + (open ? "  !" : "")));
    }
    items.push_back(backTo(PageMain));
    return items;
}
std::vector<Item> branchPageItems() {
    std::vector<Item> items;
    items.push_back(header(std::string("UNLOCK BOARD: ") + kBranches[g_branch].name));
    items.push_back(info("Street cred to spend", std::to_string(g_bank.cred)));
    for (int n = 0; n < node::Count; ++n) {
        const NodeInfo& k = kNodes[n];
        if (k.branch != g_branch) continue;
        Item it = action(k.name, k.text, [n] { buyNode(node::Id(n)); }, std::to_string(k.cred) + " cred");
        if (g_board[n]) {
            it = owned(it, "yours");
        } else if (!has(k.need)) {
            it.mark = Item::Locked;
            it.value = std::string("after ") + kNodes[k.need].name;
            it.desc = std::to_string(k.cred) + " street cred, after " + kNodes[k.need].name + ". " + it.desc;
        } else if (g_bank.cred < k.cred) {
            it.mark = Item::TooDear;
        }
        items.push_back(it);
    }
    items.push_back(backTo(PageBoard));
    return items;
}

float districtDistance(int d) {
    const Vector3 at = coords(me());
    float best = 1e6f;
    for (const Turf& t : g_turfs)
        if (t.district == d) best = std::min(best, dist2d(at, t.center));
    return best;
}
std::vector<Item> districtsPageItems() {
    std::vector<Item> items;
    items.push_back(header("DISTRICTS  " + std::to_string(g_bosses) + "/" + std::to_string(g_districts.size()) + " RUN BY YOU"));
    std::vector<std::pair<float, int>> order;  // where you hold something first, then by distance
    for (int i = 0; i < int(g_districts.size()); ++i)
        if (g_districts[size_t(i)].turfs) order.push_back({districtDistance(i) - (g_districts[size_t(i)].held ? 1e6f : 0.f), i});
    std::sort(order.begin(), order.end());
    for (const auto& o : order) {
        const District& d = g_districts[size_t(o.second)];
        const int index = o.second;
        std::string desc = (d.region.empty() ? "" : d.region + ". ") + "Run it and " + kPerks[d.perk].text + ".";
        const Power power = powerIn(index);
        if (!d.boss) desc += " " + powerLine(power) + ".";
        if (d.held) desc += std::string(" Heat: ") + heatName(d.heat) + ".";
        Item it = action(d.name, desc, [index] { g_district = index, g_page = PageDistrict; },
                         d.held ? "you " + districtLine(d) : power.boss() ? "BOSS: " + powerName(power)
                         : power.tied > 1 ? "Contested, " + std::to_string(power.tied) + " gangs" : powerName(power));
        if (d.boss) it.mark = Item::Owned, it.value = districtLine(d);
        else if (!d.held && power.held && power.tied == 1) it.tint = powerColour(power);
        items.push_back(it);
    }
    items.push_back(backTo(PageMain));
    return items;
}
std::vector<Item> districtPageItems() {
    std::vector<Item> items;
    const District& d = g_districts[size_t(g_district)];
    items.push_back(header(d.name));
    if (!d.boss) items.push_back(powerRow(g_district));
    items.push_back(info("Yours", districtLine(d)));
    items.push_back(info("Perk", kPerks[d.perk].name));
    char worth[32];
    snprintf(worth, sizeof(worth), "%.1f x", d.value);
    items.push_back(info("Worth", worth));
    items.push_back(info("Heat", std::string(heatName(d.heat)) + "  " + std::to_string(int(d.heat)) + "/100"));
    if (d.boss) {
        items.push_back(info("Respect", std::string(kRespect[respectLevel(d)].name) + "  " + std::to_string(int(d.respect)) + "/100"));
        items.push_back(action("House rule", std::string("Now: ") + kRules[d.rule].name + ". " + kRules[d.rule].text, [] { g_page = PageRules; },
                               kRules[d.rule].name));
    }
    const int price = palmPrice(d), index = g_district;
    items.push_back(nodeGated(action("Grease some palms",
                                     "30 less heat here, from wherever you are. At 70 the old owners of a district you run come to take it back; at "
                                     "80 people stay indoors and its turfs earn a fifth less.",
                                     [index] { greasePalms(index); }, money(price)),
                              node::None, price));
    items.push_back(header("TURFS"));
    for (const Turf& t : g_turfs)
        if (t.district == g_district)
            items.push_back(info(t.name, mine(t) ? (t.safe ? "home" : perMinute(turfRate(t)) + "  " + kRoots[rootStep(t)].name)
                                                 : ownerName(t.owner) + "  " + distanceText(t.center)));
    items.push_back(backTo(PageDistricts));
    return items;
}

// Beside a district's page: what running it means.
void drawDistrictCard(float bx, float by) {
    if (g_district >= int(g_districts.size())) return;
    const District& d = g_districts[size_t(g_district)];
    std::vector<std::pair<std::string, uint32_t>> lines;
    auto add = [&lines](const std::string& s, uint32_t colour) {
        for (const std::string& l : wrap(s, 40)) lines.push_back({l, colour});
        lines.push_back({"", colour});
    };
    const uint32_t good = 0x22E5D4FF, bad = 0xFF8C42FF, plain = 0xF5EFFFE0;
    if (d.boss) {  // the steps of respect: what you have, and what's next
        add(std::string(kPerks[d.perk].name) + ": " + kPerks[d.perk].text + ". Turfs earn " +
                std::to_string(int((bossBonus() + (d.landmark ? 0.1f : 0.f)) * 100.f + 0.5f)) + "% more.",
            good);
        const int level = respectLevel(d);
        for (int i = 0; i < kRespectLevels; ++i) {
            const RespectLevel& l = kRespect[i];
            if (i > level + 1) {
                lines.push_back({std::to_string(int(l.from)) + "  " + l.unlock, 0x8A7FA3FF});
                continue;
            }
            for (const std::string& w : wrap(std::to_string(int(l.from)) + "  " + l.unlock + ": " + l.text + ".", 40))
                lines.push_back({w, i <= level ? good : 0xFFC94AFFu});
        }
        lines.push_back({"", plain});
        add("Respect grows while you're around, with favours, parties and by holding your turfs.", plain);
        if (d.landmark) add(std::string(kLandmarks[d.perk].name) + " stands here. Nobody dares to take it all back.", 0xFFC94AFF);
        else add("It never goes quiet: at 70 heat the old owners come for all of it.", bad);
    } else if (d.need < 3) {
        add("Too small to run: it takes three turfs at least.", plain);
    } else {
        if (const Power p = powerIn(g_district); p.boss() && p.top != kPlayerId)
            add(ownerName(p.top) + " has every turf here: absolute boss, until you show up.", powerColour(p));
        add("Hold all " + std::to_string(d.need) + " turfs and you run " + d.name + ".", plain);
        add(std::string(kPerks[d.perk].name) + ": " + kPerks[d.perk].text + ", for your whole gang.", good);
        add("Its turfs earn " + std::to_string(int(bossBonus() * 100.f)) + "% more.", good);
        if (!d.paid) add(std::to_string(10 * d.need) + " street cred and " + money(250.0 * d.need * double(d.value)) + " the first time.", good);
        add("It never goes quiet: more attacks, and at 70 heat the old owners come for all of it.", bad);
        add("Half of them is a foothold: those turfs earn 10% more.", plain);
        add("And the neighbourhood gets to know you: house rules, favours, people who fight with you, cops who look away, a landmark of your own.", good);
    }
    const float bw = 0.24f, lh = 0.021f, bh = 0.060f + (d.boss ? 0.048f : 0.f) + lh * float(lines.size());
    drawRect(bx, by, bw, bh, 0x0D0A1AEB);
    drawRect(bx, by, 0.003f, bh, d.boss ? 0x22E5D4FF : 0xFF2E88FF);
    float y = by + 0.010f;
    drawText("HEAT", bx + 0.012f, y, 0.0135f, 0x9B8DB8FF, 0);
    drawText(heatName(d.heat), bx + bw - 0.012f, y, 0.0145f, heatColour(d.heat), 2);
    y += 0.026f;
    drawRect(bx + 0.012f, y, bw - 0.024f, 0.008f, 0x2C2650FF);  // the bar, with a mark where they come for it
    drawRect(bx + 0.012f, y, (bw - 0.024f) * d.heat / 100.f, 0.008f, heatColour(d.heat));
    drawRect(bx + 0.012f + (bw - 0.024f) * kReclaimHeat / 100.f, y - 0.003f, 0.0015f, 0.014f, 0xFF4747FF);
    y += 0.022f;
    if (d.boss) {
        drawText("RESPECT", bx + 0.012f, y, 0.0135f, 0x9B8DB8FF, 0);
        drawText(kRespect[respectLevel(d)].name, bx + bw - 0.012f, y, 0.0145f, 0x22E5D4FF, 2);
        y += 0.026f;
        drawRect(bx + 0.012f, y, bw - 0.024f, 0.008f, 0x2C2650FF);
        drawRect(bx + 0.012f, y, (bw - 0.024f) * d.respect / 100.f, 0.008f, 0x22E5D4FF);
        for (int i = 1; i < kRespectLevels; ++i)
            drawRect(bx + 0.012f + (bw - 0.024f) * kRespect[i].from / 100.f, y - 0.002f, 0.0012f, 0.012f, 0xF5EFFFB0);
        y += 0.022f;
    }
    for (const auto& l : lines) {
        if (!l.first.empty()) drawText(l.first.c_str(), bx + 0.012f, y, 0.0145f, l.second, 0);
        y += lh;
    }
}

std::string carText(const CarInfo& k) {
    return std::string(k.text) + (k.bed ? " Four doors, and the rest of your crew in the bed." : " Four doors: room for three of your crew.");
}
std::vector<Item> ridePageItems() {
    std::vector<Item> items;
    items.push_back(header("CALL A RIDE"));
    items.push_back(info("Cash", money(g_bank.cash)));
    if (!g_gangCars.empty()) items.push_back(header("YOUR GANG'S CARS"));
    for (int i : g_gangCars)
        if (!g_smallCars.count(i))
            items.push_back(nodeGated(action(kCars[i].name, carText(kCars[i]) + " Parked on the road nearest you. One every 3 minutes.", [i] { callRide(i); }, rideTag(i)),
                                      kCarNeed[kCars[i].group], ridePrice(i)));
    items.push_back(action("Choose your gang's cars", "Up to three you always use: they're on top here, and bring your backup.", [] { g_page = PageGangCars; }));
    for (int g = 0; g < kCarGroups; ++g) {
        items.push_back(header(kCarGroup[g]));
        for (int i = 0; i < kCarCount; ++i)
            if (kCars[i].group == g && !g_smallCars.count(i) && std::find(g_gangCars.begin(), g_gangCars.end(), i) == g_gangCars.end())
                items.push_back(nodeGated(action(kCars[i].name, carText(kCars[i]) + " Parked on the road nearest you. One every 3 minutes.",
                                                 [i] { callRide(i); }, rideTag(i)),
                                          kCarNeed[g], ridePrice(i)));
    }
    items.push_back(backTo(PageMain));
    return items;
}

struct Colour {
    const char *name, *style;
};
const Colour kColours[] = {{"Turquoise", "blip_style_companion"},
                           {"Light blue", "blip_style_friendly"},
                           {"Blue", "blip_style_activity"},
                           {"Lavender", "blip_style_objective_minor"}};
std::vector<Item> colourPageItems() {
    std::vector<Item> items;
    items.push_back(header("YOUR COLOUR"));
    for (const Colour& c : kColours) {
        const std::string style = c.style;
        Item it = action(c.name, "The colour of your turfs on the game's map.", [style] {
            if (!has(node::Colours)) return notifyf("First Colours, on the unlock board under Style.");
            g_cfg.playerStyle = style;
            WritePrivateProfileStringW(L"player", L"style", widen(style).c_str(), (g_dir + L"\\TurfWar.ini").c_str());
            for (Turf& t : g_turfs)
                if (mine(t)) showTurf(t);
        });
        items.push_back(g_cfg.playerStyle == style ? owned(it, "yours") : nodeGated(it, node::Colours, 0));
    }
    items.push_back(backTo(PageGang));
    return items;
}

// A gang that hates you can be bought off, for a while.
constexpr int kPeaceCred = 30;
int peaceCash() { return int(std::lround(2000.f * g_eco.priceShare)); }
void sendPeace(int gang) {
    const Gang& g = g_gangs[size_t(gang)];
    if (standing(g.id) >= 60) return notifyf("%s has no quarrel with you.", g.name.c_str());
    if (g_bank.cash < peaceCash() || g_bank.cred < kPeaceCred)
        return notifyf("That takes %s and %d street cred.", money(peaceCash()).c_str(), kPeaceCred);
    addCash(-peaceCash(), "peace offering");
    g_bank.cred -= kPeaceCred;
    notifyf("%s takes your money. They're a little less angry.", g.name.c_str());
    changeStanding(g.id, 15, "peace offering");
}

std::vector<Item> rulePageItems() {
    std::vector<Item> items;
    const District& d = g_districts[size_t(g_district)];
    const int district = g_district;
    items.push_back(header("HOUSE RULE IN " + d.name));
    for (int i = 0; i < kRuleCount; ++i) {
        Item it = action(kRules[i].name, std::string(kRules[i].text) + " You can change it every 10 minutes.", [district, i] { setRule(district, i); });
        items.push_back(d.rule == i ? owned(it, "now") : it);
    }
    items.push_back(backTo(PageDistrict));
    return items;
}
std::vector<Item> favourPageItems() {
    std::vector<Item> items;
    const FavourInfo& f = kFavours[g_favour.kind];
    items.push_back(header(g_favour.name));
    const std::string ask = std::string("\"") + f.ask + "\" ";
    for (size_t i = 0; i < f.answers.size(); ++i) {
        const Answer& a = f.answers[i];
        const int price = favourPrice(a.cash);
        Item it = action(a.label, ask + a.text,
                         [i] {
                             answerFavour(i);
                             if (!g_favour.on) g_menuOpen = false;
                         },
                         price > 0 ? money(price) : price < 0 ? "+" + money(-price) : std::string("free"));
        items.push_back(nodeGated(it, node::None, price));
    }
    items.push_back(action("Send them away", ask + "Costs a little respect.", [] {
        answerFavour(99);
        g_menuOpen = false;
    }));
    items.push_back(action("Main menu", "They can wait a minute.", [] { g_page = PageMain; }));
    return items;
}

std::vector<Item> gangPage();  // gang_pages.h
std::vector<Item> gangCarPage();
std::vector<Item> paintPage();
std::vector<Item> jobsPage();
std::vector<Item> showPage();

int parentPage(int page) {
    switch (page) {
        case PageMember: return PageRoster;
        case PageArmory: return g_armoryFor ? PageMember : PageMain;
        case PageRackets:
        case PageEquipment:
        case PagePieces:
        case PageTurfCar:
        case PageGuards: return PageTurf;
        case PageBranch: return PageBoard;
        case PageDistrict: return PageDistricts;
        case PageRules: return PageDistrict;
        case PageTrade: return PageMember;
        case PageGangCars:
        case PagePaint:
        case PageColours: return PageGang;
        default: return PageMain;
    }
}
// Empty when the page has nothing to show any more (you walked off the turf).
std::vector<Item> newPageItems(int here) {
    if (g_page >= PageTurf && g_page <= PageGuards) {
        if (!managed(here)) return {};
        const size_t ti = size_t(here);
        if (g_page == PageRackets) return racketPageItems(ti);
        if (g_page == PageEquipment) return equipmentPageItems(ti);
        if (g_page == PagePieces) return piecePageItems(ti);
        if (g_page == PageTurfCar) return turfCarPageItems(ti);
        if (g_page == PageGuards) return guardPageItems(ti);
        return turfPageItems(ti);
    }
    switch (g_page) {
        case PageBoard: return boardPageItems();
        case PageBranch: return branchPageItems();
        case PageDistricts: return districtsPageItems();
        case PageDistrict: return g_district < int(g_districts.size()) ? districtPageItems() : std::vector<Item>{};
        case PageRules:
            return g_district < int(g_districts.size()) && g_districts[size_t(g_district)].boss ? rulePageItems() : std::vector<Item>{};
        case PageFavour: return favourClose() ? favourPageItems() : std::vector<Item>{};
        case PageTrade: return tradePageItems();
        case PageTalk: return talkPageItems();
        case PageRides: return ridePageItems();
        case PageColours: return colourPageItems();
        case PageGang: return gangPage();
        case PageGangCars: return gangCarPage();
        case PagePaint: return paintPage();
        case PageJobs: return jobsPage();
        case PageBusiness: return tradePage();
        case PageShow: return showPage();
        default: return {};
    }
}
