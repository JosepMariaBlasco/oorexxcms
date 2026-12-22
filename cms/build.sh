#!/bin/bash
# Compiles WASM and WSPEC inside VM/370 and runs the examples.
# Needs the VM/370 already running, with its card reader at port 3505 (sockdev ebcdic
# autopad eof), and CMSPY: a script that gives commands to CMS, one per argument.
# Usage: CMSPY=/path/to/cms.py cms/build.sh        (about two minutes)
set -e
: "${CMSPY:?}"
python3 -I "$CMSPY" "query reader all" | grep -q 'NO RDR FILES' || { echo 'The reader is not empty: PURGE READER ALL'; exit 1; }
cd "$(dirname "$0")/.."; T=$(mktemp -d)
F="w64 wfloat wload wcomp wmem winst wexec wcode watom wsched wfile wcmd wasi wmain wspec"
O="w64 wfloat wload wcomp wmem winst wexec wcode watom wsched wfile wcmd wasi"
python3 cms/cards.py "$T" src/*.c tests/wspec.c; cp cms/o1.parm "$T"
python3 cms/send.py $(for f in $F; do echo "$T/$f.c"; done) "$T/o1.parm"
python3 cms/send.py -b examples/hilos.wasm examples/hola.wasm examples/primos.wasm examples/trim.wasm
A=(); for f in $F; do A+=("readcard $f c a"); done
A+=("readcard o1 parm a"); for e in hilos hola primos trim; do A+=("readcard $e wasm a"); done
for f in $F; do A+=("gcc $f (csect cms parm o1"); done
python3 -I "$CMSPY" "${A[@]}" "global txtlib gccres" "load wmain $O (origin 200000" "genmod wasm" \
  "load wspec $O" "genmod wspec" "wasm hola" "wasm hilos" "wasm primos 100000" > "$T/out"
grep -E 'Ready\(|rror|\*\*\*|UNDEF' "$T/out" || true
sed -n '/^wasm hola/,$p' "$T/out"; echo "log: $T/out"
