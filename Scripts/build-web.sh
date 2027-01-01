#!/usr/bin/env bash
#
#  build-web.sh
#  Compiles PlayableUIKit to WebAssembly for our web pages. It is the C code of the apps, and nothing is contracted here
#  either, so both paint the same pixels. Web/Tests/renderer.test.js compares them.
#
#      Scripts/build-web.sh
#
#  It needs exactly the Emscripten version below, because another compiler may round differently, and Node.js. The books
#  land in Web/build/kit.wasm and what a player consists of, its displays and controls, in Web/build/player.wasm. Every
#  component in every state, which only Web/Examples shows, lands in Web/build/examples.wasm. The values a page shares with
#  the C code are written to Web/Kit/values.js, control-values.js and values.css, which are committed: a check of every
#  pull request fails when they are no longer those of the headers.
#
#  Copyright © 2026 LAYERED. All rights reserved.
#

set -euo pipefail

# shellcheck source=Scripts/kit.sh
source "$(dirname "${BASH_SOURCE[0]}")/kit.sh"
readonly EMSCRIPTEN=7.0.5
web="$(cd "$(dirname "${BASH_SOURCE[0]}")/../Web" && pwd)"
objects="$(mktemp -d)"
trap 'rm -rf "$objects"' EXIT

found="$(emcc -dumpversion 2>/dev/null || true)"
if [[ ${found%-git} != "$EMSCRIPTEN" ]]; then
    echo "error: Emscripten $EMSCRIPTEN is needed, found ${found:-none}." >&2
    exit 1
fi

# Small, and with vectors, which every browser has that can show the pages. They make the module as fast as -O2 at a sixth
# less to load. PlutoVG leaves a failed glyph with longjmp.
settings=(-Os -msimd128 -sSUPPORT_LONGJMP=wasm)
compile_kit emcc "$objects" "${settings[@]}"
for page in pictures books displays controls; do
    compile_kit_files emcc "$objects/$page" "${settings[@]}" "${kit_strict[@]}" -- "$web/Renderer/$page.c"
done
compile_kit_files emcc "$objects/examples" "${settings[@]}" "${kit_strict[@]}" -- "$kit"/Tests/Sample/example*.c
compile_kit_files emcc "$objects/values" "${settings[@]}" "${kit_strict[@]}" -- "$web/Renderer"/{values,control-values,output}.c

# Link the module `$1` from the folders `$2`. The functions a page calls follow. The module has no generated JavaScript, so a
# page may forbid everything but compiling it.
# PlutoVG works with 64 KB on the stack, which is all Emscripten provides by itself.
link_module() {
    local module="$web/build/$1.wasm" folders=() folder
    for folder in $2; do folders+=("$objects/$folder"/*.o); done
    shift 2
    set -- malloc free ui_pixels_of "$@"
    emcc -O2 --no-entry -sSTANDALONE_WASM -sSUPPORT_LONGJMP=wasm -sSTACK_SIZE=1MB -sALLOW_MEMORY_GROWTH -sMALLOC=emmalloc \
        "${@/#/-Wl,--export=}" "${folders[@]}" -o "$module"
    echo "Web kit, $(basename "$module"): $(wc -c <"$module" | tr -d ' ') bytes, $(gzip -9c "$module" | wc -c | tr -d ' ') compressed."
}
mkdir -p "$web/build"
# A page with a player and no books loads only what it needs.
link_module kit 'PlutoVG UIBase UIBooks pictures books' \
    book_load book_use_cover book_permanent_id book_width book_prefers_light book_title_font &
kit_link=$!
link_module player 'PlutoVG UIBase UIDisplays UIControls pictures displays controls' \
    display_open display_close display_columns display_rows display_clear display_color display_field_length \
    display_paint_lattice display_paint_frame display_paint_shade display_levels_take display_levels_advance \
    display_history_hear display_levels_advance_with_history \
    display_text_from_the_right \
    ui_view_open ui_view_close ui_view_update ui_view_parts ui_view_next ui_view_paint ui_view_part_at ui_font_open \
    control_caption_kind control_fader_kind control_key_kind control_lamp_kind control_plate_kind control_recess_kind \
    control_scroll_bar_kind control_plate_color control_print_color &
player_link=$!
link_module examples 'PlutoVG UIBase UIDisplays UIControls UICompounds pictures examples' \
    examples_open examples_close examples_count example_component example_state example_width example_height example_views \
    example_view example_x example_y example_shade example_update example_next example_press example_sum \
    ui_view_parts ui_view_paint ui_view_part_at ui_font_open strlen &
examples_link=$!
emcc "${settings[@]}" "$objects"/{PlutoVG,UIBase,UIBooks,values}/*.o -o "$objects/values.cjs"
wait "$kit_link"
wait "$player_link"
wait "$examples_link"

for file in values.js values.css control-values.js; do
    node "$objects/values.cjs" "$file" > "$objects/$file"
    mv "$objects/$file" "$web/Kit/$file"
done

"$kit/Scripts/update/badges.sh"
