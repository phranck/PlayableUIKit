#!/usr/bin/env bash
#
#  kit.sh
#  What every build of PlayableUIKit outside of Xcode shares: where its sources lie, their settings, and how they are
#  compiled. Other scripts source it, and it does nothing by itself. Package.swift holds the
#  settings of the apps.
#
#  Copyright © 2026 LAYERED. All rights reserved.
#

# The scripts that source this file read these.
# shellcheck disable=SC2034
kit="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC2034
kit_assets="$kit/Sources/LWBooks/Assets"

# No multiplication is contracted with an addition. The assertions of PlutoVG name their file, and what we publish says
# nothing about the folders of the machine that built it.
kit_common=(
    -std=c17 -ffp-contract=off "-ffile-prefix-map=$kit=PlayableUIKit" -DPLUTOVG_BUILD_STATIC -DPVG_FT_MINIMUM_POOL_SIZE=65536
    -I"$kit/Sources/UIBase/include" -I"$kit/Sources/UIBase/shared" -I"$kit/Sources/UIBooks/include"
    -I"$kit/Sources/UITitles/include" -I"$kit/Sources/UIDisplays/include" -I"$kit/Sources/UIControls/include"
    -I"$kit/Sources/UICompounds/include" -I"$kit/Sources/UIAssemblies/include"
    -isystem "$kit/Sources/PlutoVG/include"
)
# Our modules in the kit.
# shellcheck disable=SC2034
kit_modules=(UIBase UIBooks UITitles UIDisplays UIControls UICompounds UIAssemblies)
# The tests also reach the patterns of the letters, which no host sees.
# shellcheck disable=SC2034
kit_tested=(-I"$kit/Sources/UIDisplays")
kit_strict=(-Wall -Wextra -Werror -Wshadow -Wconversion -Wsign-conversion -Wdocumentation)

# Compile files next to each other with the compiler `$1` into the folder `$2`. The settings follow, then `--` and the files.
compile_kit_files() {
    local compiler=$1 into=$2 settings=() file pids=() pid failed=0
    shift 2
    while [[ $1 != -- ]]; do settings+=("$1"); shift; done
    shift
    mkdir -p "$into"
    for file; do
        "$compiler" "${kit_common[@]}" "${settings[@]}" -c "$file" -o "$into/$(basename "$file" .c).o" &
        pids+=($!)
    done
    # All of them, so that none still writes when the directory goes.
    for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
    return "$failed"
}

# Compile the kit with the compiler `$1` into the folder `$2`, one folder for each module. Settings for all of it follow.
compile_kit() {
    local compiler=$1 into=$2 module
    shift 2
    compile_kit_files "$compiler" "$into/PlutoVG" "$@" -w -- "$kit"/Sources/PlutoVG/source/*.c
    for module in "${kit_modules[@]}"; do
        compile_kit_files "$compiler" "$into/$module" "$@" "${kit_strict[@]}" -- "$kit/Sources/$module"/*.c
    done
}
