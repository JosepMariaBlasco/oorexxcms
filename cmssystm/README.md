# `cmssystm.cls`

A package for ooRexx for CMS, as `winsystm.cls` is for Windows. An idea of the user. Draft 8, of 26 December 2026, tried on r14403.

| File | What |
|---|---|
| `cmssystm.cls` | `Minidisk`, `CMSFile`, `Reader`, `SpoolFile`; `FIND`, `INDEX`, `JUSTIFY`, `DIAG(8)`, `DIAGRC(8)`, `STORAGE()` |
| `cmssystm.md` | the manual, short on purpose |
| `cmstest.rex` | 30 checks. Makes and erases `ZQ*` files in A, and sends one to its own reader. Its exit code, how many are bad |
| `bifcms.exec`, `bifcms.rex` | the same questions for the native REXX and for ooRexx |
| `bifcms2.exec`, `bifcms2.rex` | where `JUSTIFY` puts the blanks that are left over |

**Tried:** VM/370 CE (`CMSTEST`, 30 of 30) and the real VM/ESA, CMS level 15 (30 of 30, run by the user at 16:15). `BIFCMS`: on that VM/ESA, ooRexx
and REXX370 4.02 give the same 34 answers. `BIFCMS2`: the same 36 as REXX370. From the kit (`OOREXX CMSTEST`, after `CMS15`), on VM/370: 30 of 30; not yet on
the VM/ESA. bREXX is no reference: its `JUSTIFY` is wrong, and it has no `DIAG`.

## What the user decided

- **Never decide by the text of a message** (NLS): by the return code, or by data in its documented position. `QUERY DISK m` of a disk that is not there
  gives 0 and says it only in words, so it asks `STATE * * m`, 36. An empty reader gives 0 too: the lines are looked at for their shape.
- **Only what CMS answers with a table and is wanted as objects.** Not new names for commands: `ACCESS`, `ERASE`, `MSG`, `MAKEBUF` are commands already, and
  the string of a `CMSFile` is its fileid (`"ERASE" f`). It was much bigger, and he pruned it.
- The manual says how it is used; not how it was made, nor why.
- `CMSFile` beside `.File` is a stopgap: a `.File` that knows whether it is of records or of bytes is an idea for another day.

## To do

1. `USERID()` gave `wasi`. Done in the port (`orxWasmHostInfo`, in `oorexx/wasmcms.cpp`): the first word that `CP QUERY USERID` answers.
2. **In the kit**: done, by decision of the user, 26 December 2026: `CMSSYSTM CLS` and `CMSTEST REX`, and the manual beside the kit (`kit/release.sh`).
   The installer does not run `CMSTEST`: it writes in A, sends a file to the reader and changes `SPOOL PUNCH`.
3. In a later CMS, `ADDRESS ... WITH OUTPUT` from a CMS command wants Pipelines. The package asks through the stack; only `receive`, and the message of an error, use it.
4. `READCARD fn ft fm` leaves the `:READ` card of `PUNCH` as the first record: `receive` takes it off.
5. Of the native functions, not done: `LINESIZE`, `CMSFLAG` (the data comes beside a keyword), `EXTERNALS`, `CSL`, the other codes of `DIAG`.

Sources of the formats: *VM/SP CMS Command Reference*, Release 6 (SC19-6209-05); *System Product Interpreter Reference*, Release 6 (SC24-5239-03).

## License

All of this directory: Common Public License 1.0 (decision of the user), `licenses/CPLv1.0.txt`. Not the Apache License of the rest.
