#!/usr/bin/env bash
# Run the three guide examples against the same implementation.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=Sources/UIBase
examples=Documentation/Wrappers
clang -std=c17 -ffp-contract=off -I"$base/include" -c "$base/geometry.c" -o "$work/geometry.o"
clang -fobjc-arc -framework Foundation -I"$base/include" "$examples/PKCanvas.m" "$examples/main.m" "$work/geometry.o" -o "$work/objc"
swiftc -j 1 -import-objc-header "$base/include/ui/geometry.h" "$examples/Canvas.swift" "$examples/main.swift" "$work/geometry.o" -o "$work/swift"
rustc --edition 2024 "$examples/main.rs" -C link-arg="$work/geometry.o" -o "$work/rust"
for example in objc swift rust; do
    result=$("$work/$example")
    echo "$example returned $result"
    [[ $result == *"354240 bytes" ]]
done
