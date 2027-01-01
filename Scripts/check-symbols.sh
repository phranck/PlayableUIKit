#!/usr/bin/env bash
#
#  check-symbols.sh
#  Checks what the C code of PlayableUIKit gives to the program that links it, and what it takes from the system.
#
#  A function called `close` or `write` would replace the one of the system in the whole app without any message, so all
#  names carry the prefix of their module. The kit also stays free of files, network, clocks, threads and everything of
#  Apple, so our modules may only call the functions below. PlutoVG has functions for files, which we never call.
#
#  It reads the objects of a build, one folder for each module:
#
#      Scripts/check-symbols.sh <folder>
#
#  Copyright © 2026 LAYERED. All rights reserved.
#

set -euo pipefail

objects=$1

# What our modules take from the C library: memory, searches in a text, sorting and arithmetic.
readonly allowed='calloc|malloc|realloc|free|qsort|memcpy|memset|memcmp|memmove|strlen|strchr|strcspn|strstr|bzero|sqrtf?|floorf?|ceilf?|fabsf?|fminf?|fmaxf?|fmodf?|roundf?|lroundf'
# What the compiler adds by itself, for its checks of memory among others and `bcmp` for a `memcmp` that only asks whether two
# places are equal, and `assert` in stb_truetype, which only ends the program.
readonly added='bcmp|__assert_(rtn|fail)|memset_pattern(4|8|16)|__mem(cpy|set|move)_chk|__stack_chk_(fail|guard)|__chkstk_darwin|_GLOBAL_OFFSET_TABLE_'

# Print the lines of a text that match `$1`. None is no failure, and the whole text is read, so nobody is cut off whilst writing.
matching() { grep -E "$1" || (($? == 1)); }

# Print the type and the name of each symbol of the module `$1`. macOS puts an underscore in front of every name. Linux keeps
# constants that hold addresses in `.data.rel.ro`, which nobody can write to once the program runs. `nm` takes them for data, so
# they get the type of other constants.
symbols() {
    local underscore='' constants=''
    if [[ $(uname) == Darwin ]]; then
        underscore=_
    else
        constants=$(objdump -t "$objects/$1"/*.o | awk '/[ \t]\.data\.rel\.ro/ { printf " %s ", $NF }')
    fi
    nm -P "$objects/$1"/*.o | awk -v underscore="$underscore" -v constants="$constants" 'NF > 1 && $2 ~ /^[A-Za-z]$/ {
        name = $1
        type = $2
        if (underscore != "" && index(name, underscore) == 1) name = substr(name, 2)
        if (type == "d" && index(constants, " " name " ")) type = "r"
        print type, name
    }' | sort -u
}

# Stop when the module `$1` has symbols of the types `$2` that do not match `$3`. `$4` says what is wrong with them.
check() {
    local found wrong
    found=$(symbols "$1" | matching "^[$2] " | cut -d ' ' -f 2)
    wrong=$(awk -v allowed="^($3)" '$0 != "" && $0 !~ allowed' <<< "$found")
    if [[ -n $wrong ]]; then
        echo "error: $1 $4:" >&2
        echo "$wrong" >&2
        return 1
    fi
}

for module in 'PlutoVG plutovg_|PVG_FT_' 'UIBase ui_' 'UIBooks book_' 'UITitles title_' 'UIDisplays display_' 'UIControls control_' \
    'UICompounds compound_' 'UIAssemblies assembly_'; do
    read -r name prefix <<< "$module"
    # Without any name of its own the module was not read.
    [[ -n $(symbols "$name" | matching "^T ($prefix)") ]] || { echo "error: $objects/$name defines nothing, so nothing was checked." >&2; exit 1; }
    check "$name" 'ABCDGRSTVW' "$prefix" "defines names without its prefix"
done
# `plutovg_..._file`, `_dir`, `_sys` and `_write_...` reach for files.
for name in UIBase UIBooks UITitles UIDisplays UIControls UICompounds UIAssemblies; do
    check "$name" U "ui_|book_|title_|display_|control_|compound_|assembly_|plutovg_|($allowed|$added)\$" 'uses what the kit has to stay free of'
    files=$(symbols "$name" | matching '^U plutovg_.*(_file|_dir|_sys|_write)')
    if [[ -n $files ]]; then
        echo "error: $name opens files through PlutoVG:" >&2
        echo "$files" >&2
        exit 1
    fi
done
# What a view remembers lies in an object of the host. The books still hold their fonts and the current cover.
for name in UIBase UIDisplays UIControls UICompounds UIAssemblies; do
    check "$name" 'BbDd' 'nothing' 'remembers something outside of the objects of its hosts'
done
echo 'PlayableUIKit: names, calls and memory of the C code are as they should be.'
