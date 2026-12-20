// The tables of 0.6: the unlock board, what running a district brings, the rackets and the base pieces. Part of
// turfwar.cpp (included inside its namespace). Prices and incomes are balanced in design/economy_sim.py: change both.
#pragma once

// ---- The unlock board: six branches, bought with street cred in any order you like -------------------------------
namespace node {
enum Id {
    None = -1,
    Soldiers, Medic, BootCamp, Enforcers, BiggerGang, OldHeads, Hitters, MadeMen,                           // crew
    StreetGuns, LightVests, CloseQuarters, StreetPlates, BulkDeals, HeavyHitters, HeavyPlates, Military,    // weapons
    BackupCar, CrewRide, Garage, RepairBay, WorkTrucks, FullCar, QuickResponse, MuscleCar, ArmouredCar, ArmouredRide, SecondCar,  // cars
    Checkpoint, Barricades, Fortify, CityFixer, Strongholds, Kingpin,  // turfs
    BetterGear, DirtyWork, RoomToGrow, Chemistry, ProGear, HighRollers, Bagman, HiddenRooms, BigBusiness, WholeBuilding, HeavyGear, SecondRacket, Factory, TopGear, CornerBoys, Wholesale,  // money
    GreaseMonkeys, BackDoors, Regulars, TrainingGround, CleanMoney, HouseholdName, Institution,  // services
    Threads, Colours, HangOut, WordOnTheStreet, BlockParty, GoodPress, Feared, Legend,                      // style
    StreetMedic, CornerDealer, Spotter, Gearhead, GunCollector, CookedBooks, Coach, SmoothTalker, ArmySurplus, Fireworks,  // specialists
    Count
};
}
enum Branch { BranchCrew, BranchSpecialists, BranchWeapons, BranchCars, BranchMoney, BranchServices, BranchTurfs, BranchStyle, kBranchCount };
struct BranchInfo {
    const char *name, *text;
};
const BranchInfo kBranches[kBranchCount] = {{"Crew", "Better people, more of them, and quicker out of hospital."},
                                            {"Specialists", "Trades for people who stay with you: a medic, dealers for your own guns, a mechanic and more."},
                                            {"Weapons", "What the armory sells."},
                                            {"Cars", "Backup in a fight, a ride when you need one, and cars of your own on your turfs."},
                                            {"Money", "Plants, labs, machines: rackets that make a turf rich, and better equipment for them."},
                                            {"Services", "Rackets that help you out: a chop shop, a clinic, a place to train."},
                                            {"Turfs", "Thicker walls, fewer worries."},
                                            {"Style", "Your name, your colours, your reputation."}};
struct NodeInfo {
    const char* key;  // in save.ini
    Branch branch;
    const char* name;
    int cred;
    node::Id need;
    const char* text;
};
const NodeInfo kNodes[node::Count] = {
    {"soldiers", BranchCrew, "Soldiers", 30, node::None, "Hire Soldiers, and promote Rookies to it."},
    {"medic", BranchCrew, "Field medic", 60, node::None, "Half the time in hospital, for half the bill."},
    {"bootcamp", BranchCrew, "Boot camp", 90, node::Soldiers, "New hires start at level 3."},
    {"enforcers", BranchCrew, "Enforcers", 120, node::Soldiers, "Hire Enforcers, and promote Soldiers to it."},
    {"bigger", BranchCrew, "Bigger gang", 150, node::Medic, "Room for 24 people instead of 16: more guards, more backup."},
    {"oldheads", BranchCrew, "Old heads", 220, node::BootCamp, "Everyone learns half again as fast."},
    {"hitters", BranchCrew, "Hitters", 260, node::Enforcers, "Hire Hitters, and promote Enforcers to it."},
    {"mademen", BranchCrew, "Made Men", 500, node::Hitters, "Hire Made Men, and promote Hitters to it."},

    {"streetguns", BranchWeapons, "Street guns", 20, node::None, "Hawk & Little .38 and Klose K17."},
    {"lightvest", BranchWeapons, "Light vests", 30, node::None, "Vests worth 60 health."},
    {"close", BranchWeapons, "Close quarters", 70, node::StreetGuns, "Shrewsbury Hobo Shotgun and Vom Feuer VF5 SMG."},
    {"plate", BranchWeapons, "Street plates", 110, node::LightVests, "Vests worth 130 health."},
    {"bulk", BranchWeapons, "Bulk deals", 120, node::CloseQuarters, "Weapons and vests a quarter cheaper."},
    {"heavy", BranchWeapons, "Heavy hitters", 150, node::CloseQuarters, "Schlamm DW-9 SMG and Mason & Keen Shortstraw."},
    {"heavyplate", BranchWeapons, "Heavy plates", 260, node::StreetPlates, "Vests worth 220 health."},
    {"military", BranchWeapons, "Military hardware", 280, node::HeavyHitters, "Girardi Super400, Kozlov KZ-59 and Duke 556 Assault Rifle."},

    {"backup", BranchCars, "Backup car", 25, node::None, "Call a car with two of your people during a fight. Whoever is in reserve comes; hired guns fill the rest."},
    {"ride", BranchCars, "Crew ride", 40, node::None, "Have a car brought round, anywhere: pickups, SUVs and a van, all with four doors. In a pickup the rest of your crew rides in the bed."},
    {"garage", BranchCars, "Parking spots", 60, node::CrewRide, "Buy a car for a turf of yours. It stands there for you, and comes back there when you lose it or wreck it."},
    {"bay", BranchCars, "Repair bay", 70, node::CrewRide, "Put a repair bay on a turf of yours, next to whatever else is there: drive up to it and your car is as new, at once. It resprays cars too."},
    {"trucks", BranchCars, "Work trucks", 90, node::CrewRide, "Five big pickups with a double cab, for the whole crew and for where the road stops."},
    {"fullcar", BranchCars, "Full car", 90, node::BackupCar, "Four people in the backup car instead of two."},
    {"quick", BranchCars, "Quick response", 100, node::BackupCar, "Backup again after 6 minutes instead of 10."},
    {"muscle", BranchCars, "High end", 140, node::CrewRide, "Six fast and expensive SUVs to choose from."},
    {"armoured", BranchCars, "Heavy backup", 180, node::FullCar, "Backup comes in a strong SUV, and the hired guns are Enforcers."},
    {"tank", BranchCars, "Armoured cars", 250, node::MuscleCar, "Two SUVs and a truck that take a beating, on tyres that don't burst."},
    {"second", BranchCars, "Second car", 350, node::QuickResponse, "Two backup cars, each with its own waiting time."},

    {"checkpoint", BranchTurfs, "Checkpoint", 20, node::None, "Base pieces, tier 2: sandbag nest, high barrier and guard hut."},
    {"barricades", BranchTurfs, "Barricades", 40, node::Checkpoint, "Base pieces, tier 3: steel wall, wire fence and container. They have to come round."},
    {"fortify", BranchTurfs, "Fortify", 50, node::Barricades, "Security level 2: two men of your own always on the turf. Base pieces, tier 4: gabion wall, concrete blocks and light tower."},
    {"fixer", BranchTurfs, "City fixer", 180, node::Fortify, "Heat cools down much faster, and palms are half as greedy."},
    {"stronghold", BranchTurfs, "Strongholds", 240, node::Fortify, "Security level 3: four men, and walls that hold without you. Base pieces, tier 5: army gate and wrecked bus."},

    {"kingpin", BranchTurfs, "Kingpin", 500, node::CityFixer, "Districts you run bring in twice the bonus."},

    {"gear2", BranchMoney, "Better gear", 40, node::None, "Equipment, tier 2, for every money racket: grown plants, real machines, stacked pallets."},
    {"dirty", BranchMoney, "Dirty work", 50, node::None, "The grow house."},
    {"room3", BranchMoney, "Room to grow", 80, node::BetterGear, "Money rackets up to size 3: room for 8 pieces of equipment."},
    {"chem", BranchMoney, "Chemistry", 90, node::DirtyWork, "The drug lab."},
    {"gear3", BranchMoney, "Professional gear", 130, node::BetterGear, "Equipment, tier 3, for every money racket."},
    {"rollers", BranchMoney, "High rollers", 140, node::BetterGear, "The back room."},
    {"bagman", BranchMoney, "Bagman", 150, node::DirtyWork, "Every 5 minutes someone brings you the stash of all your turfs, the new ones too, for a tenth of it at most (nothing in districts you run)."},
    {"hidden", BranchMoney, "Hidden rooms", 160, node::RoomToGrow, "Rivals see half of what you have: they come for your money rackets less often, and find half as much to carry off."},
    {"big", BranchMoney, "Big business", 200, node::Chemistry, "The money press and the crypto cabin."},
    {"room4", BranchMoney, "The whole building", 220, node::RoomToGrow, "Money rackets up to size 4: room for 11 pieces of equipment."},
    {"gear4", BranchMoney, "Heavy gear", 280, node::ProGear, "Equipment, tier 4, for every money racket."},
    {"slot2", BranchMoney, "Second racket", 400, node::BigBusiness, "Room for two rackets on every turf, of the same sort."},
    {"room5", BranchMoney, "Factory", 420, node::WholeBuilding, "Money rackets up to size 5: room for 14 pieces of equipment."},
    {"gear5", BranchMoney, "Top of the line", 480, node::HeavyGear, "Equipment, tier 5, for every money racket: the best there is."},

    {"corners", BranchMoney, "Corner boys", 45, node::None, "Your streets sell half as much again of what you make."},
    {"wholesale", BranchMoney, "Wholesale contacts", 240, node::CornerBoys, "What your streets can't sell still goes for a quarter more, and for half more through a fence."},

    {"grease", BranchServices, "Grease monkeys", 35, node::None, "The chop shop."},
    {"doors", BranchServices, "Back doors", 60, node::None, "The gun workshop and the back-alley clinic."},
    {"service3", BranchServices, "Regulars", 70, node::None, "Services up to level 3."},
    {"training", BranchServices, "Training ground", 90, node::GreaseMonkeys, "The fight club."},
    {"clean", BranchServices, "Clean money", 150, node::BackDoors, "The laundromat."},
    {"service4", BranchServices, "Household name", 190, node::Regulars, "Services up to level 4."},
    {"service5", BranchServices, "Institution", 380, node::HouseholdName, "Services up to level 5."},

    {"threads", BranchStyle, "Threads", 15, node::None, "Eight more looks for your crew."},
    {"colours", BranchStyle, "Colours", 25, node::None, "Pick the colour of your turfs on the map, and of the cars your gang drives."},
    {"hangout", BranchStyle, "Hang-out", 50, node::Threads, "Sofas, speakers, a pool table: base pieces that make a turf earn more."},
    {"word", BranchStyle, "Word on the street", 60, node::Threads, "15% more street cred from everything."},
    {"party", BranchStyle, "Block party", 80, node::HangOut, "Throw a party on a turf: the district cools down and people talk about you."},
    {"goodpress", BranchStyle, "Good press", 150, node::WordOnTheStreet, "Losing costs half the street cred."},
    {"feared", BranchStyle, "Feared", 220, node::GoodPress, "Rivals bring 15% fewer people."},
    {"legend", BranchStyle, "Legend", 600, node::Feared, "Another 25% street cred, and everything you build is 10% cheaper."},

    {"streetmedic", BranchSpecialists, "Street medic", 25, node::None, "Teach someone to save lives: they get crew who are down back on their feet, with some luck, and hand you Zombix."},
    {"cornerdealer", BranchSpecialists, "Corner dealer", 30, node::None, "Teach someone to deal in pistols, revolvers and SMGs. You buy from them on the spot, with ammo."},
    {"spotter", BranchSpecialists, "Spotter", 40, node::None, "Teach someone to keep their ears open: you hear of an attack sooner."},
    {"gearhead", BranchSpecialists, "Gearhead", 50, node::None, "Teach someone to fix cars: stand by your damaged car together. Rides get cheaper too."},
    {"guncollector", BranchSpecialists, "Gun collector", 80, node::CornerDealer, "Teach someone to deal in shotguns and hunting rifles."},
    {"cookedbooks", BranchSpecialists, "Cooked books", 100, node::Spotter, "Teach someone to keep the books: more out of every stash that reaches you."},
    {"coach", BranchSpecialists, "Coach", 110, node::StreetMedic, "Teach someone to train the others: everyone with you learns faster."},
    {"smoothtalker", BranchSpecialists, "Smooth talker", 140, node::CookedBooks, "Teach someone to talk to the police: they make your stars go away, for a price."},
    {"armysurplus", BranchSpecialists, "Army surplus", 220, node::GunCollector, "Teach someone to deal in what fell off an army truck: assault rifles, later machine guns and long range rifles."},
    {"fireworks", BranchSpecialists, "Fireworks", 320, node::ArmySurplus, "Teach someone to deal in things that go bang: molotovs, grenades, and one day launchers."},
};
bool g_board[node::Count] = {};
bool has(node::Id n) { return n == node::None || g_board[n]; }

