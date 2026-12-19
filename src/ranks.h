// Ranks in your crew, and the jobs people with a rank lead while you do something else. The tables are in data.h, the seats and
// what a rank does for somebody's health and wage with the roster. Part of turfwar.cpp, after the backup cars.
#pragma once

int seatsTaken(int rank) {
    int n = 0;
    for (const Recruit& r : g_roster) n += r.rank == rank;
    return n;
}
bool earned(const Recruit& r, int rank) {
    const CrewRank& k = kCrewRanks[rank];
    return r.wars >= k.wars && r.kills >= k.kills && loyaltyLevel(r) >= k.loyalty;
}
bool seatFree(int rank) { return !kCrewRanks[rank].seats || seatsTaken(rank) < kCrewRanks[rank].seats; }
bool readyForRank(const Recruit& r) { return r.rank + 1 < kCrewRankCount && earned(r, r.rank + 1) && seatFree(r.rank + 1); }
int peopleReady() { return int(std::count_if(g_roster.begin(), g_roster.end(), readyForRank)); }
std::string rankNeeds(const Recruit& r, int rank) {  // what it takes, with where they are
    const CrewRank& k = kCrewRanks[rank];
    std::string s = std::to_string(k.wars) + " fights at your side (" + std::to_string(r.wars) + "), " + std::to_string(k.kills) + " kills (" + std::to_string(r.kills) + ") and " +
                    kLoyalty[k.loyalty].name + " (" + kLoyalty[loyaltyLevel(r)].name + ")";
    if (k.seats) s += ". Seats taken: " + std::to_string(seatsTaken(rank)) + " of " + std::to_string(k.seats);
    return s + ".";
}
void liveStats(const Recruit& r) {  // health and aim on the ped, if there is one
    for (const CrewMember& c : g_crew)
        if (c.rid == r.id && c.deadAt == 0 && exists(c.ped)) applyRecruit(c.ped, r);
}
void giveRank(int rid) {
    Recruit* r = recruitById(rid);
    if (!r || r->rank + 1 >= kCrewRankCount) return;
    const int to = r->rank + 1;
    const CrewRank& k = kCrewRanks[to];
    if (!earned(*r, to)) return notifyf("%s hasn't earned that yet. %s takes %s", r->name.c_str(), k.name, rankNeeds(*r, to).c_str());
    if (!seatFree(to)) return notifyf("All %d seats for %s are taken. Somebody has to step down first.", k.seats, k.plural);
    if (!pay(k.cash, "a new rank")) return;
    r->rank = to;
    addLoyalty(*r, 10.f);
    liveStats(*r);
    saveRoster();
    notifyf("%s is now %s of %s!", r->name.c_str(), k.name, g_cfg.playerGang.c_str());
    for (const CrewMember& c : g_crew)
        if (c.rid == rid && c.deadAt == 0 && exists(c.ped)) say(c.ped, k.says, 6000);
    logf("rank: %s is now %s", r->name.c_str(), k.name);
    if (to == RankUnderboss) ensureFollowers();
}
void takeRank(int rid) {
    Recruit* r = recruitById(rid);
    if (!r || !r->rank) return;
    notifyf("%s is no longer %s. They won't thank you for it.", r->name.c_str(), kCrewRanks[r->rank].name);
    --r->rank;
    r->loyalty *= 0.7f;
    liveStats(*r);
    saveRoster();
}

// Somebody who has earned the next rank, told once each. And the leader's voice: everyone else along aims better.
void rankTick() {  // once a second
    static std::map<int, int> told;
    int news = 0;
    const Recruit* who = nullptr;
    for (const Recruit& r : g_roster)
        if (readyForRank(r) && told[r.id] != r.rank + 1) told[r.id] = r.rank + 1, ++news, who = &r;
    if (news == 1) notifyf("%s has earned it: make them %s on their page in the roster.", who->name.c_str(), kCrewRanks[who->rank + 1].name);
    else if (news) notifyf("%d of your people have earned a higher rank: see the roster.", news);

    static int seconds = 0;
    if (++seconds % 5) return;
    for (const CrewMember& c : g_crew) {
        const Recruit* r = recruitById(c.rid);
        if (!r || c.deadAt || !exists(c.ped)) continue;
        int aim = 0;
        for (const CrewMember& o : g_crew)
            if (const Recruit* l = o.rid != c.rid && o.deadAt == 0 ? recruitById(o.rid) : nullptr) aim = std::max(aim, kCrewRanks[l->rank].aim);
        PED::SET_PED_ACCURACY(c.ped, std::min(95, memberAccuracy(*r) + aim));
    }
}

