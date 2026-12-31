/* names as in the REXX of CMS (part 6 of native.exec): with a blank, a */
/* file of CMS; with none, a path, and there is no byte file system     */
call mk "Zqsampl DATA A", "mixed"
call st "Zqsampl DATA A"; call st "ZQSAMPL DATA A"; call st "zqsampl data a"
call st "Zqsampl DATA"; call st "Zqsampl DATA *"; call st "Zqsampl  DATA a1"
call lo "zqfresh data a"; call lo "Zqother DATA"
call mk "ZQSAMPL DATA A", "capitals"
call st "ZQSAMPL DATA A"; call st "Zqsampl DATA A"; call st "Zqsampl DATA S"
say "--- paths"
do n over .array~of("zqsampl.data", "ZQSAMPL.DATA", "./zqsampl.data", ,
  "/a/zqsampl.data", "/zqfresh.data", "zqfresh.none.x", "zqfresh", "/a", ,
  "/a/Zqsampl DATA", "/u/my dir/x")
  call st n; call lo n; end
say "delete" SysFileDelete("zqsampl.data") "mkdir" SysMkDir("/zq"),
  "directory <"directory("/a")"> <"directory()">" qualify("zqsampl.data")
say "--- appending and reading"
call lineout "ZQSAMPL DATA A", "second"; call lineout "ZQSAMPL DATA A"
call lineout "ZQSAMPL DATA a1", "third"; call lineout "ZQSAMPL DATA a1"
do i = 1 while lines("zqsampl data"~upper) > 0
  say i linein("ZQSAMPL DATA"); end
call stream "ZQSAMPL DATA", "C", "CLOSE"
say "--- national characters, and names that cannot be"
call mk "$a#b@c DATA A", "national"; call st "$a#b@c DATA A"
do n over .array~of("Zqlongname DATA A", "Zq DATA A X", "Zq DATA AA", ,
  "Zq DATA A9", "Zq.x DATA A", "Zqx DATA B/x", "Zqx DATA Q")
  call lo n; end
say "--- .File, listing, renaming, erasing"
f = .file~new("Zqsampl DATA A")
say f~exists f~length f~isFile
say "<"f~absolutePath"> <"f~name"> <"f~parent"> <"f~extension">"
say "<".file~new("Zqsampl DATA A", "/")~absolutePath">",
  "<"SysTempFileName("ZQ?? TEMP A")~left(2)">"
say .file~new("None DATA A")~exists f~isCaseSensitive .file~isCaseSensitive
call SysFileTree "zq* * A", "t.", "FOI"; do i = 1 to t.0; say t.i; end
call SysFileTree "$* DATA A", "t.", "FO"; do i = 1 to t.0; say t.i; end
say "move" SysFileMove("Zqsampl DATA A", "Zqmoved DATA A")
call st "Zqsampl DATA A"; call st "Zqmoved DATA A"
say "copy" SysFileCopy("Zqmoved DATA A", "Zqcopy DATA A")
call st "Zqcopy DATA A"
do n over .array~of("Zqmoved DATA A", "Zqcopy DATA", "zqfresh data a", ,
  "$a#b@c DATA A", "ZQSAMPL DATA A", "None DATA A")
  say "delete" n SysFileDelete(n); end
call SysFileTree "zq* * A", "t.", "FOI"; say t.0 "left"
exit
mk: say "made" lineout(arg(1), arg(2)) lineout(arg(1)) "|" arg(1); return
st: parse arg nm
  q = stream(nm, "C", "QUERY EXISTS"); y = linein(nm)
  call stream nm, "C", "CLOSE"
  say left('"'nm'"', 20) "exists <"q"> LINEIN <"y">"; return
lo: parse arg nm
  y = lineout(nm, "x"); c = stream(nm, "C", "CLOSE")
  q = stream(nm, "C", "QUERY EXISTS")
  say left('"'nm'"', 20) "LINEOUT" y "exists <"q">"
  return
