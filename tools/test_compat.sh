#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
set -- native/items/*.cpp native/core/*.cpp native/regions/*.cpp native/creatures/*.cpp native/facilities/*.cpp native/services/*.cpp native/characters/*.cpp
if test -d native/combat; then set -- "$@" native/combat/*.cpp; fi
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror "$@" tests/items/compat_test.cpp -o build/compat_test
./build/compat_test
