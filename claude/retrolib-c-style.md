# RETROLIB C style

Drawn from the code in the eight libraries by Claude; signed off by Jeremy, 25 Dec 2026.

Target: C99 (Open Watcom's partial C99) and 8086 asm, large model, a 4.77 MHz 8088 with no FPU. Every rule below follows from that.

---

## 1. Names

| Kind | Form | Example |
|---|---|---|
| Functions, variables | `lib_area_action`, lower snake case | `cga_hi_block_paste`, `dos_open_file` |
| Types | `lib_..._t` | `cga_hi_bmp_t`, `dos_error_code_t` |
| Macros, constants, enum values | `LIB_...` in capitals | `CGA_BYTES_PER_ROW`, `MOUSE_BUTTON_LEFT` |
| Files | `lib_area_kind.h`, with kinds such as `_constants`, `_types`, `_services`, `_tools` | `bios_keyboard_constants.h` |
| Asm entry points | the C name plus `_raw` | `cga_hi_block_copy_raw` |
| Asm labels | capitals, short | `END:`, `NOVEC:` |

- Every exported name carries the library prefix, enum values included (`nschk.sh <prefix>` lists the misses). Test and bench macros (`TEST_`, `BENCH_`) are the one exception.
- Mode or adapter goes after the library prefix: `cga_hi_` (mode 6), `cga_med_` (mode 4).
- Names say what a thing is in the domain: `bios_wait_for_keystroke_and_read`, not `bios_kbd0`. A function wrapping an INT is named after the interrupt function's own name.
- Don't let two kinds of name collide. Button indices are an enum (`MOUSE_BUTTON_LEFT`); the matching bit masks are `#define`s with their own word (`MOUSE_BUTTON_MASK_LEFT`).
- Pairs are named as pairs: `_new` / `_free`, `_copy` / `_paste`, `_load_raw` / `_save_raw`, `_show` / `_hide`.

## 2. Types

- Use `<stdint.h>` widths for anything with a size: `uint8_t`, `uint16_t`, `uint32_t`. `uint16_t` is the natural int on the 8086; `uint32_t` costs two registers and a call for `*` and `/`.
- `char*` is a byte buffer (VRAM rasters, file data). `const` on every pointer the function only reads.
- Typedef every struct, union and enum; no bare `struct tag` in APIs.
- Structs are packed to 1 byte (`-zp1`, and `#pragma pack(1)` / `#pragma pack()` around structs that mirror BIOS, DOS or driver data), because asm fills and reads them. Comment each field's meaning and range.
- Pack small pairs into one 32-bit union, with named fields and a `.u` for passing in registers. Say the packing in the comment, high word first:
  ```c
  typedef union {
      uint32_t u;         // packed: 0xYYYYXXXX, y in the high word, x in the low
      struct {
          uint16_t x;     // 0    W   column
          uint16_t y;     // 2    W   row
      };
  } cga_point_t;
  ```
  Field comments give the offset and size (`B`, `W`, `DW`), as asm will see them.
- No floating point. Use tables (`sin x 256`) and fixed point (`(r * table[a]) >> 8`, in `int32_t`).

## 3. Layout

- 4-space indent, no tabs, asm blocks included. Braces on the same line, for functions too:
  ```c
  void cga_hi_bmp_free(cga_hi_bmp_t* bmp) {
      if (!bmp) return;
      ...
  }
  ```
- `} else {` on one line. A one-line `else` without braces follows a one-line `if` without braces.
- The `*` goes with the type: `char* buf`, `cga_hi_bmp_t* bmp`.
- One-statement bodies may sit on the same line as their `if`, without braces, when short: `if (!bmp) return;`.
- Declare variables at the top of a function. Exception: C99 loop counters, `for (uint16_t i = 0; i < n; ++i)`.
- Prefer `++i`.
- `sizeof(*p)`, not `sizeof(type)`, for allocations.
- One space between a keyword and its parenthesis: `if (`, `for (`, `while (`, `switch (`. None between a function name and its parenthesis: `f(x)` (decided, Jeremy, 25 Dec).
- Empty parameter lists are written `f()`, not `f(void)` (decided, Jeremy, 25 Dec).
- A call, declaration or definition too long for one line has one argument to a line, indented 4, and the closing parenthesis on its own line. Don't line arguments up under the bracket. It "leaves room for comments" (decided, Jeremy, 1 Jan 2027). One that fits stays on one line:
  ```c
  gfx_blit_draw_bound(
      cursor->cursor->blocks,
      cursor->mask->blocks,
      actor_cursor_simple_corner(cursor).u,       // the hotspot lands on pos
      cursor->cursor->width,
      cursor->cursor->height,
      gfx_bound_hang                              // near an edge, draw only what shows
  );
  ```

## 4. Files

- Every file starts with the `@author` / `@copyright` block (asm: `; (c) YYYY Jeremy Simon Thornton`). The copyright gives every year the file was worked on: `2024, 2026`. Exception: a test or demo file Claude wrote (`src/TEST/`, `src/DEMO/`) carries a comment saying "Written by Claude" instead (Jeremy, 26 Dec).
- Include guard: `#ifndef LIB_FILE_H` / `#define LIB_FILE_H`, named after the file.
- A .c file includes its own header first, then system headers, then the library's.
- Split each area into `_constants.h` (`#define`s and enums), `_types.h` and the functions' header, so asm-facing values can be included alone.
- Services headers list the interrupt's functions in number order, implemented or not, as a map of what is left:
  ```c
  // 3C  Create file using handle
  dos_error_code_t dos_create_file(const char* path_name, dos_file_attributes_t create_attributes, dos_file_handle_t* fhandle);

  // 44  I/O control for devices (IOCTL)
  // 45  Duplicate file handle
  ```
- Headers inside a library include siblings by relative path (`"../cga_sync.h"`); vendored libraries come from `src/include/<LIB>/`.
- Pages for users go in `docs/`, named in lower case with hyphens, as web addresses are: `getting-started.md`, `inheritance-explainer.md`. No spaces, capitals or underscores. (The audit checks.)

## 5. Comments

- Doc comments are `/** ... */` above the declaration, in lower case, terse, as notes rather than sentences: what it does, then the contract.
  ```c
  /**
   * copy the byte-aligned area at x,y from VRAM into buf, the mirror of cga_hi_block_paste
   * p packs the position: y in the high word, x in the low word
   * does nothing if buf is NULL or w or h is 0
   */
  ```
- Tags: `@brief` and `@details` for longer entries, `@note` for things the caller must know, `@warn` for what can go wrong (no clipping, hangs on non-CGA hardware), `@url` for the reference (HelpPC, Ralf Brown), `@see`.
- Interrupt wrappers document the registers, copied from the reference:
  ```c
  /**
   * AH = 00
   * on return:
   *    AH = keyboard scan code
   *    AL = ASCII character or zero if special function key
   */
  ```
- Bit fields are drawn, as in the references:
  ```c
  /**
   *  |5|4|3|2|1|0|  CX  valid file attributes
   *   | | | | | `---- 1 = read only
   *   | | | | `----- 1 = hidden
   */
  ```
- Line comments in asm say what the register now holds (`; ES:DI->VRAM start byte`), not what the instruction does.
- File headers in a library's main header give the background once: the hardware, the interrupt, quirks (`+` lists), so function comments stay short.

## 6. Errors

Each library picks one scheme and says so in its header. Two are in use:
- **Wrappers of DOS calls return the DOS error code**: `dos_error_code_t`, `DOS_SUCCESS` on success, results through pointer arguments. The header's `@note` says the caller tests it.
- **Constructors and loaders return a pointer, or NULL and set `errno`**, with one exit through `goto error`:
  ```c
  if (!bmp || y >= bmp->height) { errno = EINVAL; goto error; }
  ...
  return slice;

  error:
      perror(__FUNCTION__);
      return NULL;
  ```
- `_free` functions accept NULL.
- Checks go in the C wrapper; the `_raw` asm entry does none. Its doc comment states what the caller guarantees (`buf != NULL, w > 0, h > 0, no clipping`).
- Don't check what the design rules out: nothing clips, by design, and the header's `@warn` says so once.

## 7. Assembly

**Choose by size:**
- A few instructions in a hot path: `#pragma aux` inline code in the header. It needs no call and no frame.
- An INT wrapper, or a short body that uses C arguments: an `__asm { }` block in a .c file.
- A loop that matters for time (blits, block copies): a `.asm` file with a `_raw` entry, called through a checked C wrapper.

**`__asm` blocks:**
- Start with `.8086`.
- Comment a line with `;`, after the instruction. Head each section with `//`, on a line of its own, and usually number it; if a section isn't numbered, ask why (decided, Jeremy, 1 Jan 2027):
  ```c
  // 1. which key?
  in      al, 60h                     ; AL = scan code, bit 7 set if it went up
  ```
- Push and pop every register that Watcom expects kept: `si`, `di`, `ds`, `es` and `bp`.
- Load DS before naming a variable of ours, and restore it after. DS is scratch in Watcom, whose own code names variables through `ss:`, so DS may point anywhere and a write can land in any memory (found in CGALIB's row table, and again in BIOSLIB 0.10.0, 1 Jan 2027). Arguments and locals are safe: they go through BP:
  ```c
  push    ds
  mov     ax, seg frame
  mov     ds, ax                      ; DS -> our data
  add     word ptr frame, 1
  pop     ds
  ```
- Return the result by leaving it in AX or AL. Wrap the function in `#pragma disable_message(107)` / `#pragma enable_message(107)` with a comment, rather than copying the result into a local.

**`#pragma aux`:**
- Say exactly what is used and clobbered: `parm [ax] [bx]`, `value [al]`, `modify exact [ax dx]`. `"*"` keeps the undecorated name for a .asm entry. `parm routine` means the routine pops its stack arguments.
- Inline code can't use labels if it may be inlined twice. Hand-encode the short jumps, and comment the byte counts so they can be redone.
- The preprocessor doesn't expand inside the asm strings, so write literals there and comment which constant each one is (`3DAh = CGA_STATUS_PORT`).

**`.asm` files:**
- `.8086` and `.model large`, with constants from a shared `.inc`.
- A header comment giving entry registers, stack arguments and who pops them.
- Numbered steps in comments (`; 1. setup ES:DI->VRAM`). Here they take `;`, as the assembler doesn't know `//`.
- Remember the 8086's limits in the code: one-bit shifts, no `push imm`, no `shl reg, n`.

## 8. Speed

- Know the budget: 16.7 ms per frame at 60 Hz, about 6.3 ms of it to drag one 40 x 40 card on a 4.77 MHz XT. Measure on 86Box or real hardware; DOSBox-X's timing and retrace aren't faithful.
- Precompute rather than compute: preshifted bitmaps (8 per image), row-offset tables, sine tables.
- Never sync inside a drawing routine. The caller syncs once per frame (`cga_sync_area`), then draws.
- Keep 32-bit maths out of inner loops. Shifts for powers of two.
- Dispatch through function pointers only at manager level; per-item work is direct calls.

## 9. Design

- **Extend a struct by holding the base as its named first member** (has-a as is-a). Upcast with `&card->actor`; downcast only where the type is known.
- **An interface is a struct whose first member is a function pointer**, so any implementation's pointer is the interface's pointer (`image_handler_t`).
- **Mirror image routines** come in pairs with the same argument order (`_copy` / `_paste`), and their comments name each other.
- **Ownership is stated:** a strip owns its bitmap; a slice owns nothing and must not outlive its strip. Say it in the type's comment.
- **Adapter-specific names stay behind a layer:** code above CGALIB uses `gfx_` names, mapped per adapter by `#define`.

## 10. Tests

- `src/TEST/test_<area>.c`, one entry per area called from `main.c`. Tests left out of a run stay compiled (`#pragma disable_message(202)` at the top of the file).
- Check against the screen or the machine itself: compare VRAM byte for byte, round-trip copy and paste, count retrace pulses.
- Results that matter go to a text file in `bin/` beside the exe (`DRAGTIME.TXT`, `TESTGFX.TXT`), with the machine they came from.
