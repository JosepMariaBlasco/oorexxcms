#!/bin/bash
# go.sh SEG "file1 file2" "command"...   sends files to A and gives the commands
cd /home/claude; T=$1; F=$2; shift 2; L=(); 
for f in $F; do b=$(basename $f); n=${b%%.*}; t=${b#*.}; python3 -I project/cms/send.py cs/$f >/dev/null || { echo "does not fit $f"; exit 1; }; L+=("readcard $n $t a"); done
python3 -I project/tools/vm370/cms.py -t $T "${L[@]}" "$@" 2>&1
