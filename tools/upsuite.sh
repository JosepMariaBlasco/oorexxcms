# upsuite.sh SNAPSHOT SUITE : a clean VM/370, with WASM, the snapshot, the suite and the loose programs
export CMSPY=/home/claude/project/tools/vm370/cms.py; W=/home/claude/project; S=$W/cms/send.py; F=$1; Q=$2
cd /home/claude; (setsid sh project/tools/vm370/start.sh > vm-boot.log 2>&1 < /dev/null &); sleep 50
python3 -I $W/kit/mkkit.py project/kit/wasm.text $(dirname $F) t/K.BIN >/dev/null
python3 -I $S -b t/K.BIN; cp t/K.BIN t/wasmkit.bin; python3 -I $S $W/kit/cms15.exec
python3 -I $CMSPY -t 250 "readcard wasmkit bin a" "readcard cms15 exec a" "cms15" | tail -2
cd t; (cd $Q/cards; python3 -I $S -b ootest.frm oorexxu.cls fileutil.cls zt0066.cls)
X="$(ls $Q/files/*.rex $Q/files/*.norex | grep -v '/g[0-9]') $(ls vmf/*.exec) vm/again.rex vm/again2.rex vm/empty.rex vm/v.rex st/small.rex st/large.rex $W/tests/suite/storage.rex"; python3 -I $S $X
A=("readcard ootest frm a" "readcard oorexxu cls a" "readcard fileutil cls a" "readcard zt0066 cls a"); for f in $X; do b=$(basename $f); A+=("readcard ${b%.*} ${b##*.} a"); done
python3 -I $CMSPY -t 200 "erase wasmkit bin a" "${A[@]}" "query reader all" | tail -2
