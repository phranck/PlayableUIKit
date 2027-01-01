#!/usr/bin/env bash
#
#  check.sh
#  Checks the C code of PlayableUIKit without running it: its layout, its descriptions, and what clang-tidy knows about
#  mistakes in C. Every finding is an error.
#
#      Scripts/check.sh [<folder>]
#
#  With a folder it also writes the documentation there: `public` for hosts, `complete` for work on the kit.
#
#  It needs clang-format and clang-tidy 23.1.8 and Doxygen 1.18.0, because another version finds other things. Homebrew has
#  them as `llvm` and `doxygen`.
#
#  Copyright © 2026 LAYERED. All rights reserved.
#

set -euo pipefail

# shellcheck source=Scripts/kit.sh
source "$(dirname "${BASH_SOURCE[0]}")/kit.sh"
trash="$(mktemp -d)"
trap 'rm -rf "$trash"' EXIT
pages=${1:-$trash/pages}
mkdir -p "$pages"/{complete,public}
pages="$(cd "$pages" && pwd)"
readonly llvm_version=23.1.8 doxygen_version=1.18.0
web="$(cd "$(dirname "${BASH_SOURCE[0]}")/../Web/Renderer" && pwd)"
# Homebrew keeps its LLVM out of the way of the one of Xcode.
PATH="$PATH:/opt/homebrew/opt/llvm/bin:/usr/local/opt/llvm/bin"

# Stop unless the program `$1` is there in the version `$2`.
need() {
    local found
    found=$("$1" --version 2>&1) || { echo "error: $1 $2 is missing." >&2; exit 1; }
    [[ $found == *"$2"* ]] || { echo "error: This check needs $1 $2, not: ${found%%$'\n'*}" >&2; exit 1; }
}
need clang-format "$llvm_version"
need clang-tidy "$llvm_version"
need doxygen "$doxygen_version"

python3 "$kit/Letterings/build.py" "$trash"
for letters in small tiny names; do
    cmp "$trash/$letters.h" "$kit/Sources/UIDisplays/$letters.h" \
        || { echo 'error: The letters differ from their source. Run Letterings/build.py.' >&2; exit 1; }
done

# Our own files. The recording and the letters are generated, and `stb.h` only takes in the code of others.
found=$(find "${kit_modules[@]/#/$kit/Sources/}" "$kit/Tests/KitTests" "$kit/Tests/Sample" -name '*.[ch]' \
    ! -name stb.h ! -name recording.h ! -name names.h ! -name small.h ! -name tiny.h | sort)
sources=() all=()
while IFS= read -r file; do
    all+=("$file")
    [[ $file != *.c ]] || sources+=("$file")
done <<< "$found"

clang-format --style="file:$kit/.clang-format" --dry-run --Werror "${all[@]}" "$web"/*.[ch]
echo 'PlayableUIKit: the layout is as it should be.'

# shellcheck source=Scripts/documentation.sh
source "$kit/Scripts/documentation.sh"
# Doxygen takes the attribute of a function the browser provides for the function itself.
describe "$pages/complete" Documentation/Doxyfile "INPUT += \"$web\"" 'PREDEFINED += "__attribute__(names)="' &
complete=$!
describe "$pages/public" Documentation/Doxyfile.public &
public=$!

# clang-tidy has to find the headers of the system, and on Linux those of the compiler. Two copies of them hide each other.
# The files of Web/Renderer need the headers of Emscripten, so only their layout and their descriptions are checked here, and
# their build turns every warning into an error. What clang-tidy says besides its findings is shown when it fails.
settings=("${kit_common[@]}" "${kit_tested[@]}" -I"$kit/Tests/Sample")
if [[ $(uname) == Darwin ]]; then
    settings+=(-isysroot "$(xcrun --show-sdk-path)")
else
    settings+=(-resource-dir "$("${CC:-clang}" -print-resource-dir)")
fi
printf '%s\0' "${sources[@]}" | xargs -0 -n 1 -P "${JOBS:-4}" bash -c \
    'said=$(clang-tidy --quiet --config-file="$0/.clang-tidy" "${@: -1}" -- "${@:1:$#-1}" 2>&1) || { echo "$said"; exit 1; }' \
    "$kit" "${settings[@]}"
echo 'PlayableUIKit: clang-tidy finds nothing.'
wait "$complete"
wait "$public"
echo 'PlayableUIKit: everything is described.'
