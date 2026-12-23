#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror native/services/*.cpp native/core/*.cpp native/regions/*.cpp native/creatures/*.cpp native/characters/*.cpp native/facilities/*.cpp tests/services/ledger_test.cpp -o build/services_test
./build/services_test
