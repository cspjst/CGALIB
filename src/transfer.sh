#!/bin/sh
# src/transfer.sh - release this library for the other RETROLIB repos to vendor (they use vendor.sh)
# Builds XXX.lib with MAKE_LIB=ON in a temporary folder, leaving bin/ alone, then copies it to lib/
# and the headers of src/XXX/ and its subfolders (not TEMP/) to include/XXX/.
# Nothing is released if the build fails or warns. Release only code you are happy with.
# Written by Claude, 24 Dec 2026; the same file is in every RETROLIB repo.
set -e
cd "$(dirname "$0")/.."                     # the repo's root
NAME=$(basename "$PWD")
P=${NAME%LIB}
p=$(echo "$P" | tr 'A-Z' 'a-z')

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/bin"
cp -R src "$tmp/"
if ! (cd "$tmp/src" && cmake -G "Watcom WMake" -D CMAKE_SYSTEM_NAME=DOS -D CMAKE_SYSTEM_PROCESSOR=I86 -D MAKE_LIB=ON -S. -B ../bin > "$tmp/cmake.log" 2>&1 \
        && cmake --build ../bin > "$tmp/build.log" 2>&1); then
    cat "$tmp/cmake.log" "$tmp/build.log" >&2
    echo "transfer: build failed, nothing released" >&2
    exit 1
fi
w=$(grep -c 'Warning!' "$tmp/build.log" || true)
if [ "$w" != 0 ]; then
    grep 'Warning!' "$tmp/build.log" >&2
    echo "transfer: $w warnings, nothing released" >&2
    exit 1
fi

mkdir -p lib
cp "$tmp/bin/$P.lib" lib/
rm -rf "include/$P"                         # so headers deleted from src/ don't linger
(cd "$tmp/src" && find "$P" -name '*.h' ! -path '*/TEMP/*') | while read -r f; do
    mkdir -p "include/$(dirname "$f")"
    cp "$tmp/src/$f" "include/$f"           # from the build, so the version header is current
done

v=$(sed -nE 's/^#define [A-Z]+_VERSION_STRING "(.*)"/\1/p' "include/$P/${p}_version.h")
echo "transferred: $NAME $v: lib/$P.lib, $(find "include/$P" -name '*.h' | wc -l | tr -d ' ') headers in include/$P/"
