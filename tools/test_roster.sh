#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror native/characters/*.cpp native/core/*.cpp native/items/*.cpp native/combat/*.cpp native/regions/*.cpp native/creatures/*.cpp native/services/*.cpp native/facilities/*.cpp tests/characters/roster_test.cpp -o build/roster_test
./build/roster_test
