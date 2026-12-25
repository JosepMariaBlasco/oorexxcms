#!/bin/bash
# The groups with WASM/CMS on Linux: linux.sh OUT WASM REXX.WASM      OUT: of prep.py; results in OUT/lin
# WASM: gcc -O2 -w -Isrc -o wasm src/*.c
O=$(realpath "$1"); export O W=$(realpath "$2") R=$(realpath "$3"); mkdir -p "$O/lin"
one() { d=$(mktemp -d); cd "$d"; for f in "$O"/files/*; do case $f in */g[0-9]*.tst) ;; *) ln -s "$f" .;; esac; done
  ln -s "$O/files/$1.tst" .; ln -sf "$R" rexx.wasm; timeout 200 "$W" '(TST' FRM 'CLS)' rexx.wasm "$1.tst" < /dev/null > "$O/lin/$1.txt" 2> "$O/lin/$1.err"; cd /; rm -rf "$d"; }
export -f one; cut -d' ' -f1 "$O/index.txt" | xargs -P"$(nproc)" -I{} bash -c 'one {}'
