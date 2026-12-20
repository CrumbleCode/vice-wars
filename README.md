<p align="center">
  <img src="assets/logo.png" alt="Vice Wars: gang turf wars for GTA VI" width="70%">
</p>

<p align="center">
  <a href="https://github.com/CrumbleCode/vice-wars/releases/latest"><img src="https://img.shields.io/github/v/release/CrumbleCode/vice-wars?include_prereleases&color=ff2e88&label=release" alt="Release"></a>
  <img src="https://img.shields.io/badge/GTA%20VI-story%20mode%20%C2%B7%20offline-0d0a1a" alt="GTA VI story mode, offline">
  <img src="https://img.shields.io/badge/needs-ViceHook%20%2B%20VISE-ff8c42" alt="Needs ViceHook and VISE">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-22e5d4" alt="MIT"></a>
</p>

<p align="center"><b>Gang turf wars for GTA VI story mode.</b> Start with two rookies, take the city block by block.</p>

<p align="center">
  <a href="https://aviary.at/open/?mod=vice-wars"><img src="https://aviary.at/img/install-badge.svg" alt="Install with aVIary" height="36"></a>
</p>

> [!CAUTION]
> **Own your copy of the game.** This mod does not support or condone piracy. Use it only with your own, legally
> obtained copy of GTA VI. The repository contains no game code and no game data, and no help is given to get, crack
> or bypass the game: such issues are closed without an answer. This is a free, fan-made, single-player mod: play it
> offline, at your own risk, without warranty (see [LICENSE](LICENSE)). GTA VI and its names are trademarks of
> Rockstar Games / Take-Two Interactive; this project is not affiliated with, endorsed or sponsored by them.

## About

You start with two rookies and a few dollars. Turfs are small, block-sized circles on the map, each owned by a
gang. Take them one war at a time, collect what they earn, pay your crew, and grow from a corner crew into the
power of the area. There is no fixed route: pick your fights, your order and your style.

