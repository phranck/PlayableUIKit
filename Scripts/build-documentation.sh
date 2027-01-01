#!/usr/bin/env bash
#
# Build a static site from the public C headers. Keep the XML outside the site.
# Usage: Scripts/build-documentation.sh [output-directory]
#
# Copyright © 2027 LAYERED. All rights reserved.

set -euo pipefail

output=${1:-Pages/doc}
mkdir -p "$output"
output=$(cd "$output" && pwd)
cd "$(dirname "${BASH_SOURCE[0]}")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
version=$(Scripts/check-version.sh)
if ! git describe --tags --exact-match --match "v$version" HEAD >/dev/null 2>&1; then
    version="$version (development)"
fi
source Scripts/documentation.sh
describe "$work" Documentation/Doxyfile.public 'GENERATE_HTML = NO' 'GENERATE_XML = YES' \
    'XML_PROGRAMLISTING = NO' 'NUM_PROC_THREADS = 1' 'FILE_PATTERNS = *.h'

generator=(npx --yes --package=periwinkle@0.5.0 periwinkle)
if [[ -n ${PERIWINKLE_BIN:-} ]]; then generator=("$PERIWINKLE_BIN"); fi
UI_VERSION="$version" "${generator[@]}" build --doxygen "$work/xml" \
    --config Documentation/periwinkle.config.mjs --out "$work/site"
cat Documentation/navigation.css >> "$work/site/styles.css"
cp Documentation/ThirdPartyNotices.txt "$work/site/"
cp LICENSE "$work/site/LICENSE.txt"
python3 -B Documentation/check-reference.py "$work/xml" "$work/site"
mkdir -p "$output/pw-fonts"
cp "$work/site/pw-fonts/"* "$output/pw-fonts/"
for file in styles.css client.js PlayableUIKit-192.png LICENSE.txt ThirdPartyNotices.txt index.html; do
    cp "$work/site/$file" "$output/$file"
done
printf 'PlayableUIKit %s documentation in %s\n' "$version" "$output"
