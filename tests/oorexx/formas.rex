/* shapes of recursion: formas.rex SHAPE LEVELS */
parse arg how n .
select case how
  when "call" then call c n
  when "func" then x = f(n)
  when "meth" then x = .a~new~m(n)
  when "stat" then x = .a~k(n)
  when "rout" then x = r(n)
  when "intr" then call i n
  when "expr" then interpret "x =" copies("(", n)"1"copies(")", n)
  when "chai" then interpret "x = 1" copies("+ 1", n)
  when "loop" then call l n
  when "sort" then x = srt(n)
  otherwise nop
end
say how n "done"; exit
c: if arg(1) > 1 then call c arg(1) - 1; return
f: procedure; parse arg n; if n = 0 then return 0; return 1 + f(n - 1)
i: if arg(1) > 1 then interpret "call i" arg(1) - 1; return
l: do 1; select
  when arg(1) > 1 then do; call l arg(1) - 1; end
  otherwise nop; end; end; return
srt: procedure; use arg n; if n = 0 then return 0
  a = .array~of(2, 1); a~sortWith(.cmp~new(n)); return n
::routine r; use arg n; if n = 0 then return 0; return 1 + r(n - 1)
::routine srt2 public; use arg n; if n = 0 then return 0
  .array~of(2, 1)~sortWith(.cmp~new(n)); return n
::class a
::method m; use arg n; if n = 0 then return 0; return 1 + self~m(n - 1)
::method k class; use arg n; if n = 0 then return 0; return 1 + self~k(n - 1)
::class cmp
::method init; expose n; use arg n
::method compare; expose n; x = srt2(n - 1); return 1
