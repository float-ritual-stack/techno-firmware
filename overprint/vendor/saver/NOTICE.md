# Saver source provenance

These helpers come from Evan's [float-ritual-stack/saver](https://github.com/float-ritual-stack/saver), revision `5c425de55490135dd2435767956ed6acae013e2a` (author recorded by Git: `evan`). Saver supplied the visual reference; OVERPRINT is an independent sibling app in **techno-firmware**.

- `core.ts`: copied from `hooks/pieces/core.ts`, including the original comments and seeded random generator.
- `glyphs.ts`: copied from `tty/glyphs.ts`, including the original hand-drawn glyph geometry.
- `rules.ts`: the small stitch, square-distance and loom-wave functions extracted from saver's Hitomezashi, Canopy and Loom pieces during the first OVERPRINT prototype.
- `render.ts`: terminal text, Kitty graphics and PNG helpers extracted from `tty/saver.ts` during that prototype. Imports now refer to this local copy of `core.ts`.

`../../cli.ts` adapts saver's terminal lifecycle, resize handling, Kitty negotiation and event socket to run only OVERPRINT. The drawing kernels in `../../draw.ts` build on the three credited rules.

No saver checkout, plugin installation, submodule or symlink is required to build or run OVERPRINT. The inspected saver revision contains no LICENSE file; this note records provenance without inventing an upstream license grant. Original source comments are retained. The firmware repository's existing license and credits are unchanged.
