# Copyright (c) 2026 Jeremy Simon Thornton, License: MIT
cmake_minimum_required(VERSION 3.10)

# Toolchain (DOS / I86 / wcl) comes from cmk.sh -D flags.
project(CGALIB VERSION 0.3.0 LANGUAGES C)

# Compiler options
# Reference: https://users.pja.edu.pl/~jms/qnx/help/watcom/compiler-tools/cpopts.html
add_compile_options(
    -0          # 8086/8088 instructions only
    -bt=dos     # Target DOS
    -ml         # Large memory model: MUST match every program linking this lib
    -za99       # C99 (partial in OW2)
    -zp1        # 1-byte struct packing (structs are filled from asm)
    -ox         # Full optimisation (note: implies -s, no stack checks)
    -os         # Favour size
    -d2         # Full debug info
    -w2         # Warning level 2
    -zq         # Quiet
)
# Optional switches:
#   -e<n>   stop after n errors
#   -fpi87  assume 8087 present (only if every target XT has one)

# Dependencies
# Vendored copies: include/{ENV,BIOS}/*.h, lib/ENV.lib, lib/BIOS.lib
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
set(ENV_LIB  ${CMAKE_CURRENT_SOURCE_DIR}/lib/ENV.lib)
set(BIOS_LIB ${CMAKE_CURRENT_SOURCE_DIR}/lib/BIOS.lib)

# Sources
# Library code
file(GLOB CGA_SOURCES
    CONFIGURE_DEPENDS
    CGA/*.c
    CGA/MED/*.c
    CGA/HI/*.c
)
# Test harness
file(GLOB TEST_SOURCES
    CONFIGURE_DEPENDS
    *.c
    CGA/*.c
    CGA/MED/*.c
    CGA/HI/*.c
    TEST/*.c
    DEMO/*.c
    BENCH/*.c
)

# Assembly sources: ../asm/*.asm -> WASM -> .obj, linked as external objects
# WASM does not see add_compile_options: keep -0 -ml in step with the C flags
find_program(WASM wasm REQUIRED)
file(GLOB ASM_SOURCES
    CONFIGURE_DEPENDS
    CGA/*.asm
    CGA/HI/*.asm
    #CGA/MED/*.asm
)
set(ASM_OBJECTS)
foreach(src ${ASM_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    set(obj ${CMAKE_CURRENT_BINARY_DIR}/${name}.obj)
    add_custom_command(
        OUTPUT  ${obj}
        COMMAND ${WASM} -zq -0 -ml -d1 -fo=${obj} ${src}
        DEPENDS ${src}
        COMMENT "WASM ${name}.asm"
    )
    list(APPEND ASM_OBJECTS ${obj})
endforeach()
set_source_files_properties(${ASM_OBJECTS} PROPERTIES
    EXTERNAL_OBJECT TRUE
    GENERATED TRUE
)

# Versioning
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/README.md.in
    ${CMAKE_CURRENT_SOURCE_DIR}/../README.md
    @ONLY
)
configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/CGA/cga_version.h.in
  ${CMAKE_CURRENT_SOURCE_DIR}/CGA/cga_version.h
  @ONLY
)

# Build mode options
option(MAKE_LIB "Build CGA.lib, and link TEST.exe against it" OFF)  # or cmake -D MAKE_LIB=ON/OFF

if(MAKE_LIB)
    # CGA.LIB from library code (C + asm)
    add_library(CGALIB STATIC ${CGA_SOURCES} ${ASM_OBJECTS})
    set_target_properties(CGALIB PROPERTIES OUTPUT_NAME CGA)
    add_executable(TEST ${TEST_SOURCES})
    target_link_libraries(TEST PRIVATE CGALIB ${ENV_LIB} ${BIOS_LIB})
else()
    # Everything compiled straight into TEST.exe
    add_executable(TEST ${TEST_SOURCES} ${CGA_SOURCES} ${ASM_OBJECTS})
    target_link_libraries(TEST PRIVATE ${ENV_LIB} ${BIOS_LIB})
endif()
