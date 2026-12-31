# Lap Counter · General Layout

Shared layout for both themes, **Pit Wall LED** and **Shōji**. Theme-specific
materials, colours and file names live in `pit-wall-led.md` and `shoji.md`.
All durations, curves and keyframes live in `timing.md`. Read `README.md` for
the file index.

## 1 · Image layout

The reference surface measures **800 × 480 pixels** on a 7-inch screen at about
3 m distance. Origin at top left, X to the right, Y downwards. An image anchor
denotes the top-left corner of the entire SVG surface including transparency.
For text, X and Y denote the horizontal centre and the alphabetic baseline.
All dimensions in pixels. Font size denotes the font size (point size), not the
height of the visible contour.

| Lane from left | X left | X middle | X colour bar and gate | Lane colour |
|---|---:|---:|---:|---|
| 1 | 0 | 100 | 5 | Red `#FF5355` |
| 2 | 200 | 300 | 205 | Green `#44F38C` |
| 3 | 400 | 500 | 405 | Cyan `#33E5FF` |
| 4 | 600 | 700 | 605 | Yellow `#FFE241` |

- **Header** across the full width from Y 0 to 79. It remains visible even
  during the signal light, pulse and gate travel.
- **Lane** each 200 × 400 from Y 80. Local references are relative to the
  top-left corner of this lane. To the local X position add the value "X left";
  to the local Y position add 80 pixels. When placing, only the digit changes.
  The lanes never exchange their positions.
- **Gate** each 190 × 400. Its own origin, in the closed state, is at "X colour
  bar and gate", Y 80. The 5 pixels on either side remain free for separation.
- The three regions of the lane end at the dividing lines at Y 256 and 368 and
  at the bottom image edge. The dividing lines and the 5 × 5 dot grid are
  already contained in the background.
- From back to front: base surface, colour bars and lap fields, digits,
  area pulse, gates, and the start light. The start light visually
  replaces the entire field under the header and lies in front of the gates.
  The result screen already lies behind the gates when opening.

## 2 · Fixed image parts (shared file list)

The file names in the following table are relative to the respective theme
folder (`pit-wall-led/` or `shoji/`). All graphics are standalone SVGs. The
stated target dimensions correspond to the SVG dimensions except for the LED
punctuation.

| Part | Pit Wall LED · `pit-wall-led/` | Shōji · `shoji/` | Image anchor and size |
|---|---|---|---|
| Header at start, race and finish | `header.svg` | `header.svg` | 0, 0 · 800 × 80 |
| Header in result | `header-result.svg` | still `header.svg` | 0, 0 · 800 × 80 |
| Start, including frames and lenses | `start-frame.svg` | `start-frame.svg` | 0, 80 · 800 × 400 |
| Four lanes from race on, also in result | `board.svg` | `board.svg` | 0, 80 · 800 × 400 |
| Lap window housing (frame only) | `lap-housing.svg` | `lap-housing.svg` | local 17, 130 · 166 × 35 |
| Gate under the label | `gate.svg` | `gate.svg` | Gate 0, 0 · 190 × 400 |
| Joints and shading over the label | `gate-joints.svg` | `gate-joints.svg` | Gate 0, 0 · 190 × 400 |

The per-theme appearance of these parts (materials, grid/point/header colours,
gate and lens construction) is described in `pit-wall-led.md` and `shoji.md`.

## 3 · Fonts, colour and light

| Original font in `fonts/` | Use |
|---|---|
| `digit-tech.7.otf` · Digit Tech 7 | All LED digits and the single placeholder dash |
| `BarlowCondensed-Medium.ttf` · 500 | Result labels, 26 px |
| `BarlowCondensed-Bold.ttf` · 700 | ERGEBNIS (RESULT), 38 px, tracking +2 px |
| `Capture-It.ttf` · Capture it | Sprayed digits and gap on the gates |

The associated notices are in `barlowcondensed-OFL.txt` and
`Capture-It-license.txt`. Digit Tech 7 contains the CC0 marking in its font
metadata.

**LED set.** Each digit sits centred in an equally wide cell. All dimensions in
the following table are fractions of the respective font size. The total width
is the sum of the cell widths. If it exceeds the maximum stated in the layout
tables, the entire string including characters and spacing is scaled only in
width proportionally to that measure. Shorter values remain centred at natural
width. The baseline is unchanged. No extra letter spacing.

| Character | Cell width | Visible character · width × height | Top edge above baseline |
|---|---:|---|---:|
| 0–9 or single dash | 0.625 | Original glyph | per font |
| Dot · `.` | 0.20 | 0.15 × 0.15 | 0.15 |
| Colon · `:` | 0.22 | 0.136 × 0.496 | 0.68 |
| Plus · `+` | 0.46 | 0.38 × 0.38 | 0.615 |

