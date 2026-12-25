#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -I native/combat native/combat/classes.cpp tests/combat/class_test.cpp -o build/class_test
./build/class_test
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -I native/combat native/combat/personality.cpp tests/combat/personality_test.cpp -o build/personality_test
./build/personality_test
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -I native/combat native/combat/battle.cpp native/combat/resolve.cpp native/combat/checkpoint.cpp native/combat/classes.cpp native/combat/spatial.cpp tests/combat/resolver_test.cpp -o build/resolver_test
./build/resolver_test
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -I native/combat native/combat/*.cpp tests/combat/ai_test.cpp -o build/ai_fights
./build/ai_fights
for source in tests/arena/*_test.cpp; do
  out="build/arena_$(basename "$source" .cpp)"
  ${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror native/arena/*.cpp "$source" -o "$out"
  "$out"
done
