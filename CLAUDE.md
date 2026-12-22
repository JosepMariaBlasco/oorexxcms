# CLAUDE.md

WASM/CMS: a WebAssembly interpreter for CMS on a System/370. Read `README.md` first.
**The user** is Josep Maria Blasco, who decides. For now the Claude of his LLMs chain
works on it; there is no chain of its own.

## Rules of the code

- C89 for GCC 3.2.3 on VM/370. No `long long`, no `float` or `double`.
- **No line over 80 columns** (a card), ASCII only: `cms/cards.py` refuses the rest.
- Global and static names: at most 8 characters, and not told apart only by case.
- Text in a module is ASCII and ours may be EBCDIC: compare with `sameas`, convert with
  `toloc` and `toasc`. Linear memory only through `mget`, `mput`, `mfill`, `mcopy`, or the
  macros of `wexec.c`: bytes are not where they seem (`BX`).
- Running out of storage in CMS does not return an error: it kills the program.
- WebAssembly calls never use the C stack.

## Before a commit

`tests/prepare.sh`, then `tests/runspec.sh` on x86-64 (with `-fsanitize=address,undefined
-fno-sanitize=alignment`) and on s390x with qemu; and `cms/build.sh` if the change can
matter to CMS. Expected: 27,289 good in `js`; in the others only the 9 failures that
`results/2026-12-22-vm370.txt` explains.

## Next

Speed (a loop of 100,000 and 5,000 strings: 53 s of CPU under Hercules);
`fd_readdir`; Error 11 instead of a trap (`orxWasmNativeStackLow`); the CMS
stack as ooRexx's queue; commands that need OS storage. Look for prior art
(the lists of VM/370 and Hercules) before announcing anything as the first.

## Git

Commit to `main`, short messages, ending with the `Co-Authored-By: Claude ...` line.
Never a `Claude-Session:` line or any link to a session.
