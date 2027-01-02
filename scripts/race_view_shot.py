#!/usr/bin/env python3
# Generates images/race-arcade.png, the arcade race screen screenshot at the
# top of README.md. Drives the real ./program through its menu via the web
# control API (the same commands a phone would send): starts a fast race,
# records a state with a finished player, a two-lap player, a one-lap player
# and a player who only started, and captures the display under Xvfb.
#
# The crossing intervals are drawn from a fixed-seed RNG, so the lap times in
# the shot look natural while the recorded race state stays reproducible.
#
# Usage: scripts/race_view_shot.py   (or: make race-view-shot)
#
# Requirements: built ./program, Xvfb, scrot, python3.
import os
import random
import signal
import subprocess
import time
import urllib.request

SEED = 20270102   # fixed: the screenshot must stay reproducible
DISPLAY = ":99"
PORT = 2223
# Crossings per player: 4 finishes the race (the fast-race screen defaults to
# 3 rounds), 3 scores two laps, 2 scores one, 1 only starts the race.
CROSSINGS = ((1, 4), (2, 3), (3, 2), (4, 1))
# Interval between two crossings, drawn from the seeded RNG.
GAP_RANGE = (0.2, 1.5)

PROJ = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OUT = os.path.join(PROJ, "images", "race-arcade.png")
os.environ["DISPLAY"] = DISPLAY


def control(name, pause=0.0):
    req = urllib.request.Request("http://127.0.0.1:%d/api/control" % PORT, data=name.encode())
    with urllib.request.urlopen(req, timeout=5) as r:
        assert r.status == 200
    time.sleep(pause)


def wait_api(timeout=30):
    deadline = time.time() + timeout
    while time.time() < deadline:
        try:
            urllib.request.urlopen("http://127.0.0.1:%d/api/status" % PORT, timeout=2)
            return
        except Exception:
            time.sleep(0.3)
    raise RuntimeError("web API never came up")


def main():
    rng = random.Random(SEED)
    subprocess.run(["pkill", "-x", "Xvfb"], capture_output=True)
    subprocess.run(["pkill", "-x", "program"], capture_output=True)
    time.sleep(0.5)

    # The app reads options.txt from its working directory; force the arcade
    # layout for the shot and restore the user's file afterwards.
    opts_path = os.path.join(PROJ, "options.txt")
    user_opts = open(opts_path).read()
    lines = user_opts.splitlines()
    if any(l.startswith("layout:") for l in lines):
        arcade = "\n".join("layout:1" if l.startswith("layout:") else l for l in lines) + "\n"
    else:
        arcade = user_opts + "layout:1\n"
    with open(opts_path, "w") as f:
        f.write(arcade)

    subprocess.Popen(["Xvfb", DISPLAY, "-screen", "0", "800x480x24", "-nolisten", "tcp"])
    app = None
    try:
        app = subprocess.Popen([os.path.join(PROJ, "program")], cwd=PROJ,
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        wait_api()
        control("enter", 0.4)   # splash -> menu (row 0: Schnelles Rennen)
        control("enter", 0.4)   # menu row 0 -> fast race setup
        for i in range(4):       # row 0 toggles a player slot, right advances
            control("enter", 0.2)
            if i < 3:
                control("right", 0.2)
        control("down", 0.2)
        control("down", 0.2)     # -> START
        t0 = time.time()
        control("enter")         # activate -> race starts, all-green at +6.55 s
        while time.time() < t0 + 6.7:
            time.sleep(0.05)
        for sensor, count in CROSSINGS:
            for _ in range(count):
                time.sleep(rng.uniform(*GAP_RANGE))
                control("sensor%d" % sensor)
        time.sleep(4.0)          # let the lap animations settle
        subprocess.run(["scrot", "-o", OUT], check=True)
        print("wrote %s" % OUT, flush=True)
    finally:
        if app is not None:
            try:
                app.send_signal(signal.SIGTERM)
                app.wait(timeout=5)
            except Exception:
                app.kill()
        subprocess.run(["pkill", "-x", "Xvfb"], capture_output=True)
        with open(opts_path, "w") as f:
            f.write(user_opts)


if __name__ == "__main__":
    main()