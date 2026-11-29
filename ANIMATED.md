# Animated MinUI (Miyoo Mini Plus)

MinUI v20251127-1 with an animated menu, ideas from [minlaunch](https://github.com/BuechlerA/minlaunch):

- the selection pill glides and resizes between rows, revealing black text where it covers a row
- the list scrolls smoothly; the pill holds its row while the list moves under it
- rows fade and slide in, one after another, when a folder opens
- a large, faint, tilted console silhouette sits in the bottom-right corner and crossfades when the system changes
  (the selected system in the main list, the selected game's system in Recently Played and Collections)

The code is in `workspace/all/minui/anim.h`, called from the list drawing in `minui.c`. Everything blends in
software onto the 16-bit screen, and rendered text is cached, so rows that only move are not rendered again.

## Build

```sh
tools/make-consoles.sh   # skeleton/SYSTEM/res/consoles/*.png from RetroArch's monochrome icons (Docker)
tools/build-minui.sh     # workspace/all/minui/build/miyoomini/minui.elf (Docker, MinUI's miyoomini toolchain)
tools/preview.sh         # run it on macOS with a mock library (brew install sdl2 sdl2_image sdl2_ttf)
tools/preview.sh record  # play a scripted demo and save every frame to build/preview-frames
```

## Install on the card

| From | To |
|---|---|
| `workspace/all/minui/build/miyoomini/minui.elf` | `/.system/miyoomini/bin/minui.elf` |
| `skeleton/SYSTEM/res/consoles/` | `/.system/res/consoles/` |

Keep the stock launcher as `/.system/miyoomini/bin/minui.elf.stock`. To go back, copy it over `minui.elf`.
A MinUI update (`MinUI.zip`) replaces `.system`, so install again after updating.

Frame timing: create an empty `/.userdata/miyoomini/enable-anim-log` and the launcher appends one line per burst of
animation (a glide, a scroll, a folder opening) to `/.userdata/miyoomini/logs/anim.txt`: frames, duration, average and
max draw time, the longest gap between shown frames, and how many gaps went over 20 ms (missed 60 fps).
Each line is flushed right away; `minui.txt` is not used because MinUI replaces it at every start.

## Credits

Console silhouettes: RetroArch "monochrome" XMB icons, [libretro/retroarch-assets](https://github.com/libretro/retroarch-assets),
CC BY 4.0. See `skeleton/SYSTEM/res/consoles/LICENSE.txt`.
