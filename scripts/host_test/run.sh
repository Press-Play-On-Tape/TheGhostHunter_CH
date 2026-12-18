#!/bin/sh
# Plays The Ghost Hunter on this computer (not the board): random button
# presses for many frames, saving a frame of each thing it sees to
# scripts/host_test/shots/*.ppm (and .png).
#
#     sh scripts/host_test/run.sh [frames] [seed]       (from the sketch folder)
#
# inc/ stands in for the CHGame library, enough to see the layout. UBSan
# stops it on any undefined behaviour.
set -e
cd "$(dirname "$0")"
rm -rf shots; mkdir -p shots
clang++ -std=c++17 -O1 -g -fsanitize=undefined -fno-sanitize-recover=undefined -Wall -Wextra -Wno-unused-parameter \
    -Iinc -I../.. main.cpp ../../src/*.cpp ../../src/*/*.cpp -o tgh_host
./tgh_host "${1:-60000}" "${2:-1}"
python3 -c "
import glob
from PIL import Image
for f in glob.glob('shots/*.ppm'):
    Image.open(f).resize((384, 384), Image.NEAREST).save(f[:-4] + '.png')
"
