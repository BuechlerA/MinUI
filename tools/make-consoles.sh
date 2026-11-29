#!/bin/sh
# Builds skeleton/SYSTEM/res/consoles/*.png from RetroArch's monochrome icons.
# Needs Docker. Fetches the icons into toolchains/retroarch-assets on first run.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
ASSETS="$ROOT/toolchains/retroarch-assets"
if [ ! -d "$ASSETS/src/xmb/monochrome" ]; then
	git clone --depth 1 --filter=blob:none --sparse https://github.com/libretro/retroarch-assets.git "$ASSETS"
	git -C "$ASSETS" sparse-checkout set src/xmb/monochrome
fi
rm -rf "$ROOT/skeleton/SYSTEM/res/consoles"
docker run --rm -v "$ROOT":/w -w /w debian:bookworm-slim sh -c '
	apt-get update -qq >/dev/null && apt-get install -y -qq --no-install-recommends librsvg2-bin python3-pil >/dev/null &&
	python3 -I tools/make-consoles.py tools/consoles.map toolchains/retroarch-assets/src/xmb/monochrome skeleton/SYSTEM/res/consoles'
