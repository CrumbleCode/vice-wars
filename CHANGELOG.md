# Changelog

## 1.1.0 (2026-12-20)

- Your crew takes on somebody in the street who opens fire on you or them, like the owner of a car you took. Only that
  person: a bystander, somebody who runs or somebody who only throws punches is left alone. Once they're down or gone, your
  crew is back at your side.
- Crew who sell weapons: talk to them with the game's own prompt and ask "What are you selling?" for their page of the
  menu. The menu key still does the same.
- The Vice Wars row of the map's list: open a gang there and it lists that gang's turfs; before, it was empty. The names
  are shorter, so the number of turfs is no longer cut off.
- The panel with the turf you're on no longer stays on screen over the map's list, nor behind the list of a talk.
- Your crew gets the time to step out of a full car; the last one used to be put beside you when it took over 3.5 seconds,
  or when you opened the map meanwhile.

## 1.0.3 (2026-12-20)

- Weapons work again with VISE. The ViceHook that comes with VISE refuses every weapon on this version of the game, so the
  dealers sold nothing (your money came back each time), and your crew and the rivals only had what the game itself gave
  them. Vice Wars now asks VISE for the weapon when ViceHook refuses.
- A weapon you bought before, with all its ammo still on you: the dealer now says you can't carry more, not what ammo costs.

## 1.0.2 (2026-12-20)

- aVIary now installs VISE with Vice Wars where it's missing (it only put ViceHook in place before). With VISE on, aVIary
  moves Vice Wars from `mods` to VISE's `plugins` folder, but not its save: Vice Wars, started in a folder without a save,
  now copies the save and `TurfWar.ini` over from the other folder once (the old copy stays), and tells you so.
- Your crew fights the police with you. From two stars on they take on the officers near you, and at one star only those
  who open fire; once you're not wanted any more they're back at your side.
- Empty the till: on a rival's street, the person behind the counter hands over what's in it, more on a street with more
  stars. You need a gun in your hand or your crew with you, and a till takes an hour to fill again. It has nothing to do
  with the game's own hold-ups. The gang that protects the shop comes for you: its lookouts, if they're out front, or else
  a car with its people.
- A turf's page tells you what there is to know on a card beside the menu, in sentences: what the street is, what it makes
  and where its money goes, its roots with a bar for the steps, and its district. The menu itself only has what you can do.
- The main menu: your crew comes before the gang, with your gang's car on top ("Call a car" when you have none). Under the
  gang: another car, then how it's doing, then what you set for it.
- The menu's turf map is gone (the game's map has the turfs now), and with it the ground it surveyed as you played.
- Test buttons only with `[debug]` settings in `TurfWar.ini`, under their own heading: `test_attacks=1` (a raid, a drive-by,
  a hit), `car_show=1` (the showroom) and the new `turf_tools=1` (add a turf where you stand, give every turf back).

## 1.0.1 (2026-12-19)

A fix for saves from 0.7 and before.

- The map of 1.0.0 dropped 45 turfs of the old map for turfs on real places, and a save that held one of them lost it.
  Now each of those becomes the nearest turf of the new map that isn't yours yet, with its stash, so you keep as many
  turfs as you had; a notice at the start says how many moved. It happens once (the log says which went where).
- An older `TurfWar.ini` without a menu key now gets F11, the key of every version before 1.0.0, instead of Delete. A new
  `TurfWar.ini` still starts on Delete, and a key you picked yourself stays as it is.

## 1.0.0 (2026-12-19)

The big one: Vice Wars on VISE, with the gangs on the game's own map, people you talk to through the game's own prompts,
turfs on the real places of the city, roots, hold-ups and hits. Played on LarpMoreBetter 0.7.0 (hotfix1 and hotfix2).

- Hits: a gang with bad blood (standing under 40) now and then sends a car after you while you drive. It comes up from
  behind and tries to run you off the road, with shooters at the windows; stop, or wreck it, and they get out to finish it
  on foot. Two of them at the start, three from rank 2, four from rank 4, tougher and better shots as you go up. Take them
  all down for cash and street cred (both grow with your rank and how many came); lose them (450 m away for 20 s) and
  that's that. At least 25 minutes between two, 45 for the same gang; never during an attack or a war. A gang's page
  says when they might. `[debug] test_attacks=1` has "Test: a hit" in the menu.
