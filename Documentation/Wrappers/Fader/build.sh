#!/usr/bin/env bash
# Build the sample and its dependencies once for all four hosts.
set -euo pipefail
cd "$(dirname "$0")/../../.."
source Scripts/kit.sh
out=${1:?Pass an absolute output directory}
mkdir -p "$out"
objects=()
for file in Sources/{UIBase,UIControls}/*.c Sources/PlutoVG/source/*.c; do
    folder=$(dirname "$file")
    object="$out/$(basename "$folder")-$(basename "$file" .c).o"
    clang "${kit_common[@]}" -c "$file" -o "$object"
    objects+=("$object")
done
src=Documentation/Wrappers/Fader
clang "${kit_common[@]}" -Wall -Wextra -Werror -c "$src/bridge.c" -o "$out/bridge.o"
ar rcs "$out/libdemo.a" "$out/bridge.o" "${objects[@]}"
