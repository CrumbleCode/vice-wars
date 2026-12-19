<!-- ARCHIVED 2026-12-18: the section of design/DESIGN.md as it was with the supply lines. -->
## 0.8: money by itself (2026-12-17)
The player's wish: more money from turfs without more chores, a bond with a turf that grows, and production chains. Nothing here asks for a
trip; what you do is choose, once. Tables: `kRoots`, `kLines`, `kLineStep` in `src/data.h`; code in `src/roots.h`.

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

**Supply lines.** Crates a minute = the weakest of the three stages (a service's level; a money racket's size times how full it is), up to 4, or 10
with Long haul. +15/30/50% after 30 min, 2 h and 5 h of running (5, 10 and 20 cred, once), +25% with all three in one district.
Each crate adds 0.03 heat a minute in the district of each stage, and the income counts in what rivals see.

| Line | Stages | $ a crate | To set up |
|---|---|---|---|
| Special brownies | grow house, food cart, gambling den | 10 | $800 |
| Fixed fights | fight club, clinic, insurance | 12 | $2,000 |
| Ghost guns | chop shop, workshop, dock | 18 | $4,000 |
| Party powder | dock, lab, back room | 26 | $8,000 |
| Phantom coin | crypto, radio, laundromat | 32 | $12,000 |
| Funny money | press, den, laundromat | 40 | $18,000 |

**Checked** with `economy_sim.py` (24 bots; `--old` without it, `--planner` builds for the lines), median $ a minute:

| Hour | Before | With it | Planner |
|---|---|---|---|
| 2 | 177 | 226 | 236 |
| 5 | 506 | 676 | 685 |
| 8 | 887 | 1,263 | 1,344 |
| 12 | 1,541 | 2,400 | 2,477 |
| 20 | 4,042 | 6,702 | 6,736 |

Ranks come at nearly the same time (the last one 23.9 h instead of 25.8 h). After about 30 hours, when the board is full, cash still piles up, more than before.
NOTICE.md:18:- The default turf positions are district centres computed from "GTA VI Landmarks Data" (CC BY 4.0, gtadb.org and
NOTICE.md:19:  contributors, https://map.gtadb.org), as reformatted in Kerosene's `data/locations.txt`.
NOTICE.md:21:- Names and sizes of the props used for rackets, base pieces and landmarks come from IMZMapEditor (MIT, TheImZguy).
NOTICE.md:23:  "GTA VI Landmarks Data" (CC BY 4.0). Their sizes and owners, and the district perks, are ours.
README.md:152:Leonida Undead (MIT), IMZMapEditor (MIT), Kerosene (MIT), Kerosene Bodyguards Plus (MIT), VISE (MIT) and the GTA VI Landmarks Data of gtadb.org (CC BY 4.0). Details in
