#!/usr/bin/env bash
# Takes screenshots of the live website served by ./program at desktop and
# mobile viewport sizes, using headless Chrome.
#
# Usage: scripts/screenshot_test.sh   (or: make screenshots)
#
# Requirements: built ./program, headless Chrome, xvfb-run, curl, ImageMagick.
# Screenshots are written to build/screenshots/.
set -u

cd "$(dirname "$0")/.."

BASE="http://127.0.0.1:2223"
OUT="build/screenshots"
LOG="$OUT/program.log"

pass=0
fail=0
ok()  { pass=$((pass+1)); echo "PASS: $1"; }
bad() { fail=$((fail+1)); echo "FAIL: $1"; }

# --- prerequisites ------------------------------------------------------------
CHROME=""
for c in google-chrome-stable google-chrome chromium chromium-browser; do
    if command -v "$c" >/dev/null 2>&1; then CHROME=$c; break; fi
done
if [ -z "$CHROME" ]; then
    echo "FAIL: no headless browser found (tried google-chrome*, chromium*)"
    exit 1
fi
for t in curl identify xvfb-run; do
    command -v "$t" >/dev/null 2>&1 || { echo "FAIL: missing $t"; exit 1; }
done
if [ ! -x ./program ]; then
    echo "FAIL: ./program not built; run 'make program' first"
    exit 1
fi

mkdir -p "$OUT"
# Only this test's own outputs — the race screenshot test writes other
# files into the same directory and must not be clobbered by a run order.
rm -f "$OUT/desktop.png" "$OUT/mobile.png" "$LOG"

# A stale listener from an earlier run would give contradictory results.
pkill -x program 2>/dev/null
sleep 0.3

# --- start the real binary under a virtual display --------------------------------
echo "starting ./program ..."
xvfb-run -a ./program > "$LOG" 2>&1 &
WPID=$!

up=0
for _ in $(seq 1 60); do
    if curl -sf -o /dev/null "$BASE/api/status"; then up=1; break; fi
    sleep 0.25
done
if [ "$up" -ne 1 ]; then
    bad "web server did not come up on port 2223"
    cat "$LOG"
    pkill -x program 2>/dev/null
    exit 1
fi
ok "web server is listening on port 2223"

# --- screenshots -------------------------------------------------------------------
PROFILE=$(mktemp -d)
shot() { # name width height device-scale-factor
    # NOTE: no --virtual-time-budget here: the page keeps an EventSource
    # (SSE) connection open forever, and a virtual time budget waits for
    # network idle, so Chrome would hang instead of writing the screenshot.
    # A plain load-time capture is deterministic enough: the initial
    # /api/status fetch resolves before Chrome snapshots the page.
    "$CHROME" --headless --no-sandbox --disable-gpu --disable-dev-shm-usage \
        --no-first-run --user-data-dir="$PROFILE" \
        --hide-scrollbars --window-size="$2,$3" --force-device-scale-factor="$4" \
        --screenshot="$OUT/$1.png" "$BASE/" > "$OUT/$1.chrome.log" 2>&1
}

shot desktop 1280 800  1
shot mobile  390  844  2

check() { # name expected-width expected-height
    if [ ! -s "$OUT/$1.png" ]; then
        bad "$1.png was not created"
        sed 's/^/    /' "$OUT/$1.chrome.log" 2>/dev/null
        return
    fi
    dims=$(identify -format '%w x %h' "$OUT/$1.png" 2>/dev/null)
    size=$(stat -c %s "$OUT/$1.png")
    if [ "$dims" = "$2 x $3" ] && [ "$size" -gt 5000 ]; then
        ok "$1.png ($dims, $size bytes) -> $OUT/$1.png"
    else
        bad "$1.png unexpected dimensions '$dims' (expected $2 x $3) or size $size bytes"
    fi
}

check desktop 1280 800
check mobile  780  1688

# --- cleanup ------------------------------------------------------------------------
pkill -x program 2>/dev/null
wait "$WPID" 2>/dev/null
rm -rf "$PROFILE"

echo "----------------------------------------"
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ] || exit 1
