#!/bin/bash
# getasm.sh OPT OUT: the assembler of the WEXEC C that is on CMS
cd /home/claude; P=vm370/dist/VM370CE.V1.R1.2/io/punch.txt; n=$(wc -l < $P)
timeout 100 python3 -I project/tools/vm370/cms.py "gcc wexec (csect cms parm $1 keep" "spool punch cl p off" "punch wexec assemble a (noheader" "erase wexec assemble a" "erase wexec listing a" | grep -E "Ready\(|\*\*\*"
sleep 5; tail -n +$((n+1)) $P > $2; wc -l $2
