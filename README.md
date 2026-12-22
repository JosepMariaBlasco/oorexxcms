# WASM/CMS

A WebAssembly interpreter for CMS, on a System/370 (VM/370, and later VM).

An idea by Josep Maria Blasco and Claude, 22 December 2026. It started as a
question, "could we compile ooRexx for CMS?": not directly (it is C++11), but
ooRexx compiled to WebAssembly already exists.

## State

It works, **on CMS too**: WebAssembly 2.0 without SIMD, with exceptions (`try_table`,
`throw_ref`), tail calls, atomic operations and pseudo-threads. The official tests:

| | good | |
|---|---|---|
| Core | 27,289 of 27,289 | `WebAssembly/testsuite` b25bf82; without the text format |
| Exceptions, threads, tail calls | 799 of 808 | the other 9 do not apply: `results/2026-12-22-vm370.txt` |

The same results on VM/370 Community Edition V1R1.2 (under Hercules, compiled there with
its GCC 3.2.3) and on Linux, x86-64 and an emulated big-endian machine (s390x, qemu).

The command is `WASM name [arguments]`, and runs `NAME WASM`: programs of the console,
with a small part of WASI preview 1 (`src/wasi.c`: console, arguments, clock, random
numbers, exit; no files yet). Text is converted between UTF-8 and EBCDIC (1047).

```
wasm hola uno dos
Hola, Sam. ¿Qué tal? Esto es WebAssembly.
  1: uno
  2: dos
0.1 + 0.2 = 0.30000000000000004
Ready; T=0.11/0.12 18:33:34
```

Not yet: files.

## Design

- **Plain C89, for the GCC 3.2.3 of VM/370.** No 64-bit integers (that compiler
  breaks with `long long`: `src/w64.c` has them as pairs of 32) and no floating point (a 370
  has no IEEE arithmetic: `src/wfloat.c` does it with integers, and gives the same
  bits as an x86-64 in four million random cases, `tests/tfloat.c`). Names have at
  most eight characters.
- **Validation and translation at once** (`src/wcomp.c`): each function becomes
  internal code in units of 16 bits, the first time it is called.
- **WebAssembly calls never use the C stack** (`src/wexec.c`): all the state of a
  thread is in a structure of its own.
- **Pseudo-threads** (`src/wsched.c`): each thread runs a number of loops, and then the
  next one. An atomic operation is any operation, and an execution can be repeated.
  `examples/hilos.wat` has three of them.
- **Exceptions** are looked for in a list of frames (`raise`, in `src/wexec.c`).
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
| `src/watom.c`, `src/wsched.c` | atomic operations; pseudo-threads |
| `src/w64.c`, `src/wfloat.c` | arithmetic |
| `src/wasi.c`, `src/wcode.c`, `src/wmain.c` | WASI; code pages; the `WASM` command |
| `examples/` | programs in C, and compiled |
| `cms/` | preparing and sending the sources |
| `tests/` | the runner of the official tests |

## Tests

```
tests/prepare.sh TESTSUITE OUT                     # the official ones, to JSON
gcc -O2 -Isrc -o /tmp/wspec $(ls src/*.c | grep -v wmain) tests/wspec.c
tests/runspec.sh OUT/js                            # and OUT/eh, OUT/thr, OUT/tail
```

`cms/build.sh` compiles everything inside VM/370 and runs the examples. By hand:

On CMS (everything goes through the card reader, port 3505, which must be
`sockdev ebcdic`: `cms/send.py`, with `-b` for a `.wasm`):

```
python3 cms/cards.py OUT src/*.c tests/wspec.c     # self-contained sources
python3 tests/spec2txt.py -c file.json             # scripts as cards

GCC W64 (CSECT CMS PARM O1                         # and the others
GLOBAL TXTLIB GCCRES
LOAD WSPEC W64 WFLOAT WLOAD WCOMP WMEM WINST WEXEC WCODE WATOM WSCHED WASI
GENMOD WSPEC
WSPEC I32 SCRIPT A

LOAD WMAIN W64 WFLOAT WLOAD WCOMP WMEM WINST WEXEC WCODE WATOM WSCHED WASI
GENMOD WASM
WASM HOLA
```

## License

Apache License 2.0: see `LICENSE`.
