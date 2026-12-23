/* a light recursion that is fine, and then a heavy one, not so deep */
parse arg light heavy .
call c light; say "light" light "ok"
signal on syntax
x = srt2(heavy); say "heavy" heavy "ok"; exit
syntax: say "Error" condition("O")~code
exit
c: if arg(1) > 1 then call c arg(1) - 1; return
::routine srt2; use arg n; if n = 0 then return 0
  .array~of(2, 1)~sortWith(.cmp~new(n)); return n
::class cmp
::method init; expose n; use arg n
::method compare; expose n; x = srt2(n - 1); return 1
