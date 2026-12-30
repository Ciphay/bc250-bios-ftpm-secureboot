#!/bin/bash
set -eu
[ $# = 2 ] && [ -f "$1" ] && [ -f "$2" ] || { echo "usage: $0 BC250-P3.00.rom AMD4700S-C0A.rom"; exit 1; }
BASE=$(readlink -f "$1")
DONOR=$(readlink -f "$2")
cd "$(dirname "$(readlink -f "$0")")"
rm -rf build
mkdir build
python3 -I ../tools/image.py generic "$BASE" bios/apcb-factory.bin build/base.rom
cp "$DONOR" build/donor.rom
for n in 1 2 4 6 8 11; do python3 -I bios/stage$n.py "$PWD"; done
python3 -I ../tools/image.py generic build/stage11.rom bios/apcb-factory.bin build/bc250-ftpm-secureboot.rom
cd build
if sha256sum -c ../../bios/SHA256SUMS; then echo "identical to the published image"; else echo "DIFFERENT from the published image"; exit 1; fi
