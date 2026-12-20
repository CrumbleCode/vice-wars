// The menu pages of gang.h and ranks.h, and the showroom. Part of turfwar.cpp, after pages.h.
#pragma once
#include "allcars.h"

std::string postText(const Recruit& r);

// ---- Your gang --------------------------------------------------------------------------------------------------------
void renameGang() {
    startTyping("THE NAME OF YOUR GANG", "Everybody will hear it.", g_cfg.playerGang == "Your Crew" ? "" : g_cfg.playerGang, 24, false, [](const std::string& s) {
        g_cfg.playerGang = s;
        saveIdentity();
        notifyf("From now on you are %s.", s.c_str());
    }, gangNameIdea);
}
void renameTag() {
    startTyping("YOUR TAG", "One to four letters, on walls all over the city.", gangTag(), 4, true, [](const std::string& s) {
        g_cfg.tag = s;
        saveIdentity();
        notifyf("%s. Short, and hard to miss.", s.c_str());
    }, nullptr);
}
void renameMember(int rid) {
    const Recruit* r = recruitById(rid);
    if (!r) return;
    const std::string model = r->model;
    startTyping("A NAME FOR " + upper(r->name), "Or a street name they'll have to live with.", r->name, 24, false, [rid](const std::string& s) {
        Recruit* q = recruitById(rid);
        if (!q || q->name == s) return;
        notifyf("%s goes by %s now.", q->name.c_str(), s.c_str());
        q->name = s;
        saveRoster();
    }, [model] { return randomName(model); });
}
std::string gangCarLine() {
    const int c = gangCar();
    return c < 0 ? "none yet" : g_gangCars.size() > 1 ? std::string(kCars[c].name) + " +" + std::to_string(g_gangCars.size() - 1) : kCars[c].name;
}
std::vector<Item> gangPage() {
    std::vector<Item> items;
    items.push_back(header("YOUR GANG"));
    items.push_back(action("Name", "Type a new one. Tab gives you an idea.", [] { renameGang(); }, g_cfg.playerGang));
    items.push_back(action("Tag", "What you spray on walls: one to four letters. On a rival's turf it brings a bit of street cred and 15% fewer people stand up for it, until they "
                                  "paint over it after half an hour. On your own turf it stays, and the turf earns 5% more.", [] { renameTag(); }, gangTag()));
    int tags = 0;
    for (const Turf& t : g_turfs) tags += t.tagged;
    items.push_back(info("Walls with your tag", std::to_string(tags) + "/" + std::to_string(g_turfs.size())));
    items.push_back(header("CARS"));
    items.push_back(action("Gang cars", "Up to three you always use. The first one comes when you call for a car, and brings your backup.", [] { g_page = PageGangCars; }, gangCarLine()));
    items.push_back(action("Paint", "The colour of every car your gang brings. Win a war with one of them close by and you get 10% more street cred.", [] { g_page = PagePaint; },
                           kPaints[g_cfg.paint].name));
    items.push_back(header("MAP"));
    items.push_back(action("Your colour", "The colour of your turfs on the map.", [] { g_page = PageColours; }));
    items.push_back(backTo(PageMain));
    return items;
}
std::vector<Item> gangCarPage() {
    std::vector<Item> items;
    items.push_back(header("GANG CARS  " + std::to_string(g_gangCars.size()) + "/" + std::to_string(kGangCars)));
    for (size_t i = 0; i < g_gangCars.size(); ++i) {
        const int c = g_gangCars[i];
        const char* does = i == 0 ? "Rides and backup. Enter takes it off the list." : "Enter makes it the first choice.";
        items.push_back(owned(action(kCars[c].name, does, [c] { pickGangCar(c); }), i == 0 ? "first choice" : i == 1 ? "second" : "third"));
    }
    if (g_gangCars.empty()) items.push_back(info("None yet", "pick one below"));
    for (int c : g_gangCars) {
        if (ownCar(c) || !canHave(c)) continue;
        Item it = action(std::string("Make the ") + kCars[c].name + " yours", "Pay street cred once, and it comes for free every time you call it. Wreck it and the next one takes 6 minutes.",
                         [c] { makeCarOurs(c); }, std::to_string(ownCred(c)) + " cred");
        if (g_bank.cred < ownCred(c)) it.mark = Item::TooDear;
        items.push_back(it);
    }
    for (int g = 0; g < kCarGroups; ++g) {
        items.push_back(header(kCarGroup[g]));
        for (int i = 0; i < kCarCount; ++i) {
            if (kCars[i].group != g || g_smallCars.count(i) || std::find(g_gangCars.begin(), g_gangCars.end(), i) != g_gangCars.end()) continue;
            items.push_back(nodeGated(action(kCars[i].name, carText(kCars[i]) + " Enter puts it on the list.", [i] {
                if (!canHave(i)) return notifyf("%s: first %s on the unlock board, under Cars.", kCars[i].name, kNodes[kCarNeed[kCars[i].group]].name);
                pickGangCar(i);
            }, ownCar(i) ? "yours, free" : money(ridePrice(i)) + " a ride"), kCarNeed[g], 0));
        }
    }
    items.push_back(backTo(PageGang));
    return items;
}
std::vector<Item> paintPage() {
    std::vector<Item> items;
    items.push_back(header("THE GANG'S PAINT"));
    if (paint::g_state == paint::Off) items.push_back(info("Not on this game build", "cars keep their own"));
    for (int i = 0; i < kPaintCount; ++i) {
        const PaintColour& p = kPaints[i];
        Item it = action(p.name, i ? "Rides, backup and the cars of your turfs come in this colour. A repair bay puts it on any other car." : "No paint job.", [i] {
            if (!kPaints[i].free && !has(node::Colours)) return notifyf("First Colours, on the unlock board under Style.");
            g_cfg.paint = i;
            saveIdentity();
            if (const Vehicle v = yourCar(); i && v.valid() && std::find(g_crewCars.begin(), g_crewCars.end(), v) != g_crewCars.end()) paintOurs(v);  // see it at once
            notifyf(i ? "Your gang drives %s." : "Your cars come %s.", lowerFirst(kPaints[i].name).c_str());
        });
        if (i == g_cfg.paint) it = owned(it, "yours");
        else if (!p.free) it = nodeGated(it, node::Colours, 0);
        items.push_back(it);
    }
    items.push_back(backTo(PageGang));
    return items;
}

