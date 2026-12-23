#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror native/items/catalog.cpp native/items/ledger.cpp native/items/codec.cpp native/items/escrow.cpp native/items/bank.cpp native/items/loot.cpp native/items/loot_codec.cpp tests/items/ledger_test.cpp -o build/items_test
./build/items_test
