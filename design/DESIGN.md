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
The medic hands out Zombix (1 to 3 on you, one every 6 to 3 minutes) instead of healing: taking it is up to you.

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
