# MinUI, animated (Miyoo Mini Plus)

A fork of [MinUI](https://github.com/shauninman/MinUI) v20251127-1 with an animated menu, for the Miyoo Mini Plus.
Everything else is stock MinUI. Ideas from [minlaunch](https://github.com/BuechlerA/minlaunch).

<img src="github/animated-demo.gif" width=480 alt="The animated menu: the pill glides between rows, the list scrolls smoothly, rows slide in and console silhouettes crossfade" />

<img src="github/animated-main.png" width=240 alt="Main list with the Game Boy Advance silhouette" /> <img src="github/animated-glide.png" width=240 alt="The pill mid-glide between two rows" /> <img src="github/animated-games.png" width=240 alt="A scrolled game list" />

*Recorded from the macOS preview with a mock library.*

## What's animated

- **Gliding pill:** the selection pill slides and resizes between rows. Where it covers a row, that part of the text turns black.
- **Smooth scrolling:** the list glides past the 6 visible rows. The pill holds its row while the list moves under it,
  and rows leaving the top or bottom fade out.
- **Rows slide in:** opening or leaving a folder fades the rows in one after another. The pill slides in with its row.
- **Console silhouette:** a large, faint, tilted console sits in the bottom-right corner and crossfades and slides when
  the system changes. It follows the selected system in the main list and the selected game's system in Recently
  Played and Collections. Tools, Recently Played and Collections have their own icons. It's hidden when a game has box art.

**Status:** runs on the Miyoo Mini Plus. Frame timings on the device are still being measured (see [Frame timing](#frame-timing)).
Other MinUI devices aren't tested.

## Install

You need a card that already runs MinUI v20251127-1 and a build of this fork (see [Build](#build)).

| Copy | To the card |
|---|---|
| `workspace/all/minui/build/miyoomini/minui.elf` | `/.system/miyoomini/bin/minui.elf` |
| `skeleton/SYSTEM/res/consoles/` | `/.system/res/consoles/` |

1. Before replacing it, rename the card's original `minui.elf` to `minui.elf.stock`.
2. To go back to stock MinUI, copy `minui.elf.stock` over `minui.elf`.
3. A MinUI update (`MinUI.zip`) replaces `.system`, so copy both again after updating.

## Build

```sh
tools/make-consoles.sh   # skeleton/SYSTEM/res/consoles/*.png from RetroArch's monochrome icons (Docker)
tools/build-minui.sh     # workspace/all/minui/build/miyoomini/minui.elf (Docker, MinUI's miyoomini toolchain)
tools/preview.sh         # run the launcher on macOS with a mock library
tools/preview.sh record  # play a scripted demo and save every frame to build/preview-frames
```

- `build-minui.sh` builds only the launcher, in MinUI's [union-miyoomini-toolchain](https://github.com/shauninman/union-miyoomini-toolchain)
  container. The first run sets up the toolchain image.
- `preview.sh` needs `brew install sdl2 sdl2_image sdl2_ttf`. In the preview, the arrow keys move, S is A and A is B.
  `MINUI_SCRIPT` replays key presses by frame number (see `workspace/macos/platform/platform.c`).

## How it works

- `workspace/all/minui/anim.h` has the easing, the glide state, a cache of rendered text (so rows that only move aren't
  rendered again) and alpha blending onto MinUI's 16-bit screen. It works the same with SDL 1.2 on the device and
  SDL 2 in the macOS preview.
- `workspace/all/minui/minui.c` draws the list in two passes: every row in white, then the pill, then the rows it covers
  again in black, clipped to the pill. The menu keeps redrawing until everything has settled, so box art is loaded once
  per game instead of every frame.
- The silhouettes come from `tools/consoles.map`, which maps MinUI emulator tags (`GB`, `SFC`, `PS`…) to RetroArch
  icon names. `tools/make-consoles.py` renders, tilts and trims them. The launcher loads each one on first use.

## Frame timing

Create an empty file `/.userdata/miyoomini/enable-anim-log`. The launcher then appends one line per burst of animation
(a glide, a scroll, a folder opening) to `/.userdata/miyoomini/logs/anim.txt`:

```
01:21:53  main list   54 frames /  423 ms  draw avg  0.5 max   2 ms  gap max   9 ms  late 0
```

- **draw:** the work per frame before it's shown.
- **gap max:** the longest pause between two frames on screen.
- **late:** how many pauses went over 20 ms, i.e. frames that missed 60 fps.

Each line is written straight away. The log doesn't use `minui.txt`, because MinUI replaces that file every time it starts.

## About MinUI

MinUI is Shaun Inman's focused launcher and libretro frontend for retro handhelds: simple launcher, simple SD card,
no settings, save states and resume built in. For its features, supported devices, releases and documentation, see
[shauninman/MinUI](https://github.com/shauninman/MinUI) and the README in each release zip.

## Credits

- [MinUI](https://github.com/shauninman/MinUI) by Shaun Inman.
- Console silhouettes: RetroArch's "monochrome" XMB icons from
  [libretro/retroarch-assets](https://github.com/libretro/retroarch-assets), CC BY 4.0.
  See `skeleton/SYSTEM/res/consoles/LICENSE.txt`.
