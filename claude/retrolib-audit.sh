#!/bin/bash
# retrolib-audit.sh - check every RETROLIB repo against claude/retrolib-new-repo.md, section 9, and claude/retrolib-c-style.md
# Written by Claude, 24 Dec 2026. The same file is in every repo's claude/ folder and the cspjst root.
#
# usage: retrolib-audit.sh [--github] [--build]
#   --github  also check each GitHub description is the README's first line, and the six shared topics (needs gh)
#   --build   also build each repo in a scratch copy and count compiler warnings
#
# A repo is any folder beside this one with claude/claude-agreement.md. Prints one line per problem,
# then a summary; exits with the number of repos that have problems. Lines marked "consider:" are
# for Jeremy to weigh, not problems: they don't make a repo fail or change the exit status.

here=$(cd "$(dirname "$0")" && pwd)
case $here in
    */LIBFORGE/*) root=${here%%/LIBFORGE/*} ;;     # the master copy, in LIBFORGE/shared/repo/claude
    *) if [ "$(basename "$here")" = claude ]; then root=$(cd "$here/../.." && pwd); else root=$here; fi ;;
esac
F=$root/LIBFORGE/shared
github=0; build=0
for a in "$@"; do
    case $a in
        --github) github=1 ;;
        --build) build=1 ;;
        *) echo "usage: $0 [--github] [--build]" >&2; exit 2 ;;
    esac
done

note='> I write my own code and use Claude for code review, test harnesses and planning; it writes library code only when I ask.'
shared='8086 c99 dos ibm-pc open-watcom retrocomputing'
repos=$(cd "$root" && for d in */; do [ -f "$d/claude/claude-agreement.md" ] && echo "${d%/}"; done)
first=$(echo "$repos" | head -1)
bad=0
W=${WATCOM:-/opt/watcom}; W=$(ls -d "$W"/{armo64,bino64,binl64,binl}/wdis 2>/dev/null | head -1); W=${W%/wdis}

# ds_scan LIB: the routines in a .lib that name a variable through DS before loading DS. DS is scratch in Watcom,
# whose own code names variables through ss:, so such a routine writes anywhere (found in BIOSLIB 0.10.0, 1 Jan 2027)
# Reads straight down each routine, and doesn't follow jumps
ds_scan() {
    local t=$(mktemp -d)
    (cd "$t" && "$W/wlib" -q -x "$1" >/dev/null 2>&1
    if [ -z "$(ls)" ]; then echo "(couldn't be read)"; else
        for o in *; do "$W/wdis" "$o"; done | awk -F'\t+' '
            { sub(/[ \t]+$/, "") }
            $NF ~ /^[A-Za-z0-9_]+_:$/ { fn = substr($NF, 1, length($NF) - 2); ds = 0; next }
            NF < 3 { next }
            { op = $(NF-1); arg = $NF; gsub(/(word|byte|dword) ptr /, "", arg) }
            op == "lds" || (op == "mov" && arg ~ /^ds,/) { ds = 1 }
            ds || op ~ /^(j|call|loop)/ { next }
            { n = split(arg, a, ","); for (i = 1; i <= n; i++) if (a[i] ~ /^_[A-Za-z][A-Za-z0-9_]*(\+0x[0-9a-f]+)?(\[[a-z]+\])*$/) print fn }' | sort -u
    fi)
    rm -rf "$t"
}

