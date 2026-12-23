/* recursion: how deep, and is Error 11 trapped? */
parse arg n .; if n = "" then n = 9999
deep = 0
signal on syntax
call down n
say "reached" n; exit
down: deep = deep + 1; if arg(1) > 1 then call down arg(1) - 1; return
syntax: say "Error" condition("O")~code "at depth" deep
say "still alive:" copies("ab", 3) 1/3
