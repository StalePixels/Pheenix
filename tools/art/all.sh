#!/bin/sh
# Paints every picture, then writes the headers, the table of the pictures, the
# palettes and the masks, and the sheets to look at.
set -e
cd "$(dirname "$0")/../.."
python3 tools/art/palette.py
python3 tools/art/boss.py
python3 tools/map/pictures.py
python3 tools/art/sprites.py
python3 tools/art/layer2.py
tools/masks.py palette common art/font/chars.png
tools/masks.py palette sprites art/ship/ship.png
tools/masks.py make
tools/masks.py check
python3 tools/art/sheet.py
python3 tools/art/mock.py
