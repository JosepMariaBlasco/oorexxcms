# CMSSYSTM: classes and functions for ooRexx for CMS

*Draft 8, 26 December 2026. For ooRexx on WASM/CMS.*

`CMSSYSTM CLS` is to CMS what `winsystm.cls` is to Windows: a package that a program asks for with one line, and that gives it

- **classes** for the things of CMS: disks, files and the reader;
- **functions** that the REXX of CMS has and ooRexx does not: `FIND`, `INDEX`, `JUSTIFY`, `DIAG`, `DIAGRC` and `STORAGE`.

It is written in Rexx, with nothing native.

```rexx
/* WHATFREE REX: how much room there is in each disk */
do d over .Minidisk~accessed
  say d d~label d~files 'files,' d~bytesFree 'bytes free'
end
::requires "cmssystm.cls"
```

## Classes

### Minidisk

| | |
|---|---|
| `.Minidisk~accessed` | an array with all the disks, in the order of search |
| `.Minidisk~of("A")` | that disk, or `.nil` if it is not accessed |

A disk has `label`, `address`, `mode`, `status` (`R/W` or `R/O`), `writable`, `extends` (the `S` of `Y/S`, or `.nil`), `cylinders`,
`blockSize`, `files`, `blocksUsed`, `blocksFree`, `blocksTotal` and `bytesFree`. What is not a number for CMS, as the cylinders of an SFS
directory, is `.nil`.

`~list("* REX")` gives its files, as `.CMSFile~list`.

### CMSFile

| | |
|---|---|
| `.CMSFile~list("* REX A")` | an array with those that are there. `* * A` if omitted |
| `.CMSFile~of("PROFILE EXEC A")` | that file, or `.nil` if it is not there. The name, exactly as it is written |

It has `name`, `type`, `mode`, `recfm`, `lrecl`, `records`, `blocks`, `label`, `lastModified` (a `DateTime`) and `disk` (its `Minidisk`): what `LISTFILE`
said when it was asked. Its string is the fileid, so it can be written in a command.

```rexx
do f over .CMSFile~list("* EXEC *")
  if f~lrecl > 80 then say f f~lrecl
end
f = .CMSFile~of("SHOPPING LIST A")
if f \= .nil then "COPYFILE" f "= OLD = (REPLACE"
::requires "cmssystm.cls"
```

**Why not `.File`?** It is there too, and it is the one for a program that has to run anywhere. But `.File` sees a file as other systems do, as so many
bytes, and a file of CMS is made of records. CMS keeps how many there are, their format and the longest one; it does not keep how many bytes they
would be as lines of text, and so `.File~length` has to read the whole file to tell. A `CMSFile` has only what the disk already knows.

### Reader and SpoolFile

`.Reader~files` is an array with the files in your reader. Each `SpoolFile` has `id`, `origin` (who sent it), `class`, `records`, `name` and `type`
(these two can be empty).

`~receive("NEW FILE A", replace)` makes a file of its cards, without the `:READ` card of `PUNCH`, and gives the return code: 28 if the file is there
already, unless `replace` is `.true`. What was sent with `SENDFILE` or `DISK DUMP` is not cards: use `RECEIVE` or `DISK LOAD`.

```rexx
do s over .Reader~files
  say s~id s~origin s~name s~type s~records
  if s~origin = "OPERATOR" then "CP PURGE RDR" s~id
end
::requires "cmssystm.cls"
```

## Functions

With the package, an old EXEC finds them as in CMS. If the program has a `::ROUTINE` with one of these names, that is the one that is called.

| | |
|---|---|
| `FIND(string, phrase)` | the number of the word where the phrase begins, or 0. As `WORDPOS`, the other way round |
| `INDEX(haystack, needle, start)` | as `POS`, the other way round |
| `JUSTIFY(string, length, pad)` | the words, from margin to margin |
| `DIAG(8, command, size)` | a command for CP. `'15'x` ends each line of the answer, which is null if it does not fit in `size` (4096) |
| `DIAGRC(8, command, size)` | the same, after 16 characters: 1 to 9, the return code; 11, the condition code |
| `STORAGE()` | the size of the machine, in hexadecimal |

```rexx
parse value diag(8, 'QUERY USERID') with user . node '15'x
say user 'at' node
say find('now is the time', 'the')       /* 3         */
say justify('The blue sky', 9, '+')      /* The++blue */
::requires "cmssystm.cls"
```

They give the same as REXX370.

**Not here:** any other code of `DIAG` (error 98.900); `STORAGE` with an address; `CMSFLAG`, `CSL`, `EXTERNALS` and `LINESIZE`.

## Tried on

VM/370 Community Edition V1 R1.2, and VM/ESA 2.4 (CMS level 15). Not tried with SFS.

## License

Copyright (c) 2026 Josep Maria Blasco. All rights reserved. Under the Common Public License 1.0, as ooRexx.
