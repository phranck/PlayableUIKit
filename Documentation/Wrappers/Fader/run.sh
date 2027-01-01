#!/usr/bin/env bash
# Run a single host or compare all four hosts in a private build directory.
set -euo pipefail
cd "$(dirname "$0")"
out=${1:?Pass the directory containing libdemo.a}
host=${2:-all}
case "$host" in c|objc|swift|rust|all) ;; *) exit 2 ;; esac
if [[ $host == c || $host == all ]]; then
    clang -std=c17 main.c "$out/libdemo.a" -lm -o "$out/c"
fi
if [[ $host == objc || $host == all ]]; then
    clang -fobjc-arc -framework Foundation PKFader.m main.m "$out/libdemo.a" -o "$out/objc"
fi
if [[ $host == swift || $host == all ]]; then
    swiftc -j 1 -swift-version 6 -import-objc-header bridge.h Fader.swift main.swift "$out/libdemo.a" -o "$out/swift"
fi
if [[ $host == rust || $host == all ]]; then
    mkdir -p "$out/cargo"
    cp Cargo.toml build.rs main.rs fader.rs "$out/cargo/"
    FADER_LIB="$out" cargo build --offline -j 1 --manifest-path "$out/cargo/Cargo.toml"
    cp "$out/cargo/target/debug/fader-example" "$out/rust"
fi
for name in c objc swift rust; do
    if [[ $host == all || $host == "$name" ]]; then
        "$out/$name" > "$out/$name.bgra" 2> "$out/$name.level"
        [[ $(cat "$out/$name.level") == 30% ]]
        [[ $(wc -c < "$out/$name.bgra") -eq 313344 ]]
        if [[ $host == all ]]; then cmp "$out/c.bgra" "$out/$name.bgra"; fi
        echo "$name 30% · two frames in $out/$name.bgra"
    fi
done
