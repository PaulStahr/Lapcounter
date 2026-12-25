"use strict";

// ---------------------------------------------------------------------------
// DOM
// ---------------------------------------------------------------------------

const connDot   = document.getElementById("conn-dot");
const connText  = document.getElementById("conn-text");
const banner    = document.getElementById("banner");
const wrap      = document.getElementById("players-wrap");
const tbody     = document.getElementById("players-body");
const controls  = document.getElementById("controls");
const sensorsEl = document.getElementById("sensors");

const openLapsBtn = document.getElementById("open-laps");
const backMainBtn = document.getElementById("back-main");
const lapModeBtn  = document.getElementById("lap-mode");
const lapsView    = document.getElementById("laps-view");
const lapsEmpty   = document.getElementById("laps-empty");
const lapsWrap    = document.getElementById("laps-wrap");
const lapsHead    = document.getElementById("laps-head");
const lapsBody    = document.getElementById("laps-body");

// ---------------------------------------------------------------------------
// Client state
// ---------------------------------------------------------------------------

let status = null; // last status object received from the server
let anchor = 0;    // performance.now() at the moment it arrived
let rows = [];     // { tr, cells } per player, indexed like status.players
let rowKey = "";   // JSON of the player names; rebuilds the table on roster change

let showingLaps = false; // true while the lap-times table is on screen
let lapMode = "splits";  // "splits" (per-lap) or "cumulative" (running total)
let lapHeadKey = "";      // JSON of player labels; rebuilds the header on roster change
let lapBodyKey = "";      // JSON of player labels + lap count; rebuilds the body on shape change
let lapCells = [];        // lapCells[lap][player + 1] = td (index 0 is the "Lap N" cell)

const LABELS = ["Place", "Round", "All", "Time", "Last", "Best"];

// ---------------------------------------------------------------------------
// Formatting — mirrors print_time() format 1: "SS.cc" (seconds not modulo
// 60, two-digit centiseconds), null -> "--.--".
// ---------------------------------------------------------------------------

function formatTime(us) {
  if (us === null || us === undefined) return "--.--";
  const sec = Math.floor(us / 1e6);
  const cs = Math.floor(us / 1e4) % 100;
  return String(sec).padStart(2, "0") + "." + String(cs).padStart(2, "0");
}

// Microseconds elapsed since the last server snapshot. Only client-local
// clock deltas are used, so server clock skew does not matter.
function elapsedUs() {
  if (!status) return 0;
  const freq = status.frequency || 1000000;
  return Math.round((performance.now() - anchor) * freq / 1000);
}

// ---------------------------------------------------------------------------
// Player table
// ---------------------------------------------------------------------------

// Rebuilds the table body when the set of players changes (new race);
// otherwise the existing rows are reused and only updated in place.
// Rows are keyed by index, not by name: fast-race players are anonymous
// (empty names), so name-keyed caching would collapse them into one row.
function ensureRows(players) {
  const key = JSON.stringify(players.map(function (p) { return p.name; }));
  if (key === rowKey) return;
  rowKey = key;

  rows = players.map(function (p) {
    const tr = document.createElement("tr");

    const nameTd = document.createElement("td");
    nameTd.className = "name";
    nameTd.textContent = p.name;
    tr.appendChild(nameTd);

    const cells = {};
    for (const label of LABELS) {
      const td = document.createElement("td");
      td.dataset.label = label;
      tr.appendChild(td);
      cells[label.toLowerCase()] = td;
    }

    return { tr: tr, cells: cells };
  });

  tbody.textContent = "";
  for (const row of rows) tbody.appendChild(row.tr);
}

function renderPlayers() {
  if (!status || !status.active) return;
  const elapsed = elapsedUs();
  const startDelta = status.start_delta;

  status.players.forEach(function (p, i) {
    const row = rows[i];
    if (!row) return;
    const c = row.cells;

    c.place.textContent = p.place === -1 ? "" : String(p.place);
    c.round.textContent = String(p.round);

    // "All": frozen at the server value once the player has finished;
    // for unfinished players it ticks locally. The server sends null
    // until the race actually started — then the value counts up from
    // zero as soon as the countdown ends.
    let allText;
    if (p.finished) {
      allText = formatTime(p.all);
    } else {
      const base = p.all !== null ? p.all : -startDelta;
      const value = base + elapsed;
      allText = value < 0 ? "--.--" : formatTime(value);
    }
    c.all.textContent = allText;

    // "Time": time since this player's last lap; ticks while unfinished.
    c.time.textContent = formatTime(p.time === null ? null : p.time + elapsed);

    c.last.textContent = p.last;
    c.best.textContent = p.best;

    row.tr.classList.toggle("finished", !!p.finished);
  });
}