- Key Lento is where you learn the game: the two strongest gangs, Sangre Azul and the Bellacqua Family, hold nothing
  there. Their 12 turfs in Lento Town and Lower Lento go to Los Manglares, Gator Road MC and the Low Tide Boys, also in a
  save that has them, with any they took there. They don't attack your turfs there, and send no hits there. The
  districts say `starter` in `turfs.txt`; an older `turfs.txt` gets the four of Key Lento by their names.
- Install: the README says how, by hand and with aVIary, now that Vice Wars wants VISE (0.9.0 or newer) besides ViceHook
  (0.14 or newer).
- A dealer in your crew sells you a weapon once: after that it's free from them whenever you want it, and only the ammo
  costs. What you bought from whom is kept with your crew.
- Your crew fights a hit: from your car's windows while they chase you, at your side once everybody is out.
- Hold up a shop with a rival's lookouts close by and they see it: they open fire, and the war for that turf starts.
- Somebody you talk to stops and turns to you while you talk, then goes back to what they were doing. While the list of
  choices is open, Space, Enter and the other keys it is worked with no longer make you jump, get in a car or shoot.
- Back from hospital in the middle of a fight: 20 seconds at your side first, taking on only who comes near you (alone
  at the defenders they were shot down again and again).
- On a turf's page, rows that only explain something are a shade dimmer, and the line at the bottom says so; the rows
  that were grey now explain themselves too.
- Fixed: somebody the medic saved stayed on the ground in larp 0.7.0-hotfix2 (the game said they stood, and after a while
  counted them as dead). Whether somebody lies is now also seen from where their head is; they are put on their feet, and
  one the medic saved who still lies in a fight is put on their feet every 8 seconds (only them: in cover the others
  crouch with the head as low).
- Fixed: the gang badges were missing on the big map (not on the minimap) in larp 0.7.0-hotfix2, where VISE can add rows
  to the map's list: a badge under one of our rows wasn't drawn. The badges stand on their own again; the "Vice Wars"
  rows with the counts stay.
