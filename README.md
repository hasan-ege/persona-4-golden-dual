# Persona 4 Golden Dual

A second-screen companion for **Persona 4 Golden** on [Eden Duo](https://github.com/igawa6/eden-duo).
On dual-screen handhelds such as the AYN Thor it makes the game play like a DS game (bottom screen 1240x1080).

| | |
|---|---|
| Title ID | `010062B01525C000` |
| Game version | update v0.2.0, build `66B2B6D53549A636` (the only build it accepts) |
| Companion | 0.3.1, `min_runtime` 22, native module (`android-arm64-v8a`, `linux-x86_64`) |
| Status | early; see [Testing](#testing) |

## What the bottom screen shows

- **Today:** date, weather, level, HP/SP, money and where you are
- **Weather:** the forecast for the coming days
- **Persona:** your Personas and their skills
- **Dungeon map:** grows as you explore, with enemies, chests and stairs
- **Battle:** turn order, the enemy affinities you have discovered and which skill to use; tap to pick commands,
  skills, Personas and targets
- **Choices:** tap conversation options and the quick travel menu

What the bottom screen shows is no longer drawn on the top screen. Without a second screen the game draws everything
on top as usual.

## Screenshots

Top screen on the left, bottom screen on the right. Taken on PC from 0.4.0, which is still being tested on the
AYN Thor; the download below is 0.3.1 and looks flatter, without the title and loading pages.

| Title menu | Loading |
|---|---|
| ![Title menu on the bottom screen](docs/screenshots/title.jpg) | ![Loading page](docs/screenshots/loading.jpg) |
| **Today** | **Weather** |
| ![Date, weather, level, HP, SP, money and place](docs/screenshots/today.jpg) | ![Weather forecast](docs/screenshots/weather.jpg) |

Battle commands (lower half of the bottom screen):

<img src="docs/screenshots/battle-commands.jpg" alt="Battle command buttons" width="560">

## Install

1. Download [`package/010062B01525C000.dsmod.zip`](package/010062B01525C000.dsmod.zip) to your device.
2. Close the game. In Eden Duo, long-press it → **Add-ons** → **Install** → **Dual screen mods** → pick the file.
3. Start the game.

You need your own copy of the game with the v0.2.0 update.

## How it works

- A native module reads the game's memory. It writes only to its own mailbox, never to game data or saves.
- A tap becomes the game's own button presses: the module walks the game's cursor to the entry and confirms it.
- A load plan (24 hooks) stops the top screen from drawing what the bottom screen shows. If the module stops, a
  countdown runs out and the game draws everything again.

## Testing

- **PC (Eden Duo, Linux):** conversation choices, quick travel, dungeon map and full battle turns by touch.
- **AYN Thor:** 0.3.0 runs at 60 FPS outside battle, with the date and choices on the bottom screen. 0.3.1 fixes the
  choice box flashing on the top screen and has not been run on the Thor yet; neither have battles and dungeons.

## Known limits

- In battle, the item list, tactics and skills aimed at an ally are still chosen on the top screen.
- Commands and skills you cannot use right now are not greyed out.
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
Persona 3 Portable and Persona 5 Royal code. Made with AI assistance (Claude Code).

Apart from the screenshots, the repository contains no game art, and no fonts, audio, keys or saves: art and the font are read from your own copy of the
game at runtime. Not affiliated with Atlus or SEGA.