// ---- Loyalty and trades -------------------------------------------------------------------------------------------
// Everyone who walks with you gets attached to you: a point a minute, more for wars won, raids held and bullets taken.
// About 15 minutes to Reliable, 45 to Trusted, 2 hours to Ride or die, 5 to Family.
struct LoyaltyLevel {
    int from;
    const char *name, *text, *news;
    float health;  // on top, as a share
    int aim;
    float wage;  // times this
};
const LoyaltyLevel kLoyalty[] = {
    {0, "New face", "no reason to die for you yet", "", 0.f, 0, 1.f},
    {30, "Reliable", "can learn a trade; 5% more health", "Ready to learn a trade: see their page in the roster.", 0.05f, 0, 1.f},
    {90, "Trusted", "10% more health, +3 aim", "Tougher, and a better shot.", 0.10f, 3, 1.f},
    {220, "Ride or die", "skill 2 in their trade; 15% more health, +5 aim, a quarter off their wage", "Better at their trade, for less of a wage.", 0.15f, 5, 0.75f},
    {600, "Family", "skill 3 in their trade; 25% more health, +8 aim, half the wage, and they stay with you when the money runs out",
     "The best there is at their trade, for half the wage. They'll stay when the money runs out.", 0.25f, 8, 0.5f},
};
constexpr int kLoyaltyLevels = int(sizeof(kLoyalty) / sizeof(kLoyalty[0]));
constexpr float kLoyalMinute = 1.f, kLoyalWon = 12.f, kLoyalLost = 5.f, kLoyalHeld = 8.f, kLoyalShot = 4.f, kLoyalUnpaid = -10.f;

