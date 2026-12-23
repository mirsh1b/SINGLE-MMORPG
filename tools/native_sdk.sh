#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
SDK=7d69bf214ce5f4bd2a75ce9047f606bdd536e679
mkdir -p deps game/bin
if [ ! -d deps/godot-cpp/.git ]; then
  git clone --depth 1 --branch 10.0.1-stable https://github.com/godotengine/godot-cpp.git deps/godot-cpp
fi
test "$(git -C deps/godot-cpp rev-parse HEAD)" = "$SDK"
if [ ! -d deps/python/SCons ]; then
  python3 -m pip install --target deps/python scons==4.11.1
fi
PYTHONPATH="$PWD/deps/python${PYTHONPATH:+:$PYTHONPATH}" python3 -m SCons platform="${PLATFORM:-linux}" target=template_debug api_version=4.8 build_profile="$PWD/native/extension/build_profile.json" -j"${JOBS:-6}" "$@"
