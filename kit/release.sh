#!/bin/bash
# The files to give to somebody with CMS, with the licences of what is inside. The version: kit/VERSION
# Usage: kit/release.sh WASM.TEXT DIR_WITH_REXX.WASM OUT.zip      REXX.WASM: a snapshot (oorexx/snapshot.sh)
# REV, if it is not that of oorexx/build.sh: the revision of ooRexx, which goes in README.txt and NOTICE
set -e
H=$(cd "$(dirname "$0")/.." && pwd); T=$(mktemp -d); N=$(basename "$3" .zip); D=$T/$N; O=$(realpath "$(dirname "$3")")/$(basename "$3")
REV=${REV:-$(sed -n 's/.*REV:-\([0-9]*\)}.*/\1/p' "$H/oorexx/build.sh")}; [ -n "$REV" ]; VER=$(cat "$H/kit/VERSION")
mkdir -p "$D/oorexx"; python3 "$H/kit/mkkit.py" "$1" "$2" "$D/WASMKIT.BIN"
cp "$H/kit/cms15.exec" "$D/CMS15.EXEC"; sed -i 's/\r$//; s/$/\r/' "$D/CMS15.EXEC"
S=$(stat -c %s "$D/WASMKIT.BIN"); sed "s/@SIZE@/$S/; s/@RECS@/$((S/80))/; s/@VER@/$VER/; s/@DATE@/$(LC_ALL=C date '+%-d %B %Y')/; s/trunk, r[0-9]*/trunk, r$REV/; s/\$/\r/" "$H/kit/INSTALL.txt" > "$D/README.txt"
sed "s/@VER@/$VER/; s/trunk, r[0-9]*/trunk, r$REV/; s/\$/\r/" "$H/kit/KNOWN.txt" > "$D/KNOWN.txt"
cp "$H/LICENSE" "$D"; sed "s/trunk r[0-9]*/trunk r$REV/; s/revision [0-9]*/revision $REV/" "$H/NOTICE" > "$D/NOTICE"
grep -q "trunk, r$REV" "$D/README.txt"; grep -q "trunk r$REV" "$D/NOTICE"; grep -q "revision $REV" "$D/NOTICE"
cp -r "$H/licenses" "$D"; sed 's/$/\r/' "$H/cmssystm/cmssystm.md" > "$D/cmssystm.md"
cp "$H"/oorexx/{build.sh,snapshot.sh,snapshot.py,wasmcms.cpp} "$H"/oorexx/*.patch "$D/oorexx"
(cd "$D" && find . -type f ! -name SHA256SUMS | sort | xargs sha256sum > SHA256SUMS)
rm -f "$O"; (cd "$T" && zip -qr "$O" "$N"); rm -r "$T"; unzip -l "$O"
