# GLOBALV for VM/370

Variables that EXECs and programs share, and that can last from one session to the next: the command
`GLOBALV` of VM/SP and later, which VM/370 does not have. It is separate from ooRexx, and needs nothing of it.

Made for `REXX_PATH`, the places where ooRexx is to look for programs, so that it can be given in the same way
on VM/370 and on a later CMS. ooRexx does not ask for it yet.

## To install it

Only on VM/370: VM/SP, VM/ESA and z/VM have their own. On VM/370 Community Edition (tried on V1R1.2): `GLOBALV ASSEMBLE`, `GLVMAKE EXEC` and `GLVTEST EXEC` on
the A disk, F 80, and `GLVMAKE`. Then `GLVTEST`, `IPL CMS`, and `GLVTEST 2`. `GLOBALV MODULE` is all that is
needed later, on any disk.

The first time that it is used it copies itself to the storage of the nucleus (some 8 KB), and stays there until
`IPL CMS` or `NUCXDROP GLOBALV`.

## What it does

    GLOBALV SELECT group                       the group for the commands to come (UNNAMED at first)
    GLOBALV SELECT group  function ...         only for this one
      SET name value name value ...            in storage, until IPL CMS
      SETL name the rest of the line           the same, with blanks
      SETS, SETLS                              and in SESSION GLOBALV A
      SETP, SETLP                              and in LASTING GLOBALV A: it lasts
      LIST names                               all, if there are no names
      STACK names                              the values, to PULL them in that order
      GET names; PUT, PUTS, PUTP names         from and to the variables of the REXX program that calls
      PURGE                                    the variables of the group, in storage
    GLOBALV GRPLIST, GRPSTACK, PURGE, INIT

Return codes: those of the manual (*z/VM CMS Commands and Utilities Reference*, SC24-6260). 0; 1, cut to 255; 4, not a
function; 12, no more storage; 24, no function; 1nn, the file cannot be written, *nn* of CMS, but it is
in storage (112: A is read only); 5nn and -5nn, GET and PUT. Those of reading the files, by 1000.

The files, too: groups of 8, names and values of up to 255 bytes. LASTING is written again when it is read, if
it has names twice or null ones.

## What is different

From what the manual says:

- `STACKR` is not there: it is for the EXEC and EXEC 2 languages.
- What is typed keeps its small letters in the values. Names are in capitals there, and as they are written with
  `ADDRESS COMMAND`.
- LASTING is written again only when it is needed, and only if it can be.
- The messages are our own, `GLVnnnx`, with the numbers of CMS.

Compared with the one of IBM, on VM/ESA 2.4 (31 December 2026): `GLVTEST`, 20 of its 21 checks are the same, and what `LIST`
and `GRPLIST` write is now as there, but for the order. The other check is `GRPSTACK`: `GLVMORE EXEC` is to see that,
and small letters. `GLVTEST` **changes `LASTING GLOBALV` and `SESSION GLOBALV`**: copy them first.

`GET` and `PUT` do not work from ooRexx, which has no EXECCOMM (-503): `STACK` does.

Plunger, which makes CMS Pipelines run on VM/370, has a `GLOBALV` of its own, with a few fixed answers. Both
at once: not tried.

## How it was tried

VM/370 CE V1R1.2, Hercules 3.13, 31 December 2026: `GLVTEST`, 21 checks and 3 after `IPL CMS`; 2,000 variables; an
`INITIAL GLOBALV` with fixed records; an EXEC of the old language (`SETL` and `GET` say no); A read only; `HX`; `NUCXDROP`;
and ooRexx, `SETL` and `STACK`. Not tried: a full disk, storage running out, a file with an error.
