#!/usr/bin/env bash
# this_file: publish.sh
# Build, bump version, and tag a release for svgccsvg.
# Artifacts are released via git tag; no package registry for C++ binaries.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "==> Building..."
bash "$SCRIPT_DIR/build.sh"

echo "==> Bumping version..."
uvx gitnextver@latest .

echo "Release tagged. Push the tag to trigger CI release artifacts."
