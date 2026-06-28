#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
exec "$root/build/src/vcat" --config "$root/configs/120-slaves.toml" "$@"
