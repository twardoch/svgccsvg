#!/usr/bin/env bash
# this_file: install.sh
# Install svgccsvg to /usr/local/bin (or INSTALL_PREFIX if set).

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

INSTALL_PREFIX="${INSTALL_PREFIX:-/usr/local}"
BUILD_DIR="$SCRIPT_DIR/build"

if [ ! -f "$BUILD_DIR/svgccsvg" ]; then
    echo "==> Binary not found, building first..."
    bash "$SCRIPT_DIR/build.sh"
fi

echo "==> Installing svgccsvg to $INSTALL_PREFIX/bin..."
cmake --install "$BUILD_DIR" --prefix "$INSTALL_PREFIX"
echo "Done."
