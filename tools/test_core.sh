#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -pedantic native/core/*.cpp native/items/*.cpp native/combat/*.cpp native/regions/*.cpp native/creatures/*.cpp native/characters/*.cpp native/facilities/*.cpp native/services/*.cpp tests/core_test.cpp -o build/core_test
./build/core_test
