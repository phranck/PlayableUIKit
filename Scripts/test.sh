#!/usr/bin/env bash
#
#  test.sh
#  Builds the C code of PlayableUIKit for this system and tests it, on a Mac as well as on Linux. The tests run once as the
#  apps get the code, and once with sanitizers, which end them at the first undefined behavior.
#
#      Scripts/test.sh
#
#  It needs clang, or another one in CC, and nothing of Apple.
#
#  Copyright © 2026 LAYERED. All rights reserved.
#

set -euo pipefail

# shellcheck source=Scripts/kit.sh
source "$(dirname "${BASH_SOURCE[0]}")/kit.sh"
compiler=${CC:-clang}
build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT

# Build and run the tests in the folder `$1` with the settings that follow.
run_tests() {
    local into="$build/$1"
    shift
    compile_kit "$compiler" "$into" "$@"
    compile_kit_files "$compiler" "$into/KitTests" "$@" "${kit_tested[@]}" "${kit_strict[@]}" -- \
        "$kit"/Tests/{KitTests,Sample}/*.c
    "$compiler" "$@" "$into"/*/*.o -lm -o "$into/kit-tests"
    "$into/kit-tests" "$kit_assets"
}

run_tests plain -O2
"$(dirname "${BASH_SOURCE[0]}")/check-symbols.sh" "$build/plain"
run_tests sanitized -O2 -g -fsanitize=address,undefined -fno-sanitize-recover=all