namespace spec {
enum Id { None = -1, Medic, Corner, Spotter, Mechanic, Backwoods, Books, Coach, Talker, Army, Fireworks, Count };
}
struct SpecInfo {
    const char *key, *name, *lower, *brief;  // key: in crew.txt; brief: over their head
    node::Id need;
    int cost;
    const char *text, *how;
    const char* skill[3];  // what each skill brings
};
const SpecInfo kSpecs[spec::Count] = {
    {"medic", "Medic", "medic", "Medic", node::StreetMedic, 400,
     "Runs to crew who are down but not dead, and gets one try to put them back on their feet: more medics, more tries. Hands you Zombix when you stand close.", "They go to whoever is down near them. Stand close for Zombix.",
     {"saves 35%, a Zombix every 6 minutes, 1 on you, hospital 20% shorter", "saves 50%, a Zombix every 4.5 minutes, up to 2, heals the crew around you, hospital 35% shorter", "saves 65%, a Zombix every 3 minutes, up to 3, hospital half as long"}},
    {"corner", "Corner dealer", "corner dealer", "Dealer", node::CornerDealer, 500,
     "Sells you pistols, revolvers and SMGs, and ammo for anything.", "Talk to them, or turn to them and press the menu key, to see what they sell.",
     {"pistols", "revolvers and a first SMG", "fast SMGs"}},
    {"spotter", "Spotter", "spotter", "Spotter", node::Spotter, 500,
     "Knows everyone who sees things: you hear of an attack sooner, whatever your intel.", "You hear of an attack sooner while they walk with you.",
     {"20 seconds sooner", "40 seconds", "a minute"}},
    {"mechanic", "Mechanic", "mechanic", "Mechanic", node::Gearhead, 700,
     "Fixes the car you drove last when you stand by it together, and gets you a ride for less.", "Stand by your damaged car with them, out of a fight.",
     {"10 seconds of work every 5 minutes, rides 10% cheaper", "7 seconds every 3 minutes, 20%", "4 seconds every minute, 30%"}},
    {"backwoods", "Gun collector", "gun collector", "Collector", node::GunCollector, 1500,
     "Sells you shotguns and hunting rifles, and ammo for anything.", "Talk to them, or turn to them and press the menu key, to see what they sell.",
     {"shotguns from under the counter", "serious shotguns and a hunting rifle", "the best of the collection"}},
    {"books", "Bookkeeper", "bookkeeper", "Books", node::CookedBooks, 1500,
     "Makes the count come out right: more out of every stash you collect, the bagman's round too.", "You get more out of every stash while they walk with you.",
     {"8% more", "14% more", "20% more"}},
    {"coach", "Coach", "coach", "Coach", node::Coach, 2000,
     "Was somebody once, and teaches the others: everyone with you learns faster.", "Everyone with you learns faster while they walk along.",
     {"25% more experience", "50% more", "75% more"}},
    {"talker", "Smooth talker", "smooth talker", "Talker", node::SmoothTalker, 3000,
     "Went to school with half the precinct: makes your stars go away, for a price.", "Turn to them and press the menu key when the police want you.",
     {"up to 2 stars, every 10 minutes", "up to 3 stars, every 7 minutes", "up to 4 stars, every 5 minutes"}},
    {"army", "Army surplus", "army surplus dealer", "Army guns", node::ArmySurplus, 6000,
     "Sells you what fell off an army truck, and ammo for anything.", "Talk to them, or turn to them and press the menu key, to see what they sell.",
     {"assault rifles", "better rifles", "machine guns and long range rifles"}},
    {"fireworks", "Fireworks dealer", "fireworks dealer", "Fireworks", node::Fireworks, 10000,
     "Sells you things that go bang, and ammo for anything.", "Talk to them, or turn to them and press the menu key, to see what they sell.",
     {"molotovs and flash grenades", "frag grenades and sticky bombs", "launchers"}},
};
struct MedicInfo {
    int carry, wait;  // Zombix you can have before they stop handing it out; seconds until the next
    float crew;       // what the crew around you gets back with it, of their health
    float hospital;   // time there, times this
    float chance, health;  // to get somebody who is down back up, and what they have left then
};
const MedicInfo kMedic[3] = {{1, 360, 0.f, 0.8f, 0.35f, 0.3f}, {2, 270, 0.3f, 0.65f, 0.5f, 0.45f}, {3, 180, 0.5f, 0.5f, 0.65f, 0.6f}};
struct MechanicInfo {
    int work, wait;
};
const MechanicInfo kMechanic[3] = {{10, 300}, {7, 180}, {4, 60}};
struct TalkerInfo {
    int stars, wait;
};
const TalkerInfo kTalker[3] = {{2, 600}, {3, 420}, {4, 300}};
const float kBooks[4] = {0.f, 0.08f, 0.14f, 0.20f};  // by skill, 0: no bookkeeper with you
// What the dealers sell, for yourself. Names and hashes: the weapon list of ViceHook's menu.
struct StockInfo {
    int dealer, skill;
    const char* name;
    uint32_t hash;
    int price;
};
const StockInfo kStock[] = {
    {spec::Corner, 1, "Scorpio Nipper .38", 0xA0F6D6A7, 200},
    {spec::Corner, 1, "Duke 1922 Pistol", 0x63701876, 300},
    {spec::Corner, 1, "Klose K17 Pistol", 0x5875B5DC, 500},
    {spec::Corner, 2, "Hawk & Little Morgan", 0x796A1F2A, 900},
    {spec::Corner, 2, "Duke Mustang .357", 0x63900E61, 1200},
    {spec::Corner, 2, "Vom Feuer VF5", 0x9B877501, 1500},
    {spec::Corner, 3, "Zhang Wu Type 9", 0x817F229B, 1900},
    {spec::Corner, 3, "Schlamm DW-9 SMG", 0x42A2194A, 2200},
    {spec::Corner, 3, "AdB PD-90", 0x78F78BAD, 3500},
    {spec::Backwoods, 1, "Shrewsbury Hobo", 0xF6A49C8C, 900},
    {spec::Backwoods, 1, "Fortune & Son Gorse", 0x73C0E6BD, 1300},
    {spec::Backwoods, 2, "Girardi AZ1200", 0x2E40179C, 2000},
    {spec::Backwoods, 2, "M&K Longshot", 0x6EE185AC, 2400},
    {spec::Backwoods, 2, "Fortune & Son Laird", 0x13A8DC79, 3200},
    {spec::Backwoods, 3, "Girardi Super400", 0xA4C51AAE, 3600},
    {spec::Backwoods, 3, "Girardi Verro", 0x218CBD7D, 4200},
    {spec::Backwoods, 3, "Shrewsbury SM-69", 0x3DB03763, 5500},
    {spec::Army, 1, "Kozlov KZ-59", 0x5DD5E66D, 5000},
    {spec::Army, 1, "Duke 556", 0x298D4E30, 6500},
    {spec::Army, 2, "Hillinger Heathen", 0x1CDD313E, 8000},
    {spec::Army, 2, "Vom Feuer VF-G1", 0xB371B958, 9000},
    {spec::Army, 2, "Hillinger M306", 0xACBF3E81, 11000},
    {spec::Army, 3, "Goodwin LMG 6", 0xF2FB85F4, 18000},
    {spec::Army, 3, "Fairview FF-SR", 0x2F824957, 20000},
    {spec::Army, 3, "Fairview FF-50", 0xF6F083A9, 28000},
    {spec::Fireworks, 1, "Flash Grenade", 0x82ACE2D4, 1200},
    {spec::Fireworks, 1, "Molotov", 0x517AB3F0, 1500},
    {spec::Fireworks, 2, "Frag Grenade", 0xC24E18BF, 4000},
    {spec::Fireworks, 2, "Sticky Bomb", 0x25EAE03C, 6000},
    {spec::Fireworks, 3, "Deever Tech GLR40", 0x7115D13A, 25000},
    {spec::Fireworks, 3, "Hillinger Boomer", 0x9A605B86, 40000},
};
constexpr int kStockCount = int(sizeof(kStock) / sizeof(kStock[0]));

