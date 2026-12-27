#!/usr/bin/env bash
# End-to-end test for click-to-select on the GUI list screens.
#
# Injects real X mouse events (XTEST via python-xlib) into ./program running
# under Xvfb and verifies that a click selects a row and a second click on
# the already selected row activates it (same as DENTER). Screenshots are
# checked by counting selection-coloured (yellow) pixels in the row bands.
#
# Requirements: built ./program, Xvfb (or an existing X display), python3
# with python-xlib, ImageMagick (import/compare/convert), curl.
# Screenshots are written to build/click_test/.
set -u

cd "$(dirname "$0")/.."

pass=0
fail=0
ok()  { pass=$((pass+1)); echo "PASS: $1"; }
bad() { fail=$((fail+1)); echo "FAIL: $1"; }

# --- prerequisites ------------------------------------------------------------
for t in curl import compare convert; do
    command -v "$t" >/dev/null 2>&1 || { echo "FAIL: missing $t"; exit 1; }
done
python3 -c 'from Xlib import display' 2>/dev/null \
    || { echo "FAIL: python3-xlib missing (sudo apt-get install python3-xlib)"; exit 1; }
[ -x ./program ] || { echo "FAIL: ./program not built; run 'make program' first"; exit 1; }

W=1280; H=800
OUT="build/click_test"
rm -rf "$OUT"; mkdir -p "$OUT"
cp options.txt "$OUT/options.txt.orig" 2>/dev/null

# --- find a usable X display, or start our own Xvfb --------------------------------
DISPLAY_NUM=""
for d in 99 98 97 96; do
    if python3 -c 'import sys; from Xlib import display; display.Display(":" + sys.argv[1])' "$d" >/dev/null 2>&1; then
        DISPLAY_NUM=$d; break
    fi
done
XVFB_PID=""
if [ -z "$DISPLAY_NUM" ]; then
    command -v Xvfb >/dev/null 2>&1 || { echo "FAIL: no X display available and no Xvfb"; exit 1; }
    Xvfb :95 -screen 0 ${W}x${H}x24 & XVFB_PID=$!
    sleep 1
    DISPLAY_NUM=95
fi
export DISPLAY=":$DISPLAY_NUM"
echo "using X display :$DISPLAY_NUM"

cleanup() {
    pkill -x program 2>/dev/null
    [ -n "$XVFB_PID" ] && kill "$XVFB_PID" 2>/dev/null
    wait 2>/dev/null
}
trap cleanup EXIT

# A stale listener from an earlier run would give contradictory results.
pkill -x program 2>/dev/null
sleep 0.3

# --- start the real binary ------------------------------------------------------------
echo "starting ./program ..."
./program > "$OUT/program.log" 2>&1 &
WPID=$!

up=0
for _ in $(seq 1 60); do
    if curl -sf -o /dev/null "http://127.0.0.1:2223/api/status"; then up=1; break; fi
    sleep 0.25
done
if [ "$up" -ne 1 ]; then
    bad "web server did not come up on port 2223"
    cat "$OUT/program.log"
    exit 1
fi
ok "web server is listening on port 2223"

# --- helpers ------------------------------------------------------------------------
click() { # x y  -- real XTEST mouse click at root coordinates
    python3 - "$1" "$2" <<'EOF'
import sys
from Xlib import display, X
from Xlib.ext import xtest
x, y = int(sys.argv[1]), int(sys.argv[2])
d = display.Display()
xtest.fake_input(d, X.MotionNotify, x=x, y=y)
xtest.fake_input(d, X.ButtonPress, 1, x=x, y=y)
xtest.fake_input(d, X.ButtonRelease, 1, x=x, y=y)
d.sync()
EOF
    sleep 0.35
}

shot() { # name
    import -window root png:- | convert png:- -crop 800x480+0+0 +repage "$OUT/$1.png" >/dev/null 2>&1
}

yellow_count() { # png x y w h -> number of selection-coloured pixels in the crop
    convert "$OUT/$1.png" -crop "${4}x${5}+${2}+${3}" +repage txt:- 2>/dev/null \
        | grep -c '#FFFF00' || true
}

diff_count() { # png1 png2 -> number of differing pixels
    compare -metric AE "$OUT/$1.png" "$OUT/$2.png" null: 2>&1 | awk '{print $1}' | head -1
}

expect_yellow() { # desc png x y w h [min]
    local min="${7:-1}"
    local n; n=$(yellow_count "$2" "$3" "$4" "$5" "$6")
    if [ "$n" -ge "$min" ]; then ok "$1 ($n yellow pixels)"; else bad "$1 (only $n yellow pixels, expected >= $min)"; fi
}

expect_no_yellow() { # desc png x y w h
    local n; n=$(yellow_count "$2" "$3" "$4" "$5" "$6")
    if [ "$n" -eq 0 ]; then ok "$1 (no yellow pixels)"; else bad "$1 (found $n yellow pixels, expected 0)"; fi
}

expect_same() { # desc png1 png2
    local n; n=$(diff_count "$2" "$3")
    if [ "$n" = "0" ]; then ok "$1"; else bad "$1 ($n pixels differ, expected 0)"; fi
}

expect_diff() { # desc png1 png2
    local n; n=$(diff_count "$2" "$3")
    if [ "$n" != "0" ] && [ -n "$n" ]; then ok "$1 ($n pixels differ)"; else bad "$1 (screenshots identical)"; fi
}

# Row band geometry (menu font is 50pt; bands are generous around the text):
#   menu rows at y = 20,120,220,320,420 (full width)
#   tournee/options rows at y = 133,266,400,533,666
#   fast_race: the app creates an 800x480 display on desktop builds, so the
#              player circles sit at y=100 with centres x=100,300,500,700
#              (r=30); Runden row y=200, START row y=300
MB=80   # menu row band height used for the yellow-pixel checks

# --- 1. splash -> menu via click ------------------------------------------------------
shot 01_splash
click 640 400
shot 02_menu_row0
expect_yellow "menu: click opens menu, row 0 selected" 02_menu_row0 0 5 "$W" "$MB" 50
expect_no_yellow "menu: row 1 not selected" 02_menu_row0 0 115 "$W" "$MB"

# --- 2. click selects Tournier row, second click activates it -----------------------------
click 640 145
shot 03_menu_row1
expect_yellow "menu: click on row 1 selects it" 03_menu_row1 0 115 "$W" "$MB"
expect_no_yellow "menu: row 0 deselected after click" 03_menu_row1 0 5 "$W" "$MB"

click 640 145
shot 04_tournee
expect_diff "tournee: second click on row 1 activated it" 03_menu_row1 04_tournee
expect_yellow "tournee: row 0 (Spieler) selected" 04_tournee 0 118 "$W" "$MB"

# --- 3. overlay back button still works ------------------------------------------------
click 20 20
shot 05_menu_back
expect_yellow "menu: DBACK overlay button returns, selection kept" 05_menu_back 0 115 "$W" "$MB"
expect_no_yellow "menu: row 0 not selected" 05_menu_back 0 5 "$W" "$MB"

# --- 4. click outside any box is a no-op ------------------------------------------------
click 640 750
shot 06_menu_miss
expect_same "menu: click outside all boxes changes nothing" 05_menu_back 06_menu_miss

# --- 5. options screen: click selects rows ------------------------------------------------
click 640 245
shot 07_menu_row2
expect_yellow "menu: click on row 2 selects it" 07_menu_row2 0 215 "$W" "$MB"
expect_no_yellow "menu: row 1 deselected" 07_menu_row2 0 115 "$W" "$MB"

click 640 245
shot 08_options
expect_diff "options: second click on row 2 activated it" 07_menu_row2 08_options
expect_yellow "options: row 0 (InputPin 0) selected" 08_options 0 118 "$W" "$MB"

click 20 20
shot 09_menu_back2
expect_yellow "menu: DBACK from options, selection kept" 09_menu_back2 0 215 "$W" "$MB"

# --- 6. fast_race: player circles side by side, Runden and START rows ----------------------
click 640 45
shot 10_menu_row0
expect_yellow "menu: click on row 0 selects it" 10_menu_row0 0 5 "$W" "$MB"
expect_no_yellow "menu: row 2 deselected" 10_menu_row0 0 215 "$W" "$MB"

click 640 45
shot 11_fastrace
expect_diff "fastrace: second click on row 0 activated it" 10_menu_row0 11_fastrace
expect_yellow "fastrace: player circle 0 highlighted" 11_fastrace 65 65 70 70 20
expect_no_yellow "fastrace: player circle 1 not highlighted" 11_fastrace 265 65 70 70

# click circle 0 again: activates it (filled circle -> solid yellow centre)
click 100 100
shot 12_fastrace_circle_on
n=$(yellow_count 12_fastrace_circle_on 90 90 20 20)
if [ "$n" -gt 0 ]; then ok "fastrace: clicked player circle activated (filled, $n yellow in centre)"; else bad "fastrace: clicked player circle not activated (no yellow in centre)"; fi

# click circle 0 a third time: toggles it off again (hollow circle -> black centre)
click 100 100
shot 13_fastrace_circle_off
expect_no_yellow "fastrace: re-click toggled player circle off" 13_fastrace_circle_off 90 90 20 20

# Runden row
click 640 225
shot 14_fastrace_rounds
expect_yellow "fastrace: click selects Runden row" 14_fastrace_rounds 0 185 "$W" 90
expect_no_yellow "fastrace: circles deselected" 14_fastrace_rounds 65 65 70 70

# START row
click 640 325
shot 15_fastrace_start
expect_yellow "fastrace: click selects START row" 15_fastrace_start 0 285 "$W" 90
expect_no_yellow "fastrace: Runden deselected" 15_fastrace_start 0 185 "$W" 90

# miss click on fast_race
click 640 750
shot 16_fastrace_miss
expect_same "fastrace: click outside all boxes changes nothing" 15_fastrace_start 16_fastrace_miss

# --- 7. back to menu, then back to splash -----------------------------------------------
click 20 20
shot 17_menu_final
expect_yellow "menu: DBACK from fastrace, row 0 selected" 17_menu_final 0 5 "$W" "$MB"

click 20 20
shot 18_splash_final
expect_diff "splash: DBACK from menu returns to splash" 17_menu_final 18_splash_final
expect_same "splash: splash screen redrawn identically" 01_splash 18_splash_final

# --- 8. options.txt must not have been modified (Save was never activated) ------------------
if diff -q options.txt "$OUT/options.txt.orig" >/dev/null 2>&1; then
    ok "options.txt unchanged (Save row never activated by click)"
else
    bad "options.txt was modified!"
fi

# --- cleanup ---------------------------------------------------------------------------
pkill -x program 2>/dev/null
wait "$WPID" 2>/dev/null

echo "----------------------------------------"
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ] || exit 1