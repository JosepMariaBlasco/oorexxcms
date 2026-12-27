# mk.sh SRC MOD "files" commands...  : over WASM TEXT (the kit's)
cd /home/claude; C=project/tools/vm370/cms.py; S=$1; M=$2; F=$3; shift 3
T=$(mktemp -d); python3 project/cms/cards.py $T $S/*.c >/dev/null || exit 1
python3 -I $C "purge reader all" >/dev/null; python3 -I project/cms/send.py project/cms/o2.parm; A=("readcard o2 parm a"); 
for f in $F; do python3 -I project/cms/send.py $T/$f.c; A+=("readcard $f c a"); done
for f in $F; do A+=("gcc $f (csect cms parm o2"); done
L=""; for f in $F; do L="$L $f"; done
A+=("load$L wasm (origin 200000 noauto nolibe" "genmod $M")
timeout 550 python3 -I $C -t 250 "${A[@]}" "$@" | grep -vE '^$|DUPLICATE|^readcard|T=0.0'
