#!/usr/bin/env bash
# A published GitHub release triggers the Pages workflow for the same tag.
set -euo pipefail

if [[ $# != 2 || $1 != --release || ! -s $2 ]]; then
    echo "Usage: $0 --release notes.md" >&2
    exit 2
fi
notes="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"
cd "$(dirname "${BASH_SOURCE[0]}")/.."
tag="v$(Scripts/check-version.sh)"
[[ -z $(git status --porcelain) && $(git rev-parse HEAD) == "$(git rev-parse "$tag^{commit}")" ]] || {
    echo "Check out the clean, verified $tag commit before publishing a release." >&2
    exit 1
}
gh release create "$tag" --verify-tag --title "$tag" --notes-file "$notes"
