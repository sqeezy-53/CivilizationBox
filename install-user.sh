#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
data="${XDG_DATA_HOME:-$HOME/.local/share}"
dest="$data/CivilizationBox/bin"
case "$dest" in *\"*|*\%*|*\$*|*\`*|*\\*) echo "Unsupported install path" >&2; exit 1;; esac
install -Dm755 civilization-box "$dest/civilization-box"
install -Dm644 screenshots/icon.png "$data/icons/hicolor/256x256/apps/civilization-box.png"
install -d "$data/applications"
awk -v path="$dest/civilization-box" '/^Exec=/ { print "Exec=\"" path "\""; next } {print}' civilization-box.desktop > "$data/applications/civilization-box.desktop"
printf '%s\n' "$data/applications/civilization-box.desktop"
