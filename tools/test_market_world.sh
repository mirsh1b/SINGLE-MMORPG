#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror native/core/*.cpp native/items/*.cpp native/combat/*.cpp native/encounter/*.cpp native/arena/*.cpp native/regions/*.cpp native/creatures/*.cpp native/characters/*.cpp native/facilities/*.cpp native/services/*.cpp native/economy/*.cpp tests/market_world_test.cpp -o build/market_world_test
./build/market_world_test