Built in C++ on [ViceHook](https://github.com/0x000NULL/vicehook) and [VISE](https://github.com/letilav0/VISE). See
[Known limits](#known-limits), the [ROADMAP](ROADMAP.md) and the [design notes](design/DESIGN.md).
**Website:** [crumblecode.github.io/vice-wars](https://crumblecode.github.io/vice-wars/).

<p align="center"><img src="docs/screenshots/crew.jpg" alt="The crew shoots from the back of a pickup to hold Wonder Whale against a raid by Los Manglares" width="100%"></p>

## Features

- **The whole map**: 187 turfs in 32 districts, each on a real corner of the city: a strip of shops, a bar, a marina, a
  yard. What stands there decides what a turf is worth and which rackets fit. Every gang has its own colour and badge
  on the game's own map, big and small. Add your own turfs from the menu or in `turfs.txt`.
- **Key Lento to start**: the island where you begin is where you learn the game. The two strongest gangs hold nothing
  there.
- **Roots**: the longer a turf is yours, the more it grows on you. It earns more, and after a while a runner brings its
  money to you.
- **Talk to people**: walk up to someone and the game's own prompt shows what you can say. Ask a shopkeeper how
  business is, offer a rival's shop your protection, tell a rival's lookout to get off your street, or give your crew
  their orders.
- **Hold-ups**: rob a shop on a rival's turf and you weaken their hold on it. Rivals do the same to your businesses.
- **Hits**: make a gang hate you enough and they send a car after you. Shake them off or finish them for cash and
  street cred.
- **Run a district**: hold all of its turfs and you get its perk and a better income. The neighbourhood greets you, asks
  favours, fights with you and looks away when the cops ask. It also draws heat, and the old owners want it back.
- **Build out your turfs**: make one rich with plants, labs, machines or servers you put down yourself, and rivals will come for it;
  or give it a service that helps you out, like a clinic or a chop shop. With three security levels, a vault, and a base you put together piece by piece.
- **An unlock board** with eight branches (crew, specialists, weapons, cars, money, services, turfs, style), bought with street cred in any order.
- **Ranks**: your people earn their way from point man to underboss.
- **Make it yours**: name your gang, spray its tag on walls and pick its cars.
- **Specialists**: people who stay with you get loyal, and can learn a trade: a medic who gets your people back on their feet, weapon dealers, a mechanic and more.
  Their trade only counts while they walk with you.
- **Cars**: have one brought round, or buy one for a turf. It waits there for you, and comes back when you lose it or wreck it.
  Everything has four doors, and in a pickup the rest of your crew rides in the bed.
- **Turf wars**: start one in a rival turf. The gang's soldiers come at you in three waves, the last
  with a named lieutenant; every gang has its own strength. Take them all down and the turf is yours. You lose if you die or leave the turf for 20 seconds.
  The police stay out of it while it lasts, and show up afterwards.
- **Your crew**: recruits follow you, ride along in your car, fight in your wars and come back after a restart.
- **Rivals hit back**: raids on your turfs and drive-bys from a car that shoots its way past and runs, while your crew
  shoots back from your car. Buy intel to be warned, and post guards. Your home turf is safe.
- **Economy**: your gang's bank, street cred and a rank. Turfs earn money that piles up until you come by to collect
  it; your crew wants paying every minute. Your rank sets how big your crew can be.
- **Five rival gangs**, each with a boss, lieutenants, a personality that changes how they fight, and something to
  say when you hit them. All of it is in plain text files you can rewrite.
- **Everything is editable**: gangs, turfs, prices, rewards, keys, models and weapons.

<p align="center"><img src="docs/screenshots/war.jpg" alt="Holding Anchor Corner with the crew and the guards against a raid by Sangre Azul" width="100%"></p>

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/raid.jpg" alt="Driving to a raid with the crew in the back of the pickup, while the neighbourhood comes out to fight along"></td>
    <td width="50%"><img src="docs/screenshots/building.jpg" alt="The list of base pieces, from sandbags to an army gate, with the crew standing by"></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/growhouse.jpg" alt="A grow house on a turf: potted plants put down one by one, with what they make and how much rivals want them"></td>
    <td width="50%"><img src="docs/screenshots/product.jpg" alt="Buying a shotgun from a crew member who is a gun collector"></td>
  </tr>
</table>

## Requirements

- GTA VI 1.0.2.1 on PC, through a runner that loads ViceHook and VISE. Tested on LarpMoreBetter 0.7.0 (hotfix1 and
  hotfix2), which comes with both, and on LarpCeption v2 with VISE 0.9.1 put in place by aVIary.
- [ViceHook](https://github.com/0x000NULL/vicehook) **0.14** or newer (tested: 0.14.2 and 0.19.0). Vice Wars does not
  ship a `ViceHook.dll`.
- [VISE](https://github.com/letilav0/VISE) **0.9.0** or newer, turned on. Vice Wars uses it for the gang colours, badges
  and names on the big map, and to talk to people through the game's own prompts. Without VISE the mod still starts,
  but with its own menu only.

## Install

**With [aVIary](https://aviary.at)**, a mod manager for GTA VI: press the button at the top of this page, or look for Vice Wars in the app.
It puts ViceHook and VISE in place too when they're missing. With VISE, aVIary puts Vice Wars in `bin\plugins` instead
of `bin\mods`, so look for `TurfWar.log` and `TurfWar.ini` there. A save you already had comes along on the first start.

**By hand:**

1. VISE and ViceHook: a LarpMoreBetter build already has both, VISE in `bin` (`vise_core.dll`, `xinput1_4.dll`,
   `vise.ini`, `vise-bundle.json` and `bin\plugins\vise-*.asi`) and ViceHook in `bin\mods`. If VISE's files end in
   `.off`, it is turned off: take the `.off` away. On another build, install VISE as its page says; it brings its own
   ViceHook.
2. See which folder Vice Wars goes in. `bin` is the folder with the game's runner (`larp.exe`):
   - there is a `ViceHook.dll` in `bin\mods` (LarpMoreBetter): `bin\mods`
   - there is none, or only a `ViceHook.dll.off`, and VISE's own `ViceHook.dll` is in `bin`: `bin\plugins`
3. Open the release zip. It has a folder `mods` with `TurfWar.asi` and a folder `TurfWar`. Copy those two into the folder
   from step 2, so you get `bin\mods\TurfWar.asi` (or `bin\plugins\TurfWar.asi`), not `bin\mods\mods\TurfWar.asi`.
4. Start the game. `TurfWar.log`, next to `TurfWar.asi`, should say `map in our colours` and `own words on the game's
   prompts: ready` a minute after you're in: then VISE is working for Vice Wars.

### Upgrading by hand

1. Close the game.
2. Copy `TurfWar.asi` and the folder `TurfWar` from the new zip over the old ones, in the folder where you have them
   now, and let Windows replace the files. Your save and `TurfWar.ini` aren't in the zip, so they stay as they are.
3. Start the game. The first line of `TurfWar.log` names the version that's running.

Moving from `bin\mods` to `bin\plugins`, because you went over to VISE's own ViceHook? Put the new files in `bin\plugins`
and delete the old `bin\mods\TurfWar.asi`, so there's only one. Leave `bin\mods\TurfWar` and `bin\mods\TurfWar.ini`
where they are: on its first start in `plugins`, Vice Wars copies your save and settings from there.

### Your save and settings

On the first start the mod writes its settings and data next to it: `TurfWar.ini`, and in `TurfWar/` the files
`gangs.txt`, `gangs/<gang>.ini`, `turfs.txt`, `economy.ini` and `save.ini`. Updates never overwrite them: delete
a file to get the new defaults back.

## Keys

| Key | What it does |
|---|---|
| Delete | Open or close the menu. Another key: the menu's SETTINGS, Menu key (or `[keys] menu` in `TurfWar.ini`, a Windows virtual-key code) |
| Up / Down, Enter, Backspace | Move, choose, close (only while the menu is open) |

Any key can be the menu key. If another mod uses the one you pick, Vice Wars tells you. Kerosene, for one, uses F1,
F3, F11 and F12, and before 1.0.0 the menu key was F11: an older `TurfWar.ini` keeps it, and with Kerosene there Vice
Wars says so at the start.

## Playing

- Somebody in your crew who sells weapons: talk to them with the game's own prompt and ask what they're selling.
- Standing on a turf of your own, the menu key opens that turf: rackets, security, stash, guards and base. Someone waiting
  for you with a favour? Walk up to them and press the same key.
- Standing in a turf shows its owner in the panel on the left. In a rival's turf, open the menu and choose
  **Take over**. The panel shows how many enemies are left and where the nearest one is.
- **Recruit** from the menu (from $300 each, plus a wage). Your rank decides how many you can have: earn street cred by
  winning wars to rank up.
- Your turfs earn money every minute. Walk or drive into one of them to collect it, until its roots send a runner.
- Walk up to someone and look at them: the game's prompt shows what you can say to them.
- The **Rivals** section of the menu tells you who runs which gang.

## Files

| File | What's in it |
|---|---|
| `TurfWar.ini` | keys, your gang's name and map colour, war settings (police, enemies at once), crew models and weapon |
| `TurfWar/gangs.txt` | the gangs: name, map colour, models, weapons, how many defend a turf |
| `TurfWar/gangs/<id>.ini` | a gang's personality, boss, lieutenants, member names and lines; its strength with `war=10-16`, `at_once=5`, `raid=7` under `[gang]` |
| `TurfWar/turfs.txt` | the turfs: name, position, radius, first owner, and `safe` for one that is never attacked and earns a third |
| `TurfWar/builds.txt` | what you built on each turf |
| `TurfWar/economy.ini` | ranks, prices, wages, rewards, turf income |
| `TurfWar/save.ini` | your progress: who owns what, your bank, your crew |
| `TurfWar.log` | what the mod did; attach it to a bug report |

## Known limits

- Played on GTA VI 1.0.2.1 with LarpMoreBetter 0.7.0 (ViceHook 0.14.2 and 0.19.0, VISE 0.9.0) and LarpCeption v2
  (VISE 0.9.1 from aVIary). Other runners may work, but haven't been tried.
- Balance can still be rough, and numbers may change.
- Most turfs outside Key Lento were placed from map data and have not all been visited yet: some may be in an odd spot.
- Hovering over a turf on the big map shows the game's own word for its circle, not the gang's name.
- Coming from 0.7 or before: your save carries over. The map of 1.0.0 has turfs on real places, and a turf of yours
  that isn't on it any more becomes the nearest new turf, so you keep as many as you had. The old `turfs.txt` stays as
  `turfs.txt.0.7.bak`. Your menu key stays F11.
- Saves from 0.2.0 keep their turf owners under the old gang ids: delete `TurfWar/turfs.txt` and
  `TurfWar/gangs.txt` to get the new gangs.

## Remove

Delete `TurfWar.asi`, `TurfWar.ini`, `TurfWar.log` and the `TurfWar` folder from the `mods` folder.

## Building from source

Visual Studio 2022 with the C++ x64 tools. Run `build.bat`; it writes `build\TurfWar.asi`.
`python tools/package.py` makes the release zip in the layout above. `tests\build_sim.bat` builds `build\sim.exe`, which runs the
plugin in a make-believe game (`tests/sim.cpp`).

## Credits

Built on the work of others, all under open licences: ViceHook (MIT), the ScriptHook VI NativeDB (CC BY 4.0),
Leonida Undead (MIT), IMZMapEditor (MIT), Kerosene (MIT), Kerosene Bodyguards Plus (MIT), VISE (MIT) and the GTA VI Landmarks Data of gtadb.org (CC BY 4.0). Details in
[NOTICE.md](NOTICE.md).

## Licence

MIT, see [LICENSE](LICENSE). The Vice Wars logo is part of this project and may be used to link to it.
