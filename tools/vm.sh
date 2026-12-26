#!/bin/bash
# vm.sh: VM/370 desde cero, con WASM y ooRexx ya instalados por el paquete (unos 2 minutos).
# Necesita kit/WASMKIT.BIN: python3 project/kit/mkkit.py WASM.TEXT CARPETA_CON_rexx.wasm kit/WASMKIT.BIN
cd /home/claude; V=project/tools/vm370; C=$V/cms.py; pkill -x s3270
setsid sh $V/arrancar.sh > vm-boot.log 2>&1 < /dev/null & sleep 45; cd /home/claude
python3 -I project/cms/send.py -b kit/WASMKIT.BIN; python3 -I project/cms/send.py project/kit/cms15.exec
python3 -I $C -t 250 "readcard wasmkit bin a" "readcard cms15 exec a" "cms15" | tail -2
