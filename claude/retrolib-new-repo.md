# Setting up a new RETROLIB repo

How to add a library to RETROLIB so it matches the others, and the conventions they share (section 9) (ACTORLIB, BIOSLIB, CGALIB, DOSLIB, DSALIB, ENVLIB, FXPLIB, HGALIB, MEMLIB, MOUSELIB, PRNGLIB). Written by Claude on 24 Dec 2026, from DSALIB's setup that day. This file is the same in every repo's `claude/` folder and in the `cspjst` root; change every copy together.

Checked on 24 Dec 2026: the scaffold in step 4, run for DSA, rebuilt DSALIB's files byte for byte (with its description and the standard .gitignore). A test library made with it built, ran in DOSBox-X and built its .lib. Section 9 comes from an audit of all eight repos the same day.

Below, `XXXLIB` is the repo (e.g. DSALIB), `XXX` the folder and file prefix in capitals (DSA), and `xxx_` the C prefix (dsa_).

## 1. Decide (Jeremy)

- The name, and the C prefix. Check that nothing in RETROLIB uses the prefix yet: `grep -rn 'xxx_' */src`. Later, ENVLIB's `src/nschk.sh <prefix>` lists functions in a folder that are missing the prefix.
- The one-line description, in the siblings' pattern: "C99/8086 library for ...: a, b and c." It is the GitHub description and the README's first line.
- Dependencies, if any, from the other libraries.

## 2. GitHub and the clone

- Jeremy creates `cspjst/XXXLIB` on GitHub with a LICENSE (MIT) and a README, then clones it into `cspjst/`.
- Description: `gh repo edit cspjst/XXXLIB --description "C99/8086 library for ..."`
- Topics. Six are shared by all: c99, dos, 8086, ibm-pc, open-watcom, retrocomputing. Add two to five of the repo's own (e.g. DSALIB: data-structures, algorithms, ring-buffer):
  `gh repo edit cspjst/XXXLIB --add-topic "c99,dos,8086,ibm-pc,open-watcom,retrocomputing,own,topics"`
- In zsh, run loops over several repos under `bash`: zsh arrays start at 1.

## 3. Trello

- Search for the board by name first (`trelloSearch` search_boards). A duplicate MOUSELIB board was once made by not searching.
- Create board `XXXLIB` in the Trello Workspace, with the description and the repo link.
- Lists, in order: Maybe, Backlog, Todo, Doing, Done.
- Labels: rename the board's default red, yellow and green to HIGH, MEDIUM and LOW, and add an `XXXLIB` label.
- Cards are prefixed "XXXLIB: ", and Claude's own tasks "[Claude]". A card moved from another board keeps its checklist, and labels with the same name map across.

## 4. The scaffold

