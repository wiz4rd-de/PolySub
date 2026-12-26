#!/usr/bin/env bash
# Runs a command that opens windows. Without a display (CI, containers) it gets a virtual one of its own.
# Xvfb picks the number of the display itself, so that many tests can start at the same time.
set -euo pipefail
if [[ -n "${DISPLAY:-}" ]] || ! command -v Xvfb >/dev/null; then
    exec "$@"
fi

dir=$(mktemp -d)
mkfifo "$dir/number"
Xvfb -displayfd 3 -screen 0 1280x1024x24 -nolisten tcp 3>"$dir/number" >/dev/null 2>&1 &
server=$!
trap 'kill $server 2>/dev/null || true; rm -rf "$dir"' EXIT
read -r -t 30 number <"$dir/number"
DISPLAY=":$number" "$@"
