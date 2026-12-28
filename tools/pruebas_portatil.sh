#!/bin/sh
# Every test of the core but the slow ones, in parallel (Git Bash, after cmake --build --preset unreal):
#   sh tools/pruebas_portatil.sh
# galsim_tests comes in 48 pieces in ctest itself (ADR 0096), seven at a time on this laptop.
# The slow ones measure time, so alone and afterwards: ctest --preset unreal -L lento.
cd "$(dirname "$0")/.." || exit 1
CTEST=$(command -v ctest || ls -d /c/Program\ Files/Microsoft\ Visual\ Studio/*/*/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe | head -1)
OUT=$("$CTEST" --preset unreal -LE lento -j 7 2>&1)
GOOD=$?
echo "$OUT" | grep -E "tests passed|Failed|Not Run|\*\*\*|Total Test time"
exit $GOOD