The punctuation comes from the Digi-Tech font itself: its `.` `:` `+` glyphs are
hard-edged squares matching the table's visible sizes — the dot a solid square
flush on the baseline, the colon two square bars, the plus a centred cross. The
font's glyph outlines provide the ink; the cell widths above give the pen
rhythm — every character advances by its cell width and the punctuation is
centred in its cell. Their colour matches the digits.

White is `#F4F6FA`, amber `#FFBD40`.

> **Time format** (how the clock, total and lap times and gaps are written) is
> a timing concern and now lives in `timing.md`.

## 4 · Start light (geometry)

In the header, `0:00.00` at **400, 66**, font size 59, maximum width 238, in
the header colour. Under the header lie the start frame and five analogue,
round glass lenses with concentric grooves. No text under the lamps.

The three shared states are called `common/lens-off.svg`,
`common/lens-red.svg` and `common/lens-green.svg`. Each surface is 200 × 200
with a transparent margin for the light glow. The five **image anchors** are at
X **16, 158, 300, 442, 584** and Y **180**. The circle centres are at X
**116, 258, 400, 542, 684** and Y **280**. The glass radius is 52 px. Glowing
core, light glow and reflection on the lens inner side are included. The hood
does not cover any glowing glass surface. The start sequence is identical for
both themes.

> The start-light **sequence timing** (when each lens changes) is in
> `timing.md`.

## 5 · Race

The header shows the current race time with the same anchor and font as at the
start. Below it there are no text labels. In all following tables with text
references, local X is the **centre** and Y the **baseline**.

| Content | Local X | Local Y | Screen Y | Font size | Max. width | Colour |
|---|---:|---:|---:|---:|---:|---|
| Placement with dot, e.g. 2. | 100 | 112 | 192 | 96 | 148 | Lane |
| Last lap | 100 | 264 | 344 | 60 | 164 | White, personal improvement in amber |
| Gap | 100 | 371 | 451 | 64 | 164 | Lane |

Before the first scored lap, a single dash stands at placement and lap time;
the gap remains empty. The first measured time is white. A new personal best
time from the second lap on is recognisable solely by the colour of the last
time. Multiple lanes may show such an improvement at the same time. The crown
appears only in the result.

### Colour bar and lap fields

All following lane-specific graphics are in `lane/`. White in a colour mask
denotes the full target colour; transparency the free area. The sheen overlays
and bolts keep their neutral black, white and grey values. Colour bar and glass
remain separate.

| Image part | Pit Wall LED | Shōji | Anchor local · Size |
|---|---|---|---|
| Lane colour, also in result | `band.svg` | `band.svg` | 5, 0 · 190 × 12 |
| Sheen above it | `steel-band-sheen.svg` | `wood-band-sheen.svg` | 5, 0 · 190 × 12 |
| Bevel around each lap field | `steel-lap-bevel.svg` | `wood-lap-bevel.svg` | 3 px outside each field · 120 × 25, cut 1:1 from both ends |
| Full surface per lap field | `steel-lap.svg` | `wood-lap.svg` | X 26, 78 or 130 · Y 138 · 44 × 19 |
| Current lap | `steel-lap-hatch.svg` | `wood-lap-hatch.svg` | 26, 138 · 148 × 19 |
| Glass over each field | `steel-lap-glass.svg` | `wood-lap-glass.svg` | as full surface |
| Reflection inside each field | `lap-glare.svg` | `lap-glare.svg` | 4 px inset from the window · 120 × 6, cut 1:1 from both ends |

The housing is at screen-Y 210, the windows at Y 218. The housing is a clean
frame — it carries no holes of its own. From left to right, each window stands
for one of the race's laps: the window count follows the lap count and the
windows are fitted into the fixed 148 px housing interior — with three laps
the windows sit exactly where the frame's original three holes were (44 × 19,
8 px gaps); fewer laps centre the wider group, more laps shrink the windows.
Around every window stands the bevel asset, cut 1:1 from both ends and placed
3 px beyond the window on all sides: it provides the bright rim ring and the
dark interior margin around the fill. Completed is full in lane colour;
current is diagonal in lane colour on the dark margin; pending is full in the
theme's pending colour (see the theme file). The hatch mask carries the
diagonal pattern over its full 148 px width; the current window shows a crop
of it from X 0 (always in range, and the stripe phase stays uniform across all
windows). The glass overlay always lies on top. After all windows are drawn,
each window receives one white low-alpha reflection box in its upper area
(alpha about 12 %, inset 4 px, 6 px tall, corner radius 2). It is the shared
`lap-glare.svg` strip, the same wide-asset trick as the bevel — half the box
width cut 1:1 from each end, rounded corners included — because primitives
ignore the colour's alpha channel in this build while bitmap blits honour the
PNG's. There is no additional lap number.