// ---- Rows on other pages ------------------------------------------------------------------------------------------------
void tagRow(std::vector<Item>& items, int here) {
    const Turf& t = g_turfs[size_t(here)];
    if (t.safe) return;
    if (t.tagged) {
        items.push_back(info("Your tag", t.owner == kPlayerId ? "on the wall, +5%" : "for another " + mmss(int(t.tagLeft))));
        return;
    }
    items.push_back(action("Spray your tag", t.owner == kPlayerId ? "On the wall in front of you, 5 seconds. This turf earns 5% more."
                                                                  : "On the wall in front of you, 5 seconds. Street cred, and 15% fewer of them stand up for this turf. If somebody sees you there's a war.",
                           [here] { startTag(here); }, money(kSprayCan)));
}
void bayRows(std::vector<Item>& items, size_t ti) {  // in the turf's menu, under CAR
    const Turf& t = g_turfs[ti];
    if (!bayOf(t)) {
        const int price = buildPrice(t, float(kPieces[kBayPiece].cost));
        Item it = nodeGated(action("Build a repair bay", "Whatever else is on this turf. Drive up to it and your car is as new at once. You see where it will stand: leave room for a car beside it.",
                                   [ti] { buyPiece(ti, kBayPiece); }, money(price)), node::RepairBay, price);
        it.ghost = kBayPiece;
        items.push_back(it);
        return;
    }
    const Vehicle v = yourCar();
    if (!byTheBay(t, v)) return items.push_back(info("Repair bay", "drive up to it"));
    if (!g_cfg.paint) return items.push_back(action("Respray this car", "First pick a paint for your gang.", [] { g_page = PagePaint; }, "pick a paint"));
    items.push_back(action("Respray this car", std::string("In the colour of your gang: ") + lowerFirst(kPaints[g_cfg.paint].name) + ".", [v] {
        if (!pay(50, "respray")) return;
        paint::order(v, g_cfg.paint, [](bool good) {
            if (good) return notifyf("That's one of ours now.");
            addCash(50, "respray refund");
            notifyf("The paint won't hold on this one. Your money's back.");
        });
    }, money(50)));
}
void rankRows(std::vector<Item>& items, const Recruit& r) {  // on a member's page
    const int id = r.id;
    items.push_back(header("RANK"));
    items.push_back(action(kCrewRanks[r.rank].name, r.rank ? kCrewRanks[r.rank].text : "No rank yet. Ranks are earned in fights at your side, and you give them.", readOnly));
    if (r.rank + 1 < kCrewRankCount) {
        const CrewRank& k = kCrewRanks[r.rank + 1];
        Item it = action(std::string("Make them ") + k.name, rankNeeds(r, r.rank + 1) + " " + k.text, [id] { giveRank(id); }, money(k.cash));
        if (!earned(r, r.rank + 1)) it.mark = Item::Locked, it.value = "not yet earned";
        else if (!seatFree(r.rank + 1)) it.mark = Item::Locked, it.value = "no seat free";
        else if (g_bank.cash < k.cash) it.mark = Item::TooDear;
        items.push_back(it);
    }
    if (r.rank >= RankSergeant) items.push_back(action("Send them on a job", "With the best two you have at home. It takes a while, and they may call you.", [] { g_page = PageJobs; }));
    if (r.rank > 0)
        items.push_back(action("Take the rank away", "One step down, and it frees the seat. It costs a third of their loyalty.", [id] {
            if (sure("take that rank away")) takeRank(id);
        }));
}
void callRows(std::vector<Item>& items) {  // on top of the main menu
    const Recruit* r = g_call ? recruitById(g_call) : nullptr;
    if (!r || r->job < 0) return;
    items.push_back(header(upper(r->name) + " IS ON THE PHONE"));
    items.push_back(action("Go for it", std::string(kJobs[r->job].call) + " Half as much again if it works, and 15% more chance that it doesn't.", [] { answerCall(true); }, "+50%"));
    items.push_back(action("Get out of there", std::string(kJobs[r->job].call) + " They come home safe with half of it.", [] { answerCall(false); }, "safe"));
}
std::vector<Item> jobsPage() {
    std::vector<Item> items;
    items.push_back(header("JOBS  " + std::to_string(jobsRunning()) + "/" + std::to_string(kJobsAtOnce)));
    for (const Recruit& r : g_roster)
        if (r.job >= 0 && r.jobLead == r.id) items.push_back(info(r.name, std::string(kJobs[r.job].name) + "  " + mmss(r.jobLeft)));
    bool any = false;
    for (const Recruit& r : g_roster) {
        if (r.rank < RankSergeant || r.job >= 0) continue;
        any = true;
        items.push_back(header(upper(std::string(kCrewRanks[r.rank].name) + " " + r.name)));
        if (!atHomeNow(r) || r.rest > 0) {
            const bool low = atHomeNow(r);
            items.push_back(info(low ? "Lies low" : "Has to be home", low ? mmss(r.rest) : postText(r)));
            continue;
        }
        const int helpers = int(jobHelpers(r.id).size()), id = r.id;
        for (int j = 0; j < kJobCount; ++j) {
            if (r.rank < kJobs[j].rank) continue;
            items.push_back(action(kJobs[j].name, std::string(kJobs[j].text) + " " + std::to_string(kJobs[j].minutes) + " minutes, " + std::to_string(jobChance(r, j, helpers)) + "% chance, with " +
                                                      std::to_string(helpers) + " others from home. Pays " + money(jobCash(j)) + " and " + std::to_string(kJobs[j].cred) + " cred. If it fails they may end up in hospital.",
                                   [id, j] { startJob(id, j); }, money(jobCash(j))));
        }
    }
    if (!any && !jobsRunning()) items.push_back(info("Nobody to lead one", "a Sergeant can"));
    items.push_back(backTo(PageMain));
    return items;
}

