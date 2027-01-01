#!/usr/bin/env bash
#
# Shared Doxygen invocation for the kit checks and the public reference.
#
# Copyright © 2027 LAYERED. All rights reserved.

# Write into directory $1 with configuration $2 and any additional settings.
write_edition() {
    local output=$1 doxyfile=$2
    shift 2
    (
        cd "$(dirname "${BASH_SOURCE[0]}")/.." || exit 1
        {
            cat "$doxyfile" || exit 1
            printf '%s\n' "OUTPUT_DIRECTORY = \"$output\"" 'HTML_OUTPUT = .' "$@"
        } | doxygen -
    )
}

# Doxygen 1.18.0 can crash in its comment scanner. Keep the existing single
# repeat for a process killed by a signal. A documentation error fails immediately.
describe() {
    local last_own_status=128
    write_edition "$@" || { (($? > last_own_status)) && write_edition "$@"; }
}
