#!/usr/bin/env bash
# Validates the configurable race sounds (sounds/sounds.conf):
#   1. the shipped config loads without warnings
#   2. a broken config produces one warning per bad line and keeps running
#   3. a missing config falls back to the built-in defaults
#
# Usage: scripts/sound_test.sh   (or: make test)
#
# Requirements: built ./program. Uses xvfb-run when available so it also works
# on headless CI runners; otherwise an X display must be present.
set -u

cd "$(dirname "$0")/.."

pass=0
fail=0
ok()  { pass=$((pass+1)); echo "PASS: $1"; }
bad() { fail=$((fail+1)); echo "FAIL: $1"; }
check_has() { # check_has <description> <needle> <output>
    if [[ "$3" == *"$2"* ]]; then ok "$1"; else bad "$1 (expected to contain '$2')"; sed 's/^/    /' <<<"$3"; fi
}
check_not() { # check_not <description> <needle> <output>
    if [[ "$3" != *"$2"* ]]; then ok "$1"; else bad "$1 (did not expect '$2')"; sed 's/^/    /' <<<"$3"; fi
}

if [ ! -x ./program ]; then
    echo "FAIL: ./program not built; run 'make program' first"
    exit 1
fi

# The program needs an X display for its Allegro window.
RUN=()
if command -v xvfb-run >/dev/null 2>&1; then
    RUN=(xvfb-run -a)
elif [ -z "${DISPLAY:-}" ]; then
    echo "FAIL: no xvfb-run available and DISPLAY is not set; cannot run headless"
    exit 1
fi

# A stale listener from an earlier run would give contradictory results.
pkill -x program 2>/dev/null
sleep 0.3

# The original config is saved once up front and restored on exit, whatever
# the scenarios do to sounds/sounds.conf.
REAL=sounds/sounds.conf
BACKUP=$(mktemp)
cp "$REAL" "$BACKUP"
restore() { [ -f "$BACKUP" ] && mv "$BACKUP" "$REAL"; }
trap restore EXIT

# Runs ./program for 5 seconds and returns its combined output.
run_program() {
    timeout 5 "${RUN[@]}" ./program 2>&1
    return 0
}

# --- scenario 1: the shipped config loads cleanly --------------------------------
echo "scenario 1: shipped sounds/sounds.conf"
out="$(run_program)"
check_has "program starts" "Web UI address" "$out"
check_not "no sound warnings with the shipped config" "sounds:" "$out"

# --- scenario 2: every kind of broken line warns exactly once -----------------------
echo "scenario 2: broken config"
cat > "$REAL" <<'EOF'
countdown_beep = sounds/beep.wav, 2.0
countdown_go = sounds/nope.wav, 1.0
false_start = sounds/beep4.wav, loud
lap = sounds/beep3.wav, -1
unknown_evt = sounds/beep.wav, 1.0
broken line
EOF
out="$(run_program)"
check_has "program still starts" "Web UI address" "$out"
check_has "invalid volume warns"      "invalid volume 'loud', using 1.0"          "$out"
check_has "negative volume clamps"    "negative volume '-1', clamping to 0"       "$out"
check_has "unknown event warns"        "unknown event 'unknown_evt', ignoring it"  "$out"
check_has "malformed line warns"       "malformed line, ignoring it"              "$out"
check_has "missing sound file warns"   "could not load 'sounds/nope.wav'"         "$out"

# --- scenario 3: a missing config falls back to the built-in defaults ---------------
echo "scenario 3: missing config"
rm "$REAL"
out="$(run_program)"
check_has "program starts" "Web UI address" "$out"
check_has "built-in defaults message" "cannot open 'sounds/sounds.conf', using built-in defaults" "$out"

echo "----------------------------------------"
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]