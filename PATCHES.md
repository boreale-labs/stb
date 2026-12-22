# Local changes to stb

What the `aurore` branch changes in [nothings/stb](https://github.com/nothings/stb). Up to
date with upstream's `2186693` (2026-12-11). To update: README, "Following upstream", then check
each point below. Every other file is
upstream's, but for the project files (README, `.github/`, `ci/`). Projects pin a commit of
`aurore`. `ci/truetype_test.c` and `ci/image_test.c` test the changes below.

Removed from upstream, to be removed again if an update brings them back: `.NO_AI/`,
`SECURITY.md`, `.github/ISSUE_TEMPLATE/`, `.github/PULL_REQUEST_TEMPLATE.md` and
`.github/workflows/ci-fuzz.yml`, which speak for upstream's own repository. Upstream's
`README.md` and `CONTRIBUTING.md` are `docs/upstream-readme.md` and
`docs/upstream-contributing.md`.

## `stb_image.h`

Two lengths computed in `size_t` (CodeQL `cpp/integer-multiplication-cast-to-long`):
`memcpy(dest, cur, (size_t) x*img_n)` in the PNG unfilter code, and the `memset` of the
JPEG coefficients. Same pictures.

## `stb_truetype.h`

- `stb_truetype.h`: not an upstream file. It is v1.28 with two local changes, kept
  when updating. Upstream's own fixes were ported by hand (the layout differs, so
  a merge does not apply).
  - The streaming option (`STBTT_STREAM_TYPE`, from htcw): data is read through
    `ttBYTE/ttUSHORT/ttSHORT/ttULONG(data, offset)` instead of pointer
    arithmetic; the file is also reformatted.
  - Glyph parsing bounded by the glyph's data (CVE-2026-18497).
  - Ported from 1.27/1.28: symbol cmap fallback, cmap format 4 `idDelta` applied
    to `glyphIdArray` entries, `stbtt_GetGlyphBox` return value for CFF,
    `start_off` look-ahead at the end of a contour, composite glyph transform
    (no double scaling, `SCALED_COMPONENT_OFFSET`), missing `return` in the CFF
    subroutine lookup, GPOS minor version 1, extension lookups (type 9) and value
    format 68, kerning falls back to the `kern` table when GPOS gives 0, no
    division by zero in the rasterizer, missing-glyph copy across ranges, `equal`
    renamed `stbtt__equal`, empty SDF bitmaps zero their outputs, SDF epsilon,
    and the new vertical metrics, underline metrics and `stbtt_ScaleForPixelWidth`.
  - Not ported: `stbtt_GetFontNameDefault` and its UTF-16 conversion (not used here;
    the streaming mode would need its own copy), the `const int *` of
    `array_of_unicode_codepoints`, and comment-only changes.

## `stb_truetype.h`: integer types outside the implementation guard (2026-12-21)

`stbtt_uint8` to `stbtt_int32` were typedef'd only under `STB_TRUETYPE_IMPLEMENTATION`, but
the declarations of the SVG and font-name functions use `stbtt_uint32`, so a file that
includes the header without the implementation (Aurore's tests) did not compile. The
typedefs now come before the guard.

## `stb_truetype.h`: GPOS lookup list offset (2026-12-21)

`stbtt_GetGlyphKernAdvance` found no kerning in a font whose pairs are in GPOS (Aurore's
text font, Inter): the lookup list was read at `lookupListOffset` from the start of the
font instead of from the start of the GPOS table (`info->gpos + lookupListOffset`), in
`stbtt__GetGlyphGPOSInfoAdvance` and `stbtt_KernTableCheck`. Text drawn through this copy
had no kerning. Checked against stb 1.28's own copy on Aurore's three fonts: same advances
for every pair.
