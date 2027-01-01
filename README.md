# ooRexx for CMS

ooRexx on a System/370 (VM/370), on VM/370+ and on VM/ESA; and **WASM/CMS**, the WebAssembly interpreter
for CMS that it runs on, which is most of what is here.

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

**And ooRexx runs on it**, since 22 December 2026: trunk (r14248 then, r14549 now), compiled to WebAssembly
(`oorexx/`), with `rexx.img` and its programs as CMS files:

```
wasm rexx hello.rex
Hello 0.333333333
Ready; T=0.10/0.15 10:49:00
```

The command is `WASM [(types)] name [arguments]`, and runs `NAME WASM`: programs of the
console and files, with a part of WASI preview 1 (`src/wasi.c`, `src/wfile.c`). Text is converted between UTF-8 and EBCDIC (1047).

```
wasm hello one two
Hello, CMS. This is WebAssembly. Café, naïve: ¿piñata?
  1: one
  2: two
0.1 + 0.2 = 0.30000000000000004
Ready; T=0.04/0.05 10:48:59
```

A recursion that is too deep is Error 11, which a program can trap: about 1,500 internal
calls, or 500 methods.

## The search for programs

`call 'util.cls'`, `::requires 'util.cls'` and `WASM REXX UTIL.CLS`: `util.cls` is not a file, but what
makes one with each place, `UTIL CLS` on that disk, in capitals. The order is that of ooRexx
elsewhere, with the disks as the `PATH`:

1. the disk of the program that calls, which nothing hides;
2. the places that an application gives to the interpreter;
3. `REXX_PATH`;
4. the disks, from A to Z.

As always in ooRexx, each type (`.cls`, that of the caller, `.rex`) is looked for in all the places
before the next one. With a fileid, `call 'UTIL CLS C'`, there is no search. To start one so:
`WASM REXX 'UTIL CLS C'`. `PARSE SOURCE` gives `UTIL CLS A1`, as the REXX of CMS.

`REXX_PATH` is in the group `OOREXX` of `GLOBALV`: disks, with blanks between them.

```
GLOBALV SELECT OOREXX SETLP REXX_PATH C F
```

What has a blank goes in quotes, simple or double, as a string of Rexx. Paths, `'/u/me/my programs'`,
are for the byte file system, which is not here yet: now they are an error, 48.900. What is typed is
put in capitals by CMS, so paths will have to be given from an EXEC, `address command 'GLOBALV ...'`.
VM/370 has no `GLOBALV`: there is one in `globalv/`. Without it there is no `REXX_PATH`, and the
rest is the same.

## Files

**With a blank, a file of CMS; with none, a path** of the byte file system, which is not here yet: to open
a path is an error, "No such file or directory", also to write a new one, and VM/370 never had such a system.
`hello.rex` is one word with a dot, so it is a path; HELLO REX is `'HELLO REX A'`. (To look for a program is
something else: `call 'hello.rex'` does find HELLO REX, as above.)

- **A fileid**, as in the REXX of CMS: `LINEIN('Sample DATA A')`. The name and the type exactly as they
  are written, small letters and `$ # @` too; the mode, in any case. Without a mode, or with
  `*`, the first disk that has it, and a new file is not made (`LINEOUT` gives 1). `STREAM(…,
  'C', 'QUERY EXISTS')` gives `Sample DATA A1`. With a name that cannot be (more than
  eight letters, a dot in a word), `LINEOUT` gives the null string.
- For `.File` a fileid is a whole name, as a path that begins with `/` is: the directory in `.File~new(name,
  directory)` is not for it. Its extension is the type.
- **To list files**, `SysFileTree('* REX A', 'f.', 'FO')`: a name, a type and maybe a mode, with `*` and `?`. It gives
  `HELLO REX A1`. Without a mode, or with `*`, all the disks, S and Y too. Small letters are not
  capitals, but with the option `I`.
- **The root**, `/`, is there and is empty, and it is the current directory. The disks are not directories in it: `/a` could be one of
  the user. `.File~temporaryPath` is `/tmp`, so with nothing there.
  To be solved with the byte file system: `/HELLO REX A` is taken as the fileid, as the C library takes the `/` off.
- A file of a disk that is only to be read cannot be opened to write, erased or renamed.
- **Text**, unless the filetype is one of a list (`btype`, in `src/wfile.c`; more with
  `WASM (DAT PIC) NAME`): each record is a line, EBCDIC 1047 to UTF-8; what is not in
  Latin-1 is written as SUB (X'3F'). An empty line is a record with one blank. In files
  with format F the blanks at the end go.
- A file is read whole when it is opened and written when it is closed: to `WASMCMS CMSUT1`
  first (a binary, `WASMCMS` and its own type), and then renamed. If the program is
  killed, what was not closed is lost. CMS has no empty files: they are not kept.
- Before a command, what is written and still in storage goes to disk.
- A binary that came in cards has a filling at the end: `WASM TRIM name length`.

## Commands

As in the REXX of CMS, and compared with it: `tests/oorexx/native.exec`, run on a real
VM/ESA (CMS level 15), `results/2026-12-23-native.txt`. The environments are:

- `CMS`, the one a program starts in: an EXEC, then a CMS command, then CP. In capitals, but
  an EXEC in REXX can see its arguments as they were written.
- `COMMAND`, and `""`: a CMS command, exactly as it is written (`STATE Sample EXEC A`). An EXEC
  needs `EXEC` before it, and CP, `CP`.
- `CMSMIXED`: only COPYFILE, DISCARD, ERASE and RENAME, without capitals; RC -7 for others.
- No others: RC -3, as when nobody has the command. `CP` is a prefix, not an environment, and
  ooRexx's `SYSTEM`, `SH` or `PATH` are not here. A negative RC is a FAILURE.

- `WITH OUTPUT`: from CP, the answer of DIAGNOSE 8; from CMS, the console, spooled to our
  reader and read from there (`WASMCMS CMSUT2`). Not if it was spooled already. There is no
  separate error output.
- **The session queue is the program stack of CMS**: `PUSH`, `QUEUE`, `PULL`, `QUEUED()` and
  `.stdque`, so that an EXEC or a command (`(STACK`) and ooRexx see the same lines. Up to 130
  characters, and only what EBCDIC 1047 has: anything else is an error (reason codes 130 and
  131), where CMS would cut it. The queues with a name are still ooRexx's. What is left
  when a program ends is there for CMS, which runs it.
- `WITH INPUT`: the lines are stacked.
- **`LINEIN()` and `PARSE LINEIN` read the terminal, and never the stack**; `LINES()` and
  `CHARS()` of it are always 1. `PULL` reads the stack, and then the terminal. (Other modules
  read the stack first, as the programs of CMS do: `terminal_only`, in `src/wcmd.c`.)
- `WASM` is loaded at X'200000', so that a command does not fall on it, and a command has what is
  below: 1.6 MB. CMS is told so (`fence`, in `src/wcmd.c`): a bigger one (`GCC`) gives an error,
  and one that asks for more without looking (`HELLO MODULE`) ends in an abend that takes WASM with it,
  but not CMS: `results/2026-12-23-storage.txt`. `WASM` cannot run inside `WASM` (nor from an EXEC).
- For other modules: the imports of `wasmcms` (`src/wcmd.c`): `command`, `output_length`,
  `output_copy`, `stack_put`, `stack_count`, `stack_get`, `terminal_only`; `file_id`, what CMS calls
  a file (`Sample DATA A1`); and `stack_low`: 1 if less than a quarter
  of the thread's frames or cells is left.

In CMS a big program gets its memory at once, and no more later (`src/wmem.c`). On VM/370, since 24
December 2026: what is free but 1.5 MB, which is for files and code. That is 8 MB for ooRexx, in a machine of 15.
`WASM (MEM=n) NAME` gives n MB at most: `(MEM=15)`, all that can be, some 8.7 MB for ooRexx; `(MEM=6)`, less for the
program, and files of up to 3 MB, not 1: `results/2026-12-24-memory.txt` and `results/2026-12-27-files.txt`. In a later CMS, below.

## A later CMS (VM/ESA)

**It runs, ooRexx too, on a real VM/ESA 2.4 (CMS level 15)**, since 23 December 2026:
`results/2026-12-23-cms15.txt`. `kit/` is how. Two files go
to a disk A: `WASMKIT BIN` (binary, F 80) and `CMS15 EXEC` (text), which takes the files out,
makes `WASM MODULE` there, tries it and writes `CMS15 RESULTS`. `kit/deck.py` makes one TEXT with the
C library inside, and `kit/mkkit.py`, the kit. `wnewcm` (`src/wfile.c`) tells which CMS it is: in a
later one nothing is read from its tables.

**The memory of the program over the 16 MB**, since 23 December 2026, if the machine has more
than that: all that there is up there, up to 256 MB, but the last one (with 32 MB, some 10; before, 7). Only
the linear memory: the module, what it reads and its tables stay below, and all runs in 24 bits but `WFAST`
and a few functions (`whmv`, `whl`, `whs`), which go to 31 and come back. So CMS is always called in 24
bits. It is asked for with `GETMAIN`, `LOC=ANY` (`whget`, in `src/wfile.c`), and cleared as it is touched.
If there is none, as before. It works on a real VM/ESA 2.4: `results/2026-12-23-31bits.txt`.

**On VM/370+ too**, since 29 December 2026: Mike Beer's VM/370 of 31 bits (<https://vm370plus.com>).
Under its CMS of EC mode, `IPL 290`, with `DEF STOR 128M`, the memory of the program comes from
`HIGHSTOR`: ooRexx has held 60 MB of strings. With its `IPL CMS`, as on VM/370:
`results/2026-12-29-vm370plus.txt`, `tools/vm370plus`.
`tests/esa/` is what it was tested with: a small S/390 with the calls to CMS that WASM makes.

## Design

- **Plain C89, for the GCC 3.2.3 of VM/370.** No 64-bit integers (that compiler
  breaks with `long long`: `src/w64.c` has them as pairs of 32) and no floating point (a 370
  has no IEEE arithmetic: `src/wfloat.c` does it with integers, and gives the same
  bits as an x86-64 in four million random cases, `tests/tfloat.c`). Names have at
  most eight characters. And **no `memcmp` with a constant length**: that compiler may say
  that two things are the same when they are not (`results/2026-12-23-names.txt`).
- **Validation and translation at once** (`src/wcomp.c`): each function becomes
  internal code in units of 16 bits, the first time it is called.
- **Registers, not a stack:** the translator knows where in the frame each value is, so
  `local.get`, `local.get`, `i32.add`, `local.set` is one instruction with three places, and
  a comparison and its jump are one too (`src/wops.h`). Half the instructions. A frame has
  up to 8,190 cells: a bigger function is refused.
- **The frequent ones, in assembler on CMS** (`cms/wfast.asm`): GCC 3.2.3 keeps the program
  counter in storage. `wexec.c` does all of them too, and is the reference: WFAST leaves to it,
  with nothing done, whatever is not usual. It knows the layout of `Fst`, `Fn`, `Frame`,
  `Type` and `Glo` (`src/wasm.h`): change them together.
- **What is called often becomes instructions of the 370** (`src/wjit.c`), since 24 December 2026: after
  1,000 calls, or in a long loop, from our internal code. Registers keep the cells of the frame, and what is new in them is
  stored only if somebody will read it (`lives`). Anything unusual is left to WFAST or to `wexec.c`, at any
  instruction: the exit stores before what is not yet in the frame. A function is in segments of 4 KB, which is what a base register reaches. 512 KB of code at
  most on VM/370, and 4 MB in a later CMS. `WASM (HEAT=0) X` only interprets; `(HEAT=1)` makes all of it, at once: for tests.
  REXXCPS goes 2.5 times as fast: `results/2026-12-24-speed.txt`.
- **WebAssembly calls never use the C stack** (`src/wexec.c`): all the state of a
  thread is in a structure of its own.
- **Pseudo-threads** (`src/wsched.c`): each thread runs a number of loops, and then the
  next one. An atomic operation is any operation, and an execution can be repeated.
  `examples/threads.wat` has three of them; in `examples/yield.wat` one waits for another with `sched_yield`.
- **Exceptions** are looked for in a list of frames (`raise`, in `src/wexec.c`).
- **A file is in pieces** (`src/wfile.c`): one that grows gets one more, and nothing is moved. `tests/tfile.c`
  tries it.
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
| `src/wjit.c` | from internal code to instructions of the 370; only CMS uses it |
| `src/watom.c`, `src/wsched.c` | atomic operations; pseudo-threads |
| `src/w64.c`, `src/wfloat.c` | arithmetic |
| `src/wasi.c`, `src/wfile.c`, `src/wcmd.c` | WASI; files; commands |
| `src/wcode.c`, `src/wmain.c` | code pages; the `WASM` command |
| `examples/` | programs in C, and compiled |
| `oorexx/` | compiling ooRexx for it |
| `cms/` | preparing and sending the sources; `wfast.asm`, the assembler |
| `tests/` | the runner of the official tests |
| `kit/` | for a later CMS: one TEXT, and an EXEC that installs and tries it; `release.sh`, the files to give; `KNOWN.txt`, what does not work; `VERSION` |
| `cmssystm/` | `cmssystm.cls`, a package of classes and functions for CMS, and its manual; in the kit |
| `tools/` | scripts to build, test and measure, as they were used |
| `results/` | what was measured and tested, by date; some programs had other names: `results/README.md` |
| `licenses/`, `NOTICE` | of what is not ours |

## Tests

```
tests/prepare.sh TESTSUITE OUT                     # the official ones, to JSON
gcc -O2 -Isrc -o /tmp/wspec $(ls src/*.c | grep -v wmain) tests/wspec.c
tests/runspec.sh OUT/js                            # and OUT/eh, OUT/thr, OUT/tail
tests/fuzz.py SEED > x.wat; wat2wasm x.wat         # for WFAST: the same on CMS and Linux?
```

`cms/build.sh` compiles everything inside VM/370 and runs the examples. By hand:

