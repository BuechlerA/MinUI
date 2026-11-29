#!/usr/bin/env python3
"""Renders the console silhouettes for the animated MinUI menu.

make-consoles.py <consoles.map> <monochrome svg dir> <out dir> [size]

For each line of consoles.map it renders the RetroArch monochrome SVG with
rsvg-convert, tilts it 8 degrees counter-clockwise and writes <out>/<TAG>.png:
white RGBA, the shape in the alpha channel. MinUI fades it in at runtime.
Runs inside tools/make-consoles.sh's container (rsvg-convert + Pillow).
"""
import os
import subprocess
import sys
import tempfile

from PIL import Image

TILT = 8  # degrees, counter-clockwise (minlaunch draws its art at -8 in SDL terms)


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    map_path, svg_dir, out_dir = sys.argv[1:4]
    size = int(sys.argv[4]) if len(sys.argv) > 4 else 340
    os.makedirs(out_dir, exist_ok=True)
    made, used = 0, set()
    with open(map_path, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            tag, icon = (s.strip() for s in line.split("=", 1))
            svg = os.path.join(svg_dir, icon + ".svg")
            if not os.path.isfile(svg):
                sys.exit(f"missing icon for {tag}: {svg}")
            with tempfile.NamedTemporaryFile(suffix=".png") as tmp:
                subprocess.run(["rsvg-convert", "-w", str(size), "-h", str(size), "-o", tmp.name, svg], check=True)
                img = Image.open(tmp.name).convert("RGBA")
            alpha = img.getchannel("A").rotate(TILT, resample=Image.BICUBIC, expand=True)
            alpha = alpha.crop(alpha.getbbox())  # trim empty margins so placement is predictable
            out = Image.new("RGBA", alpha.size, (255, 255, 255, 0))
            out.putalpha(alpha)
            out.save(os.path.join(out_dir, tag + ".png"), optimize=True)
            used.add(icon)
            made += 1
    with open(os.path.join(out_dir, "LICENSE.txt"), "w", encoding="utf-8") as f:
        f.write(
            "Console silhouettes from RetroArch's \"monochrome\" XMB icon theme,\n"
            "https://github.com/libretro/retroarch-assets (src/xmb/monochrome),\n"
            "licensed under CC BY 4.0: https://creativecommons.org/licenses/by/4.0/\n"
            "Changes: rendered to PNG, tilted 8 degrees, trimmed, renamed after MinUI emulator tags\n"
            "(see tools/consoles.map).\n\nIcons used:\n" + "".join(f"  {i}\n" for i in sorted(used))
        )
    print(f"{made} silhouettes -> {out_dir}")


if __name__ == "__main__":
    main()
