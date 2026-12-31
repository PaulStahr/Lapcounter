# Theme · Pit Wall LED

Theme-specific details for **Pit Wall LED** (`pit-wall-led/`). Shared layout is
in `general.md`; timing is in `timing.md`. Read `general.md` first.

## Materials

Pit Wall LED has an anthracite-coloured metal bezel, eight amber arrows
pointing inwards on each side, and screwed divider webs. In the result,
checkerboard fields replace the arrows.

- Grid background `#060809`, grid points `#24292E`, header font `#FFBD40`.
- The start light hangs from metal struts with clamps and ventilation slots.
  The crossbeam under the arrows stays free of markings.
- The gate is made of grey metal slats.

## File names (theme differences)

From `general.md` §2, the parts that differ from the shared list:

- **Header in result** uses `header-result.svg` (Shōji keeps `header.svg`).

All other shared parts use the same file names as the other theme. The
lane-specific graphics in `lane/` use the **steel** variants:

| Image part | Pit Wall LED file |
|---|---|
| Sheen above the colour bar | `lane/steel-band-sheen.svg` |
| Bevel around each field | `lane/steel-lap-bevel.svg` |
| Full surface per lap field | `lane/steel-lap.svg` |
| Current lap (hatch) | `lane/steel-lap-hatch.svg` |
| Glass over each field | `lane/steel-lap-glass.svg` |
| Reflection inside each field | `lane/lap-glare.svg` |

## Colours and fields

- **Pending lap-field colour:** `#24272A` (full).
- **Start light:** the shared lenses in `common/` apply (see `general.md` §4);
  the surrounding frame is the metal build described above.

## Gate

In addition to the shared gate layers (`general.md` §6), Pit Wall LED adds two
`lane/gate-bolt.svg`, each 8 × 8, at gate-X 7 and 175, gate-Y 390.
