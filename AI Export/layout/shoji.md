# Theme · Shōji

Theme-specific details for **Shōji** (`shoji/`). Shared layout is in
`general.md`; timing is in `timing.md`. Read `general.md` first.

## Materials

Shōji has, on each side of the clock, three backlit paper panels with subtle
seigaiha (wave) motifs, bright wooden webs and squarer lap fields.

- Grid background `#121412`, grid points `#32332D`, header font `#FFE5AC`.
- The start light sits in a braced wooden frame on a continuous bamboo
  cladding with brass corners.
- The waves belong only on the paper.
- The gate is made of bound bamboo sticks.

## File names (theme differences)

From `general.md` §2, the parts that differ from the shared list:

- **Header in result** keeps `header.svg` (Pit Wall LED uses
  `header-result.svg`).

All other shared parts use the same file names as the other theme. The
lane-specific graphics in `lane/` use the **wood** variants:

| Image part | Shōji file |
|---|---|
| Sheen above the colour bar | `lane/wood-band-sheen.svg` |
| Full surface per lap field | `lane/wood-lap.svg` |
| Current lap (hatch) | `lane/wood-lap-hatch.svg` |
| Glass over each field | `lane/wood-lap-glass.svg` |

## Colours and fields

- **Pending lap-field colour:** `#292626` (full).
- **Start light:** the shared lenses in `common/` apply (see `general.md` §4);
  the surrounding frame is the wooden build described above.

## Gate

In addition to the shared gate layers (`general.md` §6), for Shōji a dark shadow
in `#140B00` with 1 px offset to the right and down and 1 px blur comes behind
the entire stencil lettering, plus a centred 3-px glow in `#241304`.
