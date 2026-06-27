#!/usr/bin/env bash
# this_file: scripts/build.sh
set -euo pipefail

cmake -S . -B build -DCMAKE_INSTALL_PREFIX="$(pwd)/dist"
cmake --build build
cmake --install build
