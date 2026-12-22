parse source s; say s
parse version v; say v
f = .stream~new("datos.txt")
say "existe:" f~query("exists") "tam:" f~query("size")
do while f~lines > 0; say "[" || f~linein || "]"; end
f~close
call lineout "sale.txt", "primera"
call lineout "sale.txt", "segunda"
call lineout "sale.txt"
call lineout "sale.txt", "tercera"; call lineout "sale.txt"
do i = 1 while lines("sale.txt"); say i linein("sale.txt"); end
say stream("sale.txt", "c", "close") stream("nada.txt", "c", "query exists")"."
say SysFileDelete("sale.txt") SysFileExists("sale.txt")
a = .array~of(3, 1, 2)~sort; say a~toString(, ",")
signal on syntax; x = 1 / 0
syntax: say "error" rc condition("o")~message
