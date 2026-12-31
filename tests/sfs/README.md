# tests/sfs/

`SFSTEST EXEC` and `SFSTEST REX`: ooRexx, `cmssystm.cls` and the REXX of CMS with directories of the Shared File System that have
a letter (`ACCESS .OOREXX F`), and what CMS makes of a directory in the place of the letter. VM/370 has no SFS: there they were tried with two
minidisks (`SFSTEST F G - -`), 27 December 2026: 58 good, 0 bad; without paths, 31 December: 53 good, 0 bad; and the part of what is only to be read, with a minidisk accessed as R/O.
`.File~canWrite` says 1 of a disk that is only to be read (WASI has no permissions); to write there does give an error.
