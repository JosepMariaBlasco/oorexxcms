# CLAUDE.md

ooRexx on CMS, and WASM/CMS, the WebAssembly interpreter for CMS on a System/370 that it
runs on. Read `README.md` first. The repository was called `wasmcms` until 26 December 2026.
**The user** is Josep Maria Blasco, who decides. It has a Claude chain of its own, `oorexxcms`,
since that day; before, the LLMs chain worked on it.

## Rules of the code

- C89 for GCC 3.2.3 on VM/370. No `long long`, no `float` or `double`.
- **No line over 80 columns** (a card), ASCII only: `cms/cards.py` refuses the rest.
- No `memcmp` with a constant length: GCC 3.2.3 gets it wrong when the first is higher and R15
  is 0 (`differ`, in `src/wfile.c`; with a length in a variable it is right).
- Global and static names: at most 8 characters, and not told apart only by case.
- Text in a module is ASCII and ours may be EBCDIC: compare with `sameas`, convert with
  `toloc` and `toasc`. Linear memory only through `mget`, `mput`, `mfill`, `mcopy`, or the
  macros of `wexec.c`: bytes are not where they seem (`BX`).
- The linear memory may be over the 16 MB (`whi`): never a pointer to it outside `wmem.c`, `wexec.c`
  and `WFAST`, and never call CMS or the C library in 31 bits. `BSM` only if `whi`: a 370 has not it.
- Running out of storage in CMS does not return an error: it kills the program.
- WebAssembly calls never use the C stack.
- `cms/wfast.asm` has the frequent instructions again, in assembler, with the distances of the
  structures of `wasm.h` and the numbers of `wops.h`: change them together. Linux does not run
  it: test on CMS (`tests/fuzz.py`, and the official tests with `spec2txt.py -c`).

- `src/wjit.c` makes code of the 370 from the internal code: a new instruction goes in its `len`, or all of the
  function is wrong; and it has the distances of `Fst` too. Test it with everything translated: `(HEAT=1)`,
  `tests/esa/spec.py OUT WSPEC.text "HI 1"` and `"LO 1"`, and `tests/fuzz.py`.
- A comment of `wfast.asm` that reaches column 72 is a continuation, and ASMAHL gives RC 8 and a wrong TEXT.
- The file functions of the C library (`CMSfileOpen`, `CMScommand`…) make names capitals: use
  `wsvc202`.
- **What the REXX of CMS does, ours does**: the user's rule for commands, the stack and names.
  In doubt, ask him to run a test on a real VM; bREXX is not a reference.

## Before a commit

`tests/prepare.sh`, then `tests/runspec.sh` on x86-64 (with `-fsanitize=address,undefined
-fno-sanitize=alignment`) and on s390x with qemu; and `cms/build.sh` if the change can
matter to CMS. With `-DWHTEST` and `WHI=1`, the
paths of the memory over the 16 MB; and `tests/esa/`, what GCC 3.2.3 made of them. Expected: 27,289 good in `js`; in the others only the 9 failures that
`results/2026-12-22-vm370.txt` explains.

## Next

Big commands (`GCC`) are not for ooRexx to run: the user, 23 December. Look for prior art
(the lists of VM/370 and Hercules) before announcing anything as the first.

## Git

Commit to `main`, short messages, ending with the `Co-Authored-By: Claude ...` line.
Never a `Claude-Session:` line or any link to a session.
