// Down, but not dead: the game often leaves who it shoots on the ground with a little health left. When a medic of yours is near,
// such a crew member waits there instead of going to hospital at once, and the medic runs over and gets one try. More medics:
// more tries. Saved once in a fight. Part of turfwar.cpp, before updateCrew.
#pragma once

void say(const Ped& p, const std::string& text, int ms);  // boss.h

constexpr uint64_t kWaitForMedic = 25000, kKneel = 4000;
std::map<int, uint64_t> g_savedAt;         // by recruit: back on their feet since
float (*g_reviveRoll)() = [] { return frand(0.f, 1.f); };  // the tests have their own

void startOfFight() {  // everybody can be saved again
    static bool was = false;
    if (crewFighting() && !was) g_savedAt.clear();
    was = crewFighting();
}
bool isMedic(const CrewMember& c) {
    const Recruit* r = recruitById(c.rid);
    return r && r->spec == spec::Medic && c.deadAt == 0 && exists(c.ped) && !isKilled(c.ped);
}
bool mayTry(const CrewMember& medic, const CrewMember& patient) {
    return isMedic(medic) && medic.rid != patient.rid && std::find(patient.tried.begin(), patient.tried.end(), medic.rid) == patient.tried.end() &&
           dist2d(coords(medic.ped), coords(patient.ped)) < 45.f;
}
bool someoneComes(const CrewMember& patient) {
    return std::any_of(g_crew.begin(), g_crew.end(), [&](const CrewMember& c) { return (c.helps == patient.rid && isMedic(c)) || mayTry(c, patient); });
}

// The moment someone goes down. True: they wait for a medic. Every case is logged, to learn how often the game leaves one alive.
bool waitsForMedic(const CrewMember& c, uint64_t t) {
    const bool dead = isDead(c.ped), seated = PED::IS_PED_IN_ANY_VEHICLE(c.ped, FALSE, FALSE, FALSE);
    const auto saved = g_savedAt.find(c.rid);
    const bool again = saved != g_savedAt.end() && (crewFighting() || t - saved->second < 120000);
    const bool comes = someoneComes(c);
    logf("crew %d went down: %s, health %d of %d, incapacitated %d%s%s, medic near %d", c.rid, dead ? "dead" : "alive", ENTITY::GET_ENTITY_HEALTH(c.ped),
         ENTITY::GET_ENTITY_MAX_HEALTH(c.ped, FALSE), vh::invoke<BOOL>(0x2BFDD4D201674F42ull, c.ped) != FALSE, seated ? ", in a car" : "", again ? ", saved before" : "", comes);
    return c.rid >= 0 && !dead && !seated && !again && comes;
}

// They're lost for this fight: to hospital, as before there were medics who do this.
void toHospitalNow(CrewMember& c, uint64_t t) {
    c.down = CrewMember::Up;
    c.deadAt = t;  // the body stays a while
    removeBlip(c.blip);
    if (Recruit* r = recruitById(c.rid)) {
        const int bill = toHospital(*r);
        addLoyalty(*r, kLoyalShot);
        notifyf("%s is down: hospital for %d:%02d, %s. (%d with you)", r->name.c_str(), r->hospital / 60, r->hospital % 60, money(bill).c_str(), crewAlive());
    } else {
        notifyf("A crew member is down (%d left)", crewAlive());
    }
}

void stopHelping(CrewMember& medic) {
    medic.helps = -1;
    medic.kneelAt = 0;
    medic.following = false;
    if (exists(medic.ped)) TASK::CLEAR_PED_TASKS(medic.ped, FALSE, FALSE);
}

// Lying on the ground: ragdoll, hurt by the game's count, or the head no higher than the hips. In larp 0.7.0-hotfix2 a saved
// member lay on after REVIVE_INJURED_PED while neither of the first two said so, and the game counted them as dead after
// a while (2026-12-19).
bool lyingDown(const Ped& p) {
    if (PED::IS_PED_RAGDOLL(p) || vh::invoke<BOOL>(0x2BFDD4D201674F42ull, p)) return true;
    const int bone = PED::GET_PED_BONE_INDEX(p, int(joaat("skel_head")));
    if (bone < 0) return false;
    const Vector3 h = ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(p, bone), at = coords(p);
    if (std::fabs(h.x) + std::fabs(h.y) < 1.f || dist2d(h, at) > 3.f) return false;  // no answer
    return h.z - at.z < 0.3f;
}