// ---------------------------------------------------------------------------
// Lap-times table (rows = laps, columns = players)
// ---------------------------------------------------------------------------

// Column label: the real name when we have one, otherwise "Player N" —
// fast-race players are anonymous, and a blank column header would be
// useless here.
function playerLabel(p, i) {
  return p.name || "Player " + (i + 1);
}

// Rebuilds the lap-table header when the roster changes.
function ensureLapHead(players) {
  const key = JSON.stringify(players.map(playerLabel));
  if (key === lapHeadKey) return;
  lapHeadKey = key;

  lapsHead.textContent = "";
  const lapTh = document.createElement("th");
  lapTh.textContent = "Lap";
  lapsHead.appendChild(lapTh);
  players.forEach(function (p, i) {
    const th = document.createElement("th");
    th.textContent = playerLabel(p, i);
    lapsHead.appendChild(th);
  });
}

// Rebuilds the lap-table body when the roster or the number of laps changes.
// One row per lap, cells indexed like lapCells[lap][player + 1].
function ensureLapBody(players, maxLaps) {
  const key = JSON.stringify(players.map(playerLabel)) + "|" + maxLaps;
  if (key === lapBodyKey) return;
  lapBodyKey = key;

  lapsBody.textContent = "";
  lapCells = [];
  for (let i = 0; i < maxLaps; ++i) {
    const tr = document.createElement("tr");
    const no = document.createElement("td");
    no.className = "lap-no";
    no.textContent = String(i + 1);
    tr.appendChild(no);
    const cells = [no];
    for (let j = 0; j < players.length; ++j) {
      const td = document.createElement("td");
      tr.appendChild(td);
      cells.push(td);
    }
    lapCells.push(cells);
    lapsBody.appendChild(tr);
  }
}

// The status carries each player's cumulative lap times (µs since race
// start); splits are derived here by differencing consecutive entries.
// Values are historical facts — no local ticking, the table refreshes on
// every status push (i.e. every sensor press).
function renderLaps() {
  if (!showingLaps) return;
  const players = (status && status.active) ? status.players : [];

  let maxLaps = 0;
  players.forEach(function (p) {
    if (p.laps && p.laps.length > maxLaps) maxLaps = p.laps.length;
  });

  ensureLapHead(players);
  ensureLapBody(players, maxLaps);

  lapsEmpty.hidden = players.length > 0;
  lapsWrap.hidden = players.length === 0;

  players.forEach(function (p, j) {
    const laps = p.laps || [];
    for (let i = 0; i < maxLaps; ++i) {
      const td = lapCells[i][j + 1];
      if (i >= laps.length) {
        td.textContent = "--.--";
        continue;
      }
      if (lapMode === "splits") {
        td.textContent = formatTime(laps[i] - (i > 0 ? laps[i - 1] : 0));
      } else {
        td.textContent = formatTime(laps[i]);
      }
    }
  });
}

function renderBanner() {
  banner.classList.remove("countdown", "running", "finished");
  if (!status || !status.active) {
    banner.textContent = "waiting for race\u2026";
    wrap.hidden = true;
    return;
  }
  wrap.hidden = showingLaps; // the players table yields to the lap view

  const remaining = status.start_delta - elapsedUs();
  if (remaining > 0) {
    banner.classList.add("countdown");
    banner.textContent = "starts in " + formatTime(remaining);
  } else if (status.all_finished) {
    banner.classList.add("finished");
    banner.textContent = "race finished";
  } else {
    banner.classList.add("running");
    banner.textContent = "race running\u2026";
  }
}

function render() {
  renderBanner();
  renderPlayers();
  renderLaps();
}

// ---------------------------------------------------------------------------
// Status handling / connection
// ---------------------------------------------------------------------------

function applyStatus(s) {
  status = s;
  anchor = performance.now();
  ensureRows(s.players || []);
  render();
}

function resync() {
  fetch("/api/status")
    .then(function (r) { return r.json(); })
    .then(applyStatus)
    .catch(function () { /* network problem; SSE will retry */ });
}

function setConnected(live) {
  connDot.classList.toggle("live", live);
  connDot.classList.toggle("dead", !live);
  connText.textContent = live ? "live" : "reconnecting\u2026";
}

