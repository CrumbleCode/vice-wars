<p align="center">
  <img src="assets/logo.png" alt="Vice Wars: gang turf wars for GTA VI" width="70%">
</p>

<p align="center">
  <a href="https://github.com/CrumbleCode/vice-wars/releases/latest"><img src="https://img.shields.io/github/v/release/CrumbleCode/vice-wars?include_prereleases&color=ff2e88&label=release" alt="Release"></a>
  <img src="https://img.shields.io/badge/GTA%20VI-story%20mode%20%C2%B7%20offline-0d0a1a" alt="GTA VI story mode, offline">
  <img src="https://img.shields.io/badge/runtime-VODKA%20%2B%20ViceHook%200.9-ff8c42" alt="VODKA + ViceHook 0.9">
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

Built in C++ on [ViceHook](https://github.com/0x000NULL/vicehook). **Early development:** see
[Known limits](#known-limits), the [ROADMAP](ROADMAP.md) and the [design notes](design/DESIGN.md).

<p align="center"><img src="docs/screenshots/crew.jpg" alt="The crew shoots from the back of a pickup to hold Wonder Whale against a raid by Los Manglares" width="100%"></p>

## Features

- **The whole map**: 142 small turfs in 28 districts, shown on the map in their owner's colour. Add your own from the menu
  or in `turfs.txt`.
- **Run a district**: hold all of its turfs and you get its perk and a better income. The neighbourhood greets you, asks
  favours, fights with you and looks away when the cops ask. It also draws heat, and the old owners want it back.
- **Build out your turfs**: make one rich with plants, labs, machines or servers you put down yourself, and rivals will come for it;
  or give it a service that helps you out, like a clinic or a chop shop. With three security levels, a vault, and a base you put together piece by piece.
- **An unlock board** with eight branches (crew, specialists, weapons, cars, money, services, turfs, style), bought with street cred in any order.
- **Specialists**: people who stay with you get loyal, and can learn a trade: a medic, weapon dealers, a mechanic and more.
  Their trade only counts while they walk with you.
- **Backup**: call a car with your people when a fight goes wrong.
- **Cars**: have one brought round, or buy one for a turf. It waits there for you, and comes back when you lose it or wreck it.
  Everything has four doors, and in a pickup the rest of your crew rides in the bed.
- **Turf wars**: start one in a rival turf. The gang's soldiers come at you in three waves, the last
  with a named lieutenant; every gang has its own strength. Take them all down and the turf is yours. You lose if you die or leave the turf for 20 seconds.
  The police stay out of it while it lasts, and show up afterwards.
- **Your crew**: recruits follow you, ride along in your car, fight in your wars and come back after a restart.
- **Rivals hit back**: raids on your turfs and drive-bys from a car that shoots its way past and runs. Buy intel to be
  warned, and post guards. Your home turf is safe.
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

- GTA VI 1.0.2.1 on PC, through a runner that loads ViceHook. Tested on VODKA.
- [ViceHook](https://github.com/0x000NULL/vicehook) **0.9.0** or newer, installed separately. This mod does not ship
  a `ViceHook.dll`.

## Install

**With [aVIary](https://aviary.at)**, a mod manager for GTA VI: press the button at the top of this page, or look for Vice Wars in the app.

**By hand:** unzip the release into the game's `mods` folder (where `ViceHook.dll` is), so you get:

```
mods/TurfWar.asi
mods/TurfWar/logo.png
```

On the first start the mod writes its settings and data next to it: `TurfWar.ini`, and in `TurfWar/` the files
`gangs.txt`, `gangs/<gang>.ini`, `turfs.txt`, `economy.ini` and `save.ini`. Updates never overwrite them: delete
a file to get the new defaults back.

## Keys

| Key | What it does |
|---|---|
| F11 | Open or close the menu (`[keys] menu` in `TurfWar.ini`, a Windows virtual-key code) |
| Up / Down, Enter, Backspace | Move, choose, close (only while the menu is open) |

F4 to F10 are left alone: ViceMenu, VISE, VODKA and larp use them.

## Playing

- Standing on a turf of your own, the menu key opens that turf: rackets, security, stash, guards and base. Someone waiting
  for you with a favour? Walk up to them and press the same key.
- Standing in a turf shows its owner in the panel on the left. In a rival's turf, open the menu and choose
  **Take over**. The panel shows how many enemies are left and where the nearest one is.
- **Recruit** from the menu (from $300 each, plus a wage). Your rank decides how many you can have: earn street cred by
  winning wars to rank up.
- Your turfs earn money every minute. Walk or drive into one of them to collect it.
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

- Early development: balance is rough (the strongest gang can wipe a starting crew) and numbers will change.
- Tested only on GTA VI 1.0.2.1 with VODKA and ViceHook 0.9.0.
- Most turfs outside Key Lento were placed from map data and have not been visited yet: some may be in an odd spot.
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
