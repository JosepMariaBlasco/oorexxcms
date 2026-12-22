# WASM/CMS

A WebAssembly interpreter for CMS, on a System/370 (VM/370, and later VM).

An idea by Josep Maria Blasco and Claude, 22 December 2026. It started as a
question, "could we compile ooRexx for CMS?": not directly (it is C++11), but
ooRexx compiled to WebAssembly already exists.

## State

The core works, **on CMS too**: WebAssembly 2.0 without SIMD, decoding, validation
and execution. It passes the official tests of that version, 27,289 of 27,289
(`WebAssembly/testsuite` b25bf82; those of the text format do not apply):

- on VM/370 Community Edition V1R1.2, under Hercules, compiled there with its
  GCC 3.2.3 (`results/2026-12-22-vm370.txt`);
- on Linux, x86-64 and an emulated big-endian machine (s390x, with qemu).

Not yet: threads and atomics, exceptions, WASI, a `WASM` command.

## Design

- **Plain C89, for the GCC 3.2.3 of VM/370.** No 64-bit integers (that compiler
  breaks with `long long`: `src/w64.c` has them as pairs of 32) and no floating point (a 370
  has no IEEE arithmetic: `src/wfloat.c` does it with integers, and gives the same
  bits as an x86-64 in four million random cases, `tests/tfloat.c`). Names have at
  most eight characters.
- **Validation and translation at once** (`src/wcomp.c`): each function becomes
  internal code in units of 16 bits, the first time it is called.
- **WebAssembly calls never use the C stack** (`src/wexec.c`): all the state of a
  thread is in a structure of its own. That is what will make pseudo-threads and
  exceptions possible.
- **Storage on demand** (`src/wmem.c`): a memory of 64 MB may be declared on a
  machine of 16; only what is touched is asked for.
- **Memory in the machine's word order:** on a big-endian machine byte A of the
  linear memory is at A xor 3, so an aligned `i32.load` is a single instruction.

## Files

| | |
|---|---|
| `src/wasm.h` | types and interface |
| `src/wload.c`, `src/wcomp.c` | decoding; validation and translation |
| `src/winst.c`, `src/wmem.c` | instances; memory and tables |
| `src/wexec.c` | the interpreter |
| `src/w64.c`, `src/wfloat.c` | arithmetic |
| `tests/` | the runner of the official tests |

## Tests

```
wast2json file.wast -o DIR/file/file.json      # wabt 1.0.34, one directory each
gcc -O2 -Isrc -o /tmp/wspec src/*.c tests/wspec.c
tests/runspec.sh DIR
```

On CMS (the sources go through the card reader, port 3505, `cms/send.py`):

```
python3 cms/cards.py OUT src/*.c tests/wspec.c     # self-contained sources
python3 tests/spec2txt.py -c file.json             # scripts as cards

GCC W64 (CSECT CMS PARM O1                         # and the other seven
GLOBAL TXTLIB GCCRES
LOAD WSPEC W64 WFLOAT WLOAD WCOMP WMEM WINST WEXEC
GENMOD WSPEC
WSPEC I32 SCRIPT A
```
