#!/bin/bash
# The Simula 67 compiler of Rene Jansen (crx-simula) and cREXX, to WebAssembly with wasi-sdk, for WASM/CMS:
#   simi.wasm SOURCE.SIM OUT.RXAS     the compiler, as bytecode of cREXX and its virtual machine (rxlean)
#   simrun.wasm PROGRAM.RXAS          runs what it made
# Usage: build.sh SIMULA CREXX CREXX_BUILD WASI_SDK OUT     CREXX: at the commit in SIMULA/.github/workflows/wasi.yml. CREXX_BUILD:
#   ninja bin/rxc bin/rxas-boot bin/rxlink bin/rxlean bin/rxvm bin/library.rxbin bin/rxcexits.rxbin
set -e; H=$(cd "$(dirname "$0")" && pwd)
M=$(realpath $1) C=$(realpath $2) B=$(realpath $3) S=$(realpath $4); mkdir -p $5; O=$(realpath $5); export PATH=$B/bin:$PATH
mkdir -p $O/src; cp $H/{runi.c,redir.h,tz.c} $O/src/
sed 's/^int main(void) {/#include "redir.h"\nint main(int argc, char **argv) {\n    if (redir(argc, argv)) return 28;/' $M/wasi/run.c > $O/src/run.c
sed 's/^target_link_options.*/target_link_options(simrun PRIVATE ${L})/; s/unsupported.c/tz.c/' $M/wasi/CMakeLists.txt > $O/src/CMakeLists.txt
cat >> $O/src/CMakeLists.txt <<'X'
add_executable(simi runi.c tz.c)
target_link_libraries(simi PRIVATE rxlean_lib)
target_include_directories(simi PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
set_target_properties(simi PROPERTIES SUFFIX ".wasm")
target_link_options(simi PRIVATE ${L})
X
cd $O; awk -f $M/wasi/frontend.awk $M/simula.crexx > simula.crexx; rxc -o simula simula; rxas-boot simula
rxlink -s --gc-procs -o slim simula.rxbin $B/bin/library.rxbin
cmake -S src -B wb -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$S/share/cmake/wasi-sdk-p1.cmake -DCREXX_SOURCE=$C \
  -DCREXX_GENERATED_DIR=$B/generated -DL="-Wl,-z,stack-size=1048576;-lsetjmp;-lwasi-emulated-signal;-lwasi-emulated-process-clocks;-lwasi-emulated-getpid" \
  -DCMAKE_C_FLAGS="-D_WASI_EMULATED_SIGNAL -D_WASI_EMULATED_PROCESS_CLOCKS -D_WASI_EMULATED_GETPID -mllvm -wasm-enable-sjlj \
  -mllvm -wasm-use-legacy-eh=false -isystem $H/shim -include crxshim.h" > cmake.log
xxd -i < slim.rxbin > wb/slim.inc; xxd -i < $B/bin/library.rxbin > wb/library.inc; ninja -C wb simi simrun | tail -1
for f in simi simrun; do $S/bin/llvm-strip -o $f.wasm wb/$f.wasm; done; ls -l simi.wasm simrun.wasm
