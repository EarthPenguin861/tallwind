#!/bin/bash
# Rebuild, then let the bot play the given modes in parallel without drawing: linux/play.sh SECONDS MODE...
cd "$(dirname "$0")/.."; linux/build.sh > build/log.txt 2>&1 || { grep -E 'error|undefined' build/log.txt | head -20; exit 1; }
grep -E 'warning' build/log.txt | head; s=$1; shift; printf '%s\n' "$@" | xargs -P 4 -I{} timeout 50 build/tallwind {} $s . x 2>/dev/null | cut -c1-330
