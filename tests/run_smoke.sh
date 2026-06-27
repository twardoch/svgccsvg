#!/usr/bin/env bash
# this_file: tests/run_smoke.sh
set -euo pipefail

if [[ ${#} -ne 1 ]]; then
	echo "Usage: $0 /path/to/svgccsvg" >&2
	exit 2
fi

binary="$1"
fixture="$(dirname "$0")/fixtures/basic.svg"
temp_output="$(mktemp)"

cleanup() {
	rm -f "$temp_output"
}
trap cleanup EXIT

cat "$fixture" | "$binary" >"$temp_output"

if [[ ! -s "$temp_output" ]]; then
	echo "Smoke test failed: output is empty" >&2
	exit 1
fi

if ! grep -q "<svg" "$temp_output"; then
	echo "Smoke test failed: output does not contain <svg" >&2
	exit 1
fi
