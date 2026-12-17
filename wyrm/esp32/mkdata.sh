#!/bin/sh
# MKDATA.SH - make the English-only WYRMSPEAK voice data for FLAMEMOTE chip 2 (wyrm/esp32/data).
# Needs a built espeak-ng-data folder (see ../dos/MKDATA.TXT steps 1-3), passed as $1.
set -e
SRC=${1:?usage: mkdata.sh path/to/espeak-ng-data}
OUT=$(dirname "$0")/data
rm -rf "$OUT"; mkdir -p "$OUT/lang/gmw" "$OUT/voices"
for f in phontab phonindex phondata intonations en_dict; do cp "$SRC/$f" "$OUT/"; done
cp "$SRC/lang/gmw/en" "$OUT/lang/gmw/"
cp -r "$SRC/voices/!v" "$OUT/voices/"
du -sh "$OUT"
