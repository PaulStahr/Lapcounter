#!/usr/bin/env bash
# Takes screenshots of the website while a race is running, using headless
# Chrome. Drives the real ./program through its menu via the web control API
# (the same commands a phone would send), records a few laps, and captures
# the running player table at desktop and mobile viewport sizes.
#
# Usage: scripts/race_screenshot_test.sh   (or: make race-screenshots)
#
# Requirements: built ./program, headless Chrome, xvfb-run, curl, ImageMagick.
# Screenshots are written to build/screenshots/race-*.png.
set -u

cd "$(dirname "$0")/.."

BASE="http://127.0.0.1:2223"
OUT="build/screenshots"
LOG="$OUT/program-race.log"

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

# Player slots the fast race will have; the test activates every slot so the
# sensor commands map onto distinct players.
MAXP=$(sed -n 's/^max_player://p' options.txt | head -1 | tr -d '[:space:]')
case "$MAXP" in
    ''|*[!0-9]*) MAXP=4 ;;
esac
[ "$MAXP" -ge 1 ] 2>/dev/null || MAXP=4

mkdir -p "$OUT"
rm -f "$OUT/race-desktop.png" "$OUT/race-mobile.png" \
      "$OUT/race-laps-desktop.png" "$OUT/race-laps-mobile.png" "$LOG"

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

# --- drive the menu into a running race --------------------------------------------
# Same command flow a phone user would tap through: dismiss the splash, open
# "Schnelles Rennen", activate every player slot, then hit START.
status_json() { curl -s --max-time 2 "$BASE/api/status" | tr -d ' \t\n'; }
send() { # command [delay-after]; the control endpoint wants exact names
    curl -s -o /dev/null --max-time 2 -X POST --data "$1" "$BASE/api/control"
    sleep "${2:-0.35}"
}

send enter      # splash -> main menu
send enter      # menu: "Schnelles Rennen" -> fast race setup
# Setup row 0 picks the player slots: Enter toggles the current one,
# Right advances to the next.
for i in $(seq 1 "$MAXP"); do
    send enter
    [ "$i" -lt "$MAXP" ] && send right
done
send down       # row 1: rounds (keep the default)
send down       # row 2: START
send enter 0.1  # start the race; the 7 s countdown begins

# The race turns active as soon as racing_loop publishes its first status.
active=0
for _ in $(seq 1 40); do
    if status_json | grep -q '"active":true'; then active=1; break; fi
    sleep 0.25
done
if [ "$active" -ne 1 ]; then
    bad "race did not become active (menu navigation failed?)"
    status_json; echo
    cat "$LOG"
    pkill -x program 2>/dev/null
    exit 1
fi
ok "race is active"

# Wait out the 7-second countdown so that sensor presses actually count.
sleep 8

# Record laps: one per player slot, then a second one for the first player so
# the table shows differing round counts.
NS=$MAXP; [ "$NS" -gt 4 ] && NS=4
for i in $(seq 1 "$NS"); do
    send sensor$i 0.3
done
sleep 1
send sensor1 0.3   # first player takes a second lap

# The status is only published on mutations, so start_delta only turns
# negative once a lap press republishes it. Verify the race really runs.
sd=$(status_json | sed -n 's/.*"start_delta":\(-\{0,1\}[0-9]*\).*/\1/p')
case "$sd" in ''|*[!0-9-]*) sd=0 ;; esac
if [ "$sd" -lt 0 ]; then
    ok "countdown finished (start_delta=$sd)"
else
    bad "countdown still running (start_delta=$sd)"
fi

# --- verify the race state the browser will show -----------------------------------
st=$(status_json)
nplayers=$(printf '%s' "$st" | grep -o '"name":' | wc -l)
if [ "$nplayers" -eq "$MAXP" ]; then
    ok "status reports $nplayers player(s)"
else
    bad "expected $MAXP players in status, got $nplayers"
fi
maxround=$(printf '%s' "$st" | grep -o '"round":[0-9]*' | sed 's/[^0-9]//g' | sort -n | tail -1)
case "$maxround" in ''|*[!0-9]*) maxround=0 ;; esac
if [ "$maxround" -ge 1 ]; then
    ok "laps recorded (highest round $maxround)"
else
    bad "no laps recorded (highest round $maxround)"
fi

# --- regression: subtracting rounds during a race (the nsensor buttons) --------
# The race loop's minus branch used to range-check against the wrong enum
# boundary, so every nsensor command was silently dropped. Player 1 has two
# laps, the other players one; subtracting must decrement, and repeating it
# must never underflow below zero.
rounds_of() { # -> comma separated "round" values in player order
    status_json | grep -o '"round":[0-9]*' | sed 's/"round"://' | paste -sd,
}
before=$(rounds_of)
send nsensor1 0.3   # subtract one round from player 1
send nsensor2 0.3   # subtract one round from player 2
send nsensor2 0.3   # repeat: must stay at zero, no underflow
after=$(rounds_of)
expected=$(printf '%s' "$before" | awk -F, '{for(i=1;i<=NF;i++){v=$i+0; if(i==1)v--; if(i==2&&v>0)v--; printf "%s%s",(i>1?",":""),v}}')
if [ "$after" = "$expected" ]; then
    ok "nsensor subtracts rounds ($before -> $after)"
else
    bad "nsensor did not subtract correctly: got '$after', expected '$expected'"
fi

# --- screenshots -------------------------------------------------------------------
PROFILE=$(mktemp -d)
shot() { # name width height device-scale-factor [url-hash]
    # NOTE: no --virtual-time-budget here: the page keeps an EventSource
    # (SSE) connection open forever, and a virtual time budget waits for
    # network idle, so Chrome would hang instead of writing the screenshot.
    # A plain load-time capture is deterministic enough: the initial
    # /api/status fetch resolves before Chrome snapshots the page.
    #
    # The optional hash opens the matching view on load (the frontend mirrors
    # the visible view into the URL), so headless Chrome — which cannot click
    # — still captures the lap-times table deterministically.
    "$CHROME" --headless --no-sandbox --disable-gpu --disable-dev-shm-usage \
        --no-first-run --user-data-dir="$PROFILE" \
        --hide-scrollbars --window-size="$2,$3" --force-device-scale-factor="$4" \
        --screenshot="$OUT/$1.png" "$BASE/${5:-}" > "$OUT/$1.chrome.log" 2>&1
}

shot race-desktop 1280 800  1
shot race-mobile  390  844  2
shot race-laps-desktop 1280 800  1 "#laps"
shot race-laps-mobile  390 844  2 "#laps.cumulative"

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

check race-desktop 1280 800
check race-mobile  780  1688
check race-laps-desktop 1280 800
check race-laps-mobile  780  1688

# --- cleanup ------------------------------------------------------------------------
pkill -x program 2>/dev/null
wait "$WPID" 2>/dev/null
rm -rf "$PROFILE"

echo "----------------------------------------"
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ] || exit 1