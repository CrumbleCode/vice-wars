# Changelog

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
