# Lap Counter · Pit Wall LED and Shōji

Visual specification for the existing Allegro race display. The options offer
**Pit Wall LED** and **Shōji**. For an identical race state, both show the same
values, positions, baselines and movements. The choice only affects the
appearance. Race state, timing, scoring and operation remain unchanged. The
display itself contains no controls, colour names or theme titles.

This spec was split from a single long file so that a task only needs to load
the files relevant to it. Read **`general.md`** first, then the file(s) that
match the work.

## Files

| File | What it contains | Read it when |
|---|---|---|
| `general.md` | Shared layout: image layout, fixed parts, fonts, colour and light, start-light geometry, race, gates and result geometry | Any task on the display |
| `pit-wall-led.md` | Pit Wall LED theme: materials, file names, colours, gate and lens details | Touching the Pit Wall LED theme |
| `shoji.md` | Shōji theme: materials, file names, colours, gate and lens details | Touching the Shōji theme |
| `timing.md` | All timing and animation: time format, start-light sequence, area pulse, gate close/open motion | Touching durations, curves or keyframes |
| `reference-values.md` | Sample values (three snapshots) used to verify the layout visually | Checking a build against the design |

> **Note:** `timing.md` holds timing/animation definitions only. Those were
> previously mixed into the layout and were moved out of the layout files.

## Section map (old `UI_CONCEPT.md`)

Code comments elsewhere refer to the old single file's section numbers.

| Old `UI_CONCEPT.md` | Now |
|---|---|
| §1 Image layout | `general.md` §1 |
| §2 Materials and fixed parts | `general.md` §2 + `pit-wall-led.md` + `shoji.md` |
| §3 Font, colour and light | `general.md` §3 (time format → `timing.md`) |
| §4 Start light | `general.md` §4 (sequence timing → `timing.md`) |
| §5 Race | `general.md` §5 (area-pulse timing → `timing.md`) |
| §6 Goal entrance and gates | `general.md` §6 (gate course → `timing.md`) |
| §7 Result | `general.md` §7 |
| §8 Reference values | `reference-values.md` |
