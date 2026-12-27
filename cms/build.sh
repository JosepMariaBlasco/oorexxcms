#!/bin/bash
# Compiles WASM and WSPEC inside VM/370 and runs the examples.
# Needs the VM/370 already running, with its card reader at port 3505 (sockdev ebcdic
# autopad eof), and CMSPY: a script that gives commands to CMS, one per argument.
# Usage: CMSPY=/path/to/cms.py cms/build.sh        (about two minutes)
set -e
: "${CMSPY:?}"
python3 -I "$CMSPY" "query reader all" | grep -q 'NO RDR FILES' || { echo 'The reader is not empty: PURGE READER ALL'; exit 1; }
cd "$(dirname "$0")/.."; T=$(mktemp -d)
F="w64 wfloat wload wcomp wmem winst wexec wjit wcode watom wsched wfile wcmd wasi wmain wspec"
O="w64 wfloat wload wcomp wmem winst wexec wjit wcode watom wsched wfile wcmd wasi wfast"
python3 cms/cards.py "$T" src/*.c tests/wspec.c; cp cms/o2.parm cms/wfast.asm "$T"
python3 cms/send.py $(for f in $F; do echo "$T/$f.c"; done) "$T/o2.parm" "$T/wfast.asm"
python3 cms/send.py -b examples/threads.wasm examples/hello.wasm examples/primes.wasm examples/trim.wasm
A=(); for f in $F; do A+=("readcard $f c a"); done
A+=("readcard o2 parm a" "readcard wfast assemble a" "asmahl wfast (noterm" "erase wfast listing a"); for e in threads hello primes trim; do A+=("readcard $e wasm a"); done
for f in $F; do A+=("gcc $f (csect cms parm o2"); done
python3 -I "$CMSPY" "${A[@]}" "global txtlib gccres" "load wmain $O (origin 200000" "genmod wasm" \
  "load wspec $O" "genmod wspec" "wasm hello" "wasm threads" "wasm primes 100000" > "$T/out"
grep -E 'Ready\(|rror|\*\*\*|UNDEF' "$T/out" || true
sed -n '/^wasm hello/,$p' "$T/out"; echo "log: $T/out"
