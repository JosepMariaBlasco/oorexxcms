# low-memory.sh VARIANT GROUP PAGES
v=$1; g=$2; p=$3; O=/home/claude/t/suite400; d=$(mktemp -d); cd $d
for f in $O/files/*; do case $f in */g[0-9]*.tst) ;; *) ln -s $f .;; esac; done
ln -s $O/files/$g.tst .; ln -sf /home/claude/t/keep/$v/rexx.wasm .; ln -sf /home/claude/t/keep/$v/rexx.img .
mkdir -p /home/claude/t/res/low4; o=/home/claude/t/res/low4/$v-$g-$p.txt
WASMPAGES=$p timeout 200 /home/claude/t/wasml '(TST' FRM 'CLS)' rexx.wasm $g.tst </dev/null >$o 2>&1; r=$?
echo "$v $g $p rc=$r $(grep -hoE 'Tests ran: +[0-9]+|Failures: +[0-9]+|Errors: +[0-9]+|Trap.*|Logic.*' $o | tr -s ' ' | tr '\n' ';')"; rm -rf $d