// Every 5 minutes: a captain on a turf sees to everything you hold in that district.
void captainMinute() {
    static int minutes = 0;
    if (++minutes < 5) return;
    minutes = 0;
    std::set<int> done;
    for (const Recruit& r : g_roster) {
        if (r.rank < RankCaptain || r.hospital > 0 || r.post == "follow" || r.post == "reserve") continue;
        const auto at = std::find_if(g_turfs.begin(), g_turfs.end(), [&](const Turf& t) { return t.name == r.post && mine(t); });
        if (at == g_turfs.end() || !done.insert(at->district).second) continue;
        double got = 0;
        for (Turf& t : g_turfs)
            if (mine(t) && t.district == at->district && t.stash >= 1.f && !underAttack(int(&t - g_turfs.data()))) got += double(std::floor(t.stash)), countEarned(t, double(std::floor(t.stash))), t.stash -= std::floor(t.stash);
        got = std::floor(got * (1.0 + double(kBooks[specSkill(spec::Books)])));
        if (got < 1) continue;
        addCash(got, "captain's round");
        if (got >= 25) notifyf("%s %s brings you %s from around %s.", kCrewRanks[r.rank].name, r.name.c_str(), money(got).c_str(), r.post.c_str());
    }
}

// ---- Jobs -----------------------------------------------------------------------------------------------------------------
int g_call = 0;  // who is on the phone, with a choice for you
uint64_t g_callUntil = 0;
std::vector<int> jobCrew(int lead) {  // who is on it with them
    std::vector<int> out;
    for (const Recruit& r : g_roster)
        if (r.job >= 0 && r.jobLead == lead && r.id != lead) out.push_back(r.id);
    return out;
}
int jobsRunning() { return int(std::count_if(g_roster.begin(), g_roster.end(), [](const Recruit& r) { return r.job >= 0 && r.jobLead == r.id; })); }
bool atHomeNow(const Recruit& r) { return r.post == "reserve" && r.hospital == 0 && r.job < 0 && !isLive(r.id); }
std::vector<int> jobHelpers(int lead) {  // the best at home who don't lead jobs themselves
    std::vector<const Recruit*> home;
    for (const Recruit& r : g_roster)
        if (r.id != lead && r.rank < RankSergeant && atHomeNow(r)) home.push_back(&r);
    std::sort(home.begin(), home.end(), [](const Recruit* a, const Recruit* b) { return a->tier * 100 + a->level > b->tier * 100 + b->level; });
    std::vector<int> out;
    for (const Recruit* r : home)
        if (int(out.size()) < kJobHelpers) out.push_back(r->id);
    return out;
}
int jobChance(const Recruit& r, int job, int helpers) {
    const Job& k = kJobs[job];
    return std::clamp(k.chance + r.level + 3 * r.tier + 4 * (r.rank - k.rank) + 5 * helpers + (r.trait == Lucky ? 5 : 0), 10, 95);
}
int jobCash(int job) { return int(std::lround(double(kJobs[job].cash) * double(g_eco.priceShare) / 10.0)) * 10; }
void startJob(int rid, int job) {
    Recruit* r = recruitById(rid);
    const Job& k = kJobs[job];
    if (!r || r->rank < k.rank) return;
    if (!atHomeNow(*r)) return notifyf("%s has to be home for that.", r->name.c_str());
    if (r->rest > 0) return notifyf("%s lies low for another %s.", r->name.c_str(), mmss(r->rest).c_str());
    if (jobsRunning() >= kJobsAtOnce) return notifyf("Two jobs at a time. More would get noticed.");
    const std::vector<int> with = jobHelpers(rid);
    r->job = job, r->jobLeft = k.minutes * 60, r->jobLead = rid, r->jobMood = Recruit::Unasked;
    for (int h : with)
        if (Recruit* o = recruitById(h)) o->job = job, o->jobLeft = r->jobLeft, o->jobLead = rid;
    saveRoster();
    logf("job: %s starts \"%s\" with %zu others", r->name.c_str(), k.name, with.size());
    notifyf("%s is on it, with %zu others. Back in %d minutes.", r->name.c_str(), with.size(), k.minutes);
}
void answerCall(bool push) {
    Recruit* r = g_call ? recruitById(g_call) : nullptr;
    g_call = 0;
    if (!r || r->job < 0) return;
    r->jobMood = push ? Recruit::Push : Recruit::Back;
    notifyf(push ? "%s laughs and hangs up." : "%s takes what they have and gets out.", r->name.c_str());
}
void sendHome(Recruit& r) { r.job = -1, r.jobLeft = 0, r.jobLead = 0, r.jobMood = Recruit::Unasked; }
void finishJob(int rid) {
    Recruit& r = *recruitById(rid);
    const int job = r.job, mood = r.jobMood;
    const Job& k = kJobs[job];
    const std::vector<int> with = jobCrew(rid);
    const int chance = mood == Recruit::Back ? 100 : jobChance(r, job, int(with.size())) - (mood == Recruit::Push ? 15 : 0);
    const bool good = irand(100) < chance;
    const float share = mood == Recruit::Push ? 1.5f : mood == Recruit::Back ? 0.5f : 1.f;
    logf("job: \"%s\" by %s: %s (chance %d)", k.name, r.name.c_str(), good ? "done" : "failed", chance);
    sendHome(r);
    r.rest = kJobRest;
    if (good) {
        const int cash = int(float(jobCash(job)) * share);
        addCash(cash, "job");
        const int cred = addCred(std::max(1, int(float(k.cred) * share)), "job");
        ++r.wars;
        addLoyalty(r, 6.f), addXp(r, 60);
        notifyf("%s is back: %s and %d cred.", r.name.c_str(), money(cash).c_str(), cred);
    } else {
        const bool hurt = irand(100) < 70;
        if (hurt) toHospital(r);
        addXp(r, 25);
        notifyf(hurt ? "It went wrong. %s is in hospital, and there's nothing to share." : "It went wrong. %s got away with nothing.", r.name.c_str());
    }
    for (int h : with)
        if (Recruit* o = recruitById(h)) {
            sendHome(*o);
            if (!good && irand(100) < 40) toHospital(*o);
            addXp(*o, good ? 40 : 15);
            if (good) addLoyalty(*o, 4.f);
        }
    saveRoster();
}
void jobTick() {  // once a second
    std::vector<int> ready;
    for (Recruit& r : g_roster) {
        if (r.rest > 0) --r.rest;
        if (r.job < 0) continue;
        if (r.jobLead != r.id) {  // the one who led it left the gang
            const Recruit* lead = recruitById(r.jobLead);
            if (!lead || lead->job != r.job || lead->jobLead != lead->id) sendHome(r);
            else r.jobLeft = lead->jobLeft;
            continue;
        }
        if (--r.jobLeft <= 0) {
            ready.push_back(r.id);
        } else if (r.jobMood == Recruit::Unasked && r.jobLeft <= kJobs[r.job].minutes * 30 && !g_call && calm()) {
            r.jobMood = Recruit::Asked;
            g_call = r.id, g_callUntil = now() + 60000;
            notifyf("%s calls. %s Open the menu to answer.", r.name.c_str(), kJobs[r.job].call);
        }
    }
    if (g_call) {
        Recruit* r = recruitById(g_call);
        if (!r || r->job < 0) g_call = 0;
        else if (now() > g_callUntil) {
            g_call = 0;
            if (r->trait == Hothead) r->jobMood = Recruit::Push, notifyf("You didn't answer, and %s is %s. They go for it.", r->name.c_str(), "a hothead");
            else notifyf("You didn't answer. %s sticks to the plan.", r->name.c_str());
        }
    }
    for (int id : ready) {
        if (g_call == id) g_call = 0;
        finishJob(id);
    }
}
