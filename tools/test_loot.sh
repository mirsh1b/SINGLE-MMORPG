#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror native/items/*.cpp tests/items/loot_test.cpp -o build/loot_test
./build/loot_test
