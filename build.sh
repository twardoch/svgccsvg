#!/usr/bin/env bash
# this_file: build.sh
# Build script for svgccsvg (C++/CMake)
# Configures and builds the svgccsvg binary using CMake.
# Requires: cmake, librsvg-2.0, cairo (via pkg-config)

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

BUILD_DIR="$SCRIPT_DIR/build"

echo "==> Configuring with CMake..."
cmake -B "$BUILD_DIR" -S "$SCRIPT_DIR" -DCMAKE_BUILD_TYPE=Release

echo "==> Building..."
cmake --build "$BUILD_DIR" -j"$(nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 4)"

echo "==> Running tests..."
cmake --build "$BUILD_DIR" --target test || ctest --test-dir "$BUILD_DIR" --output-on-failure

echo "Build complete. Binary: $BUILD_DIR/svgccsvg"