On CMS (everything goes through the card reader, port 3505, which must be
`sockdev ebcdic`: `cms/send.py`, with `-b` for a `.wasm`):

```
python3 cms/cards.py OUT src/*.c tests/wspec.c     # self-contained sources
python3 tests/spec2txt.py -c file.json             # scripts as cards

GCC W64 (CSECT CMS PARM O2                         # and the others
ASMAHL WFAST                                       # cms/wfast.asm, as WFAST ASSEMBLE
GLOBAL TXTLIB GCCRES
LOAD WSPEC W64 WFLOAT WLOAD WCOMP WMEM WINST WEXEC WJIT WCODE WATOM WSCHED WFILE WCMD WASI WFAST
GENMOD WSPEC
WSPEC I32 SCRIPT A

LOAD WMAIN W64 WFLOAT WLOAD WCOMP WMEM WINST WEXEC WJIT WCODE WATOM WSCHED WFILE WCMD WASI WFAST (ORIGIN 200000
GENMOD WASM
WASM HELLO
```

## ooRexx

`oorexx/build.sh WORKDIR` makes `rexx.wasm` and `rexx.img`: trunk's WASI build with no
host; what its hosted layer lets a host define (`wasmcms.cpp`: the commands, the queue, threads' stacks
of 256 KB, `CMS` in `PARSE SOURCE`, and `USERID()`, which asks CP); and nine patches: `search.patch`: the search for programs; `filetree.patch`: `SysFileTree('* REX A')`; `environments.patch`: those of CMS;
`names.patch`: a name with a blank is a fileid, not a path;
`directories.patch`: to look for directories without the size of each file;
`probe-again.patch`: ooRexx asks if the stack is low only when it is deeper than ever before,
and a second recursion may take more in each level; and `small-heap.patch`: the first allocation of objects, which was 8 MB. The highest address touched goes from 11.1 MB to 5.0. `storage.patch`: when there is no more storage (`results/2026-12-25-storage.txt`); and
`wasi-files.patch`: WASI has no permissions, and what ooRexx thought of that. Then, with
`cms/send.py -b` and `READCARD`:

```
WASM TRIM REXX.IMG 1387260                         (the length of rexx.img: it varies)
WASM (MEM=6) REXX HELLO.REX                       (room to read rexx.img; a snapshot does not need it)
```

**Starting.** `oorexx/snapshot.sh WORKDIR OUT.wasm` makes from both one `rexx.wasm` that begins where
ooRexx has already read its image and put right the addresses in it, and which has 1,700 functions already
translated: `rexx.img` is not needed, and to start takes a tenth (`results/2026-12-23-start.txt`).
In a file of cards (F 80) that memory, the last section, is read straight to its place (`wfimg`, in `src/wfile.c`).
It is for WASM/CMS alone: the memory is in a section of ours. Always make it again after a change in
`src/wcomp.c` or `src/wops.h`: it has our internal code inside. What is asked for before `cmsSnapshot`
(`wasmcms.cpp`) is always the same: nothing of the clock, the arguments or the files can be there.

REXXCPS, 10 x 30, on Hercules: about 46,000 clauses per second (5,000 in the first version).
bREXX, native, about 61,000 by CPU time; it says half, because its clock runs at twice the
speed: `results/2026-12-22-speed.txt`.

`kit/oorexx.exec`, by the user, makes it shorter: `OOREXX HELLO` runs `HELLO REX`; `OOREXX name.type`, any other.

Programs to try, in `tests/oorexx/`; what they give, in `results/2026-12-22-oorexx.txt`.

**The test suite of ooRexx** runs on VM/370, group by group (`tests/suite/`): of the 371 groups of the language and its classes that end, 336
with no failure; 21,822 tests, with 175 failures and errors, most for want of storage or of things of Unix (directories, links, permissions, names of any
length): `results/2026-12-27-suite.txt`, and what they are, `results/2026-12-25-suite.txt`. The tests that give a command give one of CMS, and 187 that want
what is not here are not run: `results/2026-12-26-commands.txt`.

## License

What is only ours: Apache License 2.0, `LICENSE`; but `cmssystm/`, the Common Public License 1.0. The patches of `oorexx/` change files of ooRexx, and are under its licence, the
Common Public License 1.0; so is REXXCPS, `tests/oorexx/cps.rex`, from the samples of ooRexx. And **the files for CMS have work of others inside**: `REXX WASM` is ooRexx
(the same licence, the Rexx Language Association; portions, IBM), changed by the patches of `oorexx/`, with
utf8proc and the libraries of the wasi-sdk; and `WASM TEXT`, GCCLIB. `NOTICE` says what, whose and where its source is; the
texts are in `licenses/`. Whoever gets the files gets both: `kit/release.sh` puts them in.