// ---- Districts ----------------------------------------------------------------------------------------------------
// Each has one perk, for your whole gang while you run it. A second district with the same perk adds half of it again,
// a third the other half.
namespace perk {
enum Id { Smugglers, Barracks, BlackMarket, Nightlife, OldMoney, Media, Garages, Hospital, Quiet, Lookouts, Builders, Veterans, Count };
}
struct PerkInfo {
    const char *key, *name, *text;
};
const PerkInfo kPerks[perk::Count] = {
    {"smugglers", "Smugglers' coast", "every racket earns 15% more"},
    {"barracks", "Barracks", "one more guard on every turf"},
    {"blackmarket", "Black market", "weapons and vests 20% cheaper"},
    {"nightlife", "Nightlife", "turfs earn 15% more"},
    {"oldmoney", "Old money", "wages 25% lower"},
    {"media", "The local news", "15% more street cred"},
    {"garages", "Garages", "backup cars are free and back a quarter sooner"},
    {"hospital", "Friendly hospital", "half the time in hospital, no bills"},
    {"quiet", "Quiet streets", "heat cools down half again as fast"},
    {"lookouts", "Lookouts", "a minute more warning before an attack"},
    {"builders", "Builders", "rackets, equipment, security and base pieces 15% cheaper"},
    {"veterans", "Veterans", "your people learn 25% faster"},
};
// What you decide for a district you run.
struct HouseRule {
    const char *key, *name, *text;
    float income, heat, respect;  // income times this; heat and respect a minute
    int defence, warning;         // of each turf in an attack you're not at; seconds more warning
};
const HouseRule kRules[] = {
    {"usual", "Business as usual", "Nothing changes for anyone.", 1.f, 0.f, 0.f, 0, 0},
    {"peace", "Keep the peace", "No trouble on your streets: heat goes down by itself, but turfs here earn 10% less.", 0.9f, -0.5f, 0.f, 0, 0},
    {"squeeze", "Squeeze them", "Everyone pays more: turfs here earn 25% more. Heat rises, and people like you less by the minute.", 1.25f, 0.35f, -0.25f, 0, 0},
    {"open", "Open door", "Anyone can come to you: respect grows by itself and people ask favours twice as often. Turfs here earn 8% less.", 0.92f, 0.f, 0.25f, 0, 0},
    {"eyes", "Eyes on every corner", "The whole neighbourhood keeps watch: 45 s more warning, and turfs here defend much better without you. They earn 10% less.", 0.9f, 0.f, 0.f, 30, 45},
};
constexpr int kRuleCount = int(sizeof(kRules) / sizeof(kRules[0]));
// What a neighbourhood thinks of the one who runs it, and what each step brings.
struct RespectLevel {
    float from;
    const char *name, *unlock, *text;
};
const RespectLevel kRespect[] = {
    {0.f, "The new boss", "House rules", "you decide how things go here, and people come to you with favours"},
    {20.f, "A known face", "The envelope", "every 12 minutes you're around, the shops hand you something"},
    {40.f, "Respected", "Neighbours", "they come out and fight with you when a turf here is attacked"},
    {60.f, "Boss of the block", "Blind eyes", "cops here look the other way at one or two stars"},
    {75.f, "Untouchable", "The local legend", "the best fighter of the neighbourhood joins you, for free"},
    {90.f, "Legend of the streets", "Your landmark", "put up a monument: the old owners never dare to come for it all again"},
};
constexpr int kRespectLevels = int(sizeof(kRespect) / sizeof(kRespect[0]));
// The landmark of a district goes with its perk.
struct Landmark {
    const char *key, *name, *model;
    float depth;
    const char* legend;  // what the local legend is called
};
const Landmark kLandmarks[perk::Count] = {
    {"m_anchor", "The Old Anchor", "prop_am_anchor_01a", 0.4f, "Captain"},
    {"m_soldier", "The Soldier", "prop_am_bk04_statue_soldier_01a", 0.7f, "Sarge"},
    {"m_ape", "The Skunk Ape", "prop_am_statue_skunkape_01a", 1.1f, "Discount"},
    {"m_idol", "The Golden Idol", "prop_am_club_nine1nine_statue_01a", 0.6f, "Neon"},
    {"m_lion", "The Lion", "prop_am_ld_statue_lion_bk04_01a", 0.9f, "Old Money"},
    {"m_mast", "The Voice", "prop_am_antenna_set_03b", 0.9f, "Headline"},
    {"m_horse", "Horsepower", "prop_am_statue_horse_01a", 1.2f, "Wrench"},
    {"m_fountain", "The Wishing Fountain", "prop_am_garden_fountain_01a", 0.7f, "Doc"},
    {"m_lady", "The Quiet One", "prop_am_statue_classical_01a", 0.3f, "Whisper"},
    {"m_eyes", "Deep Eyes", "prop_am_statue_deepeyes_01a", 0.8f, "Hawkeye"},
    {"m_bull", "The Big Bull", "prop_am_statue_billybullseye_01a", 1.4f, "Bricks"},
    {"m_thinker", "The Old Master", "prop_am_statue_classical_02a", 0.4f, "Old Dog"},
};
struct District {
    std::string name, region;
    int perk = perk::Smugglers;
    float value = 1.f;        // how well its turfs earn
    float heat = 0.f;         // 0-100: how badly others want it
    bool boss = false;        // you hold every turf in it
    bool paid = false;        // the first time you ran it was paid out
    int need = 0, held = 0;   // turfs to take, and how many of those are yours (safe ones don't count)
    int turfs = 0;
    float respect = 0.f;      // 0-100: what the neighbourhood thinks of you
    int rule = 0;             // kRules, while you run it
    bool hero = false;        // its local legend joined you once
    bool landmark = false;    // yours stands there
    uint64_t ruleAt = 0;      // when you can change the rule again
    bool starter = false;     // where you learn the game (Key Lento): the two strongest gangs keep out
};
std::vector<District> g_districts;
float g_perkPower[perk::Count] = {};
int g_bosses = 0;  // districts you run

// ---- Rackets ------------------------------------------------------------------------------------------------------
namespace racket {
enum Id { Insurance, FoodTruck, Radio, Bingo, Dock, GrowHouse, DrugLab, ChopShop, Workshop, Clinic, FightClub, Press, Crypto, BackRoom, Laundromat, Count };
}
// Two sorts, and a turf is for one of them. Money rackets live off the equipment you put down yourself: five tiers of it, and
// more room for more of it. Rivals come for what they make. Services bring little money but help you out, and are only improved.
struct Racket {
    const char *key, *name;
    bool money;
    node::Id need;
    int cost;
    float income, heat;  // a service: $ and heat a minute at level 1; a money racket: heat for each piece of equipment
    const char* model;   // what stands on the turf for a service
    float depth;         // metres from its middle to its front
    const char* text;
};
const Racket kRackets[racket::Count] = {
    {"insurance", "Street insurance", false, node::None, 500, 6.f, 0.02f, "prop_am_workbench_metal_01a", 0.4f,
     "Shops pay so nothing happens to them. $2 more a minute for each guard posted here."},
    {"foodtruck", "Nana's food cart", false, node::None, 700, 5.f, -0.06f, "prop_am_food_cart_01a", 1.4f,
     "An honest cart, good for the neighbourhood: cools the district down, and you and your crew heal while you're on this turf, faster at a higher level."},
    {"radio", "Pirate radio", false, node::None, 1000, 3.f, 0.03f, "prop_am_speaker_03a", 0.3f,
     "Your name on the air: 1 street cred every 15 minutes for each level. Only your best three stations count."},
    {"bingo", "Gambling den", true, node::None, 500, 0.f, 0.008f, "", 0.f,
     "Machines and tables with a will of their own. Pays out every 10 minutes: anything from nothing to double. The house always wins, some nights more than others."},
    {"dock", "Smuggler's dock", true, node::None, 800, 0.f, 0.016f, "", 0.f,
     "Only by the water. Every 12 minutes a boat is in: what it brings waits here for you or your runner, and it's worth a quarter more than other trade."},
    {"grow", "Grow house", true, node::DirtyWork, 700, 0.f, 0.02f, "", 0.f, "Tomatoes, officially. Steady money, not much noise."},
    {"lab", "Drug lab", true, node::Chemistry, 1800, 0.f, 0.04f, "", 0.f,
     "Very good money, a lot of heat, and a complete lab pays: every different kind of equipment adds 15% instead of 10%. When the district is hot (60 or more) it can "
     "blow up and stay shut for 10 minutes."},
    {"chop", "Chop shop", false, node::GreaseMonkeys, 1800, 5.f, 0.08f, "prop_am_barrel_pile_01a", 0.5f,
     "Drive a car onto this turf and sell it here for parts, every 4 minutes: $250 to $1200, fast ones pay best, and a higher level pays more."},
    {"workshop", "Gun workshop", false, node::BackDoors, 2200, 4.f, 0.05f, "prop_am_ammo_crate_01a", 0.2f,
     "Weapons and vests 6% cheaper for each level of your best workshop."},
    {"clinic", "Back-alley clinic", false, node::BackDoors, 2000, 5.f, 0.f, "prop_am_bed_medical_01a", 1.2f,
     "No questions asked: 12% less time in hospital for each level of your best clinic."},
    {"fight", "Fight club", false, node::TrainingGround, 1600, 9.f, 0.06f, "prop_am_gym_tyre_01a", 0.8f,
     "Your guards and everyone in reserve train here: 1 experience a minute for each level of your best club."},
    {"press", "Money press", true, node::BigBusiness, 4000, 0.f, 0.05f, "", 0.f, "Prints its own income. The most money, and the most heat."},
    {"crypto", "Crypto cabin", true, node::BigBusiness, 3500, 0.f, 0.004f, "", 0.f,
     "Nobody knows what it does. Every 10 minutes the rate changes: from a fifth to nearly double."},
    {"backroom", "The back room", true, node::HighRollers, 2500, 0.f, 0.02f, "", 0.f,
     "High stakes behind a closed door. Earns double at night, from 20:00 to 6:00."},
    {"laundromat", "Laundromat", false, node::CleanMoney, 6000, 8.f, -0.15f, "prop_am_washing_machine_02a", 0.8f,
     "Clean money: every other racket in the district earns 8% more for each level of your best one, and the district cools down."},
};
constexpr int kRacketLevels = 5;
const float kLevelIncome[kRacketLevels + 1] = {0.f, 1.f, 1.8f, 2.8f, 4.f, 5.5f};  // services
const float kLevelCost[kRacketLevels] = {1.f, 2.f, 4.f, 7.f, 12.f};               // to level 1..5, times the racket's price
const node::Id kLevelNeed[kRacketLevels] = {node::None, node::None, node::Regulars, node::HouseholdName, node::Institution};
const float kRoomCost[kRacketLevels] = {1.f, 1.5f, 3.f, 6.f, 12.f};  // money rackets: to size 1..5
const int kRoom[kRacketLevels + 1] = {0, 4, 6, 8, 11, 14};           // pieces of equipment
const node::Id kRoomNeed[kRacketLevels] = {node::None, node::None, node::RoomToGrow, node::WholeBuilding, node::Factory};
const char* const kRoomName[kRacketLevels + 1] = {"", "a corner", "a garage", "a warehouse", "the whole building", "a factory"};
constexpr float kVariety = 0.10f, kLabVariety = 0.15f;  // on top for every different kind of equipment after the first

