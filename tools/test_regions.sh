#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
for source in tests/facility_test.cpp tests/interior_test.cpp tests/creature_test.cpp tests/creatures/east_test.cpp tests/atlas_coast_test.cpp tests/regions/placement_test.cpp tests/regions/east_test.cpp tests/regions/west_test.cpp; do
  out="build/$(basename "$source" .cpp)"
  ${CXX:-g++} -O2 -Wall -Wextra -pedantic -std=c++17 native/core/*.cpp native/items/*.cpp native/combat/*.cpp native/regions/*.cpp native/creatures/*.cpp native/characters/*.cpp native/facilities/*.cpp native/services/*.cpp "$source" -o "$out"
  "$out"
done