// ---- The showroom: every car of the game in front of you, to pick from ([debug] car_show=1) ---------------------------------
// What the game says about each (seats, doors) and what you like is kept in TurfWar\showroom.txt.
struct Showroom {
    int index = -1;
    Vehicle car;
    Vector3 at{};
    float face = 0.f;
    bool making = false, play = false;
    uint64_t next = 0;
    int others = 0, doors = 0;
} g_show;
std::map<std::string, std::string> g_showSeen;  // model -> "seats besides you | doors"
std::set<std::string> g_showLiked;
void saveShow() {
    if (FILE* f = _wfopen((g_dataDir + L"\\showroom.txt").c_str(), L"w")) {
        fprintf(f, "# model | name | seats besides the driver | doors (with bonnet and boot) | you like it\n");
        for (const ShowCar& c : kShowCars)
            if (g_showSeen.count(c.model)) fprintf(f, "%s | %s | %s | %s\n", c.model, c.name, g_showSeen[c.model].c_str(), g_showLiked.count(c.model) ? "yes" : "-");
        fclose(f);
    }
}
void loadShow() {
    for (const std::string& l : readLines(g_dataDir + L"\\showroom.txt")) {
        const auto f = splitTrim(l, '|');
        if (f.size() < 5) continue;
        g_showSeen[f[0]] = f[2] + " | " + f[3];
        if (f[4] == "yes") g_showLiked.insert(f[0]);
    }
}
void showCar(int index) {
    if (g_show.making) return;
    if (!calm() || PED::IS_PED_IN_ANY_VEHICLE(me(), FALSE, FALSE, FALSE)) return notifyf("On foot, and not in a fight. Stand where there's room for a truck.");
    if (g_show.index < 0 || dist2d(coords(me()), g_show.at) > 25.f) {  // a new spot: ahead of you, side on
        const float h = heading(me());
        const Vector3 m = coords(me());
        g_show.at = vec(m.x - std::sin(h) * 8.f, m.y + std::cos(h) * 8.f, m.z);
        g_show.face = h + 1.2f;
        float z;
        if (groundZ(g_show.at.x, g_show.at.y, m.z + 2.f, &z)) g_show.at.z = z;
        static bool loaded = false;
        if (!loaded) loaded = true, loadShow();
    }
    g_show.index = (index + kShowCount) % kShowCount, g_show.making = true;
    post([] {
        if (g_show.index < 0) return;  // a save was loaded meanwhile
        const int which = g_show.index;
        const ShowCar& k = kShowCars[which];
        if (g_show.car.valid()) deleteEntity(g_show.car);
        g_show.car = Vehicle{}, g_show.others = g_show.doors = 0;
        const uint64_t key = modelKey(k.model);
        loadModel(key, 4000);
        Vehicle car;
        const bool made = spawnVehicle(key, vec(g_show.at.x, g_show.at.y, g_show.at.z + 0.6f), g_show.face, &car) && car.valid();
        vh::invoke<void>(id::SET_MODEL_AS_NO_LONGER_NEEDED, key);
        if (g_show.index != which) {
            if (made) deleteEntity(car);
            return;
        }
        g_show.making = false;
        g_show.next = now() + 5000;
        if (!made) return logf("showroom: %s refused", k.model);
        vh::invoke<void>(id::SET_ENTITY_VISIBLE, car, TRUE);
        vh::invoke<void>(id::SET_ENTITY_AS_MISSION_ENTITY, car, TRUE, TRUE);
        g_show.car = car;
        g_show.others = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(car), g_show.doors = VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS(car);
        g_showSeen[k.model] = std::to_string(g_show.others) + " | " + std::to_string(g_show.doors);
        logf("showroom: %s (%s): %d seats besides the driver, %d doors", k.model, k.name, g_show.others, g_show.doors);
        saveShow();
    });
}
void closeShow() {
    if (g_show.index < 0 || g_show.making) return;
    if (g_show.car.valid() && exists(g_show.car)) {
        if (yourCar() == g_show.car) g_oldCars.push_back(g_show.car);  // you drove off in it
        else deleteEntity(g_show.car);
    }
    logf("showroom: closed at %s", kShowCars[g_show.index].model);
    g_show = Showroom{};
}
void showTick() {  // the menu may be closed while it plays
    static uint64_t autoAt = 0;
    if (g_cfg.carShowPlay && autoAt != 1 && calm()) {
        if (!autoAt) autoAt = now() + 25000;
        else if (now() >= autoAt) autoAt = 1, logf("showroom: plays by itself (car_show=2)"), g_show.play = true, showCar(0);
    }
    if (g_show.index < 0) return;
    if (!calm() || dist2d(coords(me()), g_show.at) > 60.f) return closeShow();
    if (g_show.play && !g_show.making && now() >= g_show.next) {
        if (g_show.index + 1 < kShowCount) g_show.next = now() + 5000, showCar(g_show.index + 1);
        else g_show.play = false, notifyf("That was all of them.");
    }
}
void drawShow() {
    if (g_show.index < 0) return;
    const ShowCar& k = kShowCars[g_show.index];
    const std::string a = std::to_string(g_show.index + 1) + "/" + std::to_string(kShowCount) + "  " + k.name + (g_showLiked.count(k.model) ? "  (picked)" : "");
    const std::string b = g_show.making ? "coming" : !g_show.car.valid() ? "the game won't give this one" : std::string(k.model) + "  |  " + std::to_string(g_show.others + 1) + " seats  |  " + std::to_string(g_show.doors) + " doors with bonnet and boot";
    drawRect(0.36f, 0.86f, 0.28f, 0.070f, 0x0D0A1AE0);
    drawRect(0.36f, 0.86f, 0.28f, 0.003f, 0xFF2E88FF);
    drawText(a.c_str(), 0.5f, 0.867f, 0.024f, 0xF5EFFFFF, 1);
    drawText(b.c_str(), 0.5f, 0.900f, 0.016f, 0x9B8DB8FF, 1);
}
std::vector<Item> showPage() {
    std::vector<Item> items;
    const int at = g_show.index;
    items.push_back(header("SHOWROOM"));
    if (at < 0) items.push_back(info("Nothing there yet", std::to_string(kShowCount) + " cars"));
    items.push_back(action(at < 0 ? "Start" : "Next car", "It comes in front of you. Stand where there's room for a truck.", [at] { showCar(at + 1); }));
    if (at >= 0) {
        items.push_back(action("The one before", "Back one.", [at] { showCar(at - 1); }));
        const std::string model = kShowCars[at].model;
        items.push_back(action(g_showLiked.count(model) ? "Not this one after all" : "Pick this one", "Remembered in showroom.txt.", [model] {
            if (!g_showLiked.insert(model).second) g_showLiked.erase(model);
            saveShow();
        }, std::to_string(g_showLiked.size()) + " picked"));
    }
    items.push_back(action(g_show.play ? "Stop the show" : "Play them all", "One every few seconds, with the menu closed too.", [at] {
        g_show.play = !g_show.play;
        if (g_show.play) showCar(at + 1);
    }));
    items.push_back(action("Skip 20", "Further on.", [at] { showCar(std::max(at, 0) + 20); }));
    if (at >= 0) items.push_back(action("Close the showroom", "Takes the car away.", [] { closeShow(); }));
    items.push_back(backTo(PageMain));
    return items;
}

