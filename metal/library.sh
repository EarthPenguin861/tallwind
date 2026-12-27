#!/bin/bash
# Compile the translated shaders: metal/library.sh SDK TARGET WORKDIR OUT.metallib
set -euo pipefail; cd "$(dirname "$0")/.."; mkdir -p "$3"; pids=()
for f in metal/shaders/*.metal; do xcrun --sdk "$1" metal -target "$2" -O2 -c "$f" -o "$3/$(basename "$f" .metal).air" & pids+=($!); done
for p in "${pids[@]}"; do wait "$p"; done; xcrun --sdk "$1" metallib "$3"/*.air -o "$4"; ls -l "$4"
