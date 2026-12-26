/* CMSTEST REX: CMSSYSTM CLS, tried.  It makes and erases ZQ* files in A,    */
/* sends one to its own reader, and leaves the rest as it was.               */
/* Copyright (c) 2026 Josep Maria Blasco. All rights reserved.               */
/* Under the Common Public License 1.0:                                      */
/* https://www.oorexx.org/license.html                                       */
.local~bad = 0; .local~good = 0
address command
parse value diag(8, "QUERY USERID") with me . node "15"x
say "user" me "node" node "storage" storage()
call is "storage is a number", x2d(right(storage(), 3)), 0
push "MINE"
say "disks:"
do d over .Minidisk~accessed
  say " " d "label" d~label "extends" d~extends "writable" d~writable -
      "files" d~files "free" d~bytesFree
end
a = .Minidisk~of("a")
call is "disk A is writable", a~writable, 1
call is "disk S is not", .Minidisk~of("S")~writable, 0
call is "disk Q is not there", .Minidisk~of("Q"), .nil
call is "Y extends S", .Minidisk~of("Y")~extends, "S"
big = .Minidisk~new("BIG 191 A R/W 999 3390 4096 49 9-01 598243 600000")
call is "a big disk", big~bytesFree, "2450403328"
address command
call is "not there", .CMSFile~of("ZQTEST DATA A"), .nil
s = .Stream~new("ZQTEST DATA A"); s~open("write replace")
s~lineOut("one"); s~lineOut("two"); s~lineOut("three"); s~close
f = .CMSFile~of("ZQTEST DATA")
call is "found with no mode", f~mode~left(1), "A"
call is "its name", f~name f~type, "ZQTEST DATA"
call is "records", f~records, 3
call is "the longest", f~lrecl, 5
say "  " f f~recfm f~lrecl f~blocks f~label f~lastModified
call is "written today", f~lastModified~standardDate, date("S")
call is "its disk", f~disk~mode, "A"
call is "its label", f~label, a~label
"COPYFILE" f "ZQCOPY DATA A"
call is "copy, a command", rc, 0
call is "list", .CMSFile~list("ZQ* DATA A")~items, 2
call is "list of a disk", a~list("ZQ* *")~items, 2
call is "list, none", .CMSFile~list("ZQNO DATA A")~items, 0
call is "list, no disk", .CMSFile~list("* * Q")~items, 0
"ERASE" .CMSFile~of("ZQCOPY DATA A")
call is "erase, a command", rc, 0
call is "now one", .CMSFile~list("ZQ* DATA A")~items, 1
n = .Reader~files~items
"CP SPOOL PUNCH TO" me; "PUNCH" f; "CP SPOOL PUNCH OFF"
r = .Reader~files
call is "in the reader", r~items, n + 1
do y over r; if y~name = "ZQTEST" then x = y; end
say "  " x "class" x~class "records" x~records "name" x~name x~type
call is "receive, 28", x~receive("ZQTEST DATA A"), 28
call is "receive", x~receive("ZQBACK DATA A"), 0
b = .CMSFile~of("ZQBACK DATA A")
call is "records, the same", b~records, 3
s = .Stream~new(b~string)
call is "what came back", s~~lineIn~lineIn~strip, "two"
s~close
"ERASE" b
call is "the reader, as it was", .Reader~files~items, n
"ERASE" f
call is "all is gone", .CMSFile~list("ZQ* DATA A")~items, 0
signal on syntax
.CMSFile~list("ZQ")
call is "a bad fileid is an error", 0, 1
done:
call is "lines in the stack", queued(), 1
parse pull l
call is "and it is mine", l, "MINE"
say .good "good," .bad "bad"
exit .bad
syntax:
  say "  " condition("o")~message
  signal done
is: procedure
  use arg what, got, want
  if got == want then do; .local~good = .good + 1; return; end
  .local~bad = .bad + 1
  say "BAD" what": got <"got">, not <"want">"
  return
::requires "cmssystm.cls"
