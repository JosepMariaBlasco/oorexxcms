/* Error 11 in threads, and several times. In TRY, DOWN inherits the
   trap: the deepest one catches it and returns: "no error" */
do i = 1 to 3
  m = .t~new~start("go", i); say m~result
end
do i = 1 to 5; say "main" i try(); end
say "end"
exit
try: procedure; signal on syntax; call down 1; return "no error"
syntax: return condition("O")~code
down: procedure; call down arg(1) + 1; return
::class t
::method go; use arg i; signal on syntax; self~deep; return "none"
syntax: return "thread" i condition("O")~code
::method deep; self~deep
