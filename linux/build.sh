#!/bin/bash
# Build the Linux playtester, recompiling only what changed: linux/build.sh
set -e; cd "$(dirname "$0")/.."; mkdir -p build; pids=()
for f in src/*.cpp linux/main.cpp; do o=build/$(basename $f .cpp).o
  if [ ! -f $o ] || [ -n "$(find $f src/*.h -newer $o | head -1)" ]; then g++ -std=c++17 -O2 -Wall -Wno-misleading-indentation -Ilinux/include -c $f -o $o & pids+=($!); fi
  while [ "$(jobs -rp | wc -l)" -ge 3 ]; do sleep .1; done
done
for p in "${pids[@]}"; do wait $p; done
g++ build/*.o -pthread -o build/tallwind -l:libEGL.so.1 -l:libGLESv2.so.2
# Models and textures are baked once, and again whenever their code changes.
[ -n "$NOBAKE" ] && exit 0
if [ ! -f build/models.bin ] || [ -n "$(find models src/assets.* src/actor.* -newer build/models.bin | head -1)" ]; then mkdir -p build/models; pids=()
  for f in models/*.cpp src/assets.cpp src/actor.cpp; do o=build/models/$(basename "$f" .cpp).o; if [ ! -f "$o" ] || [ -n "$(find "$f" models/*.h src/*.h -newer "$o" | head -1)" ]; then g++ -std=c++17 -O2 -Wall -Wno-misleading-indentation -c "$f" -o "$o" & pids+=($!); fi; done; for p in "${pids[@]}"; do wait "$p"; done
  g++ -pthread build/models/*.o -o build/bake && build/bake build/models.bin > build/bake.txt; fi
