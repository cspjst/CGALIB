# src

The files every RETROLIB library has in `src/`. `XXX` is the library's prefix, e.g. `CGA` in CGALIB; `xxx` is the same in small letters.

| File | Purpose |
|---|---|
| `cmk.sh` | configures the build with CMake for Open Watcom, into `../bin`; also writes the files made from the `.in` templates. Run it first, and again after adding a source file |
| `bld.sh` | builds `../bin/TEST.exe` |
| `transfer.sh` | releases the library: builds `XXX.lib` and copies it to `../lib/`, and the headers to `../include/`. Releases nothing if the build fails or warns |
| `vendor.sh` | copies other libraries' releases into `include/` and `lib/` here, e.g. `vendor.sh CGA MOUSE`; each library's repo must be beside this one |
| `CMakeLists.txt` | the build: version number, compiler flags, sources, and the `MAKE_LIB` option to build `XXX.lib` too |
| `README.md.in` | template for the repo's main `README.md`. Edit this one: `README.md` is overwritten by `cmk.sh` |
| `XXX/xxx_version.h.in` | template for `XXX/xxx_version.h`, which gets its version number from `CMakeLists.txt` |
| `main.c` | the entry point of `TEST.exe`: runs the tests or demos |
| `.clangd` | editor settings for clangd (e.g. in Zed): Watcom keywords and defines. Not used by the build |
| `compile_flags.txt` | include paths for clangd. Not used by the build |

| Folder | Purpose |
|---|---|
| `XXX/` | the library's own code |
| `TEST/`, `DEMO/` | tests and demos, where there are any |
| `include/`, `lib/` | headers and `.lib` files vendored from other RETROLIB libraries, where there are any. Don't edit them: `vendor.sh` replaces them |

To build, with Open Watcom and CMake installed:

```bash
cd src
./cmk.sh
./bld.sh
```
