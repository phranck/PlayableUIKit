#!/usr/bin/env bash
# Keep private project metadata in the repository. No third-party badge service needs access.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p Resources/Badges
badge() {
    local key=$1 label=$2 value=$3 color=$4 left=$5 right=$6
    [[ $value =~ ^[0-9A-Za-z.+]+$ ]] || { echo "Invalid $label value" >&2; exit 1; }
    cat > "Resources/Badges/$key.svg" <<SVG
<svg xmlns="http://www.w3.org/2000/svg" width="$((left+right))" height="20" role="img" aria-label="$label $value">
  <title>$label $value</title>
  <clipPath id="corners"><rect width="100%" height="20" rx="3"/></clipPath>
  <g clip-path="url(#corners)">
    <rect width="100%" height="20" fill="#242b30"/>
    <rect x="$left" width="$right" height="20" fill="#$color"/>
  </g>
  <g text-anchor="middle" font-family="Verdana,DejaVu Sans,sans-serif" font-size="11">
    <text x="$((left/2))" y="14" fill="white">$label</text>
    <text x="$((left+right/2))" y="14" fill="#12161a">$value</text>
  </g>
</svg>
SVG
    echo "$label $value"
}

platform() {
    sed -nE "s/.*\\.$1\\(\"([0-9.]+)\"\\).*/\\1/p" Package.swift
}
version=$(Scripts/check-version.sh)
standard=$(sed -nE 's/.*cLanguageStandard: \.c([0-9]+).*/C\1/p' Package.swift)
badge version Version "$version" ffcc00 58 54
badge language Language "$standard" f5bc71 72 42
badge macos macOS "$(platform macOS)+" 91c9ef 54 54
badge ios iOS "$(platform iOS)+" c2aff1 34 54