struct RacketSlot {
    int kind = -1, level = 0;  // level: a money racket's size
    float clock = 0.f;     // minutes since its last event (payout, boat, new rate)
    float rate = 1.f;      // crypto
    int shut = 0;          // minutes it stays closed
    bool waiting = false;  // a boat at the dock
};

// ---- Roots: how long a turf has been yours (roots.h) --------------------------------------------------------------------
struct RootStep {
    float from;  // minutes
    const char *name, *news;
    float own, rackets;  // its own income and that of its rackets, times this
    float cut;           // what its runner keeps
    int defence, cred;   // in an attack you're not at; street cred, once
};
const RootStep kRoots[] = {
    {0.f, "Fresh paint", "", 1.f, 1.f, 1.f, 0, 0},
    {15.f, "Your corner", "It has its own runner now: every 5 minutes its money comes to you.", 1.2f, 1.01f, 0.20f, 0, 1},
    {60.f, "Part of the street", "People warn each other for you: it holds better without you.", 1.4f, 1.03f, 0.15f, 10, 1},
    {150.f, "Loyal block", "Nobody saw anything: a drive-by gets away with half as much.", 1.65f, 1.05f, 0.10f, 10, 2},
    {300.f, "Old territory", "Everybody knows whose it is. Its runner hardly keeps a thing.", 1.95f, 1.07f, 0.05f, 20, 3},
    {600.f, "Sacred ground", "They'd go to jail for you here. Every dollar of it is yours.", 2.3f, 1.10f, 0.f, 30, 5},
};
constexpr int kRootSteps = int(sizeof(kRoots) / sizeof(kRoots[0]));

// ---- What a turf is (turfs.txt, from the places on it) -------------------------------------------------------------------
namespace ttype {
enum Id { Strip, Nightlife, Port, Yard, Motor, Front, Homes, Count };
}
struct TurfType {
    const char *key, *name, *text;
};
const TurfType kTurfTypes[ttype::Count] = {
    {"strip", "Shopping strip", "Shops that pay for protection, and corners where your product sells."},
    {"nightlife", "Nightlife", "Bars, clubs and hotels. Your product sells here, and the house games pay."},
    {"port", "Smuggler's port", "A marina or an airstrip: what comes in here, nobody sees."},
    {"yard", "Yard", "Sheds and warehouses where nobody asks what you make."},
    {"motor", "Motor row", "Garages that don't ask where a car comes from."},
    {"front", "Front street", "Businesses that wash dirty money: the only place for a laundromat."},
    {"homes", "Homes", "Quiet streets: little money, and rivals hardly bother."},
};
// ---- The trade (trade.h): what you make, sold on your own streets ---------------------------------------------------------
constexpr float kRightBuilding = 0.1f;  // a racket set up by the building that suits it earns this much more (spots.h)
constexpr float kStreetRoom = 3.f;      // $ a minute a business on a strip or in the nightlife can sell, times the district's value and roots
constexpr float kStreetPrice = 0.5f;    // on top of what it makes, for what sells on your streets
constexpr float kFencePrice = 0.3f;     // on top, for the rest, while a fence does business on a turf of yours
constexpr float kStreetHeat = 0.002f;   // heat a minute for every $ a minute sold, in the district where it sells
constexpr float kOpBonus = 0.5f;        // the racket of the game's own operation on a turf earns this much more there

// ---- Security, stash and base pieces ------------------------------------------------------------------------------
struct SecurityLevel {
    const char* name;
    int cost;
    node::Id need;
    int defence, muscle, pieces;  // in an attack you're not at; men of its own; room for base pieces
    const char* text;
};
const SecurityLevel kSecurity[] = {
    {"None", 0, node::None, 0, 0, 4, ""},
    {"Lookout post", 800, node::None, 20, 0, 8, "Eyes on the street: some defence when you're away, room for 8 base pieces."},
    {"Fortified", 2500, node::Fortify, 45, 2, 12, "Two men of its own, real defence when you're away, room for 12 base pieces."},
    {"Stronghold", 7000, node::Strongholds, 90, 4, 16,
     "Four tough men of its own, holds most raids by itself, a raid needs 3 minutes instead of 2 to take it, room for 16 pieces."},
};
constexpr int kSecurityCount = int(sizeof(kSecurity) / sizeof(kSecurity[0]));
struct VaultLevel {
    const char* name;
    int cost;
    float minutes, stolen;  // times the stash it holds, and what a drive-by gets away with
    const char* text;
};
const VaultLevel kVaults[] = {{"Shoe box", 0, 1.f, 0.5f, ""},
                              {"Floor safe", 700, 2.f, 0.25f, "The stash holds twice as much, and a drive-by takes a quarter instead of half."},
                              {"Vault", 3000, 4.f, 0.125f, "The stash holds four times as much, and a drive-by takes an eighth."}};
constexpr int kVaultCount = int(sizeof(kVaults) / sizeof(kVaults[0]));

struct Box {  // metres around a model's origin, seen from above; z: its lowest point
    float x0, y0, x1, y1, z;
};
enum PieceGroup { Cover, Walls, Strongpoints, Comfort, Facility, kPieceGroups };
const char* const kPieceGroup[kPieceGroups] = {"To shoot from behind.", "Closes a street or a yard: they have to come round.", "Big, and hard to miss.",
                                               "The turf earns 2% more for each hang-out piece, up to 5.", "Drive up to it: your car is as new, at once."};
struct PieceInfo {
    const char *key, *name, *model;
    int cost;
    PieceGroup group;
    int defence;    // in an attack you're not at
    node::Id need;  // on the unlock board
    Box box;        // sizes: the prop list of IMZMapEditor (MIT)
    bool across;    // its long side is its length: a quarter turn puts that across your view
};
// The defence comes in five tiers, each opened by a node on the board. What already stands stays.
constexpr node::Id kFree = node::None, kTier2 = node::Checkpoint, kTier3 = node::Barricades, kTier4 = node::Fortify, kTier5 = node::Strongholds,
                   kFun = node::HangOut;
struct PieceTier {
    node::Id need;
    const char* name;
};
const PieceTier kPieceTiers[] = {{kFree, "TIER 1: STREET COVER"}, {kTier2, "TIER 2: CHECKPOINT"}, {kTier3, "TIER 3: BARRICADES"},
                                 {kTier4, "TIER 4: FORTIFIED"},   {kTier5, "TIER 5: STRONGHOLD"}, {kFun, "HANG-OUT"}};
