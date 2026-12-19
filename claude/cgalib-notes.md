# CGALIB notes

Owner: Jeremy; Claude keeps it current at the end of each session. Read `claude/claude-agreement.md` first.

## Handover (19 Dec 2026, late)

Next session: write the body of `cga_hi_bmp_strip_slice` (declared in the header, no body yet), then use it in a test. cga_hi_blit_draw's OR half (15 Dec below) is still open.

- **Repo state:** clean and pushed, up to 8a03558. src/main.c still holds the pbm2str8 main (the test runner is commented out at its top); swap it back before a test build.
- **Naming refactor (decided 19 Dec):** done in edbf9ec. Macro prefix `CGA_HI_BMP_` (was `CGA_BMP_HI_`). "block" = one preshift copy, "cell" = one bitmap in a strip: `block_size`, `block_count`, `blocks[]`, `cga_hi_bmp_alloc_blocks` / `free_blocks`, `CGA_HI_BMP_MAX_BLOCKS`, `CGA_HI_BMP_OFFSET_BLOCK_SIZE` / `_BLOCK_COUNT` / `_BLOCKS`. PBM functions are `cga_hi_bmp_load_pbm` / `save_pbm` (P4 is the only form, so the suffix was dropped). Rejected by Jeremy: the block-operation renames (invert, rotate_right, rotate_right_all -> preshift, top -> dump) and `_raw` -> `_cg8` / `_st8`; those keep their names. File formats unchanged.
- **Slice (Jeremy's design, 19 Dec):** `cga_hi_bmp_slice_t`, same 40-byte layout as `cga_hi_bmp_t` but `const char* blocks[]` that point into a parent bitmap; owns nothing but itself. A separate type so it can't be passed to `cga_hi_bmp_free` (only a warning in C, not an error). `cga_hi_bmp_slice_new(bmp, y, height)` mallocs just the struct; `cga_hi_bmp_slice_free` frees just the struct. Reason: a copied bitmap per card costs too much memory, and a view as a `cga_hi_bmp_t` would corrupt the heap if freed. Valid only while the parent is.
  - Claude corrected Jeremy's slice_new: block pointers weren't offset by `y * bytewidth`; the bounds check was off by one and could wrap (now `y >= height || height > bmp->height - y`).
- **Strip slice:** `cga_hi_bmp_slice_t* cga_hi_bmp_strip_slice(const cga_hi_bmp_strip_t* strip, uint16_t n)` declared (renamed from select / get_ptr). Body to write: NULL with EINVAL if `!strip || n >= cell_count`, else `cga_hi_bmp_slice_new(strip->bmp, n * strip->cell_height, strip->cell_height)`. **cga_hi_bmp_strip.c still holds the first draft `const char** cga_hi_bmp_strip_select`**, which adds to the bitmap's own `blocks[]` in place (corrupts it, then the heap on free), uses a whole block as the stride, and loops to cell_count over an 8-entry array. Delete it when the slice body goes in. Nothing calls it.
- **Test (517503d, Claude's):** test_hi_blit_paste fans 13 cards, each a 40-row `cga_hi_bmp_slice_new` of CARDPACK.CG8 (cards are 40 x 40, 60 in the pack), pasted at x = 37 + 13i, y = 20 + 4i: overlapping, and the first 8 hit every x mod 8. Jeremy: "lovely test" (confirmed working).
- **Authorship not in blame:** Claude's code committed by Jeremy with no Co-Authored-By trailer: 6a6964f (strip save body), 2727188 (load fixes), 985bdd5 (footer offsets in save and load), edbf9ec (the whole naming refactor), 5f8fbb9 (the slice_new corrections). These notes are the record.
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
