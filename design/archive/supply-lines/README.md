# Archive: supply lines (0.8.0-dev, 2026-12-17)

Supply lines were built for 0.8 and replaced the next day by **the trade** (make, sell on your strips and nightlife, wash), when turfs got
types from the real map and rackets became limited to what fits a turf. They were never released or played. Kept here so the idea can be
looked at again. None of these files is built or run: nothing includes them.

## What it was
Six lines of business of three rackets each. Put the three stages on any of your turfs, pay once to set the line up, and it pays by
itself every minute:

| Line | Stages | $ a crate | To set up |
|---|---|---|---|
| Special brownies | grow house, food cart, gambling den | 10 | $800 |
| Fixed fights | fight club, clinic, insurance | 12 | $2,000 |
| Ghost guns | chop shop, workshop, dock | 18 | $4,000 |
| Party powder | dock, lab, back room | 26 | $8,000 |
| Phantom coin | crypto, radio, laundromat | 32 | $12,000 |
| Funny money | press, den, laundromat | 40 | $18,000 |

Crates a minute = the weakest stage, up to 4 (10 with the node Long haul). +15/30/50% after 30 min, 2 h and 5 h running, +25% with all
three stages in one district. Heat in each stage's district, and the income counts in what rivals see. Two unlock nodes under Money:
Supply lines (45) and Long haul (240).

## Why it was replaced
- Six fixed recipes were one more thing to learn; the player asked to keep mechanics simple.
- With rackets limited to the buildings a turf really has, many recipes could no longer be put together in one region.
- The trade ties money to the kind of turf instead (production in yards, selling on strips and in nightlife, washing on front streets).

## Files
| File | Was | Notes |
|---|---|---|
| `roots.h` | `src/roots.h` | Roots plus the lines: `LineState g_lines`, `lineCrates`, `linesMinute`, setup, saving in `roots.txt` (`> line` and `pot` lines). The roots half lives on in `src/roots.h`. |
| `lines.h` | parts of `src/data.h` and `src/gang_pages.h` | `kLines`, `kLineStep`, the two nodes, and the menu page `linesPage()` with its card `drawLineCard()`. |
| `scenario_roots.h` | `tests/scenarios.h` | The `roots` sim scenario with lines; turf names are those of the 0.7 map. |
| `economy_sim.py` | `design/economy_sim.py` | Economy sim with the lines (`--old`, `--planner`); also the 0.7 turf list. |
| `design_notes.md` | `design/DESIGN.md` | Design section with the tables and the sim results (12 h: $2,400 a minute, 20 h: $6,702). |

## Bringing it back
The current code has no line state; `tradeUpdate()` in `src/roots.h` took the place of `linesMinute()`. To revive lines: put back
`kLines`/`kLineStep` and the nodes, the `g_lines` state and its load/save in `roots.txt` (the current loader skips those lines, so
an old `roots.txt` with lines still loads), call the minute step from `rootsMinute()`, and add a menu row next to "The trade".
Recipes would have to be checked against `fits` (`tools/turf_profiles.py`): only rackets that fit a turf can open there.