### Area pulse (geometry)

The only feedback during the regular lap run is the **area pulse**. The
updated values are immediately set. `lane/lap-pulse.svg` lies in lane colour
locally at **5, 0**, size **190 × 400**, over all contents of this lane. The
surface lightens the underlying colours like in the blend mode "Multiply
inverted" (Screen). White stays white. The mask already contains the base share
of 52 % and the brighter grid points. No movement, no offset and no overflow
onto the neighbouring lane. Each lane pulses independently. At the goal
entrance the gate takes over immediately.

> The area-pulse **duration and curve** are in `timing.md`.

## 6 · Goal entrance and gates (geometry)

The coloured bar of the arriving lane becomes the moving bottom edge. The
remaining lanes stay independently visible. During the closing travel, the
previous state remains in the covered lane. The header continues to show the
race time.

**Unselected slots.** A physical column without an activated player keeps a
permanently closed gate (gate surface plus slat joints, plus bolts on Pit Wall
LED — no stencil text, no bottom edge, no glass). These gates never open, not
even in the common opening phase 2900 ms after the last finish; only the gates
of the finished lanes open then. Race and result values always stand in their
own physical column (gate X 200·slot + 5), never in a compressed column next
to the activated ones.

### Layers of a gate, from back to front

1. **Gate surface** of the theme, `gate.svg`.
2. **Stencil** in lane colour. Both lines are exactly centred on the visible
   contour at gate-X 95. Maximum 160 px visible width per line, compressed
   horizontally only if needed. The contour of the lettering remains visibly
   rough.
3. **Slat joints** of the theme, `gate-joints.svg`, coincident with the gate
   surface. This layer also lies over the digits.
4. **Bottom edge** from `lane/band.svg` in lane colour and
   `lane/gate-band-glass.svg` in original grey, both at gate-X 0 and gate-Y 388,
   size 190 × 12. (Pit Wall LED adds two bolts — see `pit-wall-led.md`.)

| Capture it | Local X in gate | Local Y | Screen Y | Font size | Tracking |
|---|---:|---:|---:|---:|---:|
| End placement 1 to 4, without dot | 95 | 234 | 314 | 214 | 0 |
| Gap except for the winner | 95 | 324 | 404 | 66 | +3 px |

The screen values apply to the closed gate. On the winner gate everything under
the 1 remains free. Also the plus and dot of the stencil belong to the font
Capture it.

### Interim state in the background

The template has, for a lane already scored and covered by the gate before the
result, a small goal field. In it lies `lane/finish-checks.svg` in white
locally at 30, 24 with 64 × 32. The placement with dot stands at 139, 69 in
lane colour, size 55, maximum 80 wide. The total time stands at 100, 147 in
lane colour, size 52, maximum 164 wide. The best lap time takes over the
position of the last lap, the gap keeps the race position. This is no additional
screen and no pause before closing.

> The gate **closing/opening motion** (durations, curves, keyframes) is in
> `timing.md`.

## 7 · Result

In the header stands **ERGEBNIS** (RESULT) in the respective header colour at
screen-X 400, baseline 54. The four colour bars and the fixed lane order remain.
The lap fields are dropped.

| Content | Local X | Local Y | Screen Y | Font size | Max. width | Colour |
|---|---:|---:|---:|---:|---:|---|
| End placement with dot | 100 | 69 | 149 | 55 | 80 | Lane |
| GESAMT (TOTAL) | 100 | 101 | 181 | 26 | – | White |
| Total time | 100 | 160 | 240 | 52 | 164 | Lane |
| BESTE RUNDE (BEST LAP) | 100 | 211 | 291 | 26 | – | White |
| BESTZEIT (BEST TIME), replaces BESTE RUNDE | 119 | 211 | 291 | 26 | – | Amber |
| Best lap time | 100 | 271 | 351 | 54 | 164 | always White |
| ABSTAND (GAP) | 100 | 324 | 404 | 26 | – | White |
| Gap | 100 | 384 | 464 | 56 | 164 | Lane |

**Absolute best time.** Exactly one lane carries the label BESTZEIT (BEST TIME)
with crown. In the case of a tie, in the template the first achieved best time
carries the crown. `lane/record-crown.svg` stands locally at 35, 188, size 32 ×
25. The greyscale levels of the crown correspond to the gold gradient from
white to `#FFF1B1`, grey `#AAAAAA` to `#FFBF46` and grey `#555555` to
`#E47B1A`. The number below remains white.

**Race win.** At position 1, `lane/winner-cup.svg` replaces the entire gap
field including label. Anchor local 60, 312, size 80 × 68. The final reduction
is already included. White stands for `#FFCA50`, the handles in `#F3F3F3` for
`#FFBF40`. No digit in the cup. Win and absolute best time are independent.
