# Blit bench: card drag (CGA mode 6)

How fast can a card be dragged in 640 x 200 mode? The results come from `test_hi_blit_drag` in `src/TEST/test_cga_blit.c`, which appends each run to `DRAGTIME.TXT` in the directory it was run from. Add a section per machine below.

## The test

Each frame is one step of a real drag with a save-under:

1. `cga_hi_block_paste`: restore the background saved at the card's last position.
2. `cga_hi_block_copy`: save the background at the new position.
3. `cga_hi_blit_draw`: AND the mask, then OR the card.

- Card: CARDPACK.CG8 cell 0, 40 x 40 pixels (5 bytes wide, the last byte being the preshift margin). Mask: cell 53. Background: 50% dithered grey (AAh even rows, 55h odd rows).
- Save-under: one 40 x 40 block (200 bytes). The block routines are byte-aligned, and the card's 8-pixel margin takes the preshift, so a card-sized block at the same x,y covers every byte the card touches.
- Per frame that is 4 passes of 5 bytes x 40 rows, about 800 VRAM bytes.
- Paths, two round trips each, positions computed before timing:

  | Path  | Movement                                      | Frames |
  |-------|-----------------------------------------------|--------|
  | horiz | x 0..600 and back, y 80 (centre row)          | 2400   |
  | vert  | y 0..160 and back, x 300 (centre column)      | 640    |
  | diag  | x 220..380 with y 0..160, and back            | 640    |

- Two runs per path:
  - **free**: no wait, the most the machine can do.
  - **sync**: `cga_sync()` at the start of each frame, before the restore, so the update starts in the vertical retrace. The most it can show is 60 fps. `cga_hi_blit_draw` doesn't sync itself (removed 20 Dec 2026); the caller syncs as needed.
- Timing: BIOS ticks (18.2065 Hz, 54,925 us each), starting on a tick edge. fps and us/frame are worked out in integer arithmetic.

## What each path covers

All three paths move the same bytes per frame, so direction shouldn't change the cost. Each still runs a different branch of the code:

- **horiz**: a fixed start row, cycling through all 8 preshifts (x mod 8).
- **vert**: the same preshift, with the start alternating between bank 0 and bank 1 (even and odd y).
- **diag**: both at once.

If the three free figures match, direction is ruled out.

## Reading the results

- **free us/frame under 16,667**: a 60 fps drag is possible.
- **16,667 to 33,333**: sync locks to 30 fps, and so on. Synced fps is always 60 divided by a whole number.
- **Tearing**: sync only guarantees the update *starts* in the retrace. CGA's vertical blank is about 4 ms, and the beam reaches row 80 (the centre card's top) about 9 ms after the sync. An update that takes longer than that can tear near the top of the screen. Watch the vert pass for it.

## Results

### DOSBox-X, 20 Dec 2026

```
run Sun Dec 20 17:05:49 2026
path  sync  frames  ticks  fps     us/frame
horiz free    2400    424  103.0      9703
horiz sync    2400    728   60.0     16660
vert  free     640    113  103.1      9697
vert  sync     640    194   60.0     16649
diag  free     640    113  103.1      9697
diag  sync     640    194   60.0     16649
```

- Direction makes no difference: free is 9,697 to 9,703 us per frame on every path (within 0.06%).
- A frame costs about 9.7 ms, so free runs at about 103 fps.
- Synced locks to exactly 60.0: a frame fits easily inside one refresh.
- **Caveat:** DOSBox-X's speed comes from its cycles setting, not 8088 timing, and it doesn't model CGA's VRAM wait states. These figures show the code works and the test is sound, not what an XT will do. Even so, 9.7 ms is longer than the ~9 ms before the beam reaches the centre row, so the synced drag already races the beam there.

### 86Box, IBM XT with CGA, 20 Dec 2026

```
run Tue Jan  1 00:13:34 1980
path  sync  frames  ticks  fps     us/frame
horiz free    2400    364  120.0      8330
horiz sync    2400    728   60.0     16660
vert  free     640     97  120.1      8324
vert  sync     640    194   60.0     16649
diag  free     640     97  120.1      8324
diag  sync     640    194   60.0     16649
```

- The 1980 date is the XT's: it has no real-time clock, so DOS starts at 1 Jan 1980 unless the date is set.
- Direction makes no difference again: 8,324 to 8,330 us per frame on every path.
- A frame costs about 8.3 ms, so free runs at 120 fps. That's faster than DOSBox-X at its default cycles, so DOSBox-X was the slower stand-in.
- **A 60 fps drag works on an XT:** synced locks to exactly 60.0, and each frame uses about half of the 16.7 ms budget, leaving about 8 ms per frame for everything else (mouse, hit testing, game logic).
- **Tearing is still possible:** 8.3 ms is a little less than the ~9 ms it takes the beam to reach the centre row after the sync. A card in the middle of the screen should just clear the beam, but one in the top half may not. Watch for it on the real XT.

### IBM XT (8088 4.77 MHz, CGA)

_To run._
