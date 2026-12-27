# Persona 4 Golden Dual

A second-screen companion for **Persona 4 Golden** on [Eden Duo](https://github.com/igawa6/eden-duo).
On dual-screen handhelds such as the AYN Thor it makes the game play like a DS game (bottom screen 1240x1080).

| | |
|---|---|
| Title ID | `010062B01525C000` |
| Game version | update v0.2.0, build `66B2B6D53549A636` (the only build it accepts) |
| Companion | 0.12.18, `min_runtime` 22, native module (`android-arm64-v8a`, `linux-x86_64`) |
| Status | early; see [Testing](#testing) |

## What the bottom screen shows

- **Today:** date, weather, level, HP/SP, money and where you are
- **Weather:** the forecast for the coming days
- **Persona:** your Personas; the chosen one with its picture, stats, strong and weak sides, skills and what they cost
- **Dungeon map:** drawn with the game's own room pictures; grows as you explore, with enemies, doors, stairs and chests on the
  part you have explored
- **Battle:** the next seven turns, the enemy affinities you have discovered and which skill to use; the enemies from left to right
  as they stand, with raised and lowered At/Df/Hit, who is down, and what protects them (guarding, element walls, reflecting
  shields, charges); before you change Persona, every skill the one at the cursor has, with cost and a tag on what hits a
  weakness (tap to look, tap again to change); tap to pick commands, skills, items and targets, and to answer
  the All-Out Attack, follow-up and escape questions
- **Level-up with eight skills:** the new skill and the old ones, with what each does; tap the one to forget
- **After a battle:** everyone's level, HP and SP, the EXP they gain and what is left to the next level, and the same for your
  Personas, while the top screen shows the Result
- **All-Out Attack:** what lies behind the top screen's portraits runs on through the bottom screen
- **Conversations:** who speaks, the words and the answers to choose from; tap to go on or to answer
- **Cards after a battle:** when the cursor is on a Persona card, that Persona's level, stats, affinities and skills
- **Quests** (pause menu): the game's list, new and finished ones marked, and what the chosen one is about; a tap picks one
- **System** (pause menu): its entries, by touch
- **Velvet Room:** its menus and the fusion cards by touch, next to the Personas you carry; the Persona you point at in a fusion list, the fusion search or the compendium: picture, stats, affinities and
  skills. The lists themselves stay on the top screen; Personas the compendium keeps as ?? stay ?? here
- **Saving and loading:** the list of saved games, by touch; the game still asks before it loads or saves
- **Shops:** all six (weapons, medicine, books, produce, trades, clothes) have a page in the look of their own screen: goods, prices,
  how many you own, the game's line about the item, and for equipment who can wear it and what changes. Tap a row to see
  it, tap it again to take it; the game still asks before it buys or sells
- **Quick travel:** its places, by touch, and the map of the town with every place you can go to
- **Pause menu:** its entries, by touch, and its coloured stripes, which sweep in and out in step with the top screen
- **Social Link rank-up:** the Arcana, its new rank and your Personas of it, with the same white flash as the top screen
- **Skill, Item, Equip, Persona, Status and Social Link pages:** more about what the cursor is on: what a skill or item does,
  everything someone wears and what a change would bring, a Persona's stats, affinities and
  skills, or your Personas of a Social Link's Arcana. The lists themselves stay on the top screen
- **Between scenes:** title menu, loading and calendar pages; the bottom screen fades with the top one, and the tunnel into
  a dungeon goes on down here

What the bottom screen shows is no longer drawn on the top screen. While people talk, the top
screen is left to the scene. Help boxes and notes nobody says in a dungeon stay on the top screen. Without a second screen the game draws everything
on top as usual.

## Screenshots

Taken on PC with 0.11.1, the item page with 0.12.0, the battle with 0.11.2, before the lists got their present look; the conversation is from 0.7.2. In battle only the bottom screen is shown, to avoid spoilers.

<p align="center">
  <img src="docs/screenshots/screens-today.webp" width="49%" alt="Date, weather, level, HP, SP, money and place">
  <img src="docs/screenshots/screens-weather.webp" width="49%" alt="Weather forecast">
  <img src="docs/screenshots/screens-shop.webp" width="49%" alt="The medicine shop above, its goods and prices below">
  <img src="docs/screenshots/screens-velvet-room.webp" width="49%" alt="The compendium above, the chosen Persona's picture, stats, affinities and skills below">
  <img src="docs/screenshots/screens-conversation.webp" width="49%" alt="The scene on the top screen; the speaker, the question and its answers on the bottom one">
  <img src="docs/screenshots/screens-pause-menu.webp" width="49%" alt="The pause menu's entries on the bottom screen, its stripes on both">
  <img src="docs/screenshots/screens-item.webp" width="49%" alt="The item list above; what the chosen item does below">
  <img src="docs/screenshots/screens-battle.webp" width="49%" alt="Turn order, enemy affinities and the command buttons">
</p>

## Install

1. Download the `.dsmod.zip` from [Releases](https://github.com/hasan-ege/persona-4-golden-dual/releases) to your device.
2. Close the game. In Eden Duo, long-press it → **Add-ons** → **Install** → **Dual screen mods** → pick the file.
3. Start the game.

You need your own copy of the game with the v0.2.0 update.

## What it changes in the game

**This companion changes your game.** When the game loads it patches the game's code in memory, so that the top screen
stops drawing what the bottom screen shows. When you tap, it moves the game's menu cursor and presses the game's buttons
for you, in battles, conversations, shops, the pause menu and quick travel. It does not edit your save, but what you do by touch counts like
any other play and is saved the next time you save. Keep a backup of your save.

## How it works

- A native module reads the game's memory. It writes to its own mailbox and to the game's menu cursors
  (in a shop also how many you want).
- A tap puts the game's own cursor on the entry and presses A for you, so the game does the rest itself.
- A load plan (61 hooks) stops the top screen from drawing what the bottom screen shows. If the module stops, a
  countdown runs out and the game draws everything again.

## Testing

- **PC (Eden Duo, Linux):** 0.12.18 on the skill page in battle, by touch. 0.12.17 in battles with two party members, on the skill and Persona pages, and on the Skill and Item pages in a dungeon. 0.12.16 on the Quest page: both ends of the list, by touch, and recorded at 60 fps while it opens and closes. 0.12.15 on the title, skipped to in haste, and during the opening film. 0.12.14 recorded at 60 fps on the title, in the pause menu, on the way into a battle, in an All-Out Attack with two members and at the end of a battle with the HP panel hidden, as in a boss fight. 0.12.13 in a battle: skills and items aimed at one enemy, all enemies, one ally and the whole party, a full round of turns and the way in, recorded at 60 fps. 0.12.12 with the transitions between screens, recorded at 60 fps: opening film, title, save list, places in town, the way into a battle and its results. 0.12.11 with the item list in battle, items added by Golden among them. 0.12.10 from the first logo to the title and into a save. 0.12.9 in battle, frame by frame while its menus open and close, and three minutes of random taps. 0.12.8 with the highest values the game allows (level 99, 999 HP and SP, 9,999,999 yen) on the day page, in the pause menu, in the medicine shop and in battle, and at the end of a battle. 0.12.7 with seven and with twelve Personas, in battle, on the day page and in the Velvet Room. 0.12.6 in three battles (your turn, a turn of Chie's, after changing Persona). 0.12.5 in all eight pages of the pause menu, opening and closing. 0.12.4 with the fusion cards by touch and in the clothes shop. 0.12.3 during a Social Link rank-up (started by a test tool, not by a story scene). 0.12.2 in the Velvet Room's menus by touch, on the Quest page, in the book and trade shops. 0.12.1 in battles with two party members: the All-Out Attack and escape questions and a level-up with eight skills, by touch. 0.12.0 on the map of the town, in the six pages behind the pause menu's entries, in the weapon
  shop, the Velvet Room and in a battle with two party members. 0.11.4 from the title into the saved games, back, and into the game, compared with the top screen frame by
  frame, on the day pages, on a dungeon floor and by touch in a battle. 0.11.3 changing Persona in battle. 0.11.2 in battles, alone and with three party members. 0.11.1 in the medicine shop. 0.11.0 in the produce, trade and clothes shops, the Velvet Room (fusion search, two and three Persona fusion,
  compendium), the list of saved games and the card selection. 0.10.0 on dungeon floors, in battles and on the Result screen, and in the pages of the pause menu; the
  Result page with four party members only with their data filled in by hand. 0.9.1 opening and closing the pause menu, compared with the top screen frame by frame. 0.9.0 in
  the three shops. 0.8.0 on the way into a dungeon and in battles with two party
  members, including the All-Out Attack and changing Persona. Conversations, choices and the pause menu were gone through
  in 0.7. A boss conversation has not been seen since 0.8.0 put it on the bottom screen.
- **AYN Thor:** up to 0.7.2, in conversations and in battles with a party, a boss among them. 0.9.0 on the day page and
  in the pause menu, with the game at 60 fps. 0.12.15 in Eden Duo 1.4.2, played from the title through
  school, town, conversations and the way into the TV, and in all eight pages of the pause menu; no dungeon and no battle. The bottom
  screen ran at 57 to 60 fps, but fell to 50 to 56 for 5 to 7 seconds about every 40 (its 60 Hz and the game's drift apart). The figures
  given here before for Eden Duo may have been the top screen's. 0.12.9 on the day page: about 28.6 fps in Peanuts Native 0.2.2.1,
  which refreshes the second screen on a 33 ms timer ([issue](https://github.com/igawa6/peanuts-native/issues/4052)).
  In Peanuts also the weather and Persona tabs, by touch. The other pages have not been measured there.

## Known limits

- The settings and difficulty pages, fishing and other minigames are on the top screen only.
- In the Velvet Room the lists of skill cards stay on the top screen; the bottom one shows your Personas meanwhile.
- The navigator's comments, 1 MORE and help boxes are on the top screen only.
- On story days the weather may differ from the forecast.
- Made for the English game text; other languages fall back to generic names.

## Build

On Linux you need `git cmake ninja python3` and a C++20 compiler, and NDK r28c for the Android module:

```bash
NDK=/path/to/android-ndk-r28c ./build.sh
```

- `overlay/`: the sources added on top of eden-duo-companions, and a small patch to it
- `tools/make_manifest.py`: writes the page layout (`manifest.json`)
- `tools/make_load_plan.py`: writes the top screen hooks (`load-plan.json`); needs the game's decompressed `main` at
  `dump/update/main.img` and `$NDK`

The output of both tools is already in `overlay/packages/`.

## License and credits

GPL-3.0-or-later. Built on [igawa6/eden-duo-companions](https://github.com/igawa6/eden-duo-companions) and reuses its
Persona 3 Portable and Persona 5 Royal code.

Apart from the screenshots, the repository contains no game art, and no fonts, audio, keys or saves: art and the font are read from your own copy of the
game at runtime. Not affiliated with Atlus or SEGA.
