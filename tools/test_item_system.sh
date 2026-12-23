#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror native/items/catalog.cpp native/items/ledger.cpp native/items/codec.cpp native/items/escrow.cpp native/items/bank.cpp native/items/loot.cpp native/items/loot_codec.cpp native/items/market.cpp native/items/market_codec.cpp tests/items/cross_feature_test.cpp -o build/item_system_test
./build/item_system_test