const PieceInfo kPieces[] = {
    {"sandbags", "Sandbags", "prop_am_range_sandbag_02a", 150, Cover, 3, kFree, {-0.24f, -0.23f, 1.77f, 1.89f, 0.f}, false},
    {"barrier", "Concrete barrier", "prop_am_barrier_concrete_01a", 200, Cover, 3, kFree, {-2.06f, -0.30f, 2.06f, 0.30f, 0.f}, false},
    {"nest", "Sandbag nest", "prop_am_range_sandbag_04a", 250, Cover, 4, kTier2, {-0.90f, -0.91f, 1.63f, 1.62f, 0.f}, false},
    {"highbarrier", "High barrier", "prop_am_barrier_concrete_06a", 300, Cover, 4, kTier2, {-2.01f, -0.24f, 1.99f, 0.24f, 0.f}, false},
    {"gabion", "Gabion wall", "prop_am_military_gabion_02a", 600, Cover, 6, kTier4, {-0.77f, -2.18f, 0.77f, 2.15f, 0.f}, true},
    {"steel", "Steel wall", "prop_am_fence_metal_corg_01a", 350, Walls, 4, kTier3, {-0.06f, -0.11f, 2.61f, 0.04f, 0.f}, false},
    {"wire", "High wire fence", "prop_am_fence_chainlink_04a", 450, Walls, 4, kTier3, {-0.04f, -0.04f, 4.30f, 0.04f, 0.f}, false},
    {"container", "Container", "prop_am_con_container_02a", 800, Walls, 6, kTier3, {-1.32f, -3.51f, 1.32f, 3.41f, 0.f}, true},
    {"blocks", "Concrete blocks", "prop_am_barrier_concrete_stack_01a", 900, Walls, 7, kTier4, {-2.12f, -2.11f, 2.14f, 2.15f, 0.f}, false},
    {"gate", "Army gate", "prop_am_gate_military_01a", 1500, Walls, 8, kTier5, {-0.07f, -0.08f, 7.32f, 0.08f, 0.f}, false},
    {"wreck", "Wrecked pickup", "prop_am_wreck_pickup_rancher_01a", 400, Strongpoints, 4, kFree, {-1.19f, -2.35f, 1.19f, 2.34f, -0.10f}, true},
    {"hut", "Guard hut", "prop_am_barrier_hut_01a", 500, Strongpoints, 4, kTier2, {-1.37f, -0.74f, 1.63f, 0.74f, 0.f}, false},
    {"lights", "Light tower", "prop_am_lighttower_02b", 1000, Strongpoints, 5, kTier4, {-0.75f, -2.62f, 0.76f, 0.61f, 0.f}, true},
    {"bus", "Wrecked bus", "prop_am_wreck_bus_02a", 1200, Strongpoints, 8, kTier5, {-1.42f, -5.09f, 1.44f, 3.33f, 0.f}, true},
    {"brazier", "Burn barrel", "prop_am_barrel_brazier_01a", 80, Comfort, 0, kFun, {-0.29f, -0.29f, 0.30f, 0.30f, 0.f}, false},
    {"bbq", "Barbecue", "prop_am_bbq_03a", 120, Comfort, 0, kFun, {-0.55f, -0.30f, 0.55f, 0.30f, 0.f}, false},
    {"parasol", "Parasol", "prop_am_parasol_01a", 120, Comfort, 0, kFun, {-1.75f, -1.75f, 1.73f, 1.73f, 0.f}, false},
    {"sofa", "Street sofa", "prop_am_rub_sofa_01a", 150, Comfort, 0, kFun, {-1.17f, -0.50f, 1.17f, 0.49f, 0.f}, false},
    {"sound", "Sound tower", "prop_am_speaker_03a", 250, Comfort, 0, kFun, {-0.19f, -0.24f, 0.19f, 0.23f, 0.f}, false},
    {"jukebox", "Jukebox", "prop_am_jukebox_01a", 400, Comfort, 0, kFun, {-0.46f, -0.32f, 0.46f, 0.36f, 0.f}, false},
    {"pool", "Pool table", "prop_am_pool_table_01a", 500, Comfort, 0, kFun, {-0.83f, -1.45f, 0.83f, 1.45f, 0.f}, true},
    // last: kBayPiece
    {"bay", "Repair bay", "prop_am_engine_hoist_01a", 1500, Facility, 0, node::RepairBay, {-0.50f, -0.75f, 0.49f, 0.80f, 0.f}, false},
};
constexpr int kPieceCount = int(sizeof(kPieces) / sizeof(kPieces[0]));
constexpr int kBayPiece = kPieceCount - 1;  // the repair bay: has a row of its own in the turf's menu, and takes no room from the base
// The equipment of the money rackets, five tiers of it for each, by board node. Sizes: the prop list of IMZMapEditor (MIT).
struct UnitInfo {
    racket::Id racket;
    int tier;
    const char *key, *name, *model;
    int cost;
    float income;  // $ a minute
    Box box;
    bool across;
};
const UnitInfo kUnits[] = {
    {racket::Bingo, 1, "arcade", "Rigged arcade machine", "prop_am_arcade_game_01a", 170, 2.5f, {-0.33f, -0.84f, 0.35f, 0.01f, 0.00f}, false},
    {racket::Bingo, 2, "hunting", "Duck hunt for money", "prop_am_arcade_game_hunting_01a", 380, 3.8f, {-0.35f, -0.69f, 0.35f, 0.36f, 0.00f}, false},
    {racket::Bingo, 3, "pingpong", "Ping-pong table", "prop_am_table_tennis_01a", 850, 5.5f, {-0.92f, -1.38f, 0.91f, 1.36f, 0.00f}, true},
    {racket::Bingo, 4, "billiards", "Hustler's pool table", "prop_am_pool_table_01a", 1800, 7.6f, {-0.83f, -1.45f, 0.83f, 1.45f, 0.00f}, true},
    {racket::Bingo, 5, "wheel", "Giant roulette wheel", "prop_am_golf_roulette_wheel_01a", 3750, 10.2f, {-0.90f, -0.90f, 0.90f, 0.90f, -0.45f}, false},
    {racket::Dock, 1, "crate", "Wooden crate", "prop_am_crate_wood_01a", 200, 2.8f, {-0.49f, -0.49f, 0.49f, 0.49f, 0.00f}, false},
    {racket::Dock, 2, "pallet", "Stacked pallet", "prop_am_con_crate_pallet_01a", 450, 4.3f, {-0.56f, -0.55f, 0.56f, 0.55f, 0.00f}, false},
    {racket::Dock, 3, "chest", "Steel chest", "prop_am_crate_metal_01a", 1000, 6.2f, {-0.89f, -0.49f, 0.88f, 0.50f, 0.00f}, false},
    {racket::Dock, 4, "cargo", "Cargo crate", "prop_am_crate_wood_07a", 2100, 8.5f, {-1.36f, -0.70f, 1.36f, 0.69f, 0.00f}, false},
    {racket::Dock, 5, "bales", "Mountain of bales", "prop_am_coke_bales_coa_raid_01c", 4400, 11.4f, {-1.58f, -1.41f, 1.50f, 1.66f, -0.01f}, false},
    {racket::GrowHouse, 1, "seedling", "Seedling", "veg_pot_cannabis_int_02", 200, 3.0f, {-0.12f, -0.12f, 0.12f, 0.12f, 0.00f}, false},
    {racket::GrowHouse, 2, "plant", "Potted plant", "veg_pot_cannabis_int_01", 450, 4.5f, {-0.42f, -0.38f, 0.34f, 0.38f, 0.00f}, false},
    {racket::GrowHouse, 3, "lamp", "Grow lamp", "prop_am_worklight_01c", 1000, 6.5f, {-0.42f, -0.36f, 0.42f, 0.37f, 0.00f}, false},
    {racket::GrowHouse, 4, "bigplant", "Two-metre plant", "veg_crop_cannabis_med_01_single", 2100, 9.0f, {-0.63f, -0.55f, 0.62f, 0.60f, -0.02f}, false},
    {racket::GrowHouse, 5, "hedge", "Row of big plants", "veg_crop_cannabis_med_01", 4400, 12.0f, {-2.84f, -0.73f, 2.92f, 0.70f, -0.08f}, false},
    {racket::DrugLab, 1, "chemicals", "Barrel of chemicals", "prop_am_barrel_biohazard_01a", 340, 4.8f, {-0.29f, -0.30f, 0.29f, 0.30f, 0.00f}, false},
    {racket::DrugLab, 2, "tub", "Mixing tub", "prop_am_bucket_drugs_01a", 760, 7.2f, {-0.28f, -0.28f, 0.28f, 0.28f, 0.00f}, false},
    {racket::DrugLab, 3, "bench", "Cooking bench", "prop_am_workbench_metal_01a", 1700, 10.4f, {-0.85f, -0.35f, 0.85f, 0.35f, 0.00f}, false},
    {racket::DrugLab, 4, "rack", "Drying rack", "prop_am_shelf_metal_11a", 3550, 14.4f, {-0.95f, -0.25f, 0.95f, 0.25f, 0.00f}, false},
    {racket::DrugLab, 5, "power", "Generator", "prop_am_generator_01a", 7500, 19.2f, {-0.81f, -3.22f, 0.81f, 0.63f, 0.00f}, true},
    {racket::BackRoom, 1, "cards", "Card table", "prop_am_table_05a", 400, 4.5f, {-0.50f, -0.50f, 0.50f, 0.50f, 0.00f}, false},
    {racket::BackRoom, 2, "bar", "Private bar", "prop_am_bar_fridge_04a", 900, 6.8f, {-0.45f, -0.65f, 0.45f, 0.00f, 0.00f}, false},
    {racket::BackRoom, 3, "safe", "Loan shark's safe", "prop_am_rob_safe_large_keypad_01a", 2000, 9.8f, {-0.38f, -0.39f, 0.38f, 0.35f, 0.00f}, false},
    {racket::BackRoom, 4, "redtable", "High stakes table", "prop_am_pool_table_03a", 4200, 13.5f, {-0.83f, -1.44f, 0.83f, 1.44f, 0.00f}, true},
    {racket::BackRoom, 5, "band", "House band", "prop_am_drum_kit_01b", 8800, 18.0f, {-1.10f, -0.75f, 0.81f, 0.51f, 0.00f}, false},
    {racket::Crypto, 1, "smallserver", "Second-hand server", "prop_am_server_small_01a", 440, 6.3f, {-0.31f, -0.30f, 0.31f, 0.31f, 0.00f}, false},
    {racket::Crypto, 2, "server", "Server cabinet", "prop_am_server_04b", 990, 9.5f, {-0.45f, -0.27f, 0.45f, 0.38f, 0.00f}, false},
    {racket::Crypto, 3, "miner", "Mining rig", "prop_am_server_02a", 2200, 13.7f, {-0.85f, -1.25f, 0.83f, 0.13f, 0.00f}, false},
    {racket::Crypto, 4, "servers", "Server wall", "prop_am_server_07a", 4600, 18.9f, {-0.99f, -0.65f, 1.00f, 0.17f, 0.00f}, false},
    {racket::Crypto, 5, "datacentre", "Data centre", "prop_am_server_06a", 9700, 25.2f, {-1.85f, -0.60f, 1.85f, 0.56f, 0.00f}, false},
    {racket::Press, 1, "printer", "Office printer", "prop_am_printer_01a", 520, 7.5f, {-0.25f, -0.23f, 0.25f, 0.23f, 0.00f}, false},
    {racket::Press, 2, "colour", "Colour printer", "prop_am_printer_03a", 1150, 11.2f, {-0.43f, -0.84f, 0.50f, -0.03f, 0.00f}, false},
    {racket::Press, 3, "copier", "Copier", "prop_am_copier_01a", 2600, 16.2f, {-0.73f, -0.93f, 0.80f, 0.00f, 0.00f}, false},
    {racket::Press, 4, "drying", "Drying shelves", "prop_am_com_shelving_01a", 5450, 22.5f, {-0.84f, -0.55f, 0.76f, 0.00f, 0.00f}, false},
    {racket::Press, 5, "atm", "Obedient cash machine", "prop_am_atm_03a", 11450, 30.0f, {-0.58f, -0.58f, 0.57f, 0.53f, 0.00f}, false},
};
constexpr int kUnitCount = int(sizeof(kUnits) / sizeof(kUnits[0])), kGearTiers = 5;
const node::Id kGearNeed[kGearTiers] = {node::None, node::BetterGear, node::ProGear, node::HeavyGear, node::TopGear};
int unitOf(int racket, int tier) {
    for (int i = 0; i < kUnitCount; ++i)
        if (kUnits[i].racket == racket && kUnits[i].tier == tier) return i;
    return 0;
}
constexpr int kUnitPiece = 300;  // piece kinds from here on: equipment KIND - 300
bool isUnit(int kind) { return kind >= kUnitPiece && kind < kUnitPiece + kUnitCount; }
constexpr int kRacketPiece = 100;  // piece kinds from here on: what stands there for service KIND - 100
constexpr int kLandmarkPiece = 200;  // and from here on: the landmark of perk KIND - 200

