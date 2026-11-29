# Design Language

The look of the documentation site, and of everything else PowerToys draws
outside Illustrator, comes from two sources in this repository: the mark in
[`logo.svg`](logo.svg), and the tokens the PowerToys windows already use in
[`ui/shared/kit/tokens.css`](ui/shared/kit/tokens.css). The site's
stylesheet, [`docs/assets/site.css`](docs/assets/site.css), uses exactly
these values.

## The Mark

A switch, for modules that each turn on and off, whose knob is a vector
anchor point with its two direction handles: a square anchor on the knob,
round handles on a line through it, as Illustrator draws them.

- **Shapes**: one pill (the track, fully rounded), one circle (the knob),
  one square (the anchor), two small circles (the handles). Round where it
  is soft, square only at the one point that is precise.
- **Weight**: strokes of 2 to 2.5 units on a 64-unit grid, so the handles
  read as fine lines against the solid track.
- **Keyline**: the handles carry a white keyline, so they stay visible on a
  dark ground.
- [`favicon.svg`](favicon.svg) drops the handles, which are lost at 16 px.
  The panel icon, [`ui/shared/icons/panel.svg`](ui/shared/icons/panel.svg),
  is the switch as a one-color glyph, like Illustrator's own panel icons.
- The mark has no letters and no app-tile shape, and is not drawn after any
  Adobe or Microsoft mark.

## Palette

The mark gives the one accent, the PowerToys blue, and the ink of its
handles. Everything else is cool neutral, and warm colors appear only in
warnings. The blue goes on links, the current page in the menu, and focus.

| Role | Light | Dark | From |
| --- | --- | --- | --- |
| Page | `#ffffff` | `#1e1f21` | Neutral |
| Menu and bars | `#f3f5f7` | `#262729` | The UI kit's `--bg` |
| Text | `#1f2328` | `#e8eaed` | The UI kit's `--text` |
| Secondary text | `#4f5a65` | `#aab1ba` | The UI kit's `--text-muted` |
| Links and accent | `#1d5fc4` | `#8ab4f8` | The mark's track; a lighter blue for text on dark |
| Links on hover | `#174fa5` | `#aecbfa` | The UI kit's `--accent-hover`, and lighter on dark |
| Current page in the menu | `#174fa5` on `#dce8fa` | `#e8eaed` on `#2b3a52` | The UI kit's `--accent-soft` |
| Code | `#1f2328` on `#eef1f4` | `#e8eaed` on `#2f3033` | Neutral |
| Lines | `#d5dbe1` | `#45484d` | The UI kit's `--border` |
| Notes | `#6e4500` on `#fff1cc` | `#f2c96d` on `#3a2f14` | The UI kit's warning colors |
| Mark ink | `#10213b` | `#10213b` | The mark's handles |

The mark's own blue, `#1d5fc4`, is too dark for text on the dark page
(3.25:1), so dark pages keep it for the mark and use `#8ab4f8` for links.

## Contrast

Checked with the WCAG 2.2 formula. Every text pair reaches 4.5:1; the mark
and the borders of controls reach 3:1.

| Pair | Light | Dark |
| --- | --- | --- |
| Text on the page | 15.80 | 13.68 |
| Secondary text on the page | 7.04 | 7.62 |
| Links on the page | 6.02 | 7.83 |
| Links on hover | 7.78 | 9.99 |
| Text in the menu | 14.45 | 12.40 |
| Secondary text in the menu | 6.44 | 6.91 |
| Links in the menu | 5.51 | 7.09 |
| The current page in the menu | 6.29 | 9.52 |
| Code | 13.93 | 10.95 |
| Links in code | 5.31 | 6.26 |
| Notes | 7.44 | 8.36 |
| Control borders on the page | 3.08 | 4.42 |
| The mark's blue on the page | 6.02 | 3.25 |

## Type

- **Family**: Segoe UI on Windows, the system font elsewhere (`system-ui`,
  `-apple-system`), as in the PowerToys windows; code in Cascadia Mono, SF
  Mono, Menlo or Consolas. One family for everything that is not code.
- **Scale**: 1.25 (a major third) from a 16 px body: 13, 16, 20, 25 and
  31 px. Headings in semibold, body in regular.
- **Line height**: 1.6 for body text, 1.25 for headings.
- **Line length**: the text column is at most 46 rem, about 75 characters.

## Spacing and Shape

- **Grid**: 4 px. Spacing steps of 4, 8, 12, 16, 24, 32 and 48 px.
- **Radii**: 4 px for small things (code, menu items), 6 px for blocks and
  tables, and fully round for pills. Nothing else.
- **Depth**: no shadows on the page; lines and the menu's own color set
  areas apart.
- **Layout**: a fixed side menu 264 px wide beside the text. Below 900 px
  the menu folds behind a button in a bar at the top of the page.
- **Motion**: only the menu sliding open on narrow screens, in 150 ms, and
  none at all when the system asks for reduced motion.
