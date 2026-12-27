#!/bin/sh
# Every test of the core but the slow ones, in parallel (Git Bash, after cmake --build --preset unreal):
#   sh tools/pruebas_portatil.sh
# galsim_tests goes in pieces (its long cases, 271 to 440, two by two and first) next to the rest of ctest.
# The slow ones measure time, so alone and afterwards: ctest --preset unreal -L lento.
cd "$(dirname "$0")/.." || exit 1
CTEST=$(command -v ctest || ls -d /c/Program\ Files/Microsoft\ Visual\ Studio/*/*/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe | head -1)
TESTS="$PWD/build/unreal/sim/Release/galsim_tests.exe"
OUT="$PWD/build/unreal/trozos"
mkdir -p "$OUT" && rm -f "$OUT"/*.txt "$OUT"/fallos.log
export TESTS OUT
COUNT=$("$TESTS" -c | grep -o '[0-9]*' | tail -1)
{ seq 271 2 440 | sed 's/$/ 1/'; { seq 1 10 270; seq 441 10 "$COUNT"; } | sed 's/$/ 9/'; } |
	(cd build/unreal/sim && xargs -P 7 -n 2 sh -c '"$TESTS" -first=$0 -last=$(($0 + $1)) > "$OUT/$0.txt" 2>&1 || echo "FALLA el trozo $0"') > "$OUT/fallos.log" &
"$CTEST" --preset unreal -LE lento -E '^galsim_tests$' -j 4 2>&1 | grep -E "tests passed|Failed|Not Run|\*\*\*"
wait
cat "$OUT/fallos.log"
GOOD=$(grep -l "Status: SUCCESS" "$OUT"/*.txt | wc -l)
ALL=$(ls "$OUT"/*.txt | wc -l)
echo "galsim_tests: $COUNT casos, $GOOD de $ALL trozos bien"
[ "$GOOD" = "$ALL" ] && [ ! -s "$OUT/fallos.log" ]
