/* names as in the REXX of CMS (part 6 of native.exec), and paths */
call mk "Zqsampl DATA A", "mixed"
call st "Zqsampl DATA A"; call st "ZQSAMPL DATA A"; call st "zqsampl data a"
call st "Zqsampl DATA"; call st "Zqsampl DATA *"; call st "Zqsampl  DATA a1"
call lo "zqfresh data a"; call lo "Zqother DATA"
call lo "zqfresh.none.x"
call st "ZQSAMPL DATA A"; call st "/a/zqsampl.data"
call mk "/a/zqsampl.data", "capitals"
call st "ZQSAMPL DATA A"; call st "/a/zqsampl.data"; call st "zqsampl.data"
call st "Zqsampl DATA A"; call st "/a/Zqsampl DATA"; call st "/s/Zqsampl DATA"
say "--- appending and reading, the two names of one file"
call lineout "ZQSAMPL DATA A", "second"; call lineout "ZQSAMPL DATA A"
call lineout "/a/zqsampl.data", "third"; call lineout "/a/zqsampl.data"
do i = 1 while lines("zqsampl data"~upper) > 0
  say i linein("ZQSAMPL DATA"); end
call stream "ZQSAMPL DATA", "C", "CLOSE"
say "--- national characters, and names that cannot be"
call mk "$a#b@c DATA A", "national"; call st "$a#b@c DATA A"
do n over .array~of("Zqlongname DATA A", "Zq DATA A X", "Zq DATA AA", ,
  "Zq DATA A9", "Zq.x DATA A", "Zq", "Zqx DATA B/x", "Zqx DATA Q")
  call lo n; end
say "--- .File, listing, renaming, erasing"
f = .file~new("Zqsampl DATA A")
say f~exists f~length f~isFile
say "<"f~absolutePath"> <"f~name"> <"f~parent">"
say .file~new("None DATA A")~exists f~isCaseSensitive .file~isCaseSensitive
call SysFileTree "/a/zq*", "t.", "FO"; do i = 1 to t.0; say t.i; end
call SysFileTree "/a/$*", "t.", "FO"; do i = 1 to t.0; say t.i; end
say "move" SysFileMove("Zqsampl DATA A", "Zqmoved DATA A")
call st "Zqsampl DATA A"; call st "Zqmoved DATA A"
say "copy" SysFileCopy("Zqmoved DATA A", "Zqcopy DATA A")
call st "Zqcopy DATA A"
do n over .array~of("Zqmoved DATA A", "Zqcopy DATA", "zqfresh data a", ,
  "$a#b@c DATA A", "/a/zqsampl.data", "None DATA A")
  say "delete" n SysFileDelete(n); end
call SysFileTree "/a/zq*", "t.", "FO"; say t.0 "left"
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