// On the ground, or getting up. Every tick; may send them to hospital.
void downTick(CrewMember& c, uint64_t t) {
    const bool gone = isDead(c.ped);
    if (c.down == CrewMember::Waiting) {
        const bool worked = std::any_of(g_crew.begin(), g_crew.end(), [&](const CrewMember& o) { return o.helps == c.rid && o.kneelAt && isMedic(o); });
        const char* why = gone ? "died" : !someoneComes(c) ? "no medic left to try" : t - c.deadAt > kWaitForMedic && !worked ? "nobody came in time" : nullptr;
        if (!why) return;
        logf("crew %d: %s, after %.1f s", c.rid, why, double(t - c.deadAt) / 1000.0);
        return toHospitalNow(c, t);
    }
    // Getting up. The game does that by itself once they can; somebody who stays down is put on their feet.
    const uint64_t since = t - c.risingAt;
    if (since < 700) return;
    if (gone || isKilled(c.ped)) {
        logf("crew %d: went down again while getting up (%s, health %d)", c.rid, gone ? "dead" : "alive", ENTITY::GET_ENTITY_HEALTH(c.ped));
        return toHospitalNow(c, t);
    }
    const bool lies = lyingDown(c.ped);
    if (lies && since < 4000) return;
    if (lies) TASK::CLEAR_PED_TASKS_IMMEDIATELY(c.ped, FALSE, FALSE);
    logf("crew %d: back up in %.1f s%s", c.rid, double(since) / 1000.0, lies ? ", put on their feet" : "");
    c.down = CrewMember::Up;
    c.deadAt = 0;
    c.target = Ped{};
    c.following = c.riding = false;
    c.outSince = 0;
    c.helps = -1;
    const int hp = ENTITY::GET_ENTITY_HEALTH(c.ped);
    if (const Recruit* r = recruitById(c.rid)) {
        applyRecruit(c.ped, *r);  // their weapon may lie in the grass
        ENTITY::SET_ENTITY_HEALTH(c.ped, hp, Entity{}, FALSE, FALSE);
        hardenCrew(c.ped, r->trait == Hothead);
    }
    makeOurs(c.ped, !crewFighting());
}

// Kneeling down goes through the game's scenarios; which of these it accepts from a script is found out here (Kerosene's list, MIT).
void kneel(CrewMember& medic, bool next) {
    static const uint32_t kinds[] = {0x0A7E6674u, 0x0B61331Au, 0x0E726ECFu, 0x173F7AA1u, 0x1A9338C9u, 0x27E63611u};
    static size_t use = 0;
    if (next) ++use;
    if (use >= std::size(kinds)) return;  // then they stand there
    TASK::TASK_START_SCENARIO_IN_PLACE_HASH(medic.ped, kinds[use], -1, TRUE, 0, -1.f, FALSE);
    logf("medic %d kneels: scenario %08X", medic.rid, kinds[use]);
}

