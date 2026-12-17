#!/bin/sh
set -eu
data="${XDG_DATA_HOME:-$HOME/.local/share}"
rm -f -- "$data/CivilizationBox/bin/civilization-box" "$data/icons/hicolor/256x256/apps/civilization-box.png" "$data/applications/civilization-box.desktop"
rmdir "$data/CivilizationBox/bin" 2>/dev/null || true
printf '%s\n' 'Civilization Box removed. Saved worlds and preferences kept.'
