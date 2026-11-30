#!/usr/bin/env bash
set -eu

cd "$(dirname "$0")"

NAME=stardew_valley
SHARE="$HOME/.local/share/$NAME"
CONFIG="$HOME/.config/$NAME"

xargs -r rm -- < build-install/install_manifest.txt

# Borra las partidas y los directorios que quedaron vacíos.
rm -rf -- "$SHARE/saves"
find "$SHARE" "$CONFIG" -depth -type d -empty -delete 2>/dev/null || true