- The menu key is **Delete** now, and it can be chosen in the menu: SETTINGS, Menu key, then press the key you want. F11
  was Kerosene's noclip too, and F12 its first person. An older `TurfWar.ini` keeps its key; with Kerosene running, Vice
  Wars says so at the start if that key is one of Kerosene's. Any key will do but Enter, Backspace, the arrows (the menu
  needs them) and Ctrl; one that something else uses too is taken, with a word about who. Ctrl with the menu key no
  longer opens the menu (Ctrl+F12 is LarpMoreBetter's bug report).
- Holding up the game's own shops (a 24/7, a gas station) counts in the turf war. Rob one on a rival's turf: that turf
  has two defenders fewer and no lookouts for 15 minutes, you get street cred by its stars, and they think less of you.
  Rivals do it to you too, about once an hour, at a business on one of your turfs while you're elsewhere: that turf loses
  half an hour of roots and earns a quarter less for 20 minutes (the turf page says so), unless somebody of yours guards
  it there. A hold-up is seen when the game says one of its robbery sites is within 30 m and your cash goes up while
  you're armed or wanted (not tried in the game yet).
- The gang's cars are checked in the game's own showroom: all 203 cars of the game, with what the game says about their
  doors. Every car Vice Wars offers has four doors and a bonnet and boot, except the Yosemite 1500, which turned out to
  have two: the Montagne XL takes its place. `[debug] car_show=2` plays the whole showroom by itself.
- `[debug] shop_probe=1` says more about the shops of the game you can rob: which are loaded near you, what the game
  keeps about the nearest, which of its flags are set, who works there, your cash and your stars.
- `[debug] go_to` waits 20 seconds after loading, so the story can't put you back home right after it.
- Roots: a turf you hold on to grows on you by itself, in six steps from Fresh paint to Sacred ground. It earns more and more (up to 2.3 times from
  the street, 10% more from its rackets), holds better without you, and brings street cred once for each step. After a quarter of an
  hour it has a runner: every 5 minutes its money comes to you, and what the runner keeps goes from a fifth to nothing. Lose a turf and half of its roots is left.
- A new map: 187 turfs in 32 districts, every one laid on the shops, bars, warehouses, garages and marinas that really stand there.
  Key Lento is now four districts (Upper Lento, Lento Sound, Lento Town and Lower Lento), with Grassrivers in the swamp to the north.
  Weak turfs elsewhere moved to real places, and some were added. Your `turfs.txt` gets the new map (the old one stays as
  `turfs.txt.0.7.bak`; turfs you added yourself are kept), and turfs with a new name start with their first owner.
- Every turf has a type from what stands there: shopping strip, nightlife, smuggler's port, yard, motor row, front street or homes.
  The turf page says what is there, and only the rackets that fit its buildings can open: a lab in a yard or a trailer park, a chop
  shop by the garages, a laundromat only on a front street (a dry cleaner, a car wash or a bank).
- Protection: every business on a turf pays, so a busy strip earns three times a street of homes.
- Stars: every turf has a potential of 1 to 5. Rivals go for the best ones more often, and a four- or five-star turf is held by one or
  two more men. Homes are attacked half as often, a turf next to a police station 40% less, but its rackets make more heat.
- The game's own world counts: on seven turfs a fence of the game does business, and with one of them yours, what your streets can't
  sell goes for 30% more. On five turfs a criminal operation of the game was going, and its racket earns half again as much there.
- The trade: what your grow houses, labs, presses and docks make sells on your own strips and in your nightlife for 50% more. Every
  business there sells $3 a minute of it, more in a district worth more and the longer the turf is yours. The rest goes wholesale.
  On the unlock board under Money: Corner boys (streets sell half as much again) and Wholesale contacts (the rest for 25% more, 50%
  through a fence). A page of its own in the menu: make, sell, wash.
- The real buildings count in the world too:
  - The businesses that pay you get a small icon on the map while you're near them, and a fence of the game a bigger one.
  - Your guards and the turf's own men hang around at the doors of its businesses.
  - When the money comes in (every 5 minutes), a runner walks the round of the businesses of a turf near you. Only to see.
  - A racket set up by the building that suits it earns 10% more: a lab or grow house by a warehouse or trailer park, a chop
    shop by a garage, a gambling den by a bar, a laundromat by a dry cleaner. While you put one down, that building is marked
    on the map and over it, and the plate says when you stand right.
- Talk to the people at the businesses of a turf, through the game's own prompts: face somebody who works at a shop (the
  barber, the clerk) or stands by one, and your questions come up beside the game's own prompts, in your words. Their answer
  is on the game's subtitle line. Where the game gives only one prompt of ours per person (larp 0.7.0-hotfix1), the
  questions take turns: the next one comes up after each answer. Where the game's prompts can't take words of ours, one
  prompt of the game's opens the questions in a list like the game's own.
  - Works in larp 0.7.0-hotfix1, where another mod's hook sits on the game's text functions: Vice Wars looks past it. It
    also searches the game's code where the runner keeps it (ViceHook's `getGameImage`), not in the runner itself.
  - Where there is more to say than fits beside the game's prompts, one prompt ("Talk business", "Orders", "Have a word")
    opens the game's own list of choices, in your words.
  - On your own turf, the people at a business also say what they need (a leaking roof, a broken window): fix it and the
    whole turf earns 10% more for an hour. Somebody at a building that suits a racket of yours there (a warehouse for a
    lab, a garage for a chop shop) can work for it: that racket earns as if it stood right by the building. Kept in
    `shops.txt`.
  - A fence on your turf tells you how the trade goes, and now and then keeps things quiet: 10 less heat in the district.
- Talk to more people the same way, through the game's prompt and its list:
  - Your crew ("Orders"): how they are holding up, guard this turf, go home, and their next rank once they earned it.
    Your guards: come with me, or go home. The game doesn't focus on your own people, so whoever stands right in front of
    you counts.
  - A rival's people on their street ("Have a word"): who their boss is; "get off this street" (if they back down, they
    walk, the turf has two defenders fewer for ten minutes and no lookouts, +5 street cred; if not, it's war); or "we're
    taking this street", which starts the war.
  - A cop in a district where you hold something: make this go away (a quarter cheaper than greasing palms from the menu,
    35 less heat), or ask what they know about you there.
  - Somebody from the neighbourhood with a favour: "What do you need?" and the answers in the game's list. The menu still
    works for all of it.
  - On your own turf they say how business is (what the street brings in, what waits for your runner) and what they have seen:
    an attack being set up nearby, or where the nearest rival hangs out.
  - On a rival's turf they say who protects them and how many would turn out for it, and you can offer your protection. Maybe
    they take it (more likely with your tag on the wall or more of the district yours), maybe they say no for ten minutes.
  - Every business that is with you means one defender fewer when you take the turf, at most half of them. They get an icon
    on the map, and the turf page says how many. When the turf changes hands, it's over. Kept in `shops.txt`.