// What is being typed, over everything.
void drawTyping() {
    if (!g_typing.on) return;
    blockGameInput(VH_BLOCK_KEYBOARD);
    drawRect(0.34f, 0.38f, 0.32f, 0.165f, 0x0D0A1AF5);
    drawRect(0.34f, 0.38f, 0.32f, 0.004f, 0xFF2E88FF);
    drawText(g_typing.title.c_str(), 0.355f, 0.395f, 0.017f, 0x22E5D4FF, 0);
    drawRect(0.355f, 0.427f, 0.29f, 0.044f, 0x2C2650FF);
    drawText((g_typing.text + (now() / 500 % 2 ? "_" : "")).c_str(), 0.365f, midText(0.427f, 0.044f, 0.026f), 0.026f, 0xF5EFFFFF, 0);
    drawText(g_typing.hint.c_str(), 0.355f, 0.481f, 0.015f, 0xF5EFFFE0, 0);
    drawText(g_typing.idea ? "Enter: that's it    Tab: give me an idea    Esc: never mind" : "Enter: that's it    Esc: never mind", 0.355f, 0.512f, 0.014f, 0x9B8DB8FF, 0);
}

// ---- Roots and the trade (roots.h) ------------------------------------------------------------------------------------------
std::string span(float minutes) {
    const int m = int(std::ceil(minutes));
    return m < 60 ? std::to_string(m) + " min" : std::to_string(m / 60) + " h" + (m % 60 ? " " + std::to_string(m % 60) : "");
}
// What stands on a turf, and what that does: from the real places there (turfs.txt).
std::string starsText(int n) { return n <= 0 ? "" : std::to_string(n) + "/5"; }
// The turf page's card, beside the menu: what the turf is, what it makes, its roots and its district, in sentences. Nothing
// on it can be chosen: the menu on the left is what you can do, the card is what there is to know. (Rows that only explained
// looked like menu entries: "Yard", "Fresh paint", "Comes to you", 2026-12-19.)
struct CardLine {
    std::string text;
    uint32_t colour;
};
struct CardPart {
    std::string title, right;  // right: on the title's line, at the right
    std::vector<CardLine> lines;
    float bar = -1.f;  // 0..1: a bar under the title (roots), with a mark for each step
};
std::vector<CardPart> turfCard(const Turf& t) {
    const uint32_t plain = 0xF5EFFFE0, good = 0x22E5D4FF, warn = 0xFF8C42FF, gold = 0xFFC94AFF;
    std::vector<CardPart> parts;
    auto part = [&parts](const std::string& title, const std::string& right = "") { parts.push_back({title, right, {}, -1.f}); };
    auto say = [&parts](const std::string& s, uint32_t c) {
        for (const std::string& l : wrap(s, 46)) parts.back().lines.push_back({l, c});
    };

    part("WHAT IT IS", t.stars ? std::to_string(t.stars) + " of 5 stars" : "");
    say(std::string(kTurfTypes[t.type].name) + ": " + lowerFirst(kTurfTypes[t.type].text), plain);
    if (!t.about.empty()) say("On the street: " + t.about + ".", plain);
    if (t.stars)
        say(t.stars == 5   ? "Every gang wants this one, and holds it with more men."
            : t.stars == 4 ? "Rivals keep an eye on it: worth a lot, so they fight for it."
                           : "The more stars, the more a turf makes and the harder rivals fight for it.",
            t.stars >= 4 ? warn : plain);
    int doors = 0;
    for (const Spot& sp : t.spots) doors += sp.paying;
    if (t.shops > 0)
        say(std::to_string(t.shops) + (t.shops == 1 ? " shop here pays" : " shops here pay") + " you to be left alone: that's its street money." +
                (doors ? " Near them, they show as small icons on your minimap." : ""),
            plain);
    if (t.fits) {
        std::string can;
        for (int k = 0; k < racket::Count; ++k)
            if (t.fits >> k & 1u) can += (can.empty() ? "" : ", ") + lowerFirst(kRackets[k].name);
        say("Rackets that fit here: " + can + ".", plain);
    }
    for (const RacketSlot& r : t.rackets)
        if (r.kind >= 0 && hasSuitedSpot(t, r.kind)) {
            if (rightBuilding(t, r.kind)) say(std::string("Your ") + lowerFirst(kRackets[r.kind].name) + " is in the right building: 10% more.", good);
            else
                say(std::string("Move your ") + lowerFirst(kRackets[r.kind].name) + " by the " +
                        spotWords(suitsAs(*suitedSpot(t, r.kind, coords(me())), r.kind)) + " and it makes 10% more.",
                    gold);
        }
    if (t.fence) say("A fence does business here: the product your streets can't sell goes for more.", good);
    if (t.op >= 0) say(std::string("An old ") + lowerFirst(kRackets[t.op].name) + " operation ran here: that racket makes half as much again.", good);
    if (t.hot) say("A police station is around the corner: your rackets make more heat, and rivals come less often.", warn);
    if (t.type == ttype::Homes) say("Quiet streets: rivals come here half as often.", plain);
    if (const float room = streetRoom(t); room > 0.f) say("Your product sells here, up to " + perMinute(room) + ".", plain);

    part("MONEY", perMinute(turfRate(t)));
    if (now() < t.robbedUntil)
        say("Held up: a quarter less for " + std::to_string((t.robbedUntil - now()) / 60000 + 1) + " more minutes.", warn);
    const float cut = carriedCut(t);
    if (cut < 0.f)
        say("While you're away its money waits here, up to " + money(stashRoom(t)) + ". Step on the turf and it goes to your cash.", plain);
    else if (cut > 0.f)
        say("A runner brings its money to you every 5 minutes and keeps " + std::to_string(int(cut * 100.f + 0.5f)) +
                "% for it. Or step on the turf and take all of it yourself.",
            plain);
    else
        say("A runner brings all of its money to you every 5 minutes.", good);
    if (t.earned >= 1.0)
        say("It has made you " + money(t.earned) + " since you took it" +
                (t.defended ? ", and you held it " + std::to_string(t.defended) + (t.defended == 1 ? " time" : " times") + " against an attack." : "."),
            plain);

    const int st = rootStep(t);
    const RootStep& k = kRoots[st];
    part("ROOTS", k.name);
    {
        const float from = k.from, to = st + 1 < kRootSteps ? kRoots[st + 1].from : from + 1.f;
        parts.back().bar = (float(st) + std::clamp((t.roots - from) / (to - from), 0.f, 1.f)) / float(kRootSteps - 1);
        if (st + 1 >= kRootSteps) parts.back().bar = 1.f;
    }
    say("The longer a turf is yours, the more it makes and the more it runs itself. Step " + std::to_string(st + 1) + " of " +
            std::to_string(kRootSteps) + ".",
        plain);
    const int own = int((k.own - 1.f) * 100.f + 0.5f), racks = int((k.rackets - 1.f) * 100.f + 0.5f);
    if (own) say("Now: " + std::to_string(own) + "% more from the street, " + std::to_string(racks) + "% more from its rackets.", good);
    if (st + 1 < kRootSteps) {
        const RootStep& n = kRoots[st + 1];
        say("Next, in " + span((n.from - t.roots) / rootPace(t, true)) + ": " + n.name + ". " + n.news, gold);
        std::string more;
        auto add = [&more](const char* w) { more += (more.empty() ? "" : ", ") + std::string(w); };
        if (guardsPosted(t.name) <= 0) add("guards");
        if (!t.tagged) add("your tag");
        if (comfortPieces(t) < 3) add("three hang-out pieces");
        say(more.empty() ? "Twice as fast while you're here, and its guards, your tag and the hang-out speed it up more."
                         : "Twice as fast while you're here. Faster still with " + more + ".",
            plain);
        say("Lose the turf and half of its roots are gone.", warn);
    } else {
        say("As deep as it gets.", good);
    }

    if (const District* d = districtOf(t)) {
        part("DISTRICT", d->name);
        if (d->boss) say("You run it: every turf here is yours.", good);
        else if (d->need < 3) say("Too small to run.", plain);
        else
            say(std::to_string(d->held) + " of its " + std::to_string(d->need) + " turfs are yours. Hold all of them and you run it.", plain);
        if (const Power p = powerIn(t.district); p.top != kPlayerId || p.tied > 1) say(powerLine(p) + ".", plain);
        say("Police heat: " + lowerFirst(heatName(d->heat)) + ", " + std::to_string(int(d->heat)) + " of 100.", d->heat >= 60.f ? warn : plain);
    }
    return parts;
}
// The card, at bx, by; returns where it ends.
float drawTurfCard(float bx, float by, size_t ti) {
    const std::vector<CardPart> parts = turfCard(g_turfs[ti]);
    const float bw = 0.25f, lh = 0.0195f, pad = 0.012f;
    float bh = 0.010f;
    for (const CardPart& p : parts) bh += 0.026f + (p.bar >= 0.f ? 0.016f : 0.f) + lh * float(p.lines.size()) + 0.008f;
    by = std::min(by, std::max(0.02f, 0.97f - bh));
    drawRect(bx, by, bw, bh, 0x0D0A1AEB);
    drawRect(bx, by, 0.003f, bh, 0x22E5D4FF);
    float y = by + 0.010f;
    for (const CardPart& p : parts) {
        drawText(p.title.c_str(), bx + pad, y, 0.0135f, 0x9B8DB8FF, 0);
        if (!p.right.empty()) drawText(p.right.c_str(), bx + bw - pad, y, 0.0145f, 0xF5EFFFFF, 2);
        y += 0.026f;
        if (p.bar >= 0.f) {  // the steps, one stretch each: how far along you are
            drawRect(bx + pad, y, bw - 2.f * pad, 0.008f, 0x2C2650FF);
            drawRect(bx + pad, y, (bw - 2.f * pad) * p.bar, 0.008f, 0x22E5D4FF);
            for (int i = 1; i < kRootSteps - 1; ++i)
                drawRect(bx + pad + (bw - 2.f * pad) * float(i) / float(kRootSteps - 1), y - 0.002f, 0.0012f, 0.012f, 0xF5EFFFB0);
            y += 0.016f;
        }
        for (const CardLine& l : p.lines) drawText(l.text.c_str(), bx + pad, y, 0.0140f, l.colour, 0), y += lh;
        y += 0.008f;
    }
    return by + bh;
}
std::string tradeTag() { return g_trade.made > 0.f ? "+" + perMinute(tradeRate()) : "nothing made yet"; }
int washDistricts() {
    std::set<int> d;
    for (const Turf& t : g_turfs)
        if (mine(t) && t.district >= 0)
            for (const RacketSlot& s : t.rackets) d.insert(s.kind == racket::Laundromat && s.level > 0 ? t.district : -1);
    d.erase(-1);
    return int(d.size());
}
std::string pct(float v) { return std::to_string(int(v * 100.f + 0.5f)) + "%"; }
std::vector<Item> tradePage() {
    std::vector<Item> items;
    const Trade& n = g_trade;
    items.push_back(header("THE TRADE"));
    items.push_back(info("You make", perMinute(n.made) + (n.made > 0.f ? "" : ": a grow house, lab, press or dock")));
    items.push_back(info("Your streets sell", n.made > 0.f ? pct(n.share) + " of it, for " + pct(kStreetPrice) + " more" : "-"));
    items.push_back(info("The rest goes", wholesalePrice() > 0.f ? std::string(n.fence ? "through your fence" : "wholesale") + ", for " + pct(wholesalePrice()) + " more"
                                                                 : "wholesale, for nothing more"));
    items.push_back(info("All in all, on top", perMinute(tradeRate())));
    std::vector<std::pair<float, size_t>> streets, makers;
    for (size_t i = 0; i < g_turfs.size(); ++i) {
        const Turf& t = g_turfs[i];
        if (streetRoom(t) > 0.f) streets.push_back({streetRoom(t), i});
        float m = 0.f;
        if (mine(t))
            for (const RacketSlot& s : t.rackets)
                if (s.kind >= 0 && productRacket(s.kind)) m += racketRate(t, s, true, false);
        if (m > 0.f) makers.push_back({m, i});
    }
    std::sort(streets.rbegin(), streets.rend()), std::sort(makers.rbegin(), makers.rend());
    items.push_back(header("WHERE IT SELLS"));
    if (streets.empty()) items.push_back(info("No streets yet", "take a strip or nightlife"));
    for (size_t k = 0; k < streets.size() && k < 6; ++k) {
        const Turf& t = g_turfs[streets[k].second];
        items.push_back(action(t.name, std::string(kTurfTypes[t.type].name) + ": " + t.about + ". Sells more the longer it's yours.", readOnly, "up to " + perMinute(streets[k].first)));
    }
    items.push_back(header("WHERE IT'S MADE"));
    if (makers.empty()) items.push_back(info("Nothing yet", "a yard, a port, homes"));
    for (size_t k = 0; k < makers.size() && k < 6; ++k) {
        const Turf& t = g_turfs[makers[k].second];
        std::string what;
        for (const RacketSlot& s : t.rackets)
            if (s.kind >= 0 && productRacket(s.kind)) what += (what.empty() ? "" : ", ") + std::string(kRackets[s.kind].name);
        items.push_back(action(t.name, what + ".", readOnly, perMinute(makers[k].first)));
    }
    items.push_back(backTo(PageMain));
    return items;
}
// Beside it: make, sell, wash.
void drawTradeCard(float bx, float by) {
    const Trade& n = g_trade;
    const uint32_t good = 0x22E5D4FF, bad = 0xFF8C42FF, plain = 0xF5EFFFE0, dim = 0x9B8DB8FF;
    const float bw = 0.24f, lh = 0.021f, row = 0.056f;
    const int wash = washDistricts();
    struct Step {
        std::string name, value, sub;
        bool on;
    } steps[3] = {
        {"Make", perMinute(n.made), "grow houses, labs, presses, docks", n.made > 0.f},
        {"Sell", n.made > 0.f ? pct(n.share) : "-", n.room > 0.f ? "your streets take " + perMinute(n.room) : "take a strip or nightlife", n.sold > 0.f},
        {"Wash", wash ? std::to_string(wash) + (wash == 1 ? " district" : " districts") : "none", "a laundromat: 8% more a level, in its district", wash > 0},
    };
    std::vector<std::pair<std::string, uint32_t>> foot;
    if (n.made > n.room && n.made > 0.f) foot.push_back({"More than your streets can take: more strips,", bad}), foot.push_back({"more nightlife, or hold them longer.", bad});
    else if (n.made > 0.f) foot.push_back({"Your streets could sell more: make more.", good});
    foot.push_back({n.fence ? "A fence takes the rest for more." : "A turf with a fence pays more for the rest.", n.fence ? good : dim});
    foot.push_back({"Where it sells draws heat, and rivals.", bad});
    const float bh = 0.022f + row * 3.f + lh * float(foot.size()) + 0.016f;
    drawRect(bx, by, bw, bh, 0x0D0A1AEB);
    drawRect(bx, by, 0.003f, bh, n.sold > 0.f ? good : 0xFF2E88FF);
    float y = by + 0.012f;
    for (int k = 0; k < 3; ++k) {
        const Step& st = steps[k];
        drawRect(bx + 0.012f, y, bw - 0.024f, row - 0.010f, 0x2C2650FF);
        drawRect(bx + 0.012f, y, 0.003f, row - 0.010f, st.on ? good : bad);
        drawText((std::to_string(k + 1) + "  " + st.name).c_str(), bx + 0.020f, y + 0.004f, 0.0145f, plain, 0);
        drawText(st.value.c_str(), bx + bw - 0.018f, y + 0.004f, 0.0145f, st.on ? good : bad, 2);
        drawText(st.sub.c_str(), bx + 0.020f, y + 0.025f, 0.0125f, dim, 0);
        y += row;
    }
    y += 0.004f;
    for (const auto& f : foot) drawText(f.first.c_str(), bx + 0.012f, y, 0.0145f, f.second, 0), y += lh;
}
