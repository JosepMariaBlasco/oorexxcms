#!/bin/sh
# VM/370+ (Mike Beer, https://vm370plus.com), a VM/370 of 31 bits, in Hercules. Usage: start.sh CE.zip DIR part1.zip ... part6.zip
# CE.zip: VM/370 CE V1R1.2 as it is distributed; parts 1 to 6 of the kit are the system, the others Debian and the language disk.
# DIR has to be new. Its changes to VM/370 are in disks/shadows: ../vm370/start.sh, which puts them aside, is not for it.
# The same ports as VM/370 (3270, 3505): not the two at once. Then: ../vm370/cms.py is IPL CMS; cms290.py, IPL 290.
set -e
Z=$1; D=$2; shift 2; [ ! -e "$D" ] || { echo "$D is there"; exit 1; }
if pgrep -x hercules >/dev/null; then echo "a Hercules is running"; exit 1; fi
mkdir -p "$D"; unzip -q "$Z" -x '*.exe' -d "$D"; for p; do unzip -qo "$p" -d "$D"; done
cd "$D"/VM370CE.V1.R1.2
# without the disks that we do not have, nor the link to another VM; the reader by the network
sed -E 's/^(0190|0182|0500) /#\1 /; s#^000C .*#000C    3505    3505 sockdev ebcdic autopad eof#' vm370ce.conf > plus.conf
printf 'pause 4\n/start 00c\npause 4\n/start 00d\n' >> hercules.rc
exec hercules -d -f plus.conf > log.txt 2>&1 < /dev/null
