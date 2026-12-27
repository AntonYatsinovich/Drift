#!/bin/sh
set -eu
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
cmake -S . -B build-check -DCMAKE_BUILD_TYPE=Release -DBUILD_GAME=OFF
cmake --build build-check --parallel 4
ctest --test-dir build-check --output-on-failure --no-tests=error
./build-check/defense_test grid
./build-check/arsenal data/weapons.txt
