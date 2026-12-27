#!/bin/bash
# cmsgo.sh "wfile wasi" "command" ... : compiles those files again on CMS, links, and gives the commands
C=/home/claude/project/tools/vm370/cms.py; O="w64 wfloat wload wcomp wmem winst wexec wcode watom wsched wfile wcmd wasi wfast"
T=$(mktemp -d); python3 /home/claude/project/cms/cards.py $T /home/claude/project/src/*.c >/dev/null || exit 1
F=$1; shift; A=(); for f in $F; do python3 -I /home/claude/project/cms/send.py $T/$f.c; A+=("readcard $f c a"); done
for f in $F; do A+=("gcc $f (csect cms parm o2"); done
[ -n "$F" ] && A+=("global txtlib gccres" "load wmain $O (origin 200000" "genmod wasm")
timeout 570 python3 -I $C -t 280 "${A[@]}" "$@" > $T/out; grep -vE "^readcard|^(gcc|load|genmod|global| wasi)|T=0.0" $T/out
