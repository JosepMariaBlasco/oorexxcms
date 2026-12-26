#!/bin/bash
cd /home/claude; V=project/tools/vm370; export CMSPY=$PWD/$V/cms.py
kill -9 $(pgrep -x hercules) 2>/dev/null; sleep 2; pkill -x s3270; setsid sh $V/arrancar.sh > vm-boot.log 2>&1 & sleep 42
cd /home/claude; project/cms/build.sh > up.log 2>&1; grep -E "primos hasta|undef|empty|Hola" up.log
cd run; python3 -I ../project/cms/send.py -b rexx.wasm rexx.img; python3 -I ../project/cms/send.py cps.rex hola.rex carga.rex
python3 -I $CMSPY "readcard rexx wasm a" "readcard rexx img a" "readcard cps rex a" "readcard hola rex a" "readcard carga rex a" "wasm trim rexx.img $(stat -c %s rexx.img)" "wasm rexx hola.rex" "query disk a" | grep -vE "^readcard|T=0.0"
