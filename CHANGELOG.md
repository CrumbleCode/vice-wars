# Changelog

## 0.7.0 (2026-12-15)

Played once in the game: a car brought round, the crew in it and in the bed of a pickup off the street, and the medic. Not seen in the
game yet: the car of a turf, the cars that still have to be unlocked, and the new check on where the crew sits.

- Twenty-one cars to have brought round instead of three, all with four doors: pickups, SUVs and a van, work trucks, high end and
  armoured. In a pickup the rest of your crew rides in the bed. They replace the sedan and the two-door muscle car.
- A car for a turf: buy one in the turf's menu (Parking spots, on the unlock board under Cars) and put it where you want it, with
  a see-through one to show where it will stand. Take it where you like. Left behind, it's back on its spot after 4 minutes, for free;
  wrecked, after 10, for a tenth of its price. Lose the turf and it waits, wrecked, until you win it back. Selling pays half.
- Two new nodes on the board, Parking spots and Work trucks. Muscle car is now High end, and Armoured SUV is Armoured cars: who had
  them keeps them.
- Fixed: the medic couldn't hand you a Zombix. The call that was used gives weapons only; now it goes through the game's own
  inventory, as when you buy one. Only on game build 1.0.2.1.
- Fixed: the crew could still end up on the roof of a car. The check asked the game where they sat and never got an answer; now it
  looks at where their heads are, and when that fails only the first three seats are used, or the whole of a pickup.

## 0.6.0 (2026-12-15)

Played five times in the game (tests 039 to 043): the menu, the board, hiring, building with the ghost, guards, a drive-by,
raids, favours, specialists, the old owners coming back for a district, winning wars, running a district and losing it again,
and putting down the equipment of money rackets all worked. Built last and not seen in the game yet: the crew in the inside seats
of a car and getting out again, the quieter minimap, rivals carrying off equipment, and equipment of tier 3 and up. Also not seen: house
rules, a backup car arriving, a save loaded in the middle of a war, and the medic handing over a Zombix.

- The whole map: 142 turfs in 28 districts, placed around the landmarks of the map. Your own `turfs.txt` is kept and
  completed, with a backup beside it.
- Run a district: hold every turf in it and it's yours. One of twelve perks for your whole gang, 25% more from its turfs and
  a one-time bonus. The price is heat: a district you run never goes quiet, hot ones are attacked more, and at 70 the old
  owners come to take all of it back, turf after turf.
- The neighbourhood gets to know you. Respect, per district, opens six steps: house rules, the envelope, neighbours who come
  out and fight with you, cops who look away at one or two stars, the local legend who joins you, and a landmark of your own.
  People on the street greet you by what they think of you, and come to you for favours: eight of them, each with a choice.
- Five house rules for a district you run: business as usual, keep the peace, squeeze them, open door, eyes on every corner.
- Stand on a turf of yours and the menu opens on that turf: rackets, security, stash, guards and base. Building takes being there.
- Fifteen rackets in two sorts, and a turf is for one of them. **Money**: a gambling den, a smuggler's dock, a grow house, a
  drug lab, a money press, a crypto cabin and the back room. You put their equipment down yourself, piece by piece: five
  tiers for each, from a seedling to a row of two-metre plants, with room for 4 pieces in the first size and 14 in the fifth.
  Different kinds together make more. **Services**: street insurance, a food cart, pirate radio, a chop shop, a gun
  workshop, a clinic, a fight club and a laundromat. They bring little money but help you out, in five levels.
- Rivals come for the money: a turf that makes a lot is attacked more, a drive-by you don't stop carries off some of the equipment,
  and a turf you lose loses a third of it and one size. Services don't draw anybody.
- Security in three levels (with men of its own from the second), a floor safe and a vault, and twenty-one base pieces you put
  down where you stand: cover that helps defend, a hang-out that earns.
- The unlock board: 69 nodes in eight branches (crew, specialists, weapons, cars, money, services, turfs, style), for street cred, in any order. Tiers and
  weapons no longer open by rank. What you used in 0.5.0 stays open.
- Backup: call a car with your people in a fight. And a ride for yourself, brought round when you need one.
- Street cred can be lost: losing a war, letting a drive-by get away, losing a turf, losing a district. Never below zero, and never your rank.
- Prices and income were recalculated: `design/economy_sim.py` puts a first district at about 2.5 hours and everything at
  about 40. `economy.ini` has new dials; what you changed in yours by hand is kept, with a backup beside it.