for r in $repos; do
    d=$root/$r
    P=${r%LIB}
    p=$(echo "$P" | tr 'A-Z' 'a-z')
    l=$(echo "$r" | tr 'A-Z' 'a-z')
    out=()
    say() { out+=("$1"); }
    con=()
    consider() { con+=("$1"); }

    # claude/
    cmp -s "$d/claude/claude-agreement.md" "$root/$first/claude/claude-agreement.md" || say "agreement differs from $first's"
    if [ -d "$F/repo" ]; then       # LIBFORGE holds the master copies
        k=$(cd "$F/repo" && find . -type f ! -name gitignore ! -name .DS_Store | sed 's|^\./||' | while read -r f; do cmp -s "$F/repo/$f" "$d/$f" || echo "$f"; done | tr '\n' ' ')
        cmp -s "$F/repo/gitignore" "$d/.gitignore" || k="$k.gitignore"
        [ -n "$k" ] && say "differs from LIBFORGE (run LIBFORGE/sync.sh): $k"
    fi
    for f in retrolib-new-repo.md retrolib-audit.sh retrolib-c-style.md; do
        cmp -s "$d/claude/$f" "$root/$first/claude/$f" || say "claude/$f missing or differs from $first's"
    done
    [ -f "$d/claude/$l-notes.md" ] || say "no claude/$l-notes.md"
    [ -f "$d/claude/$l-historiography.md" ] || say "no claude/$l-historiography.md"

    # shared files
    cmp -s "$d/.gitignore" "$root/$first/.gitignore" || say ".gitignore differs from $first's"
    for f in cmk.sh bld.sh transfer.sh vendor.sh compile_flags.txt README.md; do cmp -s "$d/src/$f" "$root/$first/src/$f" || say "src/$f differs from $first's"; done
    [ -f "$d/src/.clangd" ] || say "no src/.clangd"
    for f in transfer.sh vendor.sh compile_flags.txt .clangd README.md.in; do [ -e "$d/$f" ] && say "$f belongs in src/, not the root"; done   # a short file list on GitHub

    # release (only once a library has one): lib/ and include/ must match the source
    vs=$(sed -nE 's/^project\([A-Z]+ VERSION ([0-9.]+) .*/\1/p' "$d/src/CMakeLists.txt")
    if [ -f "$d/lib/$P.lib" ]; then
        rv=$(sed -nE 's/^#define [A-Z]+_VERSION_STRING "(.*)"/\1/p' "$d/include/$P/${p}_version.h" 2>/dev/null)
        if [ "$rv" != "$vs" ]; then say "release is ${rv:-unknown}, source is $vs: run src/transfer.sh"
        else
            st=$( (cd "$d/src" && find "$P" -name '*.h' ! -path '*/TEMP/*') | while read -r f; do cmp -s "$d/src/$f" "$d/include/$f" || echo x; done | wc -l | tr -d ' ')
            [ "$st" = 0 ] || say "release headers differ from src/$P in $st files: run src/transfer.sh"
        fi
        if [ -n "$W" ]; then
            o=$(ds_scan "$d/lib/$P.lib" | tr '\n' ' ')
            [ -n "$o" ] && say "release names a variable without loading DS, which is scratch in Watcom: $o"
        fi
    fi

    # vendored copies: each must be the sibling's current release
    for q in $(cd "$d/src/include" 2>/dev/null && ls -d */ 2>/dev/null | tr -d /); do
        ql=$(echo "$q" | tr 'A-Z' 'a-z')
        hv=$(sed -nE 's/^#define [A-Z]+_VERSION_STRING "(.*)"/\1/p' "$d/src/include/$q/${ql}_version.h" 2>/dev/null)
        rv=$(sed -nE 's/^#define [A-Z]+_VERSION_STRING "(.*)"/\1/p' "$root/${q}LIB/include/$q/${ql}_version.h" 2>/dev/null)
        if [ -z "$rv" ]; then say "vendors $q $hv, but ${q}LIB has no release"
        elif [ "$hv" != "$rv" ]; then say "vendors $q $hv, ${q}LIB has released $rv: run src/vendor.sh $q"
        else
            k=$(diff -rq "$root/${q}LIB/include/$q" "$d/src/include/$q" 2>/dev/null | wc -l | tr -d ' ')
            cmp -s "$root/${q}LIB/lib/$q.lib" "$d/src/lib/$q.lib" || k=$((k+1))
            [ "$k" = 0 ] || say "vendored $q $hv differs from ${q}LIB's release in $k files: run src/vendor.sh $q"
        fi
    done
    t=$(git -C "$d" ls-files -ci --exclude-standard | tr '\n' ' ')
    [ -n "$t" ] && say "tracked but ignored: $t"

    # README
    m=$d/src/README.md.in
    if [ ! -f "$m" ]; then say "no src/README.md.in"; else
        grep -qE '^ © Jeremy Simon Thornton [0-9]{4}(, [0-9]{4})* v @PROJECT_VERSION@$' "$m" || say "README banner: no ' © Jeremy Simon Thornton YYYY v @PROJECT_VERSION@' line"
        [ "$(awk '/^```$/{n++; next} n==1 && /^[[:space:]]*$/{b++} END{print b+0}' "$m")" = 0 ] || say "README banner: blank line inside the fence"
        awk '/^```$/{n++; next} n==1' "$m" | grep -q '[[:space:]]$' && say "README banner: trailing spaces"
        grep -qxF "$note" "$m" || say "README: the Claude note isn't the standard wording"
        grep -q '^## Dependencies' "$m" || say "README: no ## Dependencies section"
        grep -E '^\| [A-Z]+LIB \|' "$m" >/dev/null && say "README: a dependency without a GitHub link"
        v=$(sed -nE 's/^project\([A-Z]+ VERSION ([0-9.]+) .*/\1/p' "$d/src/CMakeLists.txt")
        [ "$(sed "s/@PROJECT_VERSION@/$v/" "$m")" = "$(cat "$d/README.md")" ] || say "README.md out of step with src/README.md.in (edited on GitHub, or not rebuilt)"
        desc=$(sed -n '/^# /{n;p;q;}' "$m")
        [ $github = 1 ] && {
            gd=$(gh repo view "cspjst/$r" --json description --jq .description 2>/dev/null)
            [ "$gd" = "$desc" ] || say "GitHub description isn't the README's first line"
            gt=$(gh repo view "cspjst/$r" --json repositoryTopics --jq '[.repositoryTopics[]?.name] | join(" ")' 2>/dev/null)
            for s in $shared; do echo " $gt " | grep -q " $s " || say "GitHub topic missing: $s"; done
        }
    fi

    # source headers
    n=0
    for f in $(git -C "$d" ls-files 'src/*.c' 'src/*.h' 'src/*.h.in' 'src/*.asm' | grep -v '^src/include/'); do
        case $f in
            *.asm) head -3 "$d/$f" | grep -qi '(c)\|@author' || n=$((n+1)) ;;
            src/TEST/*|src/DEMO/*) head -6 "$d/$f" | grep -q '@author\|Written by Claude' || n=$((n+1)) ;;
            *) head -6 "$d/$f" | grep -q '@author' || n=$((n+1)) ;;
        esac
    done
    [ $n = 0 ] || say "$n source files without an @author or (c) header"

    # img/ holds files for DOS: names in capitals and 8.3 (web pictures, .png .gif .jpg .svg, excepted)
    k=$(git -C "$d" ls-files img | sed 's|^img/||' | grep -v '/' | grep -viE '\.(png|gif|jpe?g|svg)$' | grep -vE '^[A-Z0-9_~!#$%&@^-]{1,8}(\.[A-Z0-9_~!#$%&@^-]{1,3})?$' | tr '\n' ' ')
    [ -n "$k" ] && say "img/ names not in capitals 8.3 (DOS): $k"

    # docs/ pages are web addresses: lower case, hyphens between words
    k=$(cd "$d" && ls docs 2>/dev/null | grep '\.md$' | grep -vE '^[a-z0-9]+(-[a-z0-9]+)*\.md$' | tr '\n' ' ')
    [ -n "$k" ] && say "docs/ names not in lower case with hyphens: $k"

    # DOSBox-X captures: never committed raw; a repo with a demo shows it in a README gallery
    k=$(git -C "$d" ls-files | grep -iE '\.avi$|_[0-9]{3}(\.raw[0-9]+)?\.png$' | tr '\n' ' ')
    [ -n "$k" ] && say "raw DOSBox-X captures committed (convert and rename into resources/gallery/): $k"
    if [ -d "$d/src/DEMO" ] && [ -f "$d/src/README.md.in" ]; then
        grep -q '^## Gallery' "$d/src/README.md.in" && grep -q '(resources/gallery/' "$d/src/README.md.in" \
            || say "has a demo but no ## Gallery in src/README.md.in using resources/gallery/"
    fi

    # C style (retrolib-c-style.md): if (, f(), no tabs, char* p
    src=$(git -C "$d" ls-files 'src/*.c' 'src/*.h' 'src/*.h.in' | grep -v '^src/include/' | sed "s|^|$d/|")
    if [ -n "$src" ]; then
        k=$(echo "$src" | xargs grep -E '\b(if|for|while|switch)\(' | wc -l | tr -d ' ')
        [ "$k" = 0 ] || say "$k lines with if( for( while( or switch(: write if ("
        k=$(echo "$src" | xargs grep -E '\b[A-Za-z_][A-Za-z0-9_]*\(void\)' | wc -l | tr -d ' ')
        [ "$k" = 0 ] || say "$k lines with f(void): write f()"
        k=$(echo "$src" | xargs grep "$(printf '\t')" | wc -l | tr -d ' ')
        [ "$k" = 0 ] || say "$k lines with tabs"
        k=$(echo "$src" | xargs grep -E '\b(char|void|int|uint8_t|uint16_t|uint32_t|[a-z_]+_t) \*[a-z_]' | wc -l | tr -d ' ')
        [ "$k" = 0 ] || say "$k lines with type *p: write type* p"
        k=0; for h in $(echo "$src" | grep -E '\.h(\.in)?$'); do
            g=$(basename "$h" .in | tr 'a-z.' 'A-Z_')
            grep -q "^#ifndef $g\$" "$h" || { k=$((k+1)); }
        done
        [ "$k" = 0 ] || say "$k headers whose include guard is not named after the file"
        # a byte register in a "*" pragma's parm list (found in FXPLIB, 29 Dec): Watcom ignores it and pushes the
        # argument, and the asm's RET leaves it on the stack at every call; pass it in the word register (AL in AX)
        o=$(echo "$src" | xargs grep -nE '^[[:space:]]*#pragma aux .*"\*".*parm[^;]*\[(a|b|c|d)(l|h)\]' | sed "s|^$d/||" | tr '\n' ' ')
        [ -n "$o" ] && say "byte register in a \"*\" pragma's parm (Watcom pushes it; use ax bx cx or dx): $o"
    fi

    # init / deinit beside new / free (Jeremy, 27 Dec): a type with x_new may also want x_init, which new
    # uses and which fills in a stack or embedded x_t; one that owns memory then needs x_deinit too.
    # Not every type wants it, so these are only flagged for consideration.
    hdr=$(git -C "$d" ls-files 'src/*.h' 'src/*.h.in' | grep -vE '^src/(include|TEST|DEMO|BENCH)/' | sed "s|^|$d/|")
    if [ -n "$hdr" ]; then
        decl=$(echo "$hdr" | xargs grep -hE '^[A-Za-z_][A-Za-z0-9_]*[ *]+[a-z][a-z0-9_]*_(new|init|deinit|free)\(' \
            | sed -E 's/^.*[ *]([a-z][a-z0-9_]*_(new|init|deinit|free))\(.*/\1/' | sort -u)
        for x in $(echo "$decl" | sed -nE 's/_new$//p'); do
            if ! echo "$decl" | grep -qx "${x}_init"; then
                consider "${x}_new has no ${x}_init, for a stack or embedded ${x}_t"
            elif echo "$decl" | grep -qx "${x}_free" && ! echo "$decl" | grep -qx "${x}_deinit"; then
                consider "${x}_init has no ${x}_deinit: fine if ${x}_t owns no memory"
            fi
        done
    fi

    # build
    grep -q '^option(MAKE_LIB' "$d/src/CMakeLists.txt" || say "src/CMakeLists.txt: MAKE_LIB isn't an option()"
    vh=$d/src/$P/${p}_version.h.in
    if [ ! -f "$vh" ]; then say "no src/$P/${p}_version.h.in"; else
        # minimums must be able to name a patch: _FULL (0xMMmmpp), not the packed 0xMMmm
        grep -q "^#define ${P}_VERSION_FULL " "$vh" || say "${p}_version.h.in has no ${P}_VERSION_FULL"
        o=$(grep -oE '_MIN_[A-Z]+_VERSION +0x[0-9A-Fa-f]+' "$vh" | awk '{ if (length($2) != 8) print $1 }' | tr '\n' ' ')
        [ -n "$o" ] && say "minimums not in full 0xMMmmpp form: $o"
        o=$(grep -oE '^#if [A-Z]+_VERSION <' "$d/src/$P/${p}_version.c" 2>/dev/null | awk '{print $2}' | tr '\n' ' ')
        [ -n "$o" ] && say "${p}_version.c compares $o(no patch): compare <LIB>_VERSION_FULL"
    fi
    if [ $build = 1 ]; then
        tmp=$(mktemp -d)
        mkdir -p "$tmp/bin" && cp -R "$d/src" "$tmp/"
        (cd "$tmp/src" && bash cmk.sh >/dev/null 2>&1 && bash bld.sh > "$tmp/build.log" 2>&1) || say "build failed"
        w=$(grep -c 'Warning!' "$tmp/build.log" 2>/dev/null)
        [ "${w:-0}" = 0 ] || say "$w compiler warnings (default build)"
        rm -rf "$tmp"
    fi

    if [ ${#out[@]} = 0 ]; then echo "$r: ok"; else
        bad=$((bad+1))
        for o in "${out[@]}"; do echo "$r: $o"; done
    fi
    for o in "${con[@]}"; do echo "$r: consider: $o"; done
done

# the cspjst root's copies
if [ -d "$F" ]; then
    for f in "$F"/repo/claude/retrolib-*; do cmp -s "$f" "$root/$(basename "$f")" || echo "cspjst: $(basename "$f") differs from LIBFORGE (run LIBFORGE/sync.sh)"; done
    cmp -s "$F/cspjst/CLAUDE.md" "$root/CLAUDE.md" || echo "cspjst: CLAUDE.md differs from LIBFORGE (run LIBFORGE/sync.sh)"
fi

[ -n "$W" ] || echo "Open Watcom not found (set WATCOM): the releases weren't checked for DS"

# this Mac: DOSBox-X saves captures to ~/dosbox/capture
cfg=$(ls "$HOME"/Library/Preferences/DOSBox-X*Preferences 2>/dev/null | tail -1)
if [ -z "$cfg" ]; then echo "DOSBox-X: no config found in ~/Library/Preferences"
elif ! grep -qE "^captures *= *$HOME/dosbox/capture/?\$" "$cfg"; then
    echo "DOSBox-X: captures in $(basename "$cfg") is not $HOME/dosbox/capture"
fi

echo "$(echo "$repos" | wc -l | tr -d ' ') repos, $bad with problems"
exit $bad