// ---- Cars ------------------------------------------------------------------------------------------------------------------
// What you can have brought round, or keep on a turf. All of them with four doors and a boot or a bed: the crew has to fit.
// Model names: Kerosene's list (MIT). Every one checked in the game's showroom (2026-12-19): six doors with bonnet and boot.
enum CarGroup { Everyday, Trucks, HighEnd, Armoured, kCarGroups };
const char* const kCarGroup[kCarGroups] = {"EVERYDAY", "WORK TRUCKS", "HIGH END", "ARMOURED"};
const node::Id kCarNeed[kCarGroups] = {node::CrewRide, node::WorkTrucks, node::MuscleCar, node::ArmouredRide};
struct CarInfo {
    const char *model, *name;
    CarGroup group;
    bool bed;         // a pickup: more of the crew in the back
    int call, price;  // brought round once; to keep on a turf
    const char* text;
};
const CarInfo kCars[] = {
    {"montagnepu", "Montagne Pickup", Everyday, true, 140, 1300, "Small for a pickup, and easy to park."},
    {"bison", "Bison", Everyday, true, 150, 1400, "Honest work, honest engine."},
    {"reclaimer", "Reclaimer", Everyday, true, 180, 1700, "Slim, and good off the road."},
    {"montagnexl", "Montagne XL", Everyday, false, 200, 1900, "A big comfortable one, with room for everybody."},  // was the Yosemite 1500: two doors in the game
    {"minivan", "Sojourn", Everyday, false, 120, 1000, "A family van. Nobody looks twice."},
    {"granger", "Granger", Everyday, false, 160, 1500, "The longest SUV there is."},
    {"baller2", "Baller", Everyday, false, 250, 2400, "Comfortable, and quicker than it looks."},
    {"sandking_4dr", "Sandking XL", Trucks, true, 280, 2800, "Heavy and wide, with a huge bed."},
    {"bison3800", "Bison 3800", Trucks, true, 290, 3000, "The Bison's big brother."},
    {"caracara4x4", "Caracara 4x4", Trucks, true, 300, 3200, "Strong off the road, and not slow on it."},
    {"kamacho", "Kamacho", Trucks, true, 320, 3500, "Climbs over what others drive round."},
    {"contender", "Contender", Trucks, true, 380, 4200, "The best of the trucks: big, high and quick."},
    {"cavalcade3", "Cavalcade XL", HighEnd, false, 340, 3500, "Big, black and impolite."},
    {"landstalker2", "Landstalker XL", HighEnd, false, 350, 3600, "Soft seats and a lot of luggage."},
    {"astron", "Astron", HighEnd, false, 360, 3800, "Small for an SUV, and it corners like a car."},
    {"dubsta", "Dubsta", HighEnd, false, 420, 4600, "Square, solid and known all over town."},
    {"toros", "Toros", HighEnd, false, 600, 7000, "An SUV that thinks it's a race car."},
    {"jugular", "Jugular", HighEnd, false, 620, 7200, "A sports car with four doors. The fastest way to bring three friends."},
    {"jubilee", "Jubilee", HighEnd, false, 650, 7500, "For when you want them to know who it is."},
    {"granger3600lx", "Armoured Granger 3600LX", Armoured, false, 900, 9500, "Takes a beating, and nothing bursts its tyres."},
    {"baller8", "Armoured Baller ST-D", Armoured, false, 1000, 10500, "The same armour under a faster car."},
    {"contender", "Armoured Contender", Armoured, true, 1100, 12000, "A truck that takes a beating, for the whole crew."},
};
constexpr int kCarCount = int(sizeof(kCars) / sizeof(kCars[0]));
constexpr int kCarPiece = 400;  // piece kinds from here on: car KIND - 400, only for where it will stand
std::string carKey(int which) { return std::string(kCars[which].model) + (kCars[which].group == Armoured ? "-armoured" : ""); }  // in builds.txt
// Everything with a bed, also what you find on the street: there the seats in the back are fine, a roof is not.
const char* const kPickups[] = {"bison", "bison1800", "bison3800", "bison900", "bison4", "bobcatxl", "caracara4x4", "contender", "declasse500", "ganado", "guardiantx2",
                                "kamacho", "marshall", "montagnepu", "picador", "rebel", "reclaimer", "riata", "sandking_4dr", "sandkingxt", "walton", "yosemite", "yosemite1500"};
