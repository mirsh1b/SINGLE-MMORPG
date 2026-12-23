#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror native/items/catalog.cpp native/items/ledger.cpp native/items/codec.cpp native/items/escrow.cpp native/items/bank.cpp tests/items/bank_test.cpp -o build/bank_test
./build/bank_test