Save the block as a file, set the name, prefix and README text at the top, and run it with `bash` from `cspjst/XXXLIB` (it stops at the first error, so don't paste it into a shell). It writes:

| File | What it is |
|---|---|
| `.gitignore` | the standard one, copied from ACTORLIB; all eight are identical |
| `src/README.md.in` | banner, description, RETROLIB line, the Claude note. CMake writes `README.md` from it, so edit this one |
| `src/CMakeLists.txt` | the sibling flags, `MAKE_LIB` as an option, version files configured into the source tree |
| `src/cmk.sh`, `src/bld.sh` | configure into `../bin`, then build |
| `src/XXX/xxx_version.h.in`, `.c` | `xxx_version()` as 0xMMmm, and `xxx_version_string()` |
| `src/main.c` | prints the name and version; exits 1 if the header and library versions differ |
| `src/.clangd`, `src/compile_flags.txt` | clangd settings for Zed: Watcom keywords, and the include paths CMake uses (add any define CMake passes to `.clangd`) |

The banner is ANSI Shadow, from a glyph table cut out of the eight existing banners, which all agree. Letters there: A B C D E F G H I L M N O P R S T U V X (F added for LIBFORGE's banner, P and X for FXPLIB's, H for HGALIB's, from the ANSI Shadow figlet font). For any other letter, the script stops: get the glyph from the ANSI Shadow figlet font, check it against the table's style, and add it.

```bash
set -e
NAME=XXXLIB                     # repo name
P=XXX                           # prefix in capitals: folder, file and macro prefix
DESC="C99/8086 library for ..."  # the one-line description, the same as GitHub's
YEAR=2026

p=$(echo "$P" | tr 'A-Z' 'a-z')
python3 - "$NAME" "$DESC" "$YEAR" <<'PY'
import os, sys
name, desc, year = sys.argv[1:]
G = {
 'A': [' █████╗ ', '██╔══██╗', '███████║', '██╔══██║', '██║  ██║', '╚═╝  ╚═╝'],
 'B': ['██████╗ ', '██╔══██╗', '██████╔╝', '██╔══██╗', '██████╔╝', '╚═════╝ '],
 'C': [' ██████╗', '██╔════╝', '██║     ', '██║     ', '╚██████╗', ' ╚═════╝'],
 'D': ['██████╗ ', '██╔══██╗', '██║  ██║', '██║  ██║', '██████╔╝', '╚═════╝ '],
 'E': ['███████╗', '██╔════╝', '█████╗  ', '██╔══╝  ', '███████╗', '╚══════╝'],
 'F': ['███████╗', '██╔════╝', '█████╗  ', '██╔══╝  ', '██║     ', '╚═╝     '],
 'G': [' ██████╗ ', '██╔════╝ ', '██║  ███╗', '██║   ██║', '╚██████╔╝', ' ╚═════╝ '],
 'H': ['██╗  ██╗', '██║  ██║', '███████║', '██╔══██║', '██║  ██║', '╚═╝  ╚═╝'],
 'I': ['██╗', '██║', '██║', '██║', '██║', '╚═╝'],
 'L': ['██╗     ', '██║     ', '██║     ', '██║     ', '███████╗', '╚══════╝'],
 'M': ['███╗   ███╗', '████╗ ████║', '██╔████╔██║', '██║╚██╔╝██║', '██║ ╚═╝ ██║', '╚═╝     ╚═╝'],
 'N': ['███╗   ██╗', '████╗  ██║', '██╔██╗ ██║', '██║╚██╗██║', '██║ ╚████║', '╚═╝  ╚═══╝'],
 'O': [' ██████╗ ', '██╔═══██╗', '██║   ██║', '██║   ██║', '╚██████╔╝', ' ╚═════╝ '],
 'P': ['██████╗ ', '██╔══██╗', '██████╔╝', '██╔═══╝ ', '██║     ', '╚═╝     '],
 'R': ['██████╗ ', '██╔══██╗', '██████╔╝', '██╔══██╗', '██║  ██║', '╚═╝  ╚═╝'],
 'S': ['███████╗', '██╔════╝', '███████╗', '╚════██║', '███████║', '╚══════╝'],
 'T': ['████████╗', '╚══██╔══╝', '   ██║   ', '   ██║   ', '   ██║   ', '   ╚═╝   '],
 'U': ['██╗   ██╗', '██║   ██║', '██║   ██║', '██║   ██║', '╚██████╔╝', ' ╚═════╝ '],
 'V': ['██╗   ██╗', '██║   ██║', '██║   ██║', '╚██╗ ██╔╝', ' ╚████╔╝ ', '  ╚═══╝  '],
 'X': ['██╗  ██╗', '╚██╗██╔╝', ' ╚███╔╝ ', ' ██╔██╗ ', '██╔╝ ██╗', '╚═╝  ╚═╝'],
}
missing = [c for c in name if c not in G]
if missing: sys.exit('no glyph for ' + ''.join(missing) + ': add it to the table')
rows = [''.join(G[c][i] for c in name).rstrip() for i in range(6)]
os.makedirs('src', exist_ok=True)
open('src/README.md.in', 'w').write('```\n' + '\n'.join(rows) + '\n'
 + ' © Jeremy Simon Thornton ' + year + ' v @PROJECT_VERSION@\n```\n'
 + '# ' + name + '\n' + desc + '\n\n'
 + 'Part of RETROLIB: C99 and 8086 assembly for the 16-bit IBM PC, XT, AT and clones, built with Open Watcom (large model).\n\n'
 + '> [!NOTE]\n'
 + '> I write my own code and use Claude for code review, test harnesses and planning; it writes library code only when I ask.\n'
 + '>\n'
 + '> How I work with Claude, and what it may do here: [claude/claude-agreement.md](claude/claude-agreement.md)\n\n'
 + '## Dependencies\n\nNone.\n')
PY

cp ../ACTORLIB/.gitignore .
mkdir -p "src/$P" bin

AUTHOR="/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   $YEAR Jeremy Simon Thornton
 */"

cat > src/cmk.sh <<'EOF'
#!/bin/bash
echo "Running CMAKE for OW2..."

# clean cache
rm -rf ../bin/CMakeCache.txt ../bin/CMakeFiles/

cmake -G "Watcom WMake" -D CMAKE_SYSTEM_NAME=DOS -D CMAKE_SYSTEM_PROCESSOR=I86 -S. -B ../bin
EOF
cat > src/bld.sh <<'EOF'
#!/bin/bash
echo "Building for OW2..."

cmake --build ../bin/ --verbose
EOF
chmod +x src/cmk.sh src/bld.sh

cat > "src/$P/${p}_version.h.in" <<EOF
$AUTHOR
#ifndef ${P}_VERSION_H
#define ${P}_VERSION_H

#define ${P}_VERSION_MAJOR  @PROJECT_VERSION_MAJOR@
#define ${P}_VERSION_MINOR  @PROJECT_VERSION_MINOR@
#define ${P}_VERSION_PATCH  @PROJECT_VERSION_PATCH@

/**
 * single comparable value: 0xMMmm (major high byte, minor low byte)
 * matches the way DOS reports its own version (major in AH, minor in AL)
 */
#define ${P}_VERSION        ((${P}_VERSION_MAJOR << 8) | ${P}_VERSION_MINOR)

/**
 * full comparable value: 0xMMmmpp (major, minor and patch a byte each), a long
 * for the minimum-version checks, which must be able to name a patch
 */
#define ${P}_VERSION_FULL   ((${P}_VERSION_MAJOR * 65536L) | (${P}_VERSION_MINOR << 8) | ${P}_VERSION_PATCH)

#define ${P}_VERSION_STRING "@PROJECT_VERSION@"

/**
* @brief   Version of ${P}.LIB as built.
*
* Packed as 0xMMmm: major in the high byte, minor in the low byte.
* Compare with the ${P}_VERSION macro to detect a header/library mismatch.
*/
unsigned int ${p}_version();

/**
* @brief   Full version string of ${P}.LIB as built, e.g. "1.2.3".
*
* Includes the patch number, which ${p}_version() omits.
*/
const char* ${p}_version_string();

#endif
EOF

cat > "src/$P/${p}_version.c" <<EOF
$AUTHOR
#include "${p}_version.h"

unsigned int ${p}_version() {
    return ${P}_VERSION;
}

const char* ${p}_version_string() {
    return ${P}_VERSION_STRING;
}
EOF

cat > src/main.c <<EOF
$AUTHOR
#include <stdio.h>

#include "$P/${p}_version.h"

int main() {
    printf("$NAME! v %s\n", ${p}_version_string());
    return ${p}_version() == ${P}_VERSION ? 0 : 1;
}
EOF

cat > src/CMakeLists.txt <<EOF
# Copyright (c) $YEAR Jeremy Simon Thornton, License: MIT
cmake_minimum_required(VERSION 3.10)

# Toolchain (DOS / I86 / wcl) comes from cmk.sh -D flags.
project($NAME VERSION 0.0.0 LANGUAGES C)

# Build $P.lib as well as TEST.exe: cmake -D MAKE_LIB=ON, or flip the default here
option(MAKE_LIB "Build $P.lib, and link TEST.exe against it" OFF)

# Compiler options
# Reference: https://users.pja.edu.pl/~jms/qnx/help/watcom/compiler-tools/cpopts.html
add_compile_options(
    -0          # 8086/8088 instructions only
    -bt=dos     # Target DOS
    -ml         # Large memory model: MUST match every program linking this lib
    -za99       # C99 (partial in OW2)
    -zp1        # 1-byte struct packing: layouts are fixed for asm
    -ox         # Full optimisation (note: implies -s, no stack checks)
    -os         # Favour size
    -d2         # Full debug info
    -w2         # Warning level 2
    -zq         # Quiet
)

# Dependencies: none

# Headers are included as "$P/${p}_*.h" from anywhere under src/
include_directories(\${CMAKE_CURRENT_SOURCE_DIR})

# Versioning: written into the source tree, so a vendored copy of $P/ carries it
configure_file(
    \${CMAKE_CURRENT_SOURCE_DIR}/README.md.in
    \${CMAKE_CURRENT_SOURCE_DIR}/../README.md
    @ONLY
)
configure_file(
    \${CMAKE_CURRENT_SOURCE_DIR}/$P/${p}_version.h.in
    \${CMAKE_CURRENT_SOURCE_DIR}/$P/${p}_version.h
    @ONLY
)

# Sources
# Library code: $P/*.c only; header-only parts need no entry
file(GLOB ${P}_SOURCES
    CONFIGURE_DEPENDS
    $P/*.c
)
# Test harness
file(GLOB TEST_SOURCES
    CONFIGURE_DEPENDS
    *.c
    TEST/*.c
)

if(MAKE_LIB)
    # $P.lib from the library code; TEST.exe gets it only through the lib
    add_library($NAME STATIC \${${P}_SOURCES})
    set_target_properties($NAME PROPERTIES OUTPUT_NAME $P)
    add_executable(TEST \${TEST_SOURCES})
    target_link_libraries(TEST PRIVATE $NAME)
else()
    # Everything compiled straight into TEST.exe
    add_executable(TEST \${TEST_SOURCES} \${${P}_SOURCES})
endif()
EOF

cat > src/.clangd <<'EOF'
# clangd (Zed) settings for this repo, on top of ~/Library/Preferences/clangd/config.yaml.
# Include paths are in compile_flags.txt: clangd resolves relative paths there, not here.
CompileFlags:
  Add:
    - -Dfar=                    # Watcom keywords without underscores
    - -Dnear=
    - -Dhuge=
EOF

printf -- '-xc\n-std=c99\n-I.\n-Iinclude\n' > src/compile_flags.txt
```

## 5. Dependencies, if there are any

Follow MOUSELIB and ACTORLIB:
- `transfer.sh` and `vendor.sh` are already in `src/`: `LIBFORGE/sync.sh` puts them there (step 7).
- `src/vendor.sh CGA ENV` copies each sibling's release (`../CGALIB/include/CGA/`, `../CGALIB/lib/CGA.lib`) into `src/include/` and `src/lib/`, and updates the version in `src/README.md.in`'s table. If the sibling has no release, run its `src/transfer.sh` first.
- In CMakeLists, replace "# Dependencies: none" with `include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)`, a `set(<LIB>_LIB ...)` for each .lib, and those names in both `target_link_libraries`. BIOS.lib goes after ENV.lib, which calls into it.
- Add `#define XXX_MIN_<LIB>_VERSION 0xMMmmpp` (major, minor and patch, e.g. `0x000206` for 0.2.6) to `xxx_version.h.in`, and the `#if <LIB>_VERSION_FULL < XXX_MIN_<LIB>_VERSION` ... `#error` checks to `xxx_version.c`, as in `mouse_version.c`. Compare `_FULL`, not `<LIB>_VERSION`, which holds no patch.
- In `src/README.md.in`, replace "None." with the table from MOUSELIB's README: library, vendored as, version, minimum.

## 6. Build and check

```bash
cd src && ./cmk.sh && ./bld.sh      # writes README.md, src/XXX/xxx_version.h, bin/TEST.exe
```

- Run `bin/TEST.exe` in DOSBox-X: it prints `XXXLIB! v 0.0.0` and exits 0.
- Check the lib build too: `cmake ... -D MAKE_LIB=ON` in a scratch copy, which must give `bin/XXX.lib`.
- Tracked in git from `bin/`: `TEST.exe`, and the .lib once there is one. The standard `.gitignore` leaves out the generated `Makefile` (decided, Jeremy, 24 Dec), the CMake cache, `CMakeFiles/`, `.map` and `.err`.
- **Releasing for other libraries:** `src/transfer.sh` builds `XXX.lib` with `MAKE_LIB` on in a temporary folder, so `bin/` is left alone, then copies it to `lib/` and the headers of `src/XXX/` (subfolders too, not `TEMP/`) to `include/XXX/`. It releases nothing if the build fails or warns. Run it when the library's code is satisfactory and others need it; `lib/` and `include/` are tracked. The consumers then run `src/vendor.sh`.

## 7. Claude's folder

- The shared files come from LIBFORGE: `../LIBFORGE/sync.sh XXXLIB` copies the agreement, this file, `retrolib-c-style.md` and `retrolib-audit.sh` into `claude/`, and `transfer.sh`, `vendor.sh`, `compile_flags.txt` and `README.md` (a table of the standard files) into `src/`, and `.gitignore` into the root.
- In LIBFORGE's master `claude-agreement.md`, change the count ("all eight" becomes "all nine"), the two lists of libraries and the Trello boards, add the repo to `shared/cspjst/CLAUDE.md`, then run `../LIBFORGE/sync.sh` to update every copy.
- `claude/xxxlib-notes.md`: the handover, beginning "Owner: Jeremy; Claude keeps it current at the end of each session. Read `claude/claude-agreement.md` first."
- `claude/xxxlib-historiography.md`: chapter 1, labelled a reconstruction if it is built from the first commit rather than from a session, in the format of the project-historiography skill.
- Then run `claude/retrolib-audit.sh --github --build`.

## 8. Commits

- Claude's own work (the `claude/` folder, the scaffold when Jeremy asks for it) is committed with the `Co-Authored-By: Claude` trailer, and the message begins with that Claude's name (the agreement, "Which Claude"). The agreement change gets one commit in each repo.
- Edits to files Jeremy wrote go under his name, with no trailer.
- Nothing is pushed until Jeremy asks.

## 9. Conventions the eight share

The code itself follows `retrolib-c-style.md`.

**Art for DOS:** files in `img/` are the ones the programs load, so their names are in capitals and 8.3 (pictures in web formats, such as CGALIB's `cga_plot.png`, excepted), as DOS sees them (`CARDPACK.PBM`), which marks them as DOS files (Jeremy, 26 Dec). Code opens them by the same name. Pictures for the README go in `resources/`, not `img/`.

**Captures and the gallery:** DOSBox-X saves screenshots and videos to `~/dosbox/capture` (the `captures` line of its config). Raw captures (`*.avi`, `test_000.raw1.png`) are never committed. A repo with a `src/DEMO/` has a `## Gallery` table in `src/README.md.in`: the raw screenshot and the video converted to a 2-colour GIF with ffmpeg, both renamed into `resources/gallery/` (Jeremy, 26 Dec).

**The root is kept short** (Jeremy, 1 Jan 2027: "the longer that first list is on github the less likely people will scroll down"): scripts, clangd settings and `README.md.in` live in `src/`. Only `.gitignore`, `LICENSE`, `README.md` and folders are at the root.

**Editor (clangd, as in Zed):** each repo has a `src/.clangd` (Watcom keywords `far`, `near`, `huge`, and any define CMake passes, such as ACTORLIB's `GFX_CGA`) and a `src/compile_flags.txt` (`-xc -std=c99 -I. -Iinclude`, the include paths CMake uses, from `src/`). The Watcom target, asm blocks and `__far` style keywords are in Jeremy's `~/Library/Preferences/clangd/config.yaml`. Relative paths only work in `compile_flags.txt`, and absolute ones would put a home folder in a public repo. Copy both into a new repo.

From the audit of 24 Dec 2026. A new repo starts with all of these; an older one is brought up to them. `claude/retrolib-audit.sh` checks them all (`--github` adds the description and topics, `--build` the warnings); a clean run prints `ok` for every repo.

**README**
- `README.md` is generated from `src/README.md.in` by every CMake run, so edit only the template. An edit made to `README.md` on GitHub is lost at the next build unless it is copied into the template (BIOSLIB, 24 Dec).
- Banner: ANSI Shadow, then one line ` © Jeremy Simon Thornton YYYY v @PROJECT_VERSION@`, with no blank line or trailing spaces inside the fence. YYYY is the year the code began, not the repo: BIOSLIB, DOSLIB, ENVLIB and MEMLIB say 2024.
- In order: the title, the one-line description (the same as GitHub's), the RETROLIB line, the Claude note, then `## Dependencies`. Repo-specific sections follow (Design, Gallery, Progress).
- The Claude note is the one in the scaffold, word for word.
- Dependencies: "None.", or the table with a Minimum column giving each minimum in full (e.g. `0.2.6`) and naming its `XXX_MIN_<LIB>_VERSION`. Link every library to its GitHub repo.

**Source files**
- Every .c, .h and .h.in starts with the `@author` / `@copyright` block. Exception: a test or demo file Claude wrote (`src/TEST/`, `src/DEMO/`) says "Written by Claude" in its opening comment instead (Jeremy, 26 Dec). Asm files start with `; (c) YYYY Jeremy Simon Thornton`.
- The copyright years are the years the file was worked on (e.g. `2024, 2026`). A new file gets the current year.
- Vendored headers under `src/include/` are copies and are left as they are.

**Build**
- The sibling flags, unchanged, so libraries link together.
- `MAKE_LIB` is an `option()`. BIOSLIB, DOSLIB, ENVLIB and MEMLIB default to ON, the others to OFF.
- No compiler warnings. An `__asm` block that leaves the result in AX or AL is the intended way to return it: wrap the function in `#pragma disable_message(107)` and `#pragma enable_message(107)`, with a comment, rather than copying the result to a local.
- `src/XXX/xxx_version.h.in` configures to `xxx_version.h`, which is tracked, so vendored copies carry it. Libraries with dependencies check each one's minimum version at build time in `xxx_version.c`.
- `src/transfer.sh` and `src/vendor.sh` are identical in every repo. A release in `lib/` and `include/` matches the source (same version, same headers); every vendored copy is its sibling's current release. The audit checks both.

**`claude/`**
- Every repo has the agreement, `xxxlib-notes.md`, `xxxlib-historiography.md`, this file and `retrolib-audit.sh`. The agreement, this file and the script are identical in every repo.

**GitHub**
- Description in the "C99/8086 library for ..." pattern; the six shared topics and the repo's own.

