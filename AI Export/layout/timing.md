# Timing and animation

All timing and animation definitions for the display. These were previously
mixed into the layout spec and were moved out here. The static layout (positions,
sizes, colours, fonts) is in `general.md`; theme appearance is in the theme
files.

## Time format

The clock, total time and lap time always show one minute digit, two second
digits and two hundredths, e.g. `0:05.01`, `1:00.00`, `9:59.99`. Gaps are
positive seconds with a plus and two hundredths, e.g. `+0.05` to `+99.99`. The
gap contains no minutes, no minus sign and no extra zero before one-digit
seconds. At position 1 the gap remains completely empty.

## Start light sequence

The shared lenses are defined in `general.md` §4. The five transitions happen
directly; the sequence is identical for both themes.

The red gap is **1 000 ms**; the switch to green happens **twice as long**
after the last red light.

| Time from start | Visible image |
|---|---|
| 0 ms | All five lenses dark |
| 550 / 1 550 / 2 550 / 3 550 / 4 550 ms | One further red lens from left to right, every 1 000 ms. Earlier ones remain red. |
| 6 550 ms | All five green at once, visible start signal; 2 000 ms after the last red. |
| 9 050 ms | Light completely gone, race display visible |

## Area pulse

The pulse surface and its mask are defined in `general.md` §5. **Duration
760 ms.** The entire curve has a soft release with the Bézier control points
(0 | 0) and (0.58 | 1). The stations are linearly connected on the thus-shaped
course. The time values in the middle row are already converted to real
milliseconds.

| Curve | Start | Main pulse | Valley | Afterglow | End |
|---|---:|---:|---:|---:|---:|
| Share of the shaped course | 0 % | 18 % | 48 % | 65 % | 100 % |
| Time approx. | 0 ms | 86 ms | 248 ms | 356 ms | 760 ms |
| Opacity of the entire mask | 0 % | 56 % | 14 % | 33 % | 0 % |

Each lane pulses independently. A new trigger of the same lane starts again at
the beginning. At the goal entrance the gate takes over immediately.

## Gate close motion

The gate layers and their geometry are defined in `general.md` §6. All layers of
a gate move together; only the crop of the own lane below the header row remains
visible. The position denotes the top edge relative to the closed position.
**Duration of the closing travel 1 250 ms.** The Bézier control points of the
entire course are (0.36 | 0.03) and (0.43 | 1).

| Station | Share of the shaped course | Time approx. | Offset Y | Bottom edge of the colour bar in the image |
|---|---:|---:|---:|---:|
| Start, only colour bar visible | 0 % | 0 ms | −388 | 92 |
| Stop | 90 % | 891 ms | 0 | 480 |
| Rebound | 94.5 % | 977 ms | −4 | 476 |
| Rest | 100 % | 1 250 ms | 0 | 480 |

The bottom edge denotes the limit behind the last visible pixel row.

## Result view and gate open

**2 900 ms after the last goal entrance** the result view appears behind the
closed gates, including the new header. All four gates open together in **850 ms**
from offset 0 to −400 with soft start and release, Bézier (0.42 | 0) and
(0.58 | 1). At the halfway point the upper 200 px of the lane area are still
covered. At the end the result view is free.
