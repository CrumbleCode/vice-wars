# Third-party material and credits

- `third_party/vicehook-sdk/` is the SDK of ViceHook 0.9.1 (MIT, Ethan Aldrich,
  https://github.com/0x000NULL/vicehook): `LICENSE-vicehook`.
- `third_party/vicehook-sdk/inc/natives.h` is adapted by ViceHook from the GTA VI NativeDB of ScriptHook VI
  (https://github.com/modpapi/scripthook-vi), CC BY 4.0: `LICENSE-nativedb`.
- The map-circle blip natives and their arguments, and how a bone is asked for, follow Leonida Undead (MIT, ssyst3mfr,
  https://github.com/ssyst3mfr/leonida-undead).
- Ped deletion, combat settings, blip styles, the crew's side-keeping and follow task, the combat attribute ids of this
  game build (Kerosene's `builds/b1794606036.h`) and the wanted-level handling follow Kerosene (MIT, ACDevkit,
  https://github.com/ACDevkit/Kerosene) and Leonida Undead.
- How the crew fights (combat style, attribute and float values) follows Kerosene Bodyguards Plus (MIT, Copyright (c) 2026 atatotata;
  parts Copyright (c) 2026 ACDevkit and the Kerosene contributors).
- The car autopilot, a fallback for drive-by cars, follows VISE Street Scene (MIT, null-pointer-it), with call ids from
  VISE (MIT, letilav0).
- Your own words on a map icon (`src/labels.h`): how a game text is found and lent follows VISE (MIT, letilav0), with its byte patterns.
  Our words on the game's interaction prompts (`labels::promptWords`) follow VISE's `_SET_INTERACTION_PROMPT_TEXT` (MIT,
  letilav0; added in VISE by keiranross, PR #19): its code patterns from `profiles/1.0.2.1.json` and the way it is called.
- Talking to the people at the shops (`src/shopkeep.h`): how the game's prompt is put on a person and its list is filled and
  read (the call ids and their arguments) follows ViceNet's `plugin/src/vicenet.cpp` (MIT, Copyright (c) 2026 the ViceNet
  contributors, https://github.com/trevaun23/ViceNET). The labels lent for the list's words are from the same list.
- The crew fighting the police with you (`src/law.h`): the police's relationship group, and that the two groups have to hate
  each other before the game's fight AI opens fire, are as ViceNet found them (MIT, `plugin/src/vicenet.cpp`, 2.1.43).
- Weapons under VISE's own ViceHook (`giveGun` in `src/turfwar.cpp`) are given through VISE's `_GIVE_ITEM_TO_PED` native (MIT,
  letilav0), called the way its Luau cookbook describes.
- The map in our own colours (`src/overlay.h`) uses VISE's game UI table (map styles, sprites, filter rows and text keys).
  Its headers are in `third_party/vise/` unchanged (MIT, Copyright (c) 2026 letilav0, https://github.com/letilav0/VISE; the
  licence is next to them). The badges are drawn by Vice Wars itself.
- The Vice Wars logo (`assets/logo.png`, `design/logo/`) is the project's own.
- The default turf positions are district centres computed from "GTA VI Landmarks Data" (CC BY 4.0, gtadb.org and
  contributors, https://map.gtadb.org), as reformatted in Kerosene's `data/locations.txt`.
- The list of people near the player (a native that hands back a managed array) is read the way Kerosene reads it (MIT, ACDevkit).
- Names and sizes of the props used for rackets, base pieces and landmarks come from IMZMapEditor (MIT, TheImZguy).
- The turfs and districts of 0.6 (`src/turfs_default.h`, made by `tools/make_turfs.py`) are placed around positions from the same
  "GTA VI Landmarks Data" (CC BY 4.0). Their sizes and owners, and the district perks, are ours.
- The map of 0.8 (`tools/make_turfs.py`) and what stands on every turf (`tools/turf_profiles.py`, made by `tools/profile_turfs.py`)
  come from "GTA VI Landmarks Data" (map/data/6, CC BY 4.0, gtadb.org and contributors, https://map.gtadb.org,
  https://creativecommons.org/licenses/by/4.0/). Changed: the places are grouped into turfs and sorted into kinds by their tags and
  names; the turf types, the rackets that fit, the stars and the descriptions are ours, in our own words. The places' own names are
  not in the mod.
- How the medic's Zombix gets into your pockets (`src/pocket.h`: the addresses, their first bytes and the call) follows Kerosene's
  `src/wallet.cpp` (MIT, Copyright (c) 2026 ACDevkit and the Kerosene contributors).
- The scenarios a medic kneels with come from Kerosene's list of animations (MIT, ACDevkit).
- How a car gets its paint (`src/paint.h`: the natives, the game's list of car parts and the addresses) follows Kerosene's
  `src/vehmods.cpp` and `src/vehcustom.cpp` (MIT, ACDevkit and contributors; the list of paints by Marek-Codex, on research by
  letilav0/VISE, MIT).
- The model names of the cars, and the list in the showroom (`src/allcars.h`), come from Kerosene's `data/vehicles.txt` (MIT, ACDevkit).
- The list of gang models and the model-key hash come from ViceHook (`menu/spawnlist.h`, `tools/spawnlist.py`).

No game code or game data is included. GTA VI is a trademark of its owners; this project is not affiliated with them.
