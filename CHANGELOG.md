# Changelog

## 0.5.0 (in development)

Built, not yet tested in game:

- Real drive-bys: a rival car comes in over the road, slows down past your turf with its people shooting from the
  windows, then makes a run for it. Kill the driver or wreck the car and they go on on foot; lose sight of it and they
  got away. Each gang has its own cars (`cars=` under `[gang]` in `gangs/<id>.ini`).
- Your crew fights the people attacking your turfs too (in 0.4.0 only in wars), and shoots from your car.
- Wars come in three waves with a breather in between, the lieutenant in the last one.
- A small crew meets fewer defenders (`scale_to_crew` in `TurfWar.ini`); after losing, a turf is closed to you for two
  minutes (`cooldown_minutes`). A turf you just took isn't attacked for ten.
- Attackers have a dot on the map, and the red dot on an attacked turf blinks. Guards stay at their post.
- Fixed: driving off during an attack and coming back counted as holding the turf.
- The test option is now two: a raid or a drive-by, at your nearest turf.

## 0.4.0 (2026-12-14)

- Your gang as a roster: everyone has a name, a tier (Rookie, Soldier, Enforcer, Hitter, Made Man), a trait, a level,
  kills and wars. Fighting gives experience; levels give health and aim; from level 5 you can promote.
- Hire at the tier your rank unlocks. The armory sells weapons and vests per member; the standard kit (set with street
  cred) is what every new hire gets and pays for.
- Orders: come with me (paid), go home (reserve, unpaid), guard one of your turfs (unpaid, up to 3 a turf).
- Down in a fight means hospital for a few minutes and a bill, not gone for good.
- Crew look: how your people dress, from ten styles.
- Sentries on rival turfs, standing with every gang (at war: they shoot on sight), gang pages, the turf map.
- Map: your turfs turquoise, rival turfs pink, no centre dots; defenders spawn ahead of you at street level.
- Counter-attacks: rivals raid your turfs or do a drive-by, more often the worse your standing. Buy intel (lookouts,
  an informant, a police scanner) to be warned 1-2 minutes ahead, with a red dot on the map. A turf under attack
  earns nothing; defend it in person or let your guards fight it out. Early: drive-by attackers come on foot.
- Your crew fights again in wars (it stays out of your ped group while fighting).
- `TurfWar.ini` `[debug] test_attacks=1` adds "Test: an attack" to the menu.

## 0.3.0 (2026-12-14)

- Kills count when the game leaves a ped at a few health points without flagging it dead (they used to come back as
  "stuck" defenders).
- Messages in their own boxes that fit the text; a boss's name on its own line. The war panel grows with its text.
- Map colours: every gang has a clearly different circle (Low Tide Boys red, Gator Road MC black, Sangre Azul dark
  blue).

- Name and look: Vice Wars, with its logo in the menu and the Neon Sunset colours.
- Economy: the gang's bank, street cred and ranks (9, many early). Turfs earn money that you collect by entering them;
  your crew is paid every minute. Recruits cost money; your rank sets your crew size. All numbers in `economy.ini`.
- Five rival gangs of our own (Low Tide Boys, Los Manglares, Gator Road MC, the Bellacqua Family, Sangre Azul), each
  with a boss, lieutenants, a personality that changes how they fight, member names and lines.
- Wars: the last defender is a named lieutenant. Defenders now come for you (advance, charge, chase); one that stays
  far away or stuck comes back near you. The panel shows the nearest enemy's distance and direction.
- Police: your wanted level is cleared and held at zero during a war; a few stars follow when it ends
  (`police_after`).
- Crew: no longer turns on you when you aim at it; a member that does is put back on your side. Follows more closely.

## 0.2.0

- Your crew: rookies that follow you, ride along, fight in your wars and come back after a restart.

## 0.1.x

- Gangs and small turfs (a Key Lento test set and Vice City), takeover wars, the gang viewer, the styled menu.

## 0.0.1

- First build: loads under ViceHook, a turf circle on the map, the overlay.
