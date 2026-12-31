#!/bin/bash
# ooRexx for WASM/CMS: trunk's WASI build with no host, small stacks and a small heap.
# Needs svn, cmake, make, curl. Usage: oorexx/build.sh WORKDIR  (about five minutes)
# Leaves WORKDIR/rexx.wasm and WORKDIR/rexx.img.
set -e
H=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1"; cd "$1"; W=$PWD; REV=${REV:-14549}
S=$W/wasi-sdk-34.0-x86_64-linux; T=$W/wasmtime-v40.0.0-x86_64-linux
[ -d "$S" ] || curl -sSLf https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-34/wasi-sdk-34.0-x86_64-linux.tar.gz | tar xz
[ -d "$T" ] || curl -sSLf https://github.com/bytecodealliance/wasmtime/releases/download/v40.0.0/wasmtime-v40.0.0-x86_64-linux.tar.xz | tar xJ
if [ ! -d oorexx ]; then
  rm -rf oorexx.tmp      # of a download that was cut
  svn export -q -r $REV https://svn.code.sf.net/p/oorexx/code-0/main/trunk oorexx.tmp
  (cd oorexx.tmp && cat "$H"/*.patch | patch -p1 -s); mv oorexx.tmp oorexx
fi
# rexximage, which makes rexx.img, runs here: it sees only WORKDIR
cat > runwasm <<E2
#!/bin/sh
exec "$T/wasmtime" run -W threads=y,shared-memory=y,exceptions=y -S threads=y --dir "$W::$W" --env PWD="\$PWD" "\$@"
E2
chmod +x runwasm
C="-DCMAKE_TOOLCHAIN_FILE=$W/oorexx/cmake/wasi-sdk-p1-threads.cmake -DWASI_SDK_PREFIX=$S
 -DCMAKE_BUILD_TYPE=Release -DCMAKE_CROSSCOMPILING_EMULATOR=$W/runwasm -DORX_BLD_LVL=$REV"
O=$W/oorexx; Y=$O/common/platform/wasi    # with the options of cmake/wasm-wasi.cmake
"$S/bin/clang++" --target=wasm32-wasip1-threads -pthread -O2 -DORX_WASM -isystem "$Y" \
  -include "$Y/SysWasiCompat.h" -fwasm-exceptions -mllvm -wasm-use-legacy-eh=false \
  -D_WASI_EMULATED_SIGNAL -D_WASI_EMULATED_GETPID -D_WASI_EMULATED_PROCESS_CLOCKS -D_WASI_EMULATED_MMAN \
  -I "$O/api" -I "$O/api/platform/unix" -I "$O/lib" -I "$O/common" -I "$O/common/platform/unix" \
  -I "$O/common/platform/hosted" -I "$O/interpreter/platform/hosted" -c "$H/wasmcms.cpp" -o wasmcms.o
# rexximage without ours, whose imports only WASM/CMS has; then rexx with it
L="-Wl,-z,stack-size=524288"
cmake -S oorexx -B build $C -DCMAKE_EXE_LINKER_FLAGS="$L"
cmake --build build --target rexx_img -j"$(nproc)"
for f in AddQueue PullFromQueue QueryQueue ClearQueue; do L="$L -Wl,--wrap=Rexx$f"; done
L="$L -Wl,--wrap=__main_void"
cmake -S oorexx -B build $C -DCMAKE_EXE_LINKER_FLAGS="$W/wasmcms.o $L"
rm -f build/bin/rexx                         # CMake does not know that it needs it
cmake --build build --target rexx_exe -j"$(nproc)"
"$S/bin/llvm-strip" -o rexx.wasm build/bin/rexx; cp build/bin/rexx.img .
ls -l rexx.wasm rexx.img
