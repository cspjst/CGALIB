#!/bin/sh
# src/vendor.sh - copy other RETROLIB libraries' releases into this repo
# usage: src/vendor.sh LIB...      e.g. src/vendor.sh CGA MOUSE
# For each, ../LIBLIB/include/LIB/ replaces src/include/LIB/, ../LIBLIB/lib/LIB.lib replaces src/lib/LIB.lib,
# and the version in src/README.md.in's dependency table is updated. Release it first with that repo's src/transfer.sh.
# Then rebuild: the build checks each library's minimum version.
# Written by Claude, 24 Dec 2026; the same file is in every RETROLIB repo.
set -e
cd "$(dirname "$0")/.."                     # the repo's root
if [ $# = 0 ]; then
    echo "usage: $0 LIB... (e.g. $0 CGA MOUSE)" >&2
    exit 2
fi
for P in "$@"; do
    from=../${P}LIB
    p=$(echo "$P" | tr 'A-Z' 'a-z')
    if [ ! -f "$from/lib/$P.lib" ] || [ ! -f "$from/include/$P/${p}_version.h" ]; then
        echo "vendor: no release in $from: run $from/src/transfer.sh first" >&2
        exit 1
    fi
    v=$(sed -nE 's/^#define [A-Z]+_VERSION_STRING "(.*)"/\1/p' "$from/include/$P/${p}_version.h")
    old=$(sed -nE 's/^#define [A-Z]+_VERSION_STRING "(.*)"/\1/p' "src/include/$P/${p}_version.h" 2>/dev/null || true)
    mkdir -p src/include src/lib
    rm -rf "src/include/$P"
    cp -R "$from/include/$P" src/include/
    cp "$from/lib/$P.lib" src/lib/
    if grep -q "| \`$P\` |" src/README.md.in; then
        sed -i.bak -E "s/(\| \`$P\` \| )[0-9]+\.[0-9]+\.[0-9]+ \|/\1$v |/" src/README.md.in && rm -f src/README.md.in.bak
    else
        echo "vendor: $P is new here: add it to src/README.md.in's dependency table, src/CMakeLists.txt and the version checks" >&2
    fi
    echo "vendored: ${P}LIB ${old:-none} -> $v"
done
