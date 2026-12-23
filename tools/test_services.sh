#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
for source in tests/services/ledger_test.cpp tests/staff_schedule_test.cpp tests/shared_checkpoint_test.cpp tests/population_test.cpp tests/sight_test.cpp; do
  out="build/$(basename "$source" .cpp)"
  ${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror native/services/*.cpp native/core/*.cpp native/items/*.cpp native/combat/*.cpp native/regions/*.cpp native/creatures/*.cpp native/characters/*.cpp native/facilities/*.cpp "$source" -o "$out"
  "$out"
done
