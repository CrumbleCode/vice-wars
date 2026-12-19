# Roadmap

Core mechanics first; progression and polish build on top of them. Guiding rules: a sandbox with no fixed route,
a fast first half hour, and wide customization. The design and the numbers are in
[design/DESIGN.md](design/DESIGN.md).

## Milestone 0: hello world (done, works in game 2026-12-14)
Build chain, load, notification, a turf circle on the map, overlay.

## Milestone 1: gangs and turfs (0.1.x, built)
- Gangs from `gangs.txt`: name, map colour (blip style), ped models, weapons, strength.
- Small turfs from `turfs.txt` (a test set in Key Lento, and Vice City), each with an owner and its colour on the map.
- Gang viewer (dev tool; removed again in 0.4.0).
- Takeover war: defenders in waves; win by clearing them, lose by dying or leaving. Ownership is saved.

## Milestone 2: crew (0.2.0, done)
- Rookies that follow, ride along, fight in your wars, and come back after a restart.

## Milestone 3: economy core (0.3.0, released)
- Gang bank (cash), street cred (spendable) and lifetime cred (rank); saved.
- Rewards: cred and loot for wars, cred for kills.
- Turf income into a stash per turf (capped), collected by entering the turf.
- Recruits cost cash; wages every minute; a warning before the bank runs dry.
- Ranks set the crew size (9 ranks, many early: a rank every few minutes in the first half hour). HUD: cash, cred, rank.
- A bonus on the first wars, so the start moves fast.
- All numbers in `economy.ini`.

## Milestone 3b: rival characters (0.3.0, released)
- Five invented gangs with a boss, lieutenants, personality, member names and lines (`gangs\<id>.ini`).
- Personality changes how a gang fights; a named lieutenant in each takeover; the boss talks to you.
- A RIVALS section in the menu.

## Milestone 3c: a world that reacts (0.4.0, released)
- Sentries on rival turfs; hurting one, running one over or shooting near them starts the war.
- Standing with every gang (attacks and takeovers cost it, time heals it); at war, sentries shoot on sight.
- Gang pages in the menu: standing, boss, lieutenants, turfs, story.
- Turf map in the menu, in our own colours, over a ground survey the mod makes as you explore.
- Smarter spawns: ahead of you, at street level, out of sight; one lieutenant per war.

## Milestone 3d: the crew as a roster (0.4.0, released)
- Members as individuals: name, tier (Rookie to Made Man), trait, level, XP, kills, wars, promotion from level 5.
- Hiring by tier, unlocked by rank; armory (12 weapons, 4 vests) per member; a standard kit set with street cred.
- Orders: with you (wage), home (reserve), guard a turf (no wage, up to 3); hospital instead of death; crew looks.

## Milestone 4: pushback (0.5.0, released)
- Counter-attacks on held turfs, more of them the worse your standing and the more turfs you hold (0.4.0). Standing
  does the job of heat: there's no second number.
- Intel that warns you, a blinking dot on the map, no income during an attack (0.4.0).
- Defend in person with your crew, or your guards fight it out.
- Real drive-bys: a car with shooters that comes past and gets away unless you stop it.
- Three waves per takeover, the last with a lieutenant; strength per gang, scaled to your crew.
- A cooldown per turf after a lost war, and a quiet spell after a won one.
- Still to check in game: the crew's new way of fighting, the biggest wars and raids, cars at turfs without a road.

## Milestone 5: districts, rackets and the unlock board (0.6.0, released)
- 142 turfs in 28 districts; running one brings a perk, more income, heat and a reclaim.
- Being the boss shows: respect in six steps, house rules, favours, greetings, neighbours, blind eyes, a local legend, a landmark.
- The turf menu: rackets, security, stash, base pieces. Not for safe turfs (your home).
- Two sorts of rackets: money (equipment you put down, five tiers and sizes, rivals want it) and services (five levels).
- The unlock board (71 nodes, eight branches, no fixed route). Street cred can be lost.
- Loyalty for who walks with you, ten specialist trades, and the defence in five tiers.
- Backup cars and rides.
- 0.7.0: 21 cars to choose from, and a car of its own for a turf. To check in game: the ghost of a car, which models have room in the bed.
- To check in game: turf spots outside Key Lento, props on the ground, backup cars arriving, how fast it all goes.

## Milestone 5c: the city itself (1.0.0, released)
- On VISE: every gang's colour and badge on the game's own map, people you talk to through the game's own prompts.
- 187 turfs in 33 districts on the real places of the city; what stands there sets what a turf is and which rackets fit.
- Roots, the trade, hold-ups of the game's shops, hits, Key Lento as the place to learn.
- To check in game: the trade page, cops and fences to talk to, rackets in the right building, the runner and the door
  guards, a crew that fights a hit, the lookouts who see a hold-up, a dealer's weapons that are free the second time.

## Milestone 5b: more customization
- Built in 1.0.0, not all played yet: gang name from the menu and tags (seen), car paint, gang cars, a repair bay,
  renaming, ranks (seen) and jobs.
- In-game turf editor: draw, move, rename and delete turfs; turn regions on or off.
- Sliders for pacing and difficulty (income, wages, counter-attacks, defenders, police).

## Milestone 6: a living map
- Rival gangs take neutral and each other's turfs over time.
- Strongholds: a gang's last turf with its boss, open after 60 % of its turfs; killing the boss breaks the gang or a
  lieutenant takes over with a new personality.
- Feuds, truces and alliances between gangs; personalities drive who attacks whom.

## Milestone 7: loot, inventory and stash
- Beat a raid, a drive-by or a hit, or win a war, and besides money there's loot: weapons, ammo, vests, cars or other
  things.
- What you get is kept: an inventory you carry and a stash at home (or on a turf), and you can use it: arm yourself or
  your crew, wear a vest, drive the car, or sell it.

## Later
- Side jobs between wars (debt collection, deliveries, drive-bys that weaken a turf before a war).
- Take control of a crew member.
- Stats screen and a leaderboard of the gangs.
