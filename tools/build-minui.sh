#!/bin/sh
# Builds only the launcher, workspace/all/minui/build/miyoomini/minui.elf, in MinUI's
# Miyoo Mini toolchain container (make -f makefile.toolchain PLATFORM=miyoomini sets it up).
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
if ! docker image inspect miyoomini-toolchain >/dev/null 2>&1; then
	make -C "$ROOT" -f makefile.toolchain PLATFORM=miyoomini toolchains/miyoomini-toolchain/.build
fi
docker run --rm -v "$ROOT/workspace":/root/workspace miyoomini-toolchain /bin/bash -c '
	. ~/.bashrc &&
	make -s -C /root/workspace/miyoomini/libmsettings >/dev/null &&
	cd /root/workspace/all/minui && make clean >/dev/null && make'
ls -la "$ROOT/workspace/all/minui/build/miyoomini/minui.elf"