function connectEvents() {
  const es = new EventSource("/api/events");
  es.onopen = function () {
    setConnected(true);
    resync(); // catch up on anything that changed while we were away
  };
  es.onmessage = function (e) {
    try {
      applyStatus(JSON.parse(e.data));
    } catch (_) { /* ignore malformed frames */ }
  };
  es.onerror = function () {
    setConnected(false); // EventSource reconnects on its own
  };
}

// ---------------------------------------------------------------------------
// View switching (live table <-> lap-times table)
//
// The visible view is mirrored into the URL hash (#laps / #laps.cumulative),
// so a reload or bookmark keeps the table the user was looking at — and the
// screenshot tests can open a specific view without clicking.
// ---------------------------------------------------------------------------

function syncViewHash() {
  const hash = showingLaps
    ? (lapMode === "cumulative" ? "#laps.cumulative" : "#laps")
    : "";
  history.replaceState(null, "", location.pathname + location.search + hash);
}

function setLapMode(mode) {
  lapMode = mode;
  lapModeBtn.textContent = (mode === "splits") ? "Splits" : "Cumulative";
  lapModeBtn.title = (mode === "splits")
    ? "currently showing per-lap splits — tap to show cumulative times"
    : "currently showing cumulative times — tap to show per-lap splits";
  syncViewHash();
  renderLaps();
}

function setView(showLaps) {
  showingLaps = showLaps;
  lapsView.hidden = !showLaps;
  wrap.hidden = showLaps || !status || !status.active;
  openLapsBtn.hidden = showLaps;
  syncViewHash();
  if (showLaps) renderLaps();
  window.scrollTo(0, 0);
}

openLapsBtn.addEventListener("click", function () { setView(true); });
backMainBtn.addEventListener("click", function () { setView(false); });

lapModeBtn.addEventListener("click", function () {
  setLapMode(lapMode === "splits" ? "cumulative" : "splits");
});

// ---------------------------------------------------------------------------
// Commands
// ---------------------------------------------------------------------------

function sendCommand(cmd) {
  fetch("/api/control", { method: "POST", body: cmd }).catch(function () {
    // Network problem — the connection pill already reflects it.
  });
}

function buildSensorRows() {
  for (let i = 1; i <= 4; ++i) {
    const row = document.createElement("div");
    row.className = "sensor-row";

    const lbl = document.createElement("div");
    lbl.className = "lbl";
    lbl.textContent = "Sensor " + i;

    const plus = document.createElement("button");
    plus.className = "ctl sensor-plus";
    plus.dataset.cmd = "sensor" + i;
    plus.textContent = "+";
    plus.setAttribute("aria-label", "sensor " + i + " plus");

    const minus = document.createElement("button");
    minus.className = "ctl sensor-minus";
    minus.dataset.cmd = "nsensor" + i;
    minus.textContent = "\u2212";
    minus.setAttribute("aria-label", "sensor " + i + " minus");

    row.appendChild(lbl);
    row.appendChild(plus);
    row.appendChild(minus);
    sensorsEl.appendChild(row);
  }
}

controls.addEventListener("click", function (e) {
  const btn = e.target.closest("button[data-cmd]");
  if (btn) sendCommand(btn.dataset.cmd);
});

window.addEventListener("keydown", function (e) {
  if (e.repeat) return;
  const t = e.target;
  if (t && (t.tagName === "INPUT" || t.tagName === "TEXTAREA" ||
            t.isContentEditable))
    return;

  let cmd = null;
  switch (e.key) {
    case "ArrowUp":    cmd = "up";    break;
    case "ArrowDown":  cmd = "down";  break;
    case "ArrowLeft":  cmd = "left";  break;
    case "ArrowRight": cmd = "right"; break;
    case "Enter":      cmd = "enter"; break;
    case "Escape":
    case "Backspace":  cmd = "escape"; break;
    default: {
      const m = /^(?:Digit|Numpad)([1-4])$/.exec(e.code);
      if (m) cmd = (e.shiftKey ? "nsensor" : "sensor") + m[1];
    }
  }
  if (cmd) {
    e.preventDefault();
    sendCommand(cmd);
  }
});

// ---------------------------------------------------------------------------
// Startup
// ---------------------------------------------------------------------------

// Open the view named by the URL hash, if any (#laps / #laps.cumulative).
(function applyHashView() {
  const h = location.hash.replace(/^#/, "");
  if (h === "laps") setLapMode("splits");
  else if (h === "laps.cumulative") setLapMode("cumulative");
  else return;
  setView(true);
})();

buildSensorRows();
connectEvents();
resync();
setInterval(render, 50);