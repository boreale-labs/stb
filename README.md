<div align="center">

<picture>
  <source media="(prefers-color-scheme: light)" srcset=".github/readme/banner-light.webp">
  <img src=".github/readme/banner-dark.webp" alt="stb: Boréale's fork of stb, C headers for images and fonts" width="760">
</picture>

</div>

# stb

A fork of [stb](https://github.com/nothings/stb), Sean Barrett's single-file libraries for C and C++. The `aurore` branch is upstream's `master` plus a few fixes, mostly in the font library.

It is the copy of stb shared by the projects of [Boréale](https://boreale.dev/?utm_source=github&utm_medium=readme): [nanovg](https://github.com/boreale-labs/nanovg) includes it as the submodule `extern/stb`, and [Aurore](https://github.com/boreale-labs/Aurore), [boreale-kit](https://github.com/boreale-labs/boreale-kit), [PlayGuard](https://github.com/boreale-labs/PlayGuard) and [Pulka](https://github.com/boreale-labs/Pulka) get it through nanovg.

[![Build](https://github.com/boreale-labs/stb/actions/workflows/build.yml/badge.svg)](https://github.com/boreale-labs/stb/actions/workflows/build.yml)
[![status: internal fork](https://img.shields.io/badge/status-internal%20fork-orange)](README.md)
[![license: MIT or public domain](https://img.shields.io/badge/license-MIT%20or%20public%20domain-blue.svg)](LICENSE)

[Local changes](PATCHES.md) · [Upstream's README](docs/upstream-readme.md) · [Releases](https://github.com/boreale-labs/stb/releases)

> [!NOTE]
> Looking for stb itself? Take it from [nothings/stb](https://github.com/nothings/stb). Only the headers below are tested here.

## What differs from upstream

| File | What the fork changes | Why |
|---|---|---|
| [`stb_truetype.h`](stb_truetype.h) | Glyph parsing stops at the end of the glyph's data (CVE-2026-18497) | A damaged glyph no longer makes an app read past its data. The rest of the file is trusted, as upstream warns: only open fonts you trust |
| | A streaming option, `STBTT_STREAM_TYPE` | Consoles with little memory read a font from its file instead of loading it whole |
| | The integer types are declared before the implementation guard | The header can be included without its implementation |
| [`stb_image.h`](stb_image.h) | Two lengths computed in `size_t` | No overflow of an `int` on a large picture; same pixels |

`stb_truetype.h` is not upstream's file with a patch on top: the streaming option reformats
all of it, so upstream's own fixes are ported by hand. [`PATCHES.md`](PATCHES.md) lists every
change and every port. The other files, `stb_image_write.h` included, are upstream's,
unchanged.

## Following upstream

`master` mirrors `nothings/stb` and takes no commit of ours; [`PATCHES.md`](PATCHES.md) says
up to which of its commits `aurore` goes. To bring its news in:

1. Update `master` (GitHub's "Sync fork"), and branch from `aurore`.
2. `git cherry-pick -x <last commit taken>..origin/master`: each commit keeps its author and
   says where it comes from, and is signed on the way (`aurore` takes signed commits only,
   upstream's are not, so a plain merge would be refused). `stb_truetype.h` conflicts whenever
   upstream touched it: keep the fork's file and port the change by hand.
3. Go through `PATCHES.md`, check each point, write down what was ported and the new last commit.
4. Open a pull request to `aurore`, merged with a **merge commit** so that the authors stay
   distinct.

**Nothing goes the other way.** stb's authors
[do not accept](docs/upstream-contributing.md) code, reports or reviews made with AI, and
this fork is maintained with AI assistants (see below). Please do not send its changes, or
problems found with it, to `nothings/stb`.

## Documentation

Each library is documented at the top of its own file. Upstream's README, with the list of
libraries and the questions people ask, is kept in
[`docs/upstream-readme.md`](docs/upstream-readme.md) (its links to files start from the root
of the repository).

| Path | Content |
|---|---|
| `stb_*.h`, `stb_vorbis.c` | The libraries |
| [`ci/`](ci/) | The fork's tests: kerning, damaged glyphs, streaming, images read back; the two small fonts they use |
| [`tests/`](tests/), [`tools/`](tools/), [`data/`](data/), [`docs/`](docs/) | Upstream's |

Releases (`vX.Y.Z`, [changelog](https://github.com/boreale-labs/stb/releases)) number the
fork as a whole; each header keeps upstream's version, written at its top.

## Contributing

Pull requests go to the `aurore` branch of this repository and are squashed, except
those that bring upstream's commits. A change to a header comes with its line in `PATCHES.md` and its test in `ci/`.
Bugs of this fork go to [its issues](https://github.com/boreale-labs/stb/issues).

## How it's made

[![Human-led, AI-assisted](https://raw.githubusercontent.com/boreale-labs/boreale/main/branding/badge-ai.svg)](https://boreale.dev/how/?utm_source=github&utm_medium=readme)

The fork is maintained by [JigSawFr](https://github.com/JigSawFr), a full-stack
engineer who has shipped production software for years, with AI coding
assistants as part of the toolbox.

- **I decide**: what is taken from upstream, and what ships.
- **AI helps write**: adapting patches, docs and tests.
- **I review everything**: every change is read, built and tested before it
  reaches `aurore`.

The original stb code is the work of its authors, who take no part in this fork; nothing
here calls an AI service.

## License and credits

**MIT or public domain**, at your choice, unchanged from stb: see [`LICENSE`](LICENSE). stb is
the work of Sean Barrett and its contributors, named in each file; `stb_dxt.h` is by Fabian
"ryg" Giesen; the streaming option of `stb_truetype.h` comes from htcw. This fork keeps their
copyright and credits.

This fork is not affiliated with or endorsed by the stb project.
