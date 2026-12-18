#!/bin/bash
NAME=resonant_grand VERSION=12.1.0 REVISION=5 TITLE="Resonant Grand"
SUMMARY="Resonant Grand, a physically modelled concert grand piano"
DESCRIPTION="A concert grand whose strings, hammers, soundboard and room are \
computed as it is played, with no recorded samples. Play it from a MIDI \
keyboard or the computer's, choose among its presets or build a piano of your \
own in the Workshop, open, record and save MIDI files, see them on a piano \
roll, and export them as WAV. It comes with thirty classical pieces, made by \
Bernd Krueger for piano-midi.de."
CATEGORIES="audio"
LICENSE="MIT;CC BY-SA 3.0 DE" COPYRIGHT="2026 Nefoxya"
HOMEPAGE="https://github.com/cyrcule/ResonantGand"
. "$(dirname "$0")/../lib.sh"

# Studio, the whole of it, over the Be API. files/app/haiku has what Windows
# gave it, sound, MIDI, dialogs and drawing, behind platform.hpp; the patch is
# what the rest needed for that: English alone, subnormal numbers flushed on
# arm64 as on x86, the light on the strings kept behind the frame.
git apply "$REPO/packages/$NAME/haiku.patch"
cp -R "$REPO/packages/$NAME/files/." .

# The instrument's table, which its source computes with NumPy: source names
# that for each processor this may be built on. A package has neither.
PYTHONPATH=$PWD/out/numpy/$(uname -m) python3 model/solve.py --detailed --output-dir out/gen \
	> "$WORK/table.log" 2>&1

compile() { # <source, with no .cpp>
	cxx -std=c++20 -O3 -DNDEBUG -DGRAND_DETAILED=1 -fno-math-errno -fopenmp-simd \
		-Wall -Wextra -Wno-multichar -Iinclude -Iapp -Iapp/studio -Iout/gen \
		-c "$1.cpp" -o "$WORK/$(tr / _ <<< "$1").o"
}
export -f compile cxx
export WORK TRIPLE
printf '%s\n' src/{piano,board,flight} app/score app/studio/{music,art,view,events,engine,export,checks} \
	app/haiku/{gdiplus,devices,dialogs,main} | xargs -P"$JOBS" -I{} bash -ec 'compile {}' > "$WORK/build.log" 2>&1
mkdir -p "$STAGE$PREFIX/apps"
cxx "$WORK"/*.o -lbe -lmedia -lmidi2 -ltracker -ltranslation -o "$STAGE$PREFIX/apps/Resonant Grand"
strip "$STAGE$PREFIX/apps/Resonant Grand"
add_resources "$STAGE$PREFIX/apps/Resonant Grand" ResonantGrand.rdef Icon.rdef

# Its music: the author's demo, and pieces from piano-midi.de, whose licence,
# not the app's, "About this music.txt" gives. They are kept here, as that site
# turns some downloads away.
music=$STAGE$PREFIX/data/Resonant\ Grand/Music
mkdir -p "$music" "$STAGE$PREFIX/data/licenses"
cp "$REPO/packages/$NAME/music/"*.{mid,txt} "$music/"
cp examples/etude.mid "$music/Nefoxya - Étude.mid"
cp "$REPO/packages/$NAME/music/LICENSE" "$STAGE$PREFIX/data/licenses/CC BY-SA 3.0 DE"

deskbar_menu "Resonant Grand"
create_package
