# Turf War: game design

Working document. Numbers are first guesses, checked with `design/economy_sim.py` (a simple bot playing in real
minutes) and to be tuned in game. The mod will read them from `economy.ini`, so tuning needs no rebuild.

## Pillars

1. **A sandbox, not a route.** No fixed path to the end: you choose which gangs to hit, in what order, what to unlock
   first and how your gang looks and fights. Turfs, gangs and numbers are all editable, and you can draw your own turfs
   in game. The goal ("Established Power") is a direction, not a script.
2. **Fast start, long tail.** Something new every few minutes in the first half hour, then steadily rarer but bigger
   steps, so nobody drops off after 30 minutes and there is still something to chase after 10 hours.
3. **Small turfs, lots of them.** Block-sized turfs (45-80 m): you take a neighbourhood street by street.
4. **Your crew is the progression.** Two rookies with .38s at the start; later a crew you built, armed and dressed your
   way. Members are people with a name and a history; losing one hurts.
5. **Holding is harder than taking.** Rivals push back; the bigger you get, the more you defend, pay and organize.

## What other turf war games and mods do (research, 2026-12-14)

| Source | Elements worth borrowing |
|---|---|
| San Andreas gang wars (GTA SA) | Start a war by attacking in enemy turf; **three escalating waves**; rivals attack your turf and you must defend; turfs give respect and money; recruit limit grows with respect. |
| Gang and Turf mod / GangMod (GTA V, script mods) | Your own named gang with chosen members and gear; zones as circles; **income from held zones**; enemies retake lost zones; custom zones; taking control of a member. |
| Saints Row 2 | **Respect gates progress**; **strongholds** unlock a gang's final fight; **pushbacks**: a rival attacks a held hood and its income stops until you kill the lieutenants; **gang customization** (look, cars). |
| The Godfather (2006) / II | Extort **businesses and rackets** per district; take **warehouses/hubs** to own a district; weapon upgrades for cash; rank raises your cut. II: **made men** you promote with specialties, **guard levels per business**, send crew to bomb/take rival businesses, **compounds** unlock after all of a family's businesses. |
| Mafia III | Rackets per district, **kickbacks** pile up to a cap until collected; earnings drop when you hit a racket (kill crew, destroy goods) until its boss shows; recruit-or-kill choices. |
| Scarface: The World Is Yours | **Fronts** bought per area; storehouse fight per area; **gang heat** (high: attacks on sight, retaliation on fronts) and **cop heat**; pay to lower heat. |
| Empire of Sin | Rackets near each other are worth more; **crew wages**, unpaid crew lose loyalty; **notoriety** unlocks stronger, pricier recruits. |
| FiveM turf scripts (RP servers) | Capture zones that stop if you leave or die; **per-zone cooldowns**; per-turf drug prices; reputation from sales/captures; leaderboards; rivalry declared before a capture. |

