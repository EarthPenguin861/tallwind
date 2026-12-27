#!/bin/bash
# Build Tallwind.ipa on a Mac with Xcode: tvos/build.sh [build number]
# The result is ad-hoc signed; atvloadly signs it again with your own Apple ID when it installs it.
set -euo pipefail; cd "$(dirname "$0")/.."; N=${1:-1}; OUT=build/tvos; APP=$OUT/Payload/Tallwind.app
rm -rf "$OUT"; mkdir -p "$APP" "$OUT/obj"; SDK=$(xcrun --sdk appletvos --show-sdk-path); CXX=$(xcrun --sdk appletvos -f clang++)
FLAGS=(-target arm64-apple-tvos14.0 -isysroot "$SDK" -std=c++17 -O2 -ffast-math -fno-finite-math-only -Wall -Wno-misleading-indentation); pids=()
for f in src/*.cpp metal/gl.mm tvos/main.mm; do "$CXX" "${FLAGS[@]}" $([[ $f == *.mm ]] && echo -fobjc-arc) -c "$f" -o "$OUT/obj/$(basename "$f").o" & pids+=($!); done
for p in "${pids[@]}"; do wait "$p"; done
"$CXX" -target arm64-apple-tvos14.0 -isysroot "$SDK" "$OUT"/obj/*.o -o "$APP/Tallwind" -framework UIKit -framework Foundation -framework Metal -framework QuartzCore -framework GameController -framework AVFoundation -framework CoreGraphics
bash metal/library.sh appletvos air64-apple-tvos14.0 "$OUT/air" "$APP/default.metallib"
# Sculpt the figures and paint the textures on this Mac; the app only carries the result.
HOST=(xcrun --sdk macosx clang++ -std=c++17 -O2 -Wall -Wno-misleading-indentation); mkdir -p "$OUT/bake"; pids=()
for f in models/*.cpp src/assets.cpp src/actor.cpp; do "${HOST[@]}" -c "$f" -o "$OUT/bake/$(basename "$f").o" & pids+=($!); done
for p in "${pids[@]}"; do wait "$p"; done
"${HOST[@]}" "$OUT"/bake/*.o -o "$OUT/baker"; "$OUT/baker" "$APP/models.bin"; [ "$(stat -f %z "$APP/models.bin")" -gt 5000000 ]
cp sound/voices.bin "$APP/voices.bin"; cp -R sound/music "$APP/music"; cp tvos/Info.plist "$APP/Info.plist"; /usr/libexec/PlistBuddy -c "Set :CFBundleVersion $N" "$APP/Info.plist"
xcrun actool tvos/Assets.xcassets --compile "$APP" --platform appletvos --minimum-deployment-target 14.0 --target-device tv --app-icon "App Icon & Top Shelf Image" --output-partial-info-plist "$OUT/icon.plist" --output-format human-readable-text
/usr/libexec/PlistBuddy -c "Merge $OUT/icon.plist" "$APP/Info.plist"; plutil -convert binary1 "$APP/Info.plist"; printf 'APPL????' > "$APP/PkgInfo"
codesign --force --sign - --timestamp=none "$APP"; codesign --verify --strict "$APP"
(cd "$OUT" && zip -qry ../Tallwind.ipa Payload); ls -l build/Tallwind.ipa
