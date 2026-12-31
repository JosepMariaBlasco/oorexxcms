parse source s; say s
parse version v; say v
f = .stream~new("DATA TXT A")
say "exists:" f~query("exists") "size:" f~query("size")
do while f~lines > 0; say "[" || f~linein || "]"; end
f~close
call lineout "OUT TXT A", "first"
call lineout "OUT TXT A", "second"
call lineout "OUT TXT A"
call lineout "OUT TXT A", "third"; call lineout "OUT TXT A"
do i = 1 while lines("OUT TXT A"); say i linein("OUT TXT A"); end
say stream("OUT TXT A", "c", "close"),
  stream("NONE TXT A", "c", "query exists")"."
say SysFileDelete("OUT TXT A") SysFileExists("OUT TXT A")
a = .array~of(3, 1, 2)~sort; say a~toString(, ",")
signal on syntax; x = 1 / 0
syntax: say "error" rc condition("o")~message