bool isCar(int kind) { return kind >= kCarPiece && kind < kCarPiece + kCarCount; }
constexpr float kCarLost = 4 * 60.f, kCarWrecked = 10 * 60.f;  // seconds until a turf has its car back
constexpr float kCarBill = 0.1f;                              // and what a wrecked one costs, of its price
struct TurfCar {
    int kind = -1;  // in kCars
    Vector3 pos{};
    float heading = 0.f;
    float wait = 0.f;  // seconds until it's back
    int bill = 0;      // to pay when it is
    Vehicle veh;       // in the world, while you're near it
    int blip = 0, fails = 0;
    bool making = false, told = false, tellsDriveable = false;
    uint64_t again = 0;  // not made before then
};
constexpr int kMaxCover = 36, kMaxComfort = 5;  // the defence all pieces together can add; hang-out pieces that count, +2% income each

struct Piece {
    int id = 0, kind = 0;
    Vector3 pos{};
    float heading = 0.f;
    Object obj;
    bool making = false, fresh = false, held = false;  // fresh: not put down yet; held: you are moving it
    int fails = 0;
    uint64_t again = 0;  // not back before then
};
const char* pieceModel(int kind) { return isCar(kind) ? kCars[kind - kCarPiece].model : isUnit(kind) ? kUnits[kind - kUnitPiece].model : kind >= kLandmarkPiece ? kLandmarks[kind - kLandmarkPiece].model : kind >= kRacketPiece ? kRackets[kind - kRacketPiece].model : kPieces[kind].model; }
bool isPiece(int kind) { return kind >= 0 && kind < kPieceCount; }  // not a racket's or a landmark
Box pieceBox(int kind) {
    if (isPiece(kind)) return kPieces[kind].box;
    if (isUnit(kind)) return kUnits[kind - kUnitPiece].box;
    if (isCar(kind)) return {-1.15f, -2.9f, 1.15f, 2.9f, -0.6f};
    const float d = kind >= kLandmarkPiece ? kLandmarks[kind - kLandmarkPiece].depth : kRackets[kind - kRacketPiece].depth;
    return {-d, -d, d, d, 0.f};
}
bool pieceAcross(int kind) { return isPiece(kind) ? kPieces[kind].across : isUnit(kind) && kUnits[kind - kUnitPiece].across; }
const char* pieceKey(int kind) { return isCar(kind) ? kCars[kind - kCarPiece].model : isUnit(kind) ? kUnits[kind - kUnitPiece].key : kind >= kLandmarkPiece ? kLandmarks[kind - kLandmarkPiece].key : kind >= kRacketPiece ? kRackets[kind - kRacketPiece].key : kPieces[kind].key; }
const char* pieceName(int kind) { return isCar(kind) ? kCars[kind - kCarPiece].name : isUnit(kind) ? kUnits[kind - kUnitPiece].name : kind >= kLandmarkPiece ? kLandmarks[kind - kLandmarkPiece].name : kind >= kRacketPiece ? kRackets[kind - kRacketPiece].name : kPieces[kind].name; }

// ---- Ranks in the crew ----------------------------------------------------------------------------------------------
// Not how good somebody shoots (that's the tier) but what they are in your gang: earned in fights at your side, given by you, and
// there are only so many seats. Who ranks makes the others better, runs turfs and leads jobs.
struct CrewRank {
    const char *name, *plural;
    int seats;                 // 0: as many as you like
    int wars, kills, loyalty;  // what it takes; loyalty: a step in kLoyalty
    int cash;                  // the party that goes with it
    float health;              // their own, on top
    int aim;                   // what everyone else with you gets on top, from the highest rank that is along
    int guard;                 // defence on top where they stand guard
    float income;              // that turf earns this much more
    const char *text, *says;
};
const CrewRank kCrewRanks[] = {
    {"Member", "Members", 0, 0, 0, 0, 0, 0.f, 0, 0, 0.f, "", ""},
    {"Point man", "Point men", 0, 2, 5, 1, 250, 0.05f, 0, 5, 0.f, "5% more health.", "First one in. Got it."},
    {"Sergeant", "Sergeants", 4, 6, 20, 1, 1000, 0.08f, 3, 15, 0.f,
     "Leads jobs from home. Along with you, the others aim better (+3). On guard, the turf holds better without you.", "Alright, you heard the boss. Line up!"},
    {"Lieutenant", "Lieutenants", 3, 12, 45, 2, 3000, 0.12f, 5, 25, 0.10f,
     "Leads bigger jobs, and the others aim even better (+5). A turf they guard earns 10% more.", "I won't let you down. Whose block are we taking?"},
    {"Captain", "Captains", 2, 22, 90, 3, 8000, 0.16f, 7, 40, 0.15f,
     "Post them on a turf and they run things around it: it earns 15% more, and every 5 minutes they bring you the stash of every turf you hold in that district.",
     "Captain. My mother will cry. Let's get to work."},
    {"Underboss", "Underbosses", 1, 40, 160, 4, 20000, 0.20f, 9, 60, 0.20f,
     "Your right hand. You can take one more person along, wages are 10% lower, and a turf they guard earns 20% more.", "You and me, boss. The whole city."},
};
constexpr int kCrewRankCount = int(sizeof(kCrewRanks) / sizeof(kCrewRanks[0]));
enum { RankMember, RankPoint, RankSergeant, RankLieutenant, RankCaptain, RankUnderboss };

// What someone with a rank does while you do something else. Halfway they call you with a choice.
struct Job {
    const char* name;
    int rank, minutes, cash, cred;
    int chance;  // percent, before what the people who go are worth
    const char *text, *call;
};
const Job kJobs[] = {
    {"Collect some debts", RankSergeant, 5, 600, 3, 70, "Knock on a few doors. Small money, small risk.", "They say there's more behind the second door."},
    {"Rob a delivery truck", RankLieutenant, 9, 1900, 8, 58, "A truck, a quiet road, and a driver who isn't paid enough.", "There's a second truck right behind it."},
    {"The big score", RankCaptain, 14, 6000, 20, 45, "Weeks of planning. Everybody's favourite plan, and nobody's safest.", "The vault's open, and the alarm is ringing."},
};
constexpr int kJobCount = int(sizeof(kJobs) / sizeof(kJobs[0]));
constexpr int kJobsAtOnce = 2, kJobHelpers = 2, kJobRest = 8 * 60;

// ---- The gang's paint -------------------------------------------------------------------------------------------------
struct PaintColour {
    const char *key, *name;
    int r, g, b;
    bool free;
};
const PaintColour kPaints[] = {
    {"none", "As they come", 0, 0, 0, true},          {"black", "Black", 12, 12, 14, true},
    {"white", "White", 240, 240, 240, true},          {"pink", "Neon pink", 255, 46, 136, false},
    {"turquoise", "Turquoise", 34, 229, 212, false},  {"orange", "Sunset orange", 255, 120, 40, false},
    {"gold", "Gold", 212, 160, 40, false},            {"red", "Blood red", 150, 10, 16, false},
    {"purple", "Royal purple", 92, 34, 150, false},   {"blue", "Midnight blue", 14, 28, 92, false},
    {"green", "Swamp green", 26, 84, 46, false},      {"lime", "Lime", 150, 220, 40, false},
    {"grey", "Gunmetal", 72, 76, 84, false},
};
constexpr int kPaintCount = int(sizeof(kPaints) / sizeof(kPaints[0]));