// A medic at work. True: busy, no other orders.
bool helpTick(CrewMember& c, uint64_t t) {
    if (c.helps < 0) {
        if (!isMedic(c) || PED::IS_PED_IN_ANY_VEHICLE(c.ped, FALSE, FALSE, FALSE)) return false;
        const CrewMember* best = nullptr;
        float bd = 1e9f;
        for (const CrewMember& o : g_crew) {
            if (o.down != CrewMember::Waiting || !mayTry(c, o)) continue;
            if (std::any_of(g_crew.begin(), g_crew.end(), [&](const CrewMember& x) { return x.helps == o.rid && isMedic(x); })) continue;
            const float d = dist2d(coords(c.ped), coords(o.ped));
            if (d < bd) bd = d, best = &o;
        }
        if (!best) return false;
        c.helps = best->rid, c.helpSince = t, c.kneelAt = c.helpAsked = 0;
        c.target = Ped{}, c.following = false;
        if (PED::IS_PED_GROUP_MEMBER(c.ped, PED::GET_PED_GROUP_INDEX(me()), FALSE)) PED::REMOVE_PED_FROM_GROUP(c.ped);
        TASK::CLEAR_PED_TASKS(c.ped, FALSE, FALSE);
        static const char* const lines[] = {"Hold on, I'm coming!", "Cover me!", "Stay with me!", "Don't you dare die!"};
        say(c.ped, pick(lines), 2500);
        logf("medic %d goes to crew %d, %.0f m", c.rid, c.helps, bd);
    }
    const auto patient = std::find_if(g_crew.begin(), g_crew.end(), [&](const CrewMember& o) { return o.rid == c.helps && o.down == CrewMember::Waiting; });
    if (patient == g_crew.end()) return stopHelping(c), false;
    if (!c.kneelAt) {
        if (dist2d(coords(c.ped), coords(patient->ped)) > 2.2f) {
            if (t - c.helpSince > 15000) {
                logf("medic %d can't get to crew %d", c.rid, c.helps);
                patient->tried.push_back(c.rid);
                return stopHelping(c), false;
            }
            if (!c.helpAsked || t - c.helpAsked > 2500) c.helpAsked = t, TASK::TASK_GO_TO_ENTITY(c.ped, patient->ped, 6000, 1.2f, 3.f);
            return true;
        }
        c.kneelAt = t;
        c.helpAsked = t;
        TASK::CLEAR_PED_TASKS(c.ped, FALSE, FALSE);
        kneel(c, false);
        return true;
    }
    if (c.helpAsked && t - c.helpAsked >= 900) {  // looked at once or twice: does it take?
        const bool takes = PED::IS_PED_USING_ANY_SCENARIO(c.ped, FALSE);
        c.helpAsked = takes || t - c.kneelAt > 2500 ? 0 : t;
        if (!takes) kneel(c, true);
    }
    if (t - c.kneelAt < kKneel) return true;

    const Recruit *r = recruitById(c.rid), *q = recruitById(patient->rid);
    const MedicInfo& k = kMedic[r ? tradeSkill(*r) - 1 : 0];
    const bool saved = g_reviveRoll() < k.chance;
    patient->tried.push_back(c.rid);
    logf("medic %d on crew %d: %s (%.0f%%)", c.rid, patient->rid, saved ? "saved" : "no luck", double(k.chance) * 100.0);
    if (saved) {
        g_savedAt[patient->rid] = t;
        patient->down = CrewMember::Rising;
        patient->risingAt = t;
        PED::REVIVE_INJURED_PED(patient->ped);  // first this, while the game still sees somebody who is hurt
        ENTITY::SET_ENTITY_HEALTH(patient->ped, std::max(40, int(float(q ? memberHealth(*q) : 200) * k.health)), Entity{}, FALSE, FALSE);
        static const char* const lines[] = {"You're good. Up, up!", "Told you you'd live.", "Walk it off.", "On your feet!"};
        say(c.ped, pick(lines), 3000);
        if (r && q) notifyf("%s got %s back on their feet.", r->name.c_str(), q->name.c_str());
    } else {
        static const char* const lines[] = {"I can't stop the bleeding!", "It's not working!", "I need more hands here!"};
        say(c.ped, pick(lines), 3000);
    }
    stopHelping(c);
    return true;
}

// Over somebody who is down: who it is, and how long they have.
void drawPlate(const Vector3& at, const std::string& text, uint32_t colour);
std::string mmss(int s);  // specialists.h
void drawDowned() {
    for (const CrewMember& c : g_crew) {
        if (c.down != CrewMember::Waiting || !exists(c.ped)) continue;
        const Recruit* r = recruitById(c.rid);
        Vector3 at = coords(c.ped);
        if (!r || dist2d(at, coords(me())) > 60.f) continue;
        const uint64_t gone = now() - c.deadAt;
        const bool worked = std::any_of(g_crew.begin(), g_crew.end(), [&](const CrewMember& o) { return o.helps == c.rid && o.kneelAt; });
        at.z += 0.9f;
        drawPlate(at, r->name.substr(0, r->name.find(' ')) + (worked ? ": hold on" : " is down  " + mmss(int((kWaitForMedic - std::min(gone, kWaitForMedic)) / 1000))),
                  worked ? 0x22E5D4FF : 0xFF8C42FF);
    }
}
