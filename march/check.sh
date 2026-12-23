#!/bin/bash
# codecinema check: compiles every example, renders one still each at 270x480, compares 1 thread
# with 4 threads byte for byte, and fails on any ray that is not a finite number. Under a minute on a quiet machine.
#   bash march/check.sh [KEEP_DIR]      KEEP_DIR gets the stills (.ppm)
cd "$(dirname "$0")" || exit 1
CXX=${CODECINEMA_CXX:-clang++-18}; D=$(mktemp -d); trap 'rm -rf "$D"' EXIT; FAIL=0; T0=$(date +%s)
build() { nice -n 15 "$CXX" -std=c++20 -O3 -march=native -pthread -I . -I examples "examples/$1.cpp" -o "$D/$1" 2> "$D/$1.log" || echo "$1" >> "$D/broken"; }
export -f build; export CXX D
ls examples/*.cpp | xargs -n1 basename -s .cpp | xargs -P 2 -I{} bash -c 'build {}'
for f in examples/*.cpp; do
    n=$(basename "$f" .cpp); fr=$(sed -n 's/^\/\/ STILL \([0-9]*\).*/\1/p' "$f"); fr=${fr:-45}; mkdir -p "$D/a" "$D/b"
    if [ ! -x "$D/$n" ]; then echo "FAIL $n does not compile"; head -5 "$D/$n.log"; FAIL=1; continue; fi
    CODECINEMA_THREADS=1 nice -n 15 "$D/$n" "$fr" "$fr" 270 480 30 "$D/a" 2> "$D/$n.err"; CODECINEMA_THREADS=4 nice -n 15 "$D/$n" "$fr" "$fr" 270 480 30 "$D/b" 2>> "$D/$n.err"
    o=$(printf 'f%05d.ppm' "$fr"); r=ok
    cmp -s "$D/a/$o" "$D/b/$o" || { r="FAIL 1 and 4 threads differ"; FAIL=1; }
    [ -s "$D/$n.err" ] && { r="FAIL $(head -1 "$D/$n.err")"; FAIL=1; }
    [ "$(stat -c %s "$D/a/$o" 2>/dev/null)" = 388815 ] || { r="FAIL no picture"; FAIL=1; }
    [ -n "$1" ] && mkdir -p "$1" && cp "$D/a/$o" "$1/$n.ppm"
    echo "$r $n"
done
echo "$(( $(date +%s) - T0 )) s"; exit $FAIL
