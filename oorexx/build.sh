#!/bin/bash
# ooRexx for WASM/CMS: trunk's WASI build with no host, small stacks and a small heap.
# Needs svn, cmake, make, curl. Usage: oorexx/build.sh WORKDIR  (about five minutes)
# Leaves WORKDIR/rexx.wasm and WORKDIR/rexx.img.
set -e
H=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1"; cd "$1"; W=$PWD; REV=14248
S=$W/wasi-sdk-34.0-x86_64-linux; T=$W/wasmtime-v40.0.0-x86_64-linux
[ -d "$S" ] || curl -sSLf https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-34/wasi-sdk-34.0-x86_64-linux.tar.gz | tar xz
[ -d "$T" ] || curl -sSLf https://github.com/bytecodealliance/wasmtime/releases/download/v40.0.0/wasmtime-v40.0.0-x86_64-linux.tar.xz | tar xJ
if [ ! -d oorexx ]; then
  svn export -q -r $REV https://svn.code.sf.net/p/oorexx/code-0/main/trunk oorexx.tmp
  (cd oorexx.tmp && patch -p1 -s < "$H/small-heap.patch"); mv oorexx.tmp oorexx
fi
# rexximage, which makes rexx.img, runs here: it sees only WORKDIR
cat > runwasm <<E2
#!/bin/sh
exec "$T/wasmtime" run -W threads=y,shared-memory=y,exceptions=y -S threads=y --dir "$W::$W" --env PWD="\$PWD" "\$@"
E2
chmod +x runwasm
C="-DCMAKE_TOOLCHAIN_FILE=$W/oorexx/cmake/wasi-sdk-p1-threads.cmake -DWASI_SDK_PREFIX=$S
 -DCMAKE_BUILD_TYPE=Release -DCMAKE_CROSSCOMPILING_EMULATOR=$W/runwasm -DORX_BLD_LVL=$REV"
"$S/bin/clang" --target=wasm32-wasip1-threads -pthread -O2 -c "$H/wasmcms.c" -o wasmcms.o
cmake -S oorexx -B build $C -DCMAKE_EXE_LINKER_FLAGS="$W/wasmcms.o -Wl,-z,stack-size=524288"
cmake --build build --target rexx_exe rexx_img -j"$(nproc)"
"$S/bin/llvm-strip" -o rexx.wasm build/bin/rexx; cp build/bin/rexx.img .
ls -l rexx.wasm rexx.img
