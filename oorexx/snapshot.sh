#!/bin/bash
# rexx.wasm as a snapshot, with the functions that programs use already translated.
# Usage: oorexx/snapshot.sh WORKDIR OUT.wasm      after build.sh WORKDIR; in seconds, on Linux
set -e
H=$(cd "$(dirname "$0")/.." && pwd); W=$(cd "$1" && pwd); T=$(mktemp -d); O=$(realpath "$2")
gcc -O2 -w -I"$H/src" -o "$T/wasm" "$H"/src/*.c; cd "$T"
cp "$W/rexx.wasm" "$W/rexx.img" .; mkdir n; cp "$H"/tests/oorexx/*.rex "$H"/tests/oorexx/data.txt n
WASMSNAP=mem.bin ./wasm rexx.wasm x
python3 "$H/oorexx/snapshot.py" rexx.wasm mem.bin n/rexx.wasm >/dev/null
for r in hello threads tree files shapes deep gap names others stack stack2 dir commands workload cps none; do
  a=; [ $r != cps ] || a="10 30"       # by itself REXXCPS does 100 x 100
  (cd n; printf 'one\ntwo\nthree\n' | WASMCODE="$T/code.bin" timeout 200 ../wasm rexx.wasm $r.rex $a >/dev/null 2>&1 || true)
done
python3 "$H/oorexx/snapshot.py" rexx.wasm mem.bin "$O" code.bin; rm -r "$T"
