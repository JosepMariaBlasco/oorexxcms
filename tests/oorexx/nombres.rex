/* names as in the REXX of CMS (part 6 of nativo.exec), and paths */
call mk "Zqprueb DATA A", "mixed"
call st "Zqprueb DATA A"; call st "ZQPRUEB DATA A"; call st "zqprueb data a"
call st "Zqprueb DATA"; call st "Zqprueb DATA *"; call st "Zqprueb  DATA a1"
call lo "zqnuevo data a"; call lo "Zqotro DATA"
call lo "zqnuevo.nada.x"
call st "ZQPRUEB DATA A"; call st "/a/zqprueb.data"
call mk "/a/zqprueb.data", "capitals"
call st "ZQPRUEB DATA A"; call st "/a/zqprueb.data"; call st "zqprueb.data"
call st "Zqprueb DATA A"; call st "/a/Zqprueb DATA"; call st "/s/Zqprueb DATA"
say "--- appending and reading, the two names of one file"
call lineout "ZQPRUEB DATA A", "second"; call lineout "ZQPRUEB DATA A"
call lineout "/a/zqprueb.data", "third"; call lineout "/a/zqprueb.data"
do i = 1 while lines("zqprueb data"~upper) > 0
  say i linein("ZQPRUEB DATA"); end
call stream "ZQPRUEB DATA", "C", "CLOSE"
say "--- national characters, and names that cannot be"
call mk "$a#b@c DATA A", "national"; call st "$a#b@c DATA A"
do n over .array~of("Zqlongname DATA A", "Zq DATA A X", "Zq DATA AA", ,
  "Zq DATA A9", "Zq.x DATA A", "Zq", "Zqx DATA B/x", "Zqx DATA Q")
  call lo n; end
say "--- .File, listing, renaming, erasing"
f = .file~new("Zqprueb DATA A")
say f~exists f~length f~isFile
say "<"f~absolutePath"> <"f~name"> <"f~parent">"
say .file~new("Nada DATA A")~exists f~isCaseSensitive .file~isCaseSensitive
call SysFileTree "/a/zq*", "t.", "FO"; do i = 1 to t.0; say t.i; end
call SysFileTree "/a/$*", "t.", "FO"; do i = 1 to t.0; say t.i; end
say "move" SysFileMove("Zqprueb DATA A", "Zqmovid DATA A")
call st "Zqprueb DATA A"; call st "Zqmovid DATA A"
say "copy" SysFileCopy("Zqmovid DATA A", "Zqcopia DATA A")
call st "Zqcopia DATA A"
do n over .array~of("Zqmovid DATA A", "Zqcopia DATA", "zqnuevo data a", ,
  "$a#b@c DATA A", "/a/zqprueb.data", "Nada DATA A")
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
