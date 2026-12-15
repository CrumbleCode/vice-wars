# Changelog

## 0.5.0 (2026-12-15)

Played in game: the drive-bys, the three waves, the crew shooting from your car, no police during attacks, the cooldown
and the new menu colours. Built last and not played yet: the crew's new way of fighting, the numbers per gang, turf
circles drawn again, and the wider search for a road.

- Real drive-bys: a rival car comes in over the road, slows down past your turf with its people shooting from the
  windows, then makes a run for it. Kill the driver or wreck the car and they go on on foot; lose sight of it and they
  got away. Each gang has its own cars (`cars=` under `[gang]` in `gangs/<id>.ini`).
- Your crew fights the people attacking your turfs too (in 0.4.0 only in wars), and shoots from your car.
- Wars come in three waves with a breather in between, the lieutenant in the last one.
- After losing, a turf is closed to you for two
  minutes (`cooldown_minutes`). A turf you just took isn't attacked for ten.
- Attackers have a dot on the map, and the red dot on an attacked turf blinks. Guards stay at their post.
- Fixed: driving off during an attack and coming back counted as holding the turf.
- Menu: what your rank doesn't allow yet says "Locked: <rank>" in orange on a dimmed row, with the cred you need; what
  you can't pay for is red, what you have is aqua.
- Defenders, attackers and crew share one fight order that doesn't interrupt a fight; whoever stands idle runs to the
  target first. Defenders were told to fight every 2.5 s, which could keep them standing still.
- The crew no longer goes after someone more than 90 m away.
- Every gang has its own strength. Soldiers in a war (more with a bigger crew and rank) / at once / in a raid:
  Low Tide Boys 8 / 4 / 5, Los Manglares 10-16 / 5 / 7, Gator Road MC 10-16 / 6 / 8, Bellacqua 20 / 7 / 12, Sangre Azul
  20-27 / 8 / 15. Change it with `war=10-16`, `at_once=5` and `raid=7` under `[gang]` in `gangs/<gang>.ini`. A gang's page
  shows how many to expect with the crew you have now.
- The crew fights: it goes at the enemy and shoots from some 20 m instead of sitting behind cover out of range (the
  chase style of Kerosene Bodyguards Plus by atatotata, MIT). Every tier aims better, shoots faster and takes more; between waves they
  patch themselves up. The end of a war says how many went down with the crew's help.
- Drive-by cars that don't get going are given two other ways to drive (the car's autopilot, as VISE Street Scene by
  null-pointer-it uses it, call ids from VISE by letilav0, both MIT). If nobody gets a shot off from the car, they stop
  at the turf and fight on foot.
- Drive-bys look further for a road to come in by; without one the shooters come on foot, as before.
- A drive-by car that vanishes with its people no longer counts as beaten when it had passed the turf.
- Turf circles that the game takes off the map (after you die, for one) are drawn again.
- No police during raids and drive-bys on your turfs, and for 15 s after (`[war] no_police`, as in wars). The police
  scanner now keeps them away after your wars instead.
- Home Block is a safe turf: never attacked, no guards, earns a third (`economy.ini`, `safe_percent`). Bert's Block is
  gone: the game allows no violence around there. An older `turfs.txt` is updated, with a backup beside it. Any turf can
  be made safe with `| safe` at the end of its line. Guards who stood on either go home.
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