Sources: [GTA SA Turf Wars (StrategyWiki)](https://strategywiki.org/wiki/Grand_Theft_Auto:_San_Andreas/Turf_Wars),
[Gang Warfare in GTA SA (gta.wiki)](https://gta.wiki/w/Gang_Warfare_in_GTA_San_Andreas),
[Gang and Turf mod](https://www.gta5-mods.com/scripts/gang-and-turf-mod), [GangMod](https://www.gta5-mods.com/scripts/gangmod),
[PC Gamer on the GTA V turf mod](https://pcgamer.com/inside-the-gta-5-mod-that-brings-san-andreas-gang-warfare-to-modern-day-los-santos),
[Saints Row strongholds (StrategyWiki)](https://strategywiki.org/wiki/Saints_Row/Strongholds), [Saints Row 2 (Wikipedia)](https://en.wikipedia.org/wiki/Saints_Row_2),
[The Godfather (2006) (Wikipedia)](https://en.wikipedia.org/wiki/The_Godfather_(2006_video_game)), [The Godfather II (Wikipedia)](https://en.wikipedia.org/wiki/The_Godfather_II_(video_game)),
[Mafia III rackets (SuperCheats)](https://www.supercheats.com/mafia-3/walkthrough/rackets-and-earn), [Mafia III kickbacks (GosuNoob)](https://www.gosunoob.com/mafia-3/collect-money-from-rackets-mafia-3/),
[Scarface TWIY gameplay (StrategyWiki)](https://strategywiki.org/wiki/Scarface:_The_World_Is_Yours/Gameplay),
[Empire of Sin (PC Gamer)](https://www.pcgamer.com/uk/trying-to-make-a-buck-in-gangster-sim-empire-of-sin/),
[Electus Gangs (FiveM)](https://forum.cfx.re/t/electus-gangs-complete-criminal-system-zones-drugs-garage-warehouse-events-and-more/5304284),
[Pinkfrog territories (FiveM)](https://pinkfrog.tebex.io/package/6966903).

We take mechanics, not content: no names, places, characters or missions from these games.

## Currencies

| | What | Earned by | Spent on |
|---|---|---|---|
| **Cash ($)** | the gang's bank (the mod's own, not the game's wallet: that is capped and hard to change safely) | turf income (collected), war loot | recruits, wages, weapons, vehicles, turf upgrades, bribes |
| **Street cred** | spendable reputation | wars won, turfs defended, kills, side jobs | unlocking member tiers, weapon classes, vehicles, perks |
| **Lifetime cred** | never spent | the same | your **rank** (crew size, what is for sale) |
| **Heat** (per rival gang, 0-100) | how much a gang wants you dead | attacking them, killing their people | lowers slowly; bribe or truce lowers it; high heat = more and bigger counter-attacks |

Splitting spendable and lifetime cred (as Saints Row and The Godfather do in their own ways) means spending never
costs you rank.

## Ranks (lifetime cred)

Many ranks early, wide apart later (the fast start). Ranks only raise the crew size and open board nodes; they never
force an order.

| Rank | Lifetime cred | Crew size | Reached (sim, median) |
|---|---|---|---|
| Nobody | 0 | 2 | start |
| Hustler | 25 | 3 | 2 min |
| Corner Crew | 70 | 3 | 12 min |
| Street Gang | 160 | 4 | 27 min |
| Set | 350 | 5 | 1.1 h |
| Outfit | 700 | 5 | 2.2 h |
| Syndicate | 1 300 | 6 | 3.8 h |
| Crime Family | 2 300 | 7 | 5.9 h |
| Established Power | 4 000 | 7 | 8.7 h |

The first wars give a bonus on top (+30, +25, +20, +15, +12, +10, +8, +5 cred for wars 1-8), so the first half hour
moves fast without making later wars worth more than they should.

## The unlock board (no fixed route)

Cred is spent on a board of five branches. Inside a branch the nodes come in order; across branches the order is
yours. A node can need a rank. In 300 simulated runs (a bot picking a random affordable node) the first five unlocks
came in 49 different orders.

| Branch | Nodes (cred, rank, $) |
|---|---|
| **Crew** | Soldier tier (30, Hustler) > Enforcer tier (160, Street Gang) > Veteran tier (600, Outfit); specialists: medic (300, Set), heavy gunner (900, Syndicate) |
| **Arsenal** | SMGs (20, -, $400) > Shotguns (80, Corner Crew, $700) > Rifles (300, Set, $1 500) > Body armour (450, Outfit, $2 000) > Heavy weapons (1 000, Syndicate, $4 000) |
| **Rides** | Street car (40, Hustler, $2 000) > Gang SUV (200, Street Gang, $7 000) > Armored van (800, Syndicate, $20 000) |
| **Turf** | Fronts: +60 % income (50, Hustler) > Guards (120, Corner Crew) > Runner: auto-collect (400, Set) > Fortify: guard level 2 (700, Outfit) |
| **Style** | Gang colours (10) > Gang outfits (60, Hustler, $1 000) > Tags on your turfs (150, Street Gang) > Custom car paint (250, Set, $3 000) |

Member tiers (unlocked on the board, then bought per recruit; wages every real minute):

| Tier | Recruit | Wage /min | Health | Accuracy |
|---|---|---|---|---|
| Rookie | $300 | $2 | 200 | 30 |
| Soldier | $1 000 | $5 | 300 | 45 |
| Enforcer | $3 500 | $12 | 450 | 60 |
| Veteran | $9 000 | $25 | 650 | 75 |

- **Members are individuals**: a street name (editable), tier, kills, wars survived. XP from fights lets you
  **promote** a member for less than a new recruit (small, frequent rewards in the mid-game).
- **Death is permanent.** A medic specialist can revive a downed member.
- **Unpaid wages**: a warning when the bank covers less than 10 minutes of wages; at $0 the newest member walks.

## Ranks, jobs and identity (0.8.0)

- A tier is how somebody shoots; a rank is what they are in your gang. Seats are limited (4 Sergeants, 3 Lieutenants, 2 Captains,
  1 Underboss), so promoting is a choice. Table: `kCrewRanks` in `src/data.h`, code: `src/ranks.h`.
- Jobs are for the people at home, who otherwise do nothing: a risk, a wait, and one choice by phone halfway.
- Name, tag, gang cars, paint and the repair bay: `src/gang.h`, pages in `src/gang_pages.h`, paint in `src/paint.h`, typing in `src/typing.h`.

## Loyalty and specialists (0.6.0)

A crew slot is the price: at most seven people walk with you, so every specialist is a choice. Tables: `src/data.h`.

| Loyalty | Points | About | Brings |
|---|---|---|---|
| New face | 0 | start | - |
| Reliable | 30 | 15 min | can learn a trade (skill 1), +5% health |
| Trusted | 90 | 45 min | +10% health, +3 aim |
| Ride or die | 220 | 2 h | skill 2, +15% health, +5 aim, wage -25% |
| Family | 600 | 5 h | skill 3, +25% health, +8 aim, half the wage, never walks out |

A point a minute with you, 12 for a war won (5 lost), 8 for a raid held, 4 for going down, -10 when the wages aren't paid.

Trades open on the board (25 to 320 cred) and cost $400 to $10 000 to learn: medic, corner dealer, spotter, mechanic, gun
collector, bookkeeper, coach, smooth talker, army surplus, fireworks. Medic, mechanic and smooth talker have a waiting time.
The medic hands out Zombix (1 to 3 on you, one every 6 to 3 minutes) instead of healing: taking it is up to you. And since 0.7.1 the medic
gets to crew who are down but not dead (the game leaves many on 6 to 10 health): 25 s to get there, 4 s of kneeling, one try per medic
at 35/50/65%, up again with 30/45/60% of their health. Two medics of skill 1 make 58%, three 73%. The price: a medic who helps doesn't
shoot and can be shot, and nobody is saved twice in one fight.

## Customization and sandbox tools

- **Your gang**: name, map colour, member models and outfits per tier, tags, car colours; all in the menu, all saved.
- **Your crew**: rename members, pick each one's model and weapon from what you've unlocked, set their role
  (follow, guard a turf, stay in the car).
- **The map**: draw turfs in game (centre, radius, name, owner), move or delete them; whole regions can be
  turned on or off; `turfs.txt` stays editable.
- **The rivals**: pick which gangs exist, their models, weapons, colours and how aggressive they are (`gangs.txt`
  and the menu).
- **Difficulty and pacing sliders**: income, wages, counter-attack rate, defender count, police during wars.
- **Your own goals**: no ending forces itself; reaching Established Power unlocks nothing exclusive, so a player
  can play a small street crew forever, or hunt one gang to extinction.
- **Ways to earn** besides wars (so a player can choose a playstyle): side jobs, holding and upgrading turfs
  (a "business" style), defending (a "fortress" style).

## Rival gangs (our own characters)

Five invented gangs; the look comes from the game's gang models (leader `_ldr_` and guard `_grd_` models for bosses
and lieutenants). Everything is in `gangs.txt` and `gangs\<id>.ini`: replace, rename, add gangs freely.

| Gang | Personality | Boss | Lieutenants | Flavour |
|---|---|---|---|---|
| **Low Tide Boys** (Key Lento) | aggressive | Desmond "Tidewater" Pike | Shorty Mack, Kelz | young corner boys, loud, hit back the same night |
| **Los Manglares** | territorial | Ines "La Viuda" Ocampo | Teo Garza, Paloma Reyes | mangrove smugglers; leave them alone and they leave you alone |
| **Gator Road MC** | unpredictable | Wade "Gator" Holloway | Buck Tanner, Lurlene Pratt | swamp-road bikers, nobody knows what they do next |
| **The Bellacqua Family** | business | Salvatore "Uncle Sal" Bellacqua | Vinnie Two-Times, Carla Bellacqua | old money, well armed, rather a deal than a mess |
| **Sangre Azul** | expansive | Aurelio "El Contador" Vance | Doc Salas, Marisol Ibarra | a disciplined cartel arm that wants the whole coast |

Personality, in the wars now (0.3.0-dev):

| Personality | In a war | Later (pushback, living map) |
|---|---|---|
| aggressive | defenders come faster (0.9 s), accuracy 45 | counter-attacks often, drive-bys on your turfs, revenge at high heat |
| territorial | +3 defenders | rarely attacks, but heat from hitting them lasts long |
| business | health 300, accuracy 50 | offers truces and buy-outs, hires guards for its turfs |
| expansive | +1 defender, faster | takes neutral and other gangs' turfs, grows when ignored |
| unpredictable | picks one of the others per war | random targets, sometimes fights another gang instead of you |

- **Lieutenants**: the last defender of a takeover is a named lieutenant (health 500, accuracy 60, +10 cred).
  Later: lieutenants lead pushbacks; killing them ends one (Saints Row).
- **Bosses**: talk to you in notifications (war start, you win, you lose: several lines each, `{turf}` and `{you}`
  filled in). Later: the boss waits in the gang's stronghold; when he dies a lieutenant takes over with a new
  personality, or the gang breaks.
- **Member names** per gang, used in messages ("Rollo of the Low Tide Boys took Marina back").
- Later: feuds between gangs, so you can play them against each other; truces and alliances.

## Turfs

- **Income**: $12/min per turf, +60 % with a **front** ($2 500). It piles up in the turf's stash, at most 40 minutes
  of it (Mafia III's kickback cap): drive past or into your turfs to collect. Later a **runner** perk collects for you.
- **Guards** ($1 500 per level, $3/min each): a held turf with guards defends itself when you are elsewhere.
- **Value tiers**: corner blocks, business strips, marinas, banks pay differently (Empire of Sin: neighbours of the
  same gang add a small bonus).
- **Strongholds**: each gang has one turf that only opens after you take 60 % of its turfs (Saints Row, The Godfather).
  Taking it breaks the gang: its remaining turfs flip to neutral and its heat stops.

## Wars

- **Taking a turf** (now): waves of defenders. Planned: **three waves** (SA), the last with a lieutenant who has more
  health and a better gun; you lose if you die or stay out too long (done).
- **Rubber band**: defenders = 6 + 0.5 x turfs you hold, tiers rising with the gang's heat.
- **Cooldown** per turf after a war (FiveM scripts): no farming the same block.
- **Counter-attacks / pushbacks** (SA, Saints Row): chance per held turf of 0.35 per hour, more with heat. The turf
  blinks on the map, its income stops, a timer runs (5 min): go and win the defence, or the guards fight it out
  (guards hold 80 % of the time, an unguarded turf 15 %).
- **Rivals among themselves**: gangs take neutral and each other's turfs off-screen, so the map moves while you are
  away.

## Rewards per action (first guesses)

| Action | Cred | Cash |
|---|---|---|
| Turf taken | 20 + 2 per defender (+ the first-wars bonus) | $100 per defender (loot) |
| Turf defended | 12 | (income keeps flowing) |
| Kill in a war | 1 | |
| Side job | 8 | $400 |
| Stronghold taken | 200 | $5 000 |

Start: $1 500 (enough for two rookies and an SMG upgrade). Turf income: $15/min per turf, stash up to 40 minutes.

## Side jobs (later, short, between wars)

Ideas that fit the natives we know: collect a debt (find a ped, chase), deliver a package across turf lines,
drive-by on a rival corner (lowers their turf's defence before a war), protect a corner deal, steal a rival car.

## Pacing check (sim)

`python -I design/economy_sim.py` plays 300 runs (v2, with the board):

| Period | New things (ranks + unlocks), median | Per hour |
|---|---|---|
| 0-30 min | 8 | 16 |
| 30-60 min | 3 | 6 |
| 1-2 h | 3 | 3 |
| 2-4 h | 5 | 2.5 |
| 4-8 h | 6 | 1.5 |
| 8-14 h | 5 | 0.8 |

The longest stretch without a new rank or unlock is still ~1.7 h (median) in the mid-game: member promotions, turf
upgrades, side jobs and customization fill it with smaller steps. Late-game cash piles up (the bot has nothing left
to buy): sandbox spending (properties, cosmetics, bigger guard levels, bribes) is the sink.

Risks:
- The bot is crude (fixed war rate, no travel time); real play is slower early and faster late.
- Fight balance depends on natives we haven't tested (accuracy, health). Tune in game first.

## 0.6: districts, rackets, the board (2026-12-15)

This replaces the board, turf and heat plans above where they differ. The tables are in `src/data.h`, the balance in
`design/economy_sim.py`.

**The loop.** Take turfs (minutes) > build them out (an hour) > run a district (2.5 hours) > be somebody there
(respect) > the next one, with another perk. Every step has its own reward and its own new problem.

**Heat is the price of power.** Per district, 0-100. Rackets, squeezing and running the place heat it up; food carts,
laundromats, parties, palms, favours and keeping the peace cool it down. The hotter, the more attacks; at 70 the old owners come for
all of a district you run, at 80 its turfs earn a fifth less. There is always a way down that costs something.

**Two currencies, two uses.** Cash builds; street cred unlocks. Cred now has somewhere to go (10,805 for the whole board) and can be
lost: a drive-by that gets away, a turf, a district. Rank comes from cred ever earned, so a loss never takes back your rank.

**A turf is for money or for services** (2026-12-15, asked for by the player after test-042: one plant for a whole grow house was
silly). The sort is simply that of the first racket you open there; a second one has to be of the same sort.
- *Money* rackets have no income of their own. It comes from equipment, put down with the ghost: five tiers (`kUnits`), room
  for 4/6/8/11/14 pieces by size (`kRoom`), and 10% on top for every different kind (a lab 15%), so old tiers stay useful. A
  piece pays itself back in about 70 minutes (tier 1) to 6 hours (tier 5).
- *Services* are one prop and five levels; what they do matters, not what they make.
- The choice has to hurt: `moneyLure` (average $ a minute, half with Hidden rooms) weighs in which turf is attacked, and the
  total of it in how often. What you lose is equipment you can see missing.
- Two board branches, Money (14) and Services (7), open it step by step: kinds, tiers and sizes apart.

**Being the boss has to show** without opening the menu: the banner, people who greet you by what they think of you, somebody waiting
with a question, neighbours running out to fight, cops who turn around, and in the end your own statue. Respect mostly grows
by being there: favours (two ways to say yes, one to say no), defending, parties. Everything it brings works only in
that district, so you pick where you are at home.

| Respect | Step | Brings |
|---|---|---|
| 0 | The new boss | house rules, favours |
| 20 | A known face | the envelope: every 12 minutes there |
| 40 | Respected | neighbours fight with you |
| 60 | Boss of the block | cops look away at one or two stars |
| 75 | Untouchable | the local legend joins you |
| 90 | Legend of the streets | your landmark: +10%, and no more reclaims |

## 0.7: cars (2026-12-15)
Every car has to take the crew: four doors, and preferably a bed (the user's rule). A ride is once and costs a tenth of what the same car
costs to keep; a turf's car pays itself back after about ten drives, and has to be fetched at that turf.

| Group | On the board | A ride | For a turf |
|---|---|---|---|
| Everyday (7) | Crew ride, 40 cred | $120-250 | $1,000-2,400 |
| Work trucks (5) | Work trucks, 90 | $280-380 | $2,800-4,200 |
| High end (6) | High end, 140 | $340-650 | $3,500-7,500 |
| Armoured (3) | Armoured cars, 250 | $900-1,100 | $9,500-12,000 |

Keeping a car also takes Parking spots (60 cred); one for each turf, not on the safe home turf. Left behind: back in 4 minutes, free.
Wrecked: 10 minutes and 10% of its price (a mechanic makes that and rides cheaper). Turf lost: the car counts as wrecked until you win it
back. Sold: half the price. The chop shop doesn't take them.

## 0.8: money by itself (2026-12-17)
The player's wish: more money from turfs without more chores, a bond with a turf that grows, and production chains. Nothing here asks for a
trip; what you do is choose, once. Tables: `kRoots`, `kTurfTypes` and the trade's constants in `src/data.h`; code in `src/roots.h`.

**Roots.** A minute for every minute held, twice as fast while you're there, +0.25 each for guards, your tag and three hang-out pieces, 15
for an attack you fought off. Mostly the turf's own income grows, not what its rackets make: that would multiply the expensive equipment
and flood the end of the game (tried: $6 million left over after 40 hours instead of $0.3 million).

| Step | After | Own income | Rackets | Runner keeps | Defence | Cred, once |
|---|---|---|---|---|---|---|
| Fresh paint | 0 | x1 | x1 | no runner | 0 | 0 |
| Your corner | 15 min | x1.2 | x1.01 | 20% | 0 | 1 |
| Part of the street | 1 h | x1.4 | x1.03 | 15% | 10 | 1 |
| Loyal block | 2.5 h | x1.65 | x1.05 | 10% | 10, robbed for half | 2 |
| Old territory | 5 h | x1.95 | x1.07 | 5% | 20 | 3 |
| Sacred ground | 10 h | x2.3 | x1.10 | 0% | 30 | 5 |

**The trade** (replaced the supply lines of the same day: six fixed chains of three rackets were one more thing to learn; their code, tables and sim are kept in `design/archive/supply-lines/`). Product
(grow house, lab, press, dock) is sold on your own streets: every business on a strip or in the nightlife sells $3 a minute, times the
district's value, the roots step's own income and 1.5 with Corner boys. What sells there earns 50% more; the rest goes wholesale for
nothing extra, 30% more while a fence of the game does business on a turf of yours, 25%/50% with Wholesale contacts. Selling adds 0.002
heat a minute for every $ a minute, in the district where it sells, and half of it counts in what rivals see.

## 0.8: turfs that are real places (2026-12-18)
The player's wish: turfs that feel unique and fit what the game has, money that depends on the sort of turf, a few turfs per district
worth much more than the rest, and more districts near Key Lento. Kept simple on purpose: no new screens to learn besides the trade.

**Where the turfs come from.** `tools/profile_turfs.py` reads map/data/6 of the GTA VI Landmarks Data (6,878 places, CC BY 4.0) and
sorts every place within a turf's radius by its tags (the game's functions: #liquor, #bar, #modshop, #pawn, #bank, #guns, @fence and
characters) and words in its name. Every turf was looked at by hand with `survey.py`/`reshape.py`-style reports: turfs with nothing
around them moved to the best cluster of places in their own district, turfs were added where a district had far more than it used.
Key Lento (286 places along 6 km of US-1) became four districts, plus Grassrivers (airfield, RV park, swamp shacks). 142 -> 187 turfs.

| Type | Made by | Turfs | Can do |
|---|---|---|---|
| Shopping strip | stores, gas, liquor, shops, pawn | 75 | sells your product, protection |
| Nightlife | bars, clubs, hotels, betting | 29 | sells your product, den, back room |
| Smuggler's port | marinas, airstrips | 30 | dock (also at an airstrip) |
| Yard | warehouses, lockups, trailer parks | 18 | grow house, lab, press, fight club |
| Motor row | garages, body shops, dealers | 16 | chop shop |
| Front street | dry cleaners, car washes, banks, salons | 10 | laundromat (only here) |
| Homes | houses, churches, masts | 9 | food cart, radio, grow house; attacked half as often |

**Money by type.** Protection = economy.ini's income x district value x (0.6 + 0.1 a paying business, a pawn shop, jeweller, loan shop,
bank or betting place counting twice, at most 12) x roots. The average turf is 0.89, so the map as a whole pays a little less than
before; the busiest (Bakery Row, Skate Plaza) pay 1.8, homes 0.6.

**Stars** are the potential of the turf itself (the district's value comes on top): protection + 0.6 x its best racket + 1.2 for a
fence + 1 for an operation + 0.5 for betting + 0.25 for a dock - 0.3 near police; 15% of turfs get one star, 25% two, 30% three, 20%
four, 10% five. Effects: rivals' choice of target x (0.5 + 0.25 a star), one more defender at four stars, two at five.

**In the world** (`src/spots.h`, `src/spots_default.h`): 500 businesses and buildings with their positions (x, y from the landmarks;
the height is found in the game when you're near). Icons only within 160 m, a few a second, so the minimap never gets a string of
beads at its edge. Guards wander within 4 m of a door instead of half the turf. The runner is a ped of your look that spawns out of
sight 12-25 m from a door, wanders 18 s at each of up to three doors and walks off; it changes nothing. The right building is any
piece of the racket within 40 m of a building that suits it: +10% on that racket (`kRightBuilding`), not in the economy sim (it is
only the player's, and small). The shops the game lets you rob are found by `SCRIPT::_GET_NEAREST_ROBBERY_SITE` and
`_GET_LOADED_ROBBERY_SITE_COUNT` (names and arguments from rage.tools, medium certainty): behind `[debug] shop_probe=1`, read only,
until the log shows what they return.

**Talking at the shops** (`src/shopkeep.h`): the game's own prompts, not the F11 menu. Who: the person you face or focus on
(`GET_PLAYER_INTERACTION_TARGET_ENTITY`; shop staff such as the barber are the game's mission entities, which the list of
people near you leaves out, as the first test in larp 0.7.0-hotfix1 showed), else the nearest person from that list; within
3.5 m of you and 25 m of a business that pays, never your crew. They get one talk interaction
(`_REGISTER_STANDALONE_INTERACTION` with the talk definition, as ViceNet does) per question, two at most, each with our words
(`labels::promptWords`: the setter behind `VISE::_SET_INTERACTION_PROMPT_TEXT`, found by VISE's code patterns, called under the
same lock). A press answers and puts fresh ones up; "done" is read every frame. In larp 0.7.0-hotfix1 (2026-12-18): a second
registration on the same person returns the first one's id, so there is one prompt per person and the questions take turns
(`g_onePer`, the next after each answer). The code is searched in the game image ViceHook maps (`getGameImage`, 0.12+; larp's
exe holds none of it), and a function that starts with another mod's hook (a jump, int3 filler, then its own bytes) still
counts when the rest is as expected: calls go through the hook, as the game's own do. Where the prompts can't
take our words: one of the game's, and pressed, the game's list with lent labels (`labels::word`), or where those can't be lent
either, a list of ours drawn like it (Bahnschrift title, white bar), read with `IS_CONTROL_JUST_PRESSED` on the menu controls
every frame. Answers on the game's subtitle line (ViceHook 0.14 `hudSubtitle`), else over their head. Offering protection on a rival's
turf: 40%, +10% with your tag there, +5% for every turf of yours in the district, -10% next to a police station, 10-85%. A yes:
-3 standing with the owner, and one defender fewer in a war for it (`withShops`, never under half). A no: -1 standing and no
again for ten minutes. All of it ends when the turf changes hands (`saveOwner`). Intel for free is fine: it is one business at a
time, and you have to walk there.

**Talking to everybody** (`src/shopkeep.h`, 2026-12-18, the user's choice: crew, rivals on the street, cops, workers on
your turf, fences, favours, the game's own list, names on the map). One talk system for all: `whoIs` says who a person is
to Vice Wars (a favour, crew, guard, sentry, cop where you hold something, else the business or fence they stand at),
`choicesFor` what you can say, `answer` what comes of it. Two things to say at most and more than one prompt per person:
a prompt each; else one of ours opens the game's list (`labels::word`, the game's list natives as ViceNet uses them; a list
drawn like it where labels can't be lent). Crew are found right in front of you as well (within 2.5 m, 45 degrees), as the
game's focus skips your own people. What it adds: goodwill (+10% on the turf for an hour, for a fixed price of six
minutes of what the turf makes, once an hour a business), a hired hand (`Spot::hired`: `rightBuilding` counts it), a
fence's quiet (-10 heat, every 20 minutes), sentries run off (`Turf::scaredUntil`: -2 defenders, at least half, and no
sentries for ten minutes; 20% + 8% a crew member + 4% a rank + 10% with your tag, 10-80%), a cop's price (palms at 3/4,
-35 heat). Everything the F11 menu had stays there. Rival bosses have no person in the world yet, so there's nobody to
talk to; the game's fences (the trade's helpers) are talked to at their spots.

**Key Lento for learners** (2026-12-19, the user's wish: a new player shouldn't be gunned down right away). The four
districts of Key Lento are `starter` in `turfs.txt`. The two strongest gangs (most defenders in `gangs.txt`: Sangre Azul
14, Bellacqua 12) hold nothing there (`tools/make_turfs.py` checks it), `keepStarterEasy()` hands their turfs there to
the owner of this version's map (or the weaker gang with the fewest in that district) whenever turfs load, `planAttack`
leaves them out for a turf there, and they send no hits while you're within 500 m of one.

**Hits** (`src/hit.h`, 2026-12-19, the user's idea). A gang under 40 standing may send a car while you drive: a chance a
minute of 2% (standing 39) to 8% (0), at least 25 min between hits and 45 for the same gang, none during an attack or a
war. Who: the gangs with bad blood, weighted by how bad. The car starts 110-170 m behind you on a road (out of view if it
can), with 2 people (rank 0-1), 3 (2-3) or 4 (4+); health 200 + 40 a rank (up to 6), accuracy 25 + 5 a rank (up to 55).
Driving after you: the game's chase task, its ram mission (2), or driving to where you are every 1.5 s, in that order
until one moves the car (the log says which). Passengers shoot within 55 m. They get out and fight when the car stops,
is wrecked, loses its driver, or you're on foot within 70 m. Won (all down, at least one seen dead): (250 + 150 x rank)
x size / 2 cash, 3 + 2 x size cred. Lost them: 450 m for 20 s (in the car) or 300 m for 15 s (on foot). Gave up: 5 min
of chase or 4 of fighting. Not seen in the game yet.

**Hold-ups** (`src/robbery.h`, 2026-12-19, the user's choice: weaken the rival, street cred, and rivals do the same to
you: less progress and less income for a while). Seen through the game's robbery sites (`_GET_NEAREST_ROBBERY_SITE`
within 30 m) and the wallet (ViceHook 0.14 `moneyGet`): +$20 or more while armed or wanted, once a site every 15
minutes. On a rival's turf: `scaredUntil` 15 min (two defenders fewer, no sentries), cred 3 + stars, standing -2. A
rival's turf has no roots or income of its own in Vice Wars, so it can't lose those. Rivals' hold-ups: a 1-in-60 roll
each minute, at a paying business on a turf of yours you're not on, by the nearest rival; -30 min of roots and x0.75
income for 20 min (`Turf::robbedUntil`); a guard posted there stops it. Not seen in the game yet: whether cash really
comes into the wallet during a hold-up there, and whether the sites are where the shops are.

**Names on the map without VISE text keys** (`overlay::frameTick`): each owner gets one of the talk list's labels on all
its badges (`BLIP_SET_TEXT`). They say our words from the frame M, Esc or P goes down until 40 frames after the game
runs again (scripts don't run while the map is open, and nothing else of the game's shows those labels then). Seen
working in larp 0.7.0-hotfix1 (2026-12-18).

**The map in our colours** (`src/overlay.h`): VISE's game UI table, from `vise_core.dll` (`vise_core_get_gameui_api`), works for
a plugin of larp's own ViceHook too: VISE only asks that the call comes on a game script thread. Asked for every 2 s for a
minute after the start; then off for the session. Per owner: a circle style of the game's no other owner has (yours as
picked; a gang's from `gangs.txt` unless it is the default, else the next of `kCircles`) and its colour, a 128 px badge drawn
with GDI (the tag in Arial Black, four letters in Bahnschrift Condensed; dark letters on light colours, light ones with a dark
edge on dark colours) that VISE bakes into a round sprite with a white rim, styles at scale 1.5, 1.9 for four and five stars,
2.0 under attack, in the owner's group of the map's list. The circle colours as drawn on the pause map in larp 0.7.0-hotfix1
(2026-12-18): companion turquoise, store grey, activity blue, friendly light blue; objective, objective_minor, area and
loot_objective pink; mission pink with a big black dot (so it comes last). Hovering one shows the style's own name. A style of ours with a colour override on the circle style was
tried first: the game kept drawing the parent's colour (2026-12-18), so circles are the game's styles. The badge comes and goes
with the circle, so the minimap shows no more of them than of circles. Hover names are text keys: each different text holds a
key for the session, so they say nothing that changes all the time (no money).

**Checked** with `economy_sim.py` (10 bots on the real map; `--old` is 0.7 on the same map), median $ a minute:

| Hour | 0.7 | 0.8 | of it, the trade |
|---|---|---|---|
| 2 | 171 | 182 | 10 |
| 5 | 471 | 552 | 54 |
| 8 | 841 | 1,204 | 117 |
| 12 | 1,488 | 2,210 | 238 |
| 20 | 3,462 | 5,381 | 708 |

Less than roots with supply lines (2,400 and 6,702 at 12 and 20 h). The early game is as fast; ranks come at the same times. The bots can build less on a turf now (only what fits), so their cash piles up from about 20 hours; a player has cars, crew and tiers to spend on as well.
