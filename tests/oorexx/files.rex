parse source s; say s
parse version v; say v
f = .stream~new("data.txt")
say "exists:" f~query("exists") "size:" f~query("size")
do while f~lines > 0; say "[" || f~linein || "]"; end
f~close
call lineout "out.txt", "first"
call lineout "out.txt", "second"
call lineout "out.txt"
call lineout "out.txt", "third"; call lineout "out.txt"
do i = 1 while lines("out.txt"); say i linein("out.txt"); end
say stream("out.txt", "c", "close") stream("none.txt", "c", "query exists")"."
say SysFileDelete("out.txt") SysFileExists("out.txt")
a = .array~of(3, 1, 2)~sort; say a~toString(, ",")
signal on syntax; x = 1 / 0
syntax: say "error" rc condition("o")~message
