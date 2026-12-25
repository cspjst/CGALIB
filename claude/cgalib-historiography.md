# CGALIB historiography

Why CGALIB is the way it is: what was considered, what the measurements said, and who decided. Chapters run in date order; times are GMT. Earlier chapters are only changed to correct facts.

CGALIB is RETROLIB's CGA graphics library: plotting, lines, bitmaps and blitting in mode 4 (320 x 200) and mode 6 (640 x 200). It vendors BIOSLIB and ENVLIB, and ACTORLIB stands on it.

---

## 1. From plotting to a 60 fps card drag (6 Nov–21 Dec 2026, reconstruction)

*Reconstructed by Claude on 24 Dec 2026 from the git log and `claude/cgalib-notes.md`. The notes record 13–21 Dec in detail, and the decisions they name are Jeremy's; earlier steps are inferred from commits.*

### 1.1 Plotting and lines (6–16 Nov)
- **6–13 Nov:** repo, Watcom DOS build, then versioning and BIOSLIB and ENVLIB integration (13 Nov).
- **14–16 Nov:** medium (mode 4) and high (mode 6) resolution plotting with benchmarks, VRAM helpers, and Bresenham lines in both modes. Version 0.1.9 on 15 Nov. The README's gallery and plotting performance sections date from here.

### 1.2 Bitmaps (20 Nov–1 Dec)
- Hi-res bitmap save and load, PBM loading (with comments, then P4), right rotation, and the card art, CARDPACK.pbm (28 Nov). The first blits worked across the odd and even banks by 30 Nov. On 1 Dec build artefacts were tracked, and BIOS.lib and ENV.lib vendored.

### 1.3 An asm blitter (11–15 Dec)
- 11 Dec: the 8086 assembly blitter. 12 Dec: the API named "blit", and the card pack preprocessed into the preshifted CG8 format (`pbm2cg8`). 13–15 Dec: screen paste and copy, block copy and paste for save-unders, and the masked AND and OR blits.
- 13 Dec: the agreement and `claude/` folder. The same day Jeremy decided the RETROLIB structure: each library standalone, with its own copy of the agreement and no central unit (notes).

### 1.4 Strips and slices (16–19 Dec)
- A "stack" of bitmaps became the bitmap strip (renamed 16 Dec), then cells, a strip footer, raw strip files (.ST8, `pbm2str8`), and slices: views of one cell. The bitmap calls were renamed to "block" terminology on 19 Dec.

### 1.5 The drag at 60 fps (20–21 Dec)
- **20 Dec:** the drag benchmark; one-pass masked draw, block paste-copy and beam-chase sync; then `cga_sync_area`, which races the beam or chases it per frame. On the 86Box XT, version 2 of the drag took 6.3 ms per frame (version 1: 8.3 ms) and held 60 fps synced (notes; `src/BENCH/blit_bench.md`). Claude wrote `cga_sync_area` at Jeremy's request.
- **21 Dec:** a retrace detector, because DOSBox-X raises the retrace bit twice per refresh in mode 6; renamed `cga_sync_can_race` with its return flipped (Jeremy: "test" clashed with the harness names, and "emu" would be wrong on 86Box). The sync visualiser led Jeremy to decide the mode 6 drag step: x 2, y 1, "much more natural". Version 0.2.1.

### 1.6 Since
- 24 Dec: `cga_dim_t` and `cga_rect_t` added to `cga_types.h` (Jeremy), for ACTORLIB's `gfx_` layer.

**What it adds up to:** in six weeks CGALIB went from plotting pixels to a masked, preshifted, save-under card drag that holds 60 fps on an emulated 4.77 MHz XT, which is what made ACTORLIB possible.

**Sources:** CGALIB git log (6 Nov–24 Dec 2026); `claude/cgalib-notes.md` (handovers 13–21 Dec); `src/BENCH/blit_bench.md`.
