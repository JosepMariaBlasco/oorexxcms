# `cmssystm.cls`: handed over by the LLMs chain, v112b, to v112a (26 December 2026)

A package for ooRexx on CMS, as `winsystm.cls` is for Windows. An idea of the user, who has asked to pass it on. Draft 8, tried on r14403.

| File | What |
|---|---|
| `cmssystm.cls` | `Minidisk`, `CMSFile`, `Reader`, `SpoolFile`; `FIND`, `INDEX`, `JUSTIFY`, `DIAG(8)`, `DIAGRC(8)`, `STORAGE()` |
| `cmssystm.md` | the manual, short on purpose |
| `cmstest.rex` | 30 checks. Makes and erases `ZQ*` files in A, and sends one to its own reader. Its exit code, how many are bad |
| `bifcms.exec`, `bifcms.rex` | the same questions for the native REXX and for ooRexx |
| `bifcms2.exec`, `bifcms2.rex` | where `JUSTIFY` puts the blanks that are left over |

**Tried:** VM/370 CE (`CMSTEST`, 30 of 30) and the real VM/ESA, CMS level 15 (30 of 30, run by the user at 16:15). `BIFCMS`: on that VM/ESA, ooRexx
and REXX370 4.02 give the same 34 answers. `BIFCMS2`: the same 36 as REXX370. bREXX is no reference: its `JUSTIFY` is wrong, and it has no `DIAG`.

## What the user decided

- **Never decide by the text of a message** (NLS): by the return code, or by data in its documented position. `QUERY DISK m` of a disk that is not there
  gives 0 and says it only in words, so it asks `STATE * * m`, 36. An empty reader gives 0 too: the lines are looked at for their shape.
- **Only what CMS answers with a table and is wanted as objects.** Not new names for commands: `ACCESS`, `ERASE`, `MSG`, `MAKEBUF` are commands already, and
  the string of a `CMSFile` is its fileid (`"ERASE" f`). It was much bigger, and he pruned it.
- The manual says how it is used; not how it was made, nor why.
- `CMSFile` beside `.File` is a stopgap: a `.File` that knows whether it is of records or of bytes is an idea for another day (`todo.md` of v112b).

## For v112a

1. **`USERID()` gives `wasi`.** It is a built-in function, so the package cannot replace it: `SystemInterpreter::getUserid()`, `getpwuid`, in the port.
2. **In the kit**, if the user says so: `cmssystm.cls`, `cmstest.rex` and the manual. It has no licence line yet.
3. In a later CMS, `ADDRESS ... WITH OUTPUT` from a CMS command wants Pipelines. The package asks through the stack; only `receive`, and the message of an error, use it.
4. `READCARD fn ft fm` leaves the `:READ` card of `PUNCH` as the first record: `receive` takes it off.
5. Of the native functions, not done: `LINESIZE`, `CMSFLAG` (the data comes beside a keyword), `EXTERNALS`, `CSL`, the other codes of `DIAG`.

Sources of the formats: *VM/SP CMS Command Reference*, Release 6 (SC19-6209-05); *System Product Interpreter Reference*, Release 6 (SC24-5239-03).
