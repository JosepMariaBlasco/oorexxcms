#!/bin/sh
# Runs the official tests. Usage: runspec.sh directory-with-json [runner...]
[ -d "$1" ] || { echo "Usage: runspec.sh directory-with-json [runner...]"; exit 24; }
D=$1; shift; R=${*:-/tmp/wspec}
for j in "$D"/*/*.json; do
  t=${j%.json}.txt; python3 "$(dirname "$0")/spec2txt.py" "$j" > "$t" || echo "$j"
  $R "$t" "$(dirname "$j")/" || { [ $? -gt 100 ] && echo "$t: CRASH"; }
done | sed "s#$D/[^ ]*/##"
