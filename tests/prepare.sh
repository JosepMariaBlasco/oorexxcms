#!/bin/bash
# Official tests to JSON, one directory each: OUT/js (core), OUT/eh, OUT/thr, OUT/tail.
# Usage: prepare.sh TESTSUITE OUT     TESTSUITE: a full clone of WebAssembly/testsuite
# Needs wabt 1.0.34 (apt) and wasm-tools 1.219.1 (cargo install wasm-tools --locked).
# Then: tests/runspec.sh OUT/js [qemu-s390x] [/tmp/wspec]
[ $# = 2 ] || { echo "Usage: prepare.sh TESTSUITE OUT"; exit 24; }
S=$1; O=$2; git -C "$S" checkout -q b25bf82 || exit 1
conv() { mkdir -p "$O/$1/$3"; wast2json $4 "$2" -o "$O/$1/$3/$3.json"; }
for f in "$S"/*.wast; do b=$(basename "$f" .wast); case $b in simd*) ;; *) conv js "$f" "$b";; esac; done
for b in atomic exports imports memory; do conv thr "$S/proposals/threads/$b.wast" $b --enable-threads; done
for b in return_call return_call_indirect; do conv tail "$S/proposals/tail-call/$b.wast" $b --enable-tail-call; done
for b in throw throw_ref try_table; do                  # only in the newest version
  mkdir -p "$O/eh/$b"; git -C "$S" show 8e2554a:$b.wast > "$O/eh/$b.wast"
  (cd "$O/eh" && wasm-tools json-from-wast $b.wast --wasm-dir $b -o $b/$b.json)
done
