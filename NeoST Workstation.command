#!/bin/sh
# Lance le bureau personnel depuis le Finder ou un terminal.
set -eu
cd "$(dirname "$0")"
PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
export PATH
if [ ! -x build/neost ]; then
    echo "Build NeoST first: cmake -B build && cmake --build build --target neost" >&2
    exit 1
fi
profile=workstations/Ocean
theme=ocean
if [ "${1:-}" = "--graphite" ]; then
    profile=workstations/Graphite
    theme=graphite
    shift
fi
if [ ! -e "$profile" ]; then
    python3 tools/workstation.py install --profile "$profile" --theme "$theme"
fi
exec ./build/neost --workstation "$profile" "$@"
