#!/bin/bash
# Draw fixed views with Metal on a Mac, to compare with the Pi's: metal/mactest.sh
set -euo pipefail; cd "$(dirname "$0")/.."; OUT=build/mactest; mkdir -p "$OUT/obj" "$OUT/bake" "$OUT/assets" "$OUT/pics"; pids=()
CXX=(xcrun --sdk macosx clang++ -target arm64-apple-macos14.0 -std=c++17 -O2 -ffast-math -fno-finite-math-only -Wall -Wno-misleading-indentation)
bash metal/library.sh macosx air64-apple-macos14.0 "$OUT/air" "$OUT/default.metallib" & pids+=($!)
for f in src/*.cpp metal/gl.mm metal/mactest.mm; do "${CXX[@]}" $([[ $f == *.mm ]] && echo -fobjc-arc) -c "$f" -o "$OUT/obj/$(basename "$f").o" & pids+=($!); done
for f in models/*.cpp src/assets.cpp src/actor.cpp; do "${CXX[@]}" -fno-fast-math -c "$f" -o "$OUT/bake/$(basename "$f").o" & pids+=($!); done
for p in "${pids[@]}"; do wait "$p"; done
"${CXX[@]}" "$OUT"/obj/*.o -o "$OUT/mactest" -framework Metal -framework QuartzCore -framework Foundation; "${CXX[@]}" "$OUT"/bake/*.o -o "$OUT/baker"
"$OUT/baker" "$OUT/assets/models.bin"; cp sound/voices.bin "$OUT/assets/"; cp -R sound/music "$OUT/assets/music"
MTL_DEBUG_LAYER=1 MTL_DEBUG_LAYER_ERROR_MODE=nslog MTL_DEBUG_LAYER_WARNING_MODE=nslog "$OUT/mactest" "$OUT/assets" "$OUT/default.metallib" "$OUT/pics" 2>&1 | tee "$OUT/pics/log.txt"
