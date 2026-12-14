# Roadmap

Core mechanics first; progression and polish build on top of them. Guiding rules: a sandbox with no fixed route,
a fast first half hour, and wide customization. The design and the numbers are in
[design/DESIGN.md](design/DESIGN.md).

## Milestone 0: hello world (done, works in game 2026-12-14)
Build chain, load, notification, a turf circle on the map, overlay.

## Milestone 1: gangs and turfs (0.1.x, built)
- Gangs from `gangs.txt`: name, map colour (blip style), ped models, weapons, strength.
- Small turfs from `turfs.txt` (a test set in Key Lento, and Vice City), each with an owner and its colour on the map.
- Gang viewer (dev tool).
- Takeover war: defenders in waves; win by clearing them, lose by dying or leaving. Ownership is saved.

## Milestone 2: crew (0.2.0, built, to test)
- Rookies that follow, ride along, fight in your wars, and come back after a restart.

## Milestone 3: economy core (0.3.0)
- Gang bank (cash), street cred (spendable) and lifetime cred (rank); saved.
- Rewards: cred and loot for wars, cred for kills.
- Turf income into a stash per turf (capped), collected by entering the turf.
- Recruits cost cash; wages every minute; a warning before the bank runs dry.
- Ranks set the crew size (9 ranks, many early: a rank every few minutes in the first half hour). HUD: cash, cred, rank.
- A bonus on the first wars, so the start moves fast.
- All numbers in `economy.ini`.

## Milestone 3b: rival characters (in 0.3.0-dev)
- Five invented gangs with a boss, lieutenants, personality, member names and lines (`gangs\<id>.ini`).
- Personality changes how a gang fights; a named lieutenant in each takeover; the boss talks to you.
- A RIVALS section in the menu.

## Milestone 4: pushback
- Counter-attacks on held turfs (rate from heat and size), blinking on the map, income stops, a timer.
- Defend in person, or the guards fight it out. Guards per turf (bought).
- Heat per rival gang; a war cooldown per turf.
- Three waves per takeover, the last with a lieutenant.

## Milestone 5: gang building (the unlock board)
- An unlock board with five branches (crew, arsenal, rides, turf, style): order inside a branch, free choice across
  them. No fixed route.
- Member tiers (rookie, soldier, enforcer, veteran) and specialists (medic, heavy gunner).
- Members as individuals: name, kills, XP, promotion.
- Weapon classes for the crew (pistols to heavy).
- Gang vehicles (street car, SUV, armored van), spawned at a held turf.
- Turf upgrades: fronts (+income), guard levels.
- Customization: gang name, colour, outfits/models per tier, tags, car paint; rename members, pick their model,
  weapon and role.
- In-game turf editor: draw, move, rename and delete turfs; turn regions on or off.
- Sliders for pacing and difficulty (income, wages, counter-attacks, defenders, police).

## Milestone 6: a living map
- Rival gangs take neutral and each other's turfs over time.
- Strongholds: a gang's last turf with its boss, open after 60 % of its turfs; killing the boss breaks the gang or a
  lieutenant takes over with a new personality.
- Feuds, truces and alliances between gangs; personalities drive who attacks whom.
- More turfs across Vice City and Leonida; turf value tiers and neighbour bonus.

## Later
- Side jobs between wars (debt collection, deliveries, drive-bys that weaken a turf before a war).
- Bribes and truces to lower heat.
- A runner perk that collects turf income.
- Revive downed crew; take control of a crew member.
- Stats screen and a leaderboard of the gangs.
