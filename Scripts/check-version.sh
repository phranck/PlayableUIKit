#!/usr/bin/env bash
#
#  check-version.sh
#  Checks that a tag and the header of the kit name the same version, and that both follow Semantic Versioning.
#
#      Scripts/check-version.sh v0.1.0
#
#  Without a tag it checks and prints only the version of the header.
#
#  Copyright © 2026 LAYERED. All rights reserved.
#

set -euo pipefail

readonly tag=${1:-}
header="$(cd "$(dirname "${BASH_SOURCE[0]}")/../Sources/UIBase/include/ui" && pwd)/version.h"
readonly header

version=$(sed -nE 's/^#define UI_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"$/\1/p' "$header")
[[ -n $version ]] || { echo "error: $header names no version of three numbers." >&2; exit 1; }
[[ -z $tag || $tag == "v$version" ]] || { echo "error: The tag is $tag, but the header says $version." >&2; exit 1; }
echo "$version"
