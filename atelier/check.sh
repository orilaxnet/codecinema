#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 orilaxnet. See LICENSE.
# check.sh - 1. builds everything; 2. stores the soft light of the small stills and drapes the people of the painting, once (kept in cache/);
# 3. draws one small still of each example with 1 and with 4 threads: same bytes? no value that is not finite? Also: is the light the same with
# 1 and 4 threads, are faces, feet and hands of people right, does every call of the manual exist, is the scene printed in the manual the one in examples/, is the list of marks written.
# NOBUILD=1: test the programs that are in bin/ (for a machine without a compiler).
cd "$(dirname "$0")"; set -o pipefail; bad=0; d=$(mktemp -d); trap 'rm -rf "$d"' EXIT; t0=$SECONDS; fault() { echo "FAULT: $*"; bad=1; }
if [ -n "$NOBUILD" ]; then echo "NOT BUILT, testing what is in bin/"; else make -s all bin/every_call bin/measure bin/hands bin/moves || { echo "FAULT: does not build"; exit 1; }; echo "built, $((SECONDS - t0)) s"; fi
draw() { local n=$1 t=$2 th=$3 out=$4; shift 4; "bin/$n" --draft --size 180x320 --still "$t" --threads "$th" --again --out "$d/$out" "$@" > "$d/$out.log" 2>&1 || { fault "$n with $th thread(s)"; tail -n 3 "$d/$out.log"; }; }
same() { ls "$1"/*.png > /dev/null 2>&1 && diff -r "$1" "$2" > /dev/null; }
quick() { mkdir -p "$d/p$1/out"; ln -sfn "$PWD/cache" "$d/p$1/cache"; local b=$PWD/bin/painting; (cd "$d/p$1" && THREADS=$1 "$b" quick > log 2>&1) || { fault "painting with $1 thread(s)"; tail -n 3 "$d/p$1/log"; }; }
scenes=("machine 2" "arch 3" "beam 4.8" "wall 0.3" "people 5.0")

t1=$SECONDS; mkdir -p cache; quick 4; echo "people of the painting ready, $((SECONDS - t1)) s"
if [ ! -f cache/painting.rgb ] || [ ! -f cache/painting.h ]; then s0=$SECONDS; THREADS=4 bin/painting > "$d/painting.log" 2>&1 || { fault "painting"; tail -n 3 "$d/painting.log"; }; echo "painting for the wall made, $((SECONDS - s0)) s"; fi
for s in "${scenes[@]}"; do set -- $s; s0=$SECONDS; draw $1 $2 4 $1.4; echo "$1: light ready, first still drawn, $((SECONDS - s0)) s"; done
echo "all that is made once: $((SECONDS - t1)) s"

t1=$SECONDS
awk '/^```cpp/ {on = 1; next} /^```/ {if (on) exit} on' MANUAL.md | diff -q - <(grep -v -E '^// (SPDX|Copyright)' examples/first.cpp) > /dev/null && echo "manual: its scene is examples/first.cpp" || fault "the scene in MANUAL.md is not examples/first.cpp"
draw first 1 1 f1 --cache "$d/c1"; draw first 1 4 f4 --cache "$d/c4"
same "$d/f1" "$d/f4" && diff -r "$d/c1" "$d/c4" > /dev/null && echo "first: light and picture the same with 1 and 4 threads" || fault "first differs between 1 and 4 threads"
printf '0 .2 one\n.2 .4 two\n' > "$d/voice.txt"; draw every_call .3 1 e1 --cache "$d/e" --voice "$d/voice.txt"; draw every_call .3 4 e4 --cache "$d/e" --voice "$d/voice.txt"
same "$d/e1" "$d/e4" && echo "every call of the manual: the same with 1 and 4 threads" || fault "every_call differs between 1 and 4 threads, or drew nothing"
for s in "${scenes[@]}"; do set -- $s; s0=$SECONDS; draw $1 $2 1 $1.1; same "$d/$1.1" "$d/$1.4" && echo "$1: the same with 1 and 4 threads, $((SECONDS - s0)) s" || fault "$1 differs between 1 and 4 threads, or drew nothing"; done
quick 1; cmp -s "$d/p1/out/stage.png" "$d/p4/out/stage.png" && echo "painting: its stage the same with 1 and 4 threads" || fault "painting differs between 1 and 4 threads"
bin/measure > "$d/measure.txt" && echo "people: eight faces within human proportions" || { fault "proportions of faces"; cat "$d/measure.txt"; }
bin/moves --slide > "$d/slide.txt" && echo "people: planted feet do not slide" || { fault "feet slide"; cat "$d/slide.txt"; }
bin/hands --size 48x48 --looks 1 0 --threads 4 --still 4 5 6 7 8 --out "$d/hands" --cache "$d/hc" > "$d/hands.txt" 2>&1; sed -n 's/.*deepest point *\([0-9.]*\) mm.*/\1/p' "$d/hands.txt" | awk '{n++; if ($1 + 0 >= 2) bad = 1} END {exit !(n >= 5 && !bad)}' && echo "people: hands go less than 2 mm into what they hold" || { fault "hands"; grep deepest "$d/hands.txt"; }
bin/first --list --out "$d/l" > /dev/null 2>&1; [ "$(grep -c '^cut' "$d/l/first.marks")" = 2 ] && echo "list: both cuts found" || fault "list of marks"
if ls lib/oidn/ok-* > /dev/null 2>&1; then for s in "people 5.0" "arch 3"; do set -- $s; for n in 1 4; do bin/$1 --size 180x320 --still $2 --looks 2 6 --denoise --round-hair --threads $n --again --out "$d/dn$n" --cache "$d/dc" > "$d/dn$n.log" 2>&1 || { fault "--denoise with $n thread(s)"; tail -n 3 "$d/dn$n.log"; }; done; done; same "$d/dn1" "$d/dn4" && echo "denoiser: the same with 1 and 4 threads" || fault "--denoise differs between 1 and 4 threads"; else echo "denoiser: not fetched (./libs.sh), not tested"; fi
grep -l "not finite" "$d"/*.log 2> /dev/null && fault "values that are not finite"
echo "stills: $((SECONDS - t1)) s"; [ $bad = 0 ] && echo "ALL GOOD" || echo "NOT GOOD"; exit $bad
