#!/bin/sh
# Needs only g++ or clang++. No board, no downloads.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
${CXX:-g++} -std=c++17 -O1 -Wall -Wextra -DCOMMISSIONING_STAGE=4 -DPAYOUT_SIGN=1 -Iinclude -I../display/include test/test_machine.cpp -o "$out/t"
"$out/t"
# The 5 kg test rig's two-layer drum
${CXX:-g++} -std=c++17 -O1 -Wall -Wextra -Wno-unused-function -DCOMMISSIONING_STAGE=1 -DSECOND_LAYER_TURNS=9.5 -DROPE_TRAVEL_MM=2100 -DPAYOUT_SIGN=1 -Iinclude -I../display/include test/test_machine.cpp -o "$out/layers"
"$out/layers"
for bad in "-DCOMMISSIONING_STAGE=2 -DSECOND_LAYER_TURNS=9.5 -DROPE_TRAVEL_MM=2100" "-DSECOND_LAYER_TURNS=1" "-DSECOND_LAYER_TURNS=9.5" "-DSECOND_LAYER_TURNS=8 -DROPE_TRAVEL_MM=2100" "-DSECOND_LAYER_TURNS=12"; do
  echo '#include "machine_config.h"' > "$out/layers.cpp"
  if ${CXX:-g++} -std=c++17 -Iinclude $bad -fsyntax-only "$out/layers.cpp" 2>/dev/null; then echo "Unsafe rig setting accepted: $bad"; exit 1; fi
done
# Exercise the compiled configuration as well as both runtime trip directions.
echo '#include "machine_config.h"' > "$out/limits.cpp"
for mm in 800 2350 799 2351; do
  if ${CXX:-g++} -std=c++17 -Iinclude -DROPE_TRAVEL_MM="$mm" -fsyntax-only "$out/limits.cpp" 2>"$out/error"; then
    if [ "$mm" = 799 ] || [ "$mm" = 2351 ]; then echo "Unsafe travel accepted: $mm"; exit 1; fi
  else
    grep -q 'v0 travel must be' "$out/error" || { cat "$out/error"; exit 1; }
    if [ "$mm" = 800 ] || [ "$mm" = 2350 ]; then exit 1; fi
  fi
done
