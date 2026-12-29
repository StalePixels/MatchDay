#!/bin/sh
# look.sh NAME SECONDS: one run of the NEX in the pinesy harness with probe.lua. No sound, no window.
# MD_HARNESS is the folder of pinesy-harness, MD_BUILD is release or debug, MD_PROBE work.lua for its measure. probe.lua has the
# other variables. Prints the folder of the run.
: "${MD_HARNESS:?the folder of pinesy-harness}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
name=$1; seconds=$2
build=$root/${MD_FOLDER:-build/${MD_BUILD:-release}}
mkdir -p "$root/build/test"; cp "$root/original/Match Day.tzx" "$root/build/test/md.tzx"
scn="$root/build/test/$name.scn"
{
    echo "put $build/MatchDay.nex /md/md.nex"
    echo "put $root/build/test/md.tzx /md/md.tzx"         # the harness takes no name with a space
    echo 'autostart .cd "/md"'
    echo 'autostart MOVE "md.tzx" TO "Match Day.tzx"'
    echo 'autostart .nexload md.nex'
    echo no-network
    echo "mame -nothrottle${MD_WAV:+ -wavwrite $MD_WAV}"
    echo "seconds $seconds"
    echo timeout 170
} > "$scn"
MD_MAP="$build/tmp/MatchDay.map" MD_LOG="${MD_LOG:-$root/build/test/$name.log}" PINESY_HARNESS_PROBE=$here/${MD_PROBE:-probe.lua} \
    python3 "$MD_HARNESS/run.py" "$scn" | sed -n 's/^run dir *//p'
