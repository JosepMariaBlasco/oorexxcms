#!/bin/bash
# The files to give to somebody with a later CMS, with the licences of what is inside.
# Usage: kit/release.sh WASM.TEXT DIR_WITH_REXX.WASM OUT.zip      REXX.WASM: a snapshot (oorexx/snapshot.sh)
set -e
H=$(cd "$(dirname "$0")/.." && pwd); T=$(mktemp -d); N=$(basename "$3" .zip); D=$T/$N; O=$(realpath "$(dirname "$3")")/$(basename "$3")
mkdir -p "$D/oorexx"; python3 "$H/kit/mkkit.py" "$1" "$2" "$D/WASMKIT.BIN" no-cps
cp "$H/kit/cms15.exec" "$D/CMS15.EXEC"; sed -i 's/\r$//; s/$/\r/' "$D/CMS15.EXEC"
S=$(stat -c %s "$D/WASMKIT.BIN"); sed "s/@SIZE@/$S/; s/@RECS@/$((S/80))/; s/\$/\r/" "$H/kit/INSTALL.txt" > "$D/README.txt"
cp "$H/LICENSE" "$H/NOTICE" "$D"; cp -r "$H/licenses" "$D"
cp "$H"/oorexx/{build.sh,snapshot.sh,snapshot.py,wasmcms.cpp} "$H"/oorexx/*.patch "$D/oorexx"
(cd "$D" && find . -type f ! -name SHA256SUMS | sort | xargs sha256sum > SHA256SUMS)
rm -f "$O"; (cd "$T" && zip -qr "$O" "$N"); rm -r "$T"; unzip -l "$O"
