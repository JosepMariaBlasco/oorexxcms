#!/bin/sh
# Baja y arranca VM/370 CE V1R1.2 en Hercules, dentro del entorno de Claude.
# Uso: arrancar.sh [directorio]      Probado el 22/12/2026 (Ubuntu, Hercules 3.13).
set -e
if pgrep -x hercules >/dev/null; then echo 'Ya hay un Hercules en marcha: párelo antes.'; exit 1; fi
D=${1:-/home/claude/vm370}
Z=VM370CE.V1.R1.2.zip
SHA=7772e914171409cc50b4e3d28d4fb3970a4d1fb347c43688092b667d35d68c5e
command -v hercules >/dev/null && command -v s3270 >/dev/null || { apt-get update -q; apt-get install -y -q hercules s3270; }
mkdir -p "$D/dist"; cd "$D"
[ -f $Z ] || curl -sSL -o $Z https://www.vm370.org/sites/default/files/software/$Z
echo "$SHA  $Z" | sha256sum -c -
[ -d dist/VM370CE.V1.R1.2 ] || unzip -q $Z -x '*.exe' -d dist
cd dist/VM370CE.V1.R1.2
# Discos limpios en cada arranque: tras una parada brusca, CP preguntaría cómo
# arrancar y se quedaría esperando. Lo anterior no se borra: se aparta.
[ -d disks/shadows ] && mv disks/shadows disks/shadows.$(date +%Y%m%d%H%M%S)
mkdir disks/shadows
# La lectora, en el puerto 3505, y la perforadora (io/punch.txt, para sacar ficheros:
# SPOOL PUNCH CL P OFF y PUNCH nombre tipo A (NOHEADER); CP tiene que ponerlas en marcha.
sed -E 's#^000C .*#000C    3505    3505 sockdev ebcdic autopad eof#' vm370ce.conf > ubl.conf
grep -q 'start 00c' hercules.rc || printf 'pause 4\n/start 00c\n' >> hercules.rc
grep -q 'start 00d' hercules.rc || printf 'pause 4\n/start 00d\n' >> hercules.rc
nohup setsid hercules -d -f ubl.conf </dev/null >log.txt 2>&1 &
sleep 24; tail -5 log.txt