- Peace offerings for a gang that hates you, and colours for your turfs.
- Who is in charge: coming into a district shows its name and the gang with the upper hand, or its absolute boss. The menu,
  the district pages and the list say it too, in that gang's colour.
- Two districts start with an absolute boss: the Bellacqua Family in Downtown, Sangre Azul in South Beach. Eight are contested.
- Saving is spread out: it used to hold up one frame every 5 seconds for about 10 ms, now a part at a time and only what changed.
- Text sits in the middle of the selected row and the other boxes, instead of against the bottom.
- The guards of your own turfs have a name plate over their head, like a rival's sentries, in your colour.
- Loading a save: the mod keeps its hands off the world while the game loads or fades, and starts over with its people in the
  new one. A war that was going on is called off. The game crashed when a save was loaded in the middle of a war, and the crew
  came back behind the loading screen.
- The turf map closes when you go to another page, where it covered what you were building.
- After a war you won nobody attacks for five minutes, and nobody asks a favour while the bodies are still warm. A raid of
  15 came one minute after the district was won, without warning.
- Attackers only take a turf while one of them stands in it; led away by a fight, they go back to it. You count as having
  fought for it when one of them fell, also from further off.
- Four messages on the screen at most; the others wait their turn.
- The game's map shows the turfs within 1500 m (`[war] map_range`): the others were a string of dots around the minimap.
  All of them show when you open the big map. Until the mod has seen which key that is, the five nearest rival turfs always do.
- Your crew only takes the seats inside a car. In a full minivan two of them lay on its roof, and one never came off it again.
  They get no other order until they are out, and whoever is stuck is put next to you.
- A hot district says so before a lab blows up there: when you open it, on its page and when it happens.
- Backup and drive-by cars look for a road around a turf, not only at its middle.
- Building shows a ghost: the piece you are about to buy stands see-through in front of you, walks along with you, and Left and
  Right turn it. Red text says why it can't stand there. It lands exactly there, and not while you stand in its spot (you
  could end up inside a container). Rackets and the landmark have one too.
- Move what you built, for free, rackets too.
- Nine new pieces for the defence: high barrier, gabion wall, steel wall, high wire fence, concrete blocks, army gate, wrecked
  pickup, light tower and wrecked bus. The better ones add more defence, and the total can go up to 36 instead of 24.
- Who wants to ask you a favour has a name plate, a line on the screen with the distance, direction and time left, and the
  game's mission icon on the map, which says who it is when you point at it. They looked like one of your crew.
  (`[map] mission_style` and `mission_icon` change the icon.)
- A turf under attack turns pink on the game's map, with a mark that says what is happening there. It could not be told from the
  others.
- The pieces of the defence open in five tiers: street cover from the start, then Checkpoint, Barricades, Fortify and
  Strongholds on the unlock board. What already stands stays, and a save that has Fortify keeps everything up to it.
- Loyalty: whoever walks with you gets attached to you, a point a minute, and more for a war won, a raid held or a bullet
  taken. Five steps from New face to Family: more health, better aim, a lower wage, and Family never walks out. The crew you
  had gets points for the wars it fought.
- Specialists: teach someone who is Reliable a trade, and it counts while they walk with you. Ten trades, each with three
  skills that come with loyalty: a medic who hands you the game's own Zombix when you stand close, for you to
  take when you need it, four dealers who sell you weapons and ammo
  (pistols and SMGs, shotguns and hunting rifles, army rifles, explosives), a mechanic who fixes your car, a spotter, a
  bookkeeper, a coach, and a smooth talker who makes your stars go away. Turn to a dealer and press the menu key. What they
  are and when they're ready again hangs over their head.
- Names go with the person: no more Carmen who is a man, in the neighbourhood and in your crew. Crew you already had get a
  model that goes with their name, in the same outfit.
- Nobody calls the cops when another mod keeps them away.
- No attack in the first three minutes after a start or a load.
- Fixed: the crew stayed in the car when you got out in a fight, and was shot there. Name plates hung over the big map.
- Fixed: a guard you told to come along could stand in two places for a moment, and a hospital bill could take your bank below zero.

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
