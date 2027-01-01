# CGALIB notes

Owner: Jeremy; Claude keeps it current at the end of each session. Read `claude/claude-agreement.md` first.

## Audit (24 Dec 2026)

Audit against `claude/retrolib-new-repo.md` (Claude, at Jeremy's request, 24 Dec 2026); committed 25 Dec.
- historiography started: chapter 1, a reconstruction from the git log and these notes
- `MAKE_LIB` is an option, default OFF as before
- `@author` added to 27 C files, and `; (c)` to 4 asm files
- README: trailing spaces in the banner removed
- The default build gives exactly the same warnings as the committed code (built from HEAD to compare).
- Jeremy's decisions on the audit (24 Dec): ignore the generated Makefile everywhere, one standard .gitignore, tidy up (except *.old), bump CGALIB, fix the warnings, the unified description in DSALIB, and the guide and audit script referenced from the agreement. `claude/retrolib-audit.sh --github --build` now prints ok for all eight repos.
- version 0.2.2, for cga_dim_t and cga_rect_t; bin/Makefile untracked; `cga_peek_vram_byte`'s W107 quieted, code unchanged; the 12 W202s for test functions left out of the run list quieted in the three test files. bin/CGA.lib and TEST.exe were not rebuilt
- `transfer.sh` and `vendor.sh` (Claude, at Jeremy's request, 24 Dec), identical in every repo: transfer.sh releases the library to lib/ and include/ from its own MAKE_LIB=ON build, refusing on any warning; vendor.sh copies a sibling's release in and updates the README table. Tested end to end in a scratch copy of all eight repos. first release made with it: CGALIB 0.2.2 in lib/CGA.lib and include/CGA/ (20 headers).
- Style fixes to the draft C style guide (DSALIB/claude/retrolib-c-style.md, Jeremy's decisions of 25 Dec), across all eight repos: 200 `if(` / `for(` / `while(` / `switch(` to `if (`, 19 `f(void)` to `f()`, 2 `void *p` to `void* p`, tabs expanded (465 lines, tab stop 4), one `} else {` joined. Machine code checked identical before and after for every changed file that builds, apart from assert line numbers in DOSLIB's test. The audit now checks these rules. CGALIB and MOUSELIB re-released from the tidied source, and CGA re-vendored into ACTORLIB.
- Releases and style guide (25 Dec): BIOSLIB 0.9.1, DOSLIB 0.8.5, ENVLIB 0.0.2 and MEMLIB 0.6.2 re-released with transfer.sh at Jeremy's request, and every consumer re-vendored from them (ENV←BIOS, MEM←DOS, CGA/MOUSE/ACTOR←BIOS+ENV), so vendored copies carry the renamed names. `retrolib-c-style.md` signed off by Jeremy and copied to every claude/ folder and the cspjst root; the agreement, setup guide and CLAUDE.md point to it, and the audit checks it is identical everywhere. The audit's vendored check now compares the files and the .lib, not only the version string.

## Handover (1 Jan 2027, late): chasing the beam on a VGA, 0.4.0

- **Why:** Jeremy's XT has a VGA card at present. ACTORLIB's hand cursor, drawn from the start of retrace, sank in the top fifth of the screen. Jeremy's idea: detect a VGA and sync differently there.
- **`cga_sync_vga.h` / `.c` (Claude wrote it at Jeremy's request):** `cga_sync_vga_init` asks ENVLIB if it is a VGA and times one refresh on the timer chip; `cga_sync_area_vga` is `cga_sync_area` by time instead of by counting lines. ENV.lib is now used for more than its version.
- **The figures:** a VGA in mode 6 is 449 scan lines at 70 Hz, each of the 200 drawn twice. Line 0 is 37 scan lines, 1.2 ms, after the start of retrace; a CGA takes 38 of its lines, 2.4 ms.
- **Why not count:** `cga_sync_area` would stop half way, and at XT speed a counting loop saw 9 of 400 lines in DOSBox-X.
- **Checked in DOSBox-X** (vgaonly, svga_s3): returns 3 scan lines after the beam has passed at full speed, which is the margin, and 5 to 7 at about XT speed. On Jeremy's XT with a VGA card, ACTORLIB's hand no longer sinks: "no more submarines" (1 Jan).

## Handover (1 Jan 2027): drawing over the edges, started

- **Bounders (Jeremy's idea, "bounding functions passed to blitters"; Claude wrote the code at Jeremy's request):** `cga_hi_bound.h` / `.c`, released as 0.3.0 and vendored in ACTORLIB, with `gfx_` names there. A bounder is told where an image wants to be and returns the pieces of it to draw, each wholly on screen. The blit and the save-under take the same bounder, so they can't disagree.
- **Written:** `cga_hi_bound_hang` (one piece or none), `cga_hi_blit_draw_bound`, `cga_hi_block_copy_bound` / `_paste_bound`, and `cga_hi_blit_draw_part_raw.asm`: `draw_raw` plus a start offset and a step over each row's hidden bytes. An image wholly on screen still goes through `draw_raw`.
- **Why it is cheap:** the sides are cut by whole bytes, as 640 is 80 bytes and the images are preshifted. The save-under needed no new asm, since a block copy packs any width.
- **Torus:** `cga_hi_bound_torus`, 1, 2 or 4 pieces with the same blitter. 640 divides by 8, so x mod 8, and so the preshifted copy, is the same on both sides.
- **Test:** `test_cga_bound` (Claude) compares all 16 KB of VRAM with a slow C reference, for hang and torus. It passes in DOSBox-X; breaking the blitter or the hang bounder on purpose makes it fail. Not run on 86Box or the XT. `main.c` doesn't call it.
- **Demo:** `src/DEMO/demo_bound.c` (Claude): a card over a dither, T for torus, H for hang, arrows to steer. `main.c` runs it at present, in place of `test_blit`. Run from bin. A scripted copy left the background intact after 400 frames in DOSBox-X; tearing can only be judged by eye.
- **Jeremy on the demo:** "excellent pretty good 60fps". Not said on which machine.
- **Next:** the README needs a Gallery now there is a demo (audit).
- **Watch:** an image wrapped top to bottom is in two places for the beam, so `cga_sync_area` can't treat it as one area.

## Handover (27 Dec 2026): cga_hi_bmp tidied, in-place init, 0.2.6 released

Next session: Jeremy sets it. Open: the real XT drag bench (Trello https://trello.com/c/s7Fn4KDc); `cga_hi_bmp_strip` has no init (the audit's `consider:`).

- **Repo state:** clean and pushed, up to ee33db4. Released: CGALIB 0.2.6 in lib/ and include/ (transfer.sh, 23 headers).
- **Slices split out (Jeremy asked; Claude moved the code, under his name; 0.2.4, a616221):** `cga_hi_bmp_slice.h` / `.c` hold `cga_hi_bmp_slice_t`, `_new` and `_free`. The type stays in the slice header (Jeremy), not a `_types.h`.
- **Rotates and invert split out (0.2.5, cc007b6):** Jeremy was uneasy with pixel operations in the bitmap container. `cga_hi_bmp_rotate.h` / `.c` (`rotate_right`, `rotate_right_all`; rotates are expected to become a family) and `cga_hi_bmp_transform.h` / `.c` (`invert`). Function names kept, per his 19 Dec decision. `cga_hi_bmp.c` is now lifecycle, file I/O, block allocation and `cga_hi_bmp_top`.
- **In-place init (0.2.6, 7530efd):** for consistency with Jeremy's older new / free / init trios. `cga_hi_bmp_init(bmp, w, h, block_count)` and `cga_hi_bmp_deinit(bmp)` (frees all blocks, keeps the struct; `@warn` never `cga_hi_bmp_free` a bitmap from init). `cga_hi_bmp_slice_init(slice, bmp, y, h)`, with no deinit, since a slice owns nothing. `_new` is `malloc` plus init, `_free` is deinit plus `free`. `cga_hi_bmp_free_blocks` keeps its count, for `alloc_blocks`' rollback (Jeremy chose a separate deinit). Bad arguments to `_new` are now reported by `perror` as `..._init`.
- **Checks (Claude):** every moved function's machine code is identical to before (only the `__FUNCTION__` string addresses moved). No warnings with `MAKE_LIB` on or off. A headless DOSBox-X test of the init calls (scratch, not in the repo): stack against heap results byte for byte, bad arguments, deinit twice, 300 leak rounds. Watcom's `_heapchk` is no use here: it reports a bad node after one `fopen` in an empty program.
- **Audit (LIBFORGE 80c86b7, synced to all eight):** `consider:` lines for `x_new` without `x_init`, and `x_init` and `x_free` without `x_deinit`. Advisory: they fail nothing.
- **ACTORLIB:** its notes and Trello (https://trello.com/c/4hRkMv1B) say to re-vendor 0.2.6 and add the new includes. Its minimum-version check holds only major.minor, so 0.2.6 needs a patch test, Jeremy's call.
- **Working rule (Jeremy, 27 Dec):** in a CGALIB session, don't fuss over ACTORLIB knock-ons: "youre cgalib besides its draft".

## Handover (26 Dec 2026)

- **0.2.3 (Jeremy asked, Claude made the change, under his name):** `cga_hi_bmp_new` sets all `CGA_HI_BMP_MAX_BLOCKS` slots to NULL, not only the first `block_count`, so a caller that raises `block_count` later (ACTORLIB's `gfx_bmp_optimise`) doesn't find heap garbage that `cga_hi_bmp_alloc_block` would take for a block (e420d39, released; 521c59d, the bump and release). ACTORLIB vendors 0.2.3.
- **img/ names in capitals (Jeremy, 26 Dec):** `CARDPACK.PBM`, `JOKER.PBM`, `JOKERNEG.PBM`; `test_cga_blit.c` opens `JOKERNEG.PBM`. `cga_plot.png` is README art; the audit skips web pictures.

## Handover (21 Dec 2026): retrace detector

Next session: Jeremy sets it. Open: run the new `bin/TEST.exe` on the real XT (expect "single retrace pulse, race or chase, cutoff 70"); the open items in the "20 Dec, late" handover below still stand.

- **Repo state:**
  - c2b86a4 (Jeremy): the `cga_sync_test_emu` declaration and comments in cga_sync.h (workshop).
  - 6144d70 (Claude, at Jeremy's request): `src/CGA/cga_sync_test_emu.asm`, the drag test change, bin/TEST.exe.
  - 1247bc3 (Jeremy): his DOSBox-X run in bin/DRAGTIME.TXT.
- **Tested by Jeremy (21 Dec) in DOSBox-X and 86Box: "all good".** His DOSBox-X run: double pulse, chase only, synced 60.0 on all paths, free 6.7 ms. His 86Box run: single pulse, race or chase, cutoff 70, synced 60.0 on all paths, free 6.3 ms, tick for tick the same as the 20 Dec race or chase runs. Both are in src/BENCH/blit_bench.md. Not yet run on the real XT.
- **Renamed 21 Dec (Jeremy):** `cga_sync_test_emu` is now `cga_sync_can_race`, with the return flipped. "test" clashed with the harness's `test_` names, and "emu" / "is_emulated" would be wrong on 86Box, an emulator that behaves like a real CGA. Commits before the rename use the old name.
- **`cga_sync_can_race()`:** returns 1 if 3DAh bit 3 pulses once per refresh, 0 if more than once or never. Raw asm, `value [al] modify exact [ax bx cx dx es]`. It waits for a BIOS tick to start, then counts rising edges over 4 ticks; 1 to 19 returns 1. It takes 220 to 275 ms.
  - Call it once, in the mode to be used: `cutoff = cga_sync_can_race() ? 70 : 0xFFFF` for `cga_sync_area` (race or chase, or always chase).
  - A 1 means the retrace bit can be trusted, not that the machine is real.
  - The ticks end the loop, so it doesn't hang on non CGA hardware, but interrupts must be on.
- **Claude's checks in headless DOSBox-X** (8 calls per mode set, beside a separate 5 s pulse count): machine=cga mode 6 gives 599 pulses, returns 0; modes 3 and 4 give about 300, return 1; vgaonly mode 6 gives 350 (70 Hz), returns 1; hercules gives none, returns 0. Rechecked after the rename and flip; Jeremy confirmed the renamed TEST.exe works on 86Box.
- **Drag test:** `drag_run_sync` takes the cutoff as an argument (`DRAG_RACE_Y` 70 or `DRAG_CHASE_ONLY` 0xFFFF), and DRAGTIME.TXT records which was used. DOSBox-X synced is back to 60 fps on all paths (120 / 83.8 with the fixed 70).
- **Sync visualiser (Claude, at Jeremy's request):** `test_hi_sync_visual()` in test_cga_blit.c. One card bounces around the grey screen, one synced step per frame: ENTER starts it at x 1 y 1, ENTER restarts it at x 2 y 1, ENTER exits. Untimed, for watching. It crosses every line, so where `cga_sync_can_race` allows it, it both races and chases. Claude's headless DOSBox-X check (1,000 frames per pass): 60 fps, background intact. `test_blit` runs it before the drag bench.
- **Decided (Jeremy, 21 Dec): in mode 6 the minimum drag step is x 2, y 1, to be used in drag and drop.** Confirmed after watching both in the visualiser: "2,1 is much more natural". Only the visualiser uses it so far; there is no drag and drop code yet.
  - **Why (Claude's working):** a mode 6 pixel is about 2.4 times taller than wide, so 2 across by 1 down is close to a square step (0.83 to 1). At 60 fps, crossing the screen takes 5.3 s at x 2 against 10.7 s at x 1; the 200 lines take 3.3 s at y 1. INT 33h's default mickey ratio is 2:1 the same way.
  - **Possible saving (Claude's note, not decided):** if x is always even, only 4 of the 8 preshifts are used, and the card strip would halve from 96,000 to 48,000 bytes, inside one segment. Every position must then be even, drops and snap-backs included.
  - **Drag bench (Claude's suggestion, not decided):** keep it at x 1, so it still covers all 8 preshifts. The step doesn't change the time per frame.
- **Historiography:** still missing.

## Handover (20 Dec 2026, late): race or chase, 60 fps on the 86Box XT

Next session: Jeremy sets it. Open: the version 2 drag bench on the real XT (Trello https://trello.com/c/s7Fn4KDc); wrapper bodies for `cga_hi_blit_and` / `_or`; `inline` in the header; the 5140 run. The earlier "evening" handover below still holds except where this one updates it.

- **Repo state:** clean and pushed, up to 0f5ec39.
  - 9ddad1a (Jeremy): optimised masked blit indexing.
  - 86f2af0 (Claude): drag_run_sync races or chases; the 86Box version 2 results in blit_bench.md.
  - a4fc938 (Claude): `src/CGA/cga_sync_area.asm`; drag_run_sync uses it.
  - 0f5ec39 (Jeremy): the `cga_sync_area` declaration in cga_sync.h (workshop), bin/DRAGTIME.TXT, bin/TEST.exe.
- **86Box XT, version 2, chase only:** free 6.3 ms per frame (159 fps, version 1 took 8.3 ms); synced only 52.8 fps horizontal and 40.4 vertical/diagonal. Each frame waited for a fresh retrace and then for the beam, so a card low on the screen finished after the next retrace and lost a whole refresh. DOSBox-X had shown 60 only because of its second, mid-screen retrace pulse.
- **Race or chase (Jeremy asked; Claude wrote):** `cga_sync_area(top, bottom, cutoff)`, raw asm, `parm [ax] [bx] [cx] modify exact [ax cx dx]`.
  - Race when top >= cutoff: wait for the retrace and go, finishing before the beam reaches the card.
  - Chase otherwise: wait for the retrace, then for the beam to pass line bottom - 1.
  - It compares once up front, and each path has its own retrace wait.
  - The drag calls `cga_sync_area(min y, max y + 40, DRAG_RACE_Y)`.
  - **Result on the 86Box XT:** 60.0 on every path, no tearing (Jeremy: "it looks beautiful on 86box!"). In DOSBox-X it shows 120 / 83.8 and tears worse than free running, because `cga_sync` there returns on the fake pulse: judge sync only on 86Box or hardware.
- **Cutoff rule:** CGA mode 6 vsync is at line 224 of 262, so display line 0 starts about 38 lines (2.4 ms) after the retrace; a line takes 63.5 us. With the update U lines long, race is safe while top >= U - 38, and chase while bottom <= 224 - U. For 6.3 ms (99 lines), race works from line 61 and chase up to a bottom of 125.
- **Decided (Jeremy, 20 Dec): cutoff 70, not 62.** The cutoff doesn't change fps; it only trades spare CPU per frame (race leaves about 10 ms, chase near the cutoff about 1 ms). 62 is the tearing edge; 70 is mid-overlap with about 0.5 ms slack either way. Recompute it from the real XT's update time if CPU gets tight. Jeremy: `cga_sync_area` gains nothing measurable over the C branch, but it is more intuitive and self-documenting, so it stays.
- **Unsynced:** Jeremy: for drag and drop, not syncing may be acceptable; to be seen on hardware.
- **Next (Jeremy, 20 Dec late): a retrace detector**, because sync choices differ between real or 86Box and DOSBox-X. Done 21 Dec: Jeremy asked Claude to write it, and it went into CGALIB, now named `cga_sync_can_race` (see the 21 Dec handover). The design as first noted:
  - **Test the behaviour, not the identity:** the question is whether 3DAh bit 3 pulses twice per refresh in mode 6, not whether this is DOSBox. Measuring that covers future DOSBox-X fixes and other emulators with the same quirk.
  - **How:** with mode 6 set, count rising edges of bit 3 over 4 BIOS ticks (about 220 ms). Expect about 13 at 60 Hz (real CGA, 86Box) and about 26 at 120 Hz (DOSBox-X); split at about 20. Claude's diagnostic: 599 edges in 10 s in text mode, 1,198 in mode 6. It must run in mode 6, since DOSBox-X gives a correct 60 Hz in text mode. Run it once at startup.
  - **Use:** no new code path, just the cutoff for `cga_sync_area`. Single pulse: 70 (race or chase). Double pulse: 0xFFFF (always chase), which gave a clean 60 in DOSBox-X; racing is what tears there.
  - **Identity checks** (a "DOSBox" string in the BIOS ROM, DOSBox-X's integration I/O ports) are possible but unverified by Claude, and they don't say whether a given build has the quirk.
  - **Where (Jeremy to choose):** CGALIB, as a CGA timing property next to `cga_sync` (e.g. retrace pulses per second in the current mode), or ENVLIB, as environment detection beside the adapter detection.
- **Attribution:** cga_sync_row and cga_sync_area are Claude's (new logic). The one-pass draw and paste-copy are Jeremy's, as workshop work (see the evening handover).
- **Historiography:** still missing.

## Handover (20 Dec 2026, evening): 60 fps drag with no tearing

Next session: Jeremy sets it. Open items: the version 2 drag bench on 86Box and the real XT (blit_bench.md has an empty slot); the earlier open items (wrapper bodies for `cga_hi_blit_and` / `_or`, `inline` in the header, the 5140 run) still stand.

- **Repo state:** clean and pushed, up to 270705b.
  - 330cece: committed by Claude with the trailer as all Claude's own; that overclaims. Jeremy's ruling (20 Dec): cga_sync_row.asm and the test changes are Claude's own work. cga_hi_blit_draw_raw.asm and cga_hi_block_paste_copy_raw.asm are workshop work, Claude reshuffling Jeremy's own routines (his AND and OR blits, his block paste and copy) into one pass and one call, so they are Jeremy's. The pushed commit was left as it is; this note is the correction.
  - 270705b (Jeremy): the workshop edits to cga_hi_blit.h, cga_hi_blit.c and cga_sync.h, plus blit_bench.md (Claude's version 2 write-up, committed under Jeremy's name), bin/TEST.exe and bin/DRAGTIME.TXT.
  - **For next time:** combining or rearranging Jeremy's existing routines counts as workshop work even when it lands in a new file. Claude's own is new logic (here cga_sync_row), tests, tools and their exes.
- **What changed (Jeremy's requests, Claude did the work; see the attribution above):**
  - `cga_hi_blit_draw` is now one pass: `cga_hi_blit_draw_raw.asm`, VRAM = (VRAM AND mask) OR image, `lodsw / and ax,es:[di] / or ax,[si+bx-2] / stosw`. Mask at DS:SI, image at DS:SI+BX, so `@warn` bmps[x mod 8] and masks[x mod 8] must share a segment (true for slices of one strip). Raw signature `(bmps, p, masks, w, h)`: masks (far), w and h on the stack, `ret 8`. The old two-pass inline draw is gone; `cga_hi_blit_and_raw` / `_or_raw` remain. Jeremy chose the wrapper to check entry only (no FP_SEG fallback, no i86.h).
  - `cga_hi_block_paste_copy(buf, p_old, p_new, w, h)`: `cga_hi_block_paste_copy_raw.asm` pastes the save-under at the old position, then copies the new position into it. The paste finishes first, so the areas may overlap.
  - Neither routine syncs (Jeremy: sync pulled out of both, one wait per frame by the caller). Sync-inside versions were tried first: two waits per frame halve the rate on a real CGA.
  - `cga_sync_row(row)`: `src/CGA/cga_sync_row.asm`, a far routine. Waits for retrace start (3DAh bit 3), then for display line 0 (bit 0 low), then counts line ends (bit 0 high) and returns as line row - 1 ends. Pragma `parm [ax] modify exact [ax cx dx]`.
  - test_cga_blit.c: `drag_start`, `drag_end`, `drag_run_free` (paste_copy, draw) and `drag_run_sync` (`cga_sync_row(max(y_old, y_new) + h)`, paste_copy, draw), with no `if` in either loop.
- **Results (DOSBox-X, machine=cga, cycles=324; Jeremy's run matched Claude's headless run):** free 6.7 ms per frame, 149 fps (version 1 took 9.7 ms, 103 fps). Synced 60.0 on all paths, and Jeremy saw no tearing. Details in src/BENCH/blit_bench.md.
- **Found on the way:** DOSBox-X raises 3DAh bit 3 twice per refresh in mode 6 (1,198 rising edges in 10 s, against 599 in text mode). A frame short enough to catch the second pulse reports 120 fps synced and tears, because the beam is mid-screen. Seen with both sync-inside versions: the horizontal card showed only its top third, and the vertical and diagonal cards sank at the ends of their runs. A real CGA has one vertical sync per refresh in mode 6, so DOSBox-X synced figures in mode 6 aren't trustworthy without the beam chase.
- **Beam chase reasoning:** the beam reaches display line 0 about 2.4 ms after the retrace starts, then 63.5 us per line. Updating behind the beam leaves about 14 ms (16.7 ms less the card's 2.5 ms) before it comes back to the card. The CPU waits up to 12.7 ms at the bottom of the screen.
- **ACTORLIB:** its vendored CGA headers and CGA.lib predate all of this; its notes say to re-vendor.
- **Historiography:** still missing.

## Handover (20 Dec 2026)

Next session: Jeremy sets it. Open items: bodies for the checked wrappers `cga_hi_blit_and` and `cga_hi_blit_or` (declared in cga_hi_blit.h, no body in cga_hi_blit.c; tests call the raw entries or `cga_hi_blit_draw`); whether `cga_hi_blit_draw` stays `inline` in the header; the drag bench on the real IBM XT and on Jeremy's IBM 5140 Convertible (Trello "CGALIB: blit drag bench on the real IBM XT").

- **Repo state:** clean and pushed, up to 7641f0d. src/main.c holds the test runner again (test_blit runs test_hi_blit_drag).
- **Working rule (Jeremy, 20 Dec):** don't run ahead. Claude reviewed `cga_hi_bmp_strip_slice` after Jeremy said "done and tested", which was the step he was about to ask for: "it was not unwelcome but it was next which is frustrating". Wait for Jeremy to set the next step; review only when asked.
- **Done 20 Dec:**
  - `cga_hi_bmp_strip_slice(strip, n)` (Jeremy): returns a `cga_hi_bmp_slice_t` of cell n via `cga_hi_bmp_slice_new`, freed with `cga_hi_bmp_slice_free`. The old `select` is gone. The strip manager is complete (Trello Done).
  - `cga_hi_blit_and_raw` (Jeremy's fix): `OB0` was `add di` and should be `sub` (copied from OB1). Only odd byte widths broke, which includes the 40-pixel cards.
  - `cga_hi_blit_or_raw` (Jeremy, Claude fixed the slips from copying the AND routine at his request): `or bx, 7` should have been `and bx, 7` (it read pointers up to 2.5 KB past the table), plus the comments. In cga_hi_blit.h (Claude, at his request): the OR pragma named `cga_hi_blit_and_raw` (so Watcom called the decorated `cga_hi_blit_or_raw_`), and the include was `"..\cga_sync.h"`, which wcc on the Mac can't open.
  - `cga_hi_blit_draw` = AND the mask, then OR the image. Jeremy removed its `cga_sync()`: the caller syncs as needed ("pro re nata").
  - Raw loaders (Claude, at his request): `cga_hi_bmp_load_raw` and `cga_hi_bmp_strip_load_raw` print `file "<path>" cannot be opened` before the perror, with errno preserved.
- **Card art (Claude, at his request; img/CARDPACK.PBM and .CG8):** 40 x 40 cells, 60 in the strip. 0..51 are faces, 52 is the old solid shape (unused), 53 is the mask, 54..59 are backs. The rule a masked draw needs: in the CG8, face AND mask == 0 everywhere. Outside the card (the 12 rounded-corner pixels and the 8-pixel margin, columns 32..39), faces and backs are 0 and the mask is 1; inside the card the mask is 0. Fixed in the PBM (1 = black, the CG8 is inverted), then regenerated with dos/PBM2CG8.EXE in headless DOSBox-X. Checked across all 8 preshift blocks; nothing changed inside the cards.
- **Tests (Claude, src/TEST/test_cga_blit.c, all run by Jeremy):** test_hi_blit_and (mask holes in white); test_hi_blit_draw (24 cards over black, then over AAh/55h grey, `new_grey()` helper); test_hi_blit_circle (all 58 faces and backs in a ring, 256-entry Q8 sine table, rx 192 = 2.4 x ry 80 for mode 6 pixel aspect); test_hi_blit_drag (timed save-under drag: block paste, block copy, draw; horizontal, vertical and diagonal; free and synced; appends to DRAGTIME.TXT).
- **Bench (src/BENCH/blit_bench.md):** 86Box IBM XT with CGA: 8.3 ms per frame, 120 fps free, synced locks to 60.0, about 8 ms of each frame spare. DOSBox-X: 9.7 ms. Direction makes no difference. Possible tearing in the top half: the update takes about 8.3 ms and the beam reaches row 80 about 9 ms after the sync. For the 5140: LCD ghosting, `cga_sync` may hang if 3DAh bit 3 doesn't toggle, VRAM timing may differ.
- **Attribution rule (Jeremy, 20 Dec 2026, "the Rembrandt rule"):** Claude owns and commits, with the trailer, work that is Claude's own: tests, tools and their exes, files Claude creates. Boilerplate, and edits Claude makes on Jeremy's files at his direction, go into Jeremy's commits under his name, with no trailer, as workshop work. In the agreement of all six repos from 20 Dec 2026.
- **Authorship not in blame:** Jeremy committed Claude's work without a Co-Authored-By trailer in 1693b4a (OR fixes, header pragma/include, card art, test_hi_blit_draw and test_hi_blit_circle) and 7641f0d (test_hi_blit_drag, blit_bench.md, the loader messages). These notes are the record. 91c1b55 (test_hi_blit_and) carries the trailer and names Jeremy's two constants.
- **Naming refactor (decided 19 Dec):** done in edbf9ec. Macro prefix `CGA_HI_BMP_` (was `CGA_BMP_HI_`). "block" = one preshift copy, "cell" = one bitmap in a strip: `block_size`, `block_count`, `blocks[]`, `cga_hi_bmp_alloc_blocks` / `free_blocks`, `CGA_HI_BMP_MAX_BLOCKS`, `CGA_HI_BMP_OFFSET_BLOCK_SIZE` / `_BLOCK_COUNT` / `_BLOCKS`. PBM functions are `cga_hi_bmp_load_pbm` / `save_pbm` (P4 is the only form, so the suffix was dropped). Rejected by Jeremy: the block-operation renames (invert, rotate_right, rotate_right_all -> preshift, top -> dump) and `_raw` -> `_cg8` / `_st8`; those keep their names. File formats unchanged.
- **pbm2str8** (364ffc5, Claude's, src/pbm2str8.old): `pbm2str8 <file.pbm> <cell height>`. Run headless in DOSBox-X on CARDPACK.PBM at 48: 96,012 bytes, the first 96,008 identical to img/CARDPACK.CG8, footer 0030 0032. Its stderr messages (bad height, no args) weren't seen, since DOS can't redirect stderr. Jeremy confirmed it works.
- **DOSBox-X headless** works for checking a tool: `/Applications/dosbox-x.app/Contents/MacOS/dosbox-x -defaultconf -nopromptfolder -fastlaunch -c "mount c <dir>" -c "c:" -c "RUN.BAT"`, with `exit` at the end of RUN.BAT and output redirected to files; wrap it in `perl -e 'alarm 60; exec @ARGV'` (macOS has no `timeout`). Its "8087 only fpu code" log lines are the emulator's, not errors.
- **Historiography:** still missing; not started this session either.

## Handover (15 Dec 2026)

Next session (15 Dec): finish cga_hi_blit_draw (the OR half), then the bitmap strip manager. Superseded by 19 Dec above for the strip.

- **Repo state:** clean and pushed, up to b946c50.
  - 7f135ef: cga_hi_blit_and_raw (CGA/HI/cga_hi_blit_and_raw.asm) and its checked wrapper; header entries for AND and OR; cga_hi_blit_draw as an `inline` wrapper in cga_hi_blit.h; odd-width byte-copy loop setup corrected in the paste routines and block_copy_raw.
  - b946c50: the AND routine updated; the cga_hi_blit_paste wrapper; the test runner switched to test_hi_blit_paste; the OR path disabled.
- **Decided (Jeremy, 15 Dec):** blit_draw is an AND pass with the masks, then an OR pass with the bitmaps: two raw asm routines, each in its own file, called from a C wrapper. Inner loop `lodsw / and ax,es:[di] / stosw`: the same clocks as `and es:[di],ax / inc di` x2 on the 8086, 286 and 386, and a byte shorter, which helps the bus-bound 8088.
- **Open, found by Claude on 15 Dec** (compiled with the Debug flags, not linked):
  - The commented-out OR pragma still names `cga_hi_blit_and_raw`. When it is uncommented it must name `cga_hi_blit_or_raw`, or the call goes to Watcom's decorated `cga_hi_blit_or_raw_` and won't match the asm's public.
  - `inline` on cga_hi_blit_draw in the header: the Debug build doesn't inline it. Each .c that includes the header emits its own `cga_hi_blit_draw_` and calls it. Whether two such objects collide at link isn't checked.
  - `cga_hi_blit_or_raw.asm` holds only `end`.
- **Bitmap strip manager (to design, no decisions yet):** takes a strip of vertical bitmaps as a resource (a cga_hi_bmp_t from load_raw, e.g. CARDPACK.CG8) and hands out the nth bitmap. Points raised: it must hand out an 8-pointer table (tab[k] = data[k] + n * bytewidth * h), not a char*; precompute every table (32 bytes each, 1,664 for 52 cards) or build one on demand (a static buffer is overwritten, and draw needs a bitmap table and a mask table at once); masks are a second strip with the same geometry; count = height / h; n >= count gives NULL; it either owns or borrows the cga_hi_bmp_t.
- **Historiography:** still missing. The agreement says to start it in a session in this repo, and this one didn't. Start it next session (chapter 1 reconstructed from the git log).
- **Elsewhere:** synergy's WELFARE has received the RETROLIB handover (synergy 4fb3857, history chapter 9). BIOSLIB is one commit behind origin (0dd86eb "Update README to include progress section", made on GitHub) and hasn't been pulled.

## Handover (13 Dec 2026)

The next session is in CGALIB, to implement cga_hi_blit_draw (AND mask, then OR image), the last Todo card. Board: https://trello.com/b/MJ5thSFN/cgalib. The parent blitter card ("HI RES preshifted bitmap blitter") is in Done: card art, rotate-right (standing in for shift right), preshift and masks are complete, and medium res (in its description) comes later. Each function in cga_hi_blit.h has its own card, labelled CGALIB and HIGH. Done: cga_hi_screen_paste, cga_hi_screen_copy, cga_hi_block_paste, cga_hi_block_copy, cga_hi_blit_paste (reworked 13 Dec), and "change default colour in hi mode". The old checklist items sit in a "Split out to own cards" checklist on the parent card, because the tools can't delete check items.

**Repo state (CGALIB, main):** clean and pushed, up to 618584e.
- a7dc8f9: step comments in cga_hi_blit_paste_raw.asm renumbered to match the block files.
- Later on 13 Dec (repo housekeeping, no blitter change): the claude/ folder, AI policy and README note; the shared README description; 0d1f192 adds the CGA_MIN_ENV_VERSION check in cga_version.c (Claude's code, with reason and trailer; compiled and the check proven to fire, not yet through a real cmake build); 618584e adds the README Dependencies section.
- 807a531: cga_hi_screen_copy and test_hi_screen_copy.
- ebd43bb: cga_hi_block_paste (C wrapper) + cga_hi_block_paste_raw (asm) and test_hi_block_paste.
- 4312ef2 / 85ebb15: blit_paste_raw reworked to stack args and block order; test_hi_blit_paste steps x by 1.
- 2775398: cga_hi_block_copy + cga_hi_block_copy_raw, test_hi_block_copy, paste asm files renamed to *_paste_raw.asm.
- main.c is the test runner (cga_puts, then test_blit()). test_blit() runs only test_hi_block_copy; the others are commented out. The tools are built by temporarily swapping in a tool main, then renaming TEST.exe and moving it to dos/. Their sources are kept as src/*.old so the *.c glob skips them. The CGA_SOURCES and ASM_SOURCES globs run at cmake configure time, so a new .c or .asm needs a reconfigure.
- Implemented in cga_hi_blit.h: screen_paste, screen_copy (inline asm); block_paste, block_copy, blit_paste (C wrappers with NULL/zero checks) over *_raw asm. blit_draw is declared but commented out until written.
- Expected warnings: W202 for test functions not called because the runners are commented out; W107 in cga_vram.c cga_peek_vram_byte (value returned in AL from inline asm, intended).

**Build flags:** bin/ is a CMAKE_BUILD_TYPE=Debug build, and its C_FLAGS end with -d2 after -ox, which turns optimisation off. Disassembly checks must use the real flags (bin/CMakeFiles/TEST.dir/flags.make), not plain -ox: the first block_paste read p from BX/CX inside _asm, which worked at -ox but crashed in the Debug build because the NULL check loads buf into BX/CX. Inside an _asm, read params by name; registers are only guaranteed at entry to a #pragma aux or naked routine. Open Watcom is at /opt/watcom (armo64 binaries: wcc, wasm, wdis).

**Watcom and DS (checked by disassembly, 13 Dec):** under -ml, DS is scratch. Compiled C loads DS from far pointers and returns without restoring it, reaches DGROUP through SS (ss:_g), and reloads DS after any call, even to a #pragma aux routine whose modify list omits ds. So no asm block needs to save DS, and none does now. The _asm blocks save the general registers they use automatically. The pragma aux modify lists of cga_hi_blit_paste_raw and cga_puts include ds for documentation. A label may end an _asm block. Claude first said the opposite (that DS had to be restored) and was wrong. Caveat (rechecked 13 Dec, wcc -ml -0 -ox): the compiler doesn't track DS writes inside _asm, so DS is scratch only across a real call. When a function containing an _asm that sets DS was inlined into a caller in the same file, the caller then read through [bx] without reloading DS, still assuming it held the far pointer's segment. This matters only if such a function is called from within its own .c under -ox; no current asm-bearing function is (the only same-file call, cga_hi_bmp_rotate_right_all to cga_hi_bmp_rotate_right, stays a real call with the project flags, and DS is reloaded at the top of its loop).

**Design (decided):**
- Positioned routines are a C wrapper (NULL / zero checks only) over a *_raw asm routine, one per file (WASM labels are global per file, no `option scoped`): cga_hi_block_paste_raw.asm, cga_hi_block_copy_raw.asm, cga_hi_blit_paste_raw.asm. Convention: #pragma aux name "*" parm routine [dx ax] [cx bx] modify [ax bx cx dx si di ds es]; buf/bmps DX:AX, p CX:BX (CX = y, BX = x), w [bp+6], h [bp+8], ret 4. Same step order in all three: push bp / mov bp,sp / cld; 1. VRAM pointer via CGA_ROW_OFFSETS; 2. buffer pointer; 3.0 byte width, 3.1/3.2 strides; 4.x odd byte width (movsb + rep movsw); 5.x even (rep movsw). Labels WODD etc. are kept even where unused (user's choice).
- C style (Jeremy, 18 Dec 2026): `if (` with a space. Older files mix `if(` and `if (`; new code, Claude's included, uses `if (`.
- Block paste/copy keep the strides in BP (2000h - bytes, to bank 1) and BX (1FB0h + bytes, back to bank 0). blit_paste_raw is there to test self-modifying code: it patches the same strides into the loops' add/sub imm16s (placeholder 0C0DEh, first done in 89c5498), and says so in its top comment.
- screen_copy/paste are inline asm in cga_hi_blit.c: rep movsw 40 words per row, then add 1FB0h to reach the bank 1 row and sub 2000h to return to bank 0, as immediates (registers were no quicker). CGA_BYTES_PER_BANK is 1F40h (8000 visible bytes), not 2000h; using it as the bank step garbled the screen.
- Naming by alignment, header order screen, block, blit. `screen` = the whole 640 x 200, buf a row-order raster, 80 x 200 = 16,000 bytes (e.g. a cga_hi_bmp_t's data), and the routine does the bank interleave. `block` = byte-aligned (low 3 bits of x ignored), cga_hi_block_copy (VRAM to buf) and cga_hi_block_paste (buf to VRAM). `blit` = preshifted and pixel-positioned (x mod 8 picks the block; "sprite" was tried and dropped), cga_hi_blit_paste (opaque) and cga_hi_blit_draw(bmps, masks, p, w, h) (AND mask, then OR image). w is in pixels, rounded up to whole bytes. No clipping.
- All positioned routines take a packed uint32_t p (y high word, x low word). bmps/masks are const char** tables of 8 preshifted blocks, each set through its own pointer table.
- The save-under copy is a separate pass from the blit draw; combining them to save a call and return was dropped.
- No code runs from the mouse interrupt except updating a global mouse info struct. All drawing happens in the main loop, so reentrancy isn't an issue for the self-modifying blitters.
- Foreground colour: cga_hi_set_foreground_colour updates the BDA shadow at 0040:0066h (keeping bits 7-4) and writes 3D9h. It needs CGA emulation: DOSBox-X with machine=svga_s3 ignores 3D9h in mode 6, so the user's DOSBox-X is now set to machine=cga.

**Bitmap prep (DOS tools, PPM2CGA style, files and wildcards):**
- pbm2cg8: load PBM → invert → rotate_right_all → cga_hi_bmp_save_raw, same name with .CG8. .CG8 is the native save_raw format with all 8 preshifted blocks. img/CARDPACK.CG8 is a 40 x 2400 strip, 96,008 bytes, and works. Card i is data[k] + i * 5 * h, with no cutting.
- pbm2neg: load PBM → invert → cga_hi_bmp_save_pbm_P4, so the image is already in CGA polarity for cga_hi_screen_paste (load with cga_hi_bmp_load_pbm_P4(file, 1), pass data[0]). joker.pbm → JOKERNEG.pbm shows correctly (in yellow) with screen_paste.
- cga_hi_bmp_save_pbm_P4 writes block 0 with the strict P4 header, follows save_raw for errors, and returns the bytes written or 0. Claude wrote it at the user's request, after first putting a local copy in main.c; that's the reason for the library-gaps rule.

**Tests (src/TEST/test_cga_blit.c, all pass in DOSBox):** test_hi_block_paste and test_hi_blit_paste (CARDPACK.CG8 card 0, x 275..294 and y 4..23 by 1: block jumps right only at x mod 8 == 0, blit moves 1 pixel per step; 20 steps because each getchar ENTER echoes a newline in mode 6 and more than 25 scroll the screen); test_hi_block_copy (pattern, copy 200 x 97 at 163,51, invert, paste back in place, then cls and paste at 8,8); draw_hi_pattern() is a shared static helper; test_hi_screen_paste (jokerneg.pbm, yellow foreground); test_hi_screen_copy (draw_hi_pattern: border, diagonals, a line fan and points over both banks; copies to a bitmap, inverts it, cls, pastes it back as a negative).

**Board history:** asm cards 1/7–4/7, 6/7 and 7/7 are in Done (1/7, 3/7 and 4/7 superseded by the blit asm). 5/7, the VRAM compare harness, was abandoned as redundant and archived. The 86Box/XT bench in 6/7's and 7/7's "done when" wasn't run, and the README performance card is still open.

**RETROLIB structure (decided 13 Dec 2026):** the six libraries stay lightweight and standalone: each keeps its own copy of the agreement, there is no central unit, and no synergy-style welfare. Jeremy: "welfare is a powerful part of "serious" projects but introduces friction to coding projects its my call and id rather make progress and police myself". A handover describing this way of working sits untracked in `~/synergy/handover/handover-2026-12-13-retrolib-to-welfare.md`; its two open questions (copies or pointers, welfare or not) are answered by that decision. Synergy, if wanted, runs in its own fresh Claude Code session in `~/synergy` ("Read synergy-wakeup-sop.md"), not from a RETROLIB session.

**MOUSELIB:** MOUSELIB is at 0.2.0 with the polling set done, which is enough for drag and drop. Its history is in MOUSELIB/claude/mouselib-historiography.md.

## Legacy: Claude's code before 13 Dec 2026

Before 13 Dec 2026, commits didn't have to say when Claude wrote library code, or why, so `git blame` can't show Claude's part in older lines. Known from the 13 Dec 2026 session and CLAUDE.md; earlier sessions weren't audited. All were committed by Jeremy with no trailer:
- c8a4010: `cga_hi_bmp_save_pbm_P4`, written by Claude at Jeremy's request (first as a local copy in main.c, which led to the library-gaps rule).
- ebd43bb: `cga_hi_block_paste_raw.asm`. Jeremy wrote the routine as inline asm; Claude moved it into its own .asm file and changed the entry (registers, then stack args) at his request.
- 4312ef2: `cga_hi_blit_paste_raw` reworked by Claude at Jeremy's request: stack args for w and h, and the step order of block paste.
- 2775398: `cga_hi_block_copy_raw.asm`, written by Claude as the mirror of Jeremy's block paste; its C wrapper and header entries.
- a7dc8f9: comment renumbering in `cga_hi_blit_paste_raw.asm`.