- With VISE running, the game's map in our own colours:
  - Every gang has a colour of its own, and a round badge with its tag in the middle of each of its turfs (yours in the
    colour you picked). A turf worth four or five stars has a bigger badge, a turf under attack a red one with "!".
  - The game draws circles in only a few colours of its own (in larp 0.7.0-hotfix1: turquoise, grey, blue, light blue and
    pink), so every gang gets one of those that no other owner has, and its badges the same colour: circle and badge say
    the same. Two gangs share pink; their badges are pink and raspberry. A gang with a colour of its own in `gangs.txt`
    keeps it. The turf map in the menu uses the same colours.
  - The badges are big enough to read on the whole map, a four-letter tag in a narrower letter.
  - Where VISE has them for this game build: hovering a turf says its name, whose it is and its stars, and the map's filter
    list on the left gets a row "Vice Wars" with a group for every gang and how many turfs it holds. VISE 0.8.0 in larp
    0.7.0-hotfix1 has neither (`text` and `map rows` unavailable in `vise.log`).
  - Where it doesn't: hovering a badge says whose turf it is and how many turfs they hold ("Low Tide Boys - 29 turfs"). For
    that Vice Wars lends one of the game's text labels per gang, only from the moment you open the map (M, Esc or P) until
    a moment after it closes, so the game's own prompts never show those words.
  - Without VISE the map is as it was.
- For finding out more: `shop_probe=1` under `[debug]` writes what the game says about its shops that can be robbed near you
  in the log. It only reads. For testing, `go_to=<turf>` puts you by that turf's first business once the game is loaded.
- Turfs you already hold start with an hour of roots.
- Your gang, a page of its own in the menu. Type its name there (Tab gives you an idea), and its tag of one to four letters.
- Gang cars: up to three cars you always use. The first is one press away in the main menu, is on top of the list of rides, and brings
  your backup; the second drives the second backup car.
- Make a gang car yours: pay street cred once (30 for a small pickup, 125 for a Jugular, 220 for the best armoured one) and it comes for free
  every time you call it. Wreck it and the next one takes 6 minutes.
- Kicking somebody out of the gang asks twice.
- Paint: your gang's cars come in your colour, out of twelve. Win a war with one of them close by for 10% more street cred.
- Tags: spray yours on a wall in any turf. On a rival's it brings street cred and 15% fewer people stand up for it, until they paint over
  it after half an hour; somebody may see you do it. On your own turf it stays and the turf earns 5% more. A whole district under your
  tag pays once.
- Repair bay: a new thing to put on a turf, next to whatever else is there. Drive up to it and your car is as new, at once. It also
  resprays the car you're in. On the unlock board under Cars.
- Ranks in your crew: Point man, Sergeant, Lieutenant, Captain and Underboss. Earned with fights, kills and loyalty, given by you, and
  with a limited number of seats. A leader makes the others aim better, guards better, and makes a turf earn more; a captain collects the
  stashes of a district; an underboss lets you take one more along.
- Jobs: a Sergeant or higher leads people you have at home on a job. Halfway they call you: go for it, or get out.
- Give the people in your crew another name.
- A new car under High end: the Jugular, a four-door sports car.
- For picking cars: `car_show=1` under `[debug]` in `TurfWar.ini` adds a showroom to the menu, with every car of the game.
- Wages are easier to live with: when your pocket is empty they come out of your stashes, and they wait while a fight is on. Nobody leaves your gang over money any more: after five
  minutes without pay somebody goes home, and you can call them back. They also keep the step of loyalty they reached.
- Fighting off an attack counts as a fight for everybody who was there.
- A medic saves lives: crew who go down but aren't dead stay where they fell for 25 seconds, with their name and the time over them.
  A medic of yours within 45 m runs over, kneels for 4 seconds and gets one try: 35%, 50% or 65%, by skill, and they get up with part
  of their health. Every medic gets a try, so more of them is more chance. Once per person in a fight. Who is dead, sits in a car or
  has no medic near goes to hospital as before.
- The log says of everyone who goes down whether the game left them alive.
- Fixed: in some cars one of your crew was put on the hood (seen in a Toros). Not seen in the game yet.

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
