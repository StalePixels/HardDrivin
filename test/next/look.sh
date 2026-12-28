#!/bin/sh
# look.sh NAME SECONDS PROBE: one run on the Next in pinesy-harness, with a Lua probe. Prints the folder of the run.
# HD_HARNESS is the folder of pinesy-harness. HD_BUILD is debug or release. HD_HZ=60: 60 pictures a second.
# PINESY_HARNESS_IMAGES is where the harness makes its SD card images. HD_DISK=no: the original is not on the card.
# HD_NET=yes: with the network, at real speed.
: "${HD_HARNESS:?the folder of pinesy-harness}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd); build=${HD_BUILD:-release}
name=$1; seconds=$2; probe=$3
out=$root/build/test/next; mkdir -p "$out"; scn="$out/$name.scn"
[ -f "$out/disk.dsk" ] || cp "$root/original/Hard Drivin'.dsk" "$out/disk.dsk"
cat > "$scn" <<END
put $root/build/$build/HardDrivin.nex /hd/hd.nex
$([ "$HD_DISK" = no ] || echo put $out/disk.dsk /hd/disk.dsk)
autostart $([ "$HD_HZ" = 60 ] && echo 'OUT 9275,5: OUT 9531,5' || echo 'PRINT "50"')
autostart .cd "/hd"
$([ "$HD_DISK" = no ] || echo 'autostart MOVE "disk.dsk" TO "Hard Drivin'"'"'.dsk"')
autostart .nexload hd.nex
$([ "$HD_NET" = yes ] || printf 'no-network\nmame -nothrottle')
seconds $seconds
timeout ${HD_TIMEOUT:-100}
END
HD_MAP="$root/build/$build/tmp/HardDrivin.map" HD_TESTS=$here PINESY_HARNESS_PROBE=$probe PINESY_HARNESS_RUNS=$out \
    python3 "$HD_HARNESS/run.py" "$scn" > "$out/$name.out" 2>&1
image=$(readlink "$out/$name/latest/sd.img") && [ -f "$image" ] && rm "$image"
echo "$out/$name/latest"
