/* The biggest file: grow.rex TYPE STEP(KB) MAX(KB). It is written in  */
/* steps until it cannot, closed, read and compared. While it is all in*/
/* storage: a command, a thread and a small file. Is something left?   */
parse arg ft step max .
f = 'GROWZ' ft~upper 'A'; call SysFileDelete f
if ft = 'bin' then rec = 'ABCDEFGH'~copies(128)
else rec = ('ABCDEFGH'~copies(10)~left(63) || '0a'x)~copies(16)
s = .stream~new(f); o = s~open('write replace'); n = 0; signal on syntax
st = rec~copies(step)
do while n < max
  r = s~charout(st); if r \= 0 then leave
  n = n + step
end
say ft 'step' step 'written' n 'KB, left' r s~state; st = ''
c = s~close; say 'close' c 'size' stream(f, 'c', 'query size')
s = .stream~new(f); say 'open' s~open('read') 'chars' s~chars
ok = 1; k = 0
do while s~chars > 0
  if s~charin(, 1024) \== rec then ok = 0
  k = k + 1
end
say 'read' k 'KB, same' ok
address command 'STATE GROWZ' ft~upper 'A'; say 'state' rc
m = .test~new; t = m~start('go'); say 'thread' t~result
call lineout 'SMALL DAT A', 'one line'; call lineout 'SMALL DAT A'
say 'small' linein('SMALL DAT A')
say 'close' s~close; call SysFileDelete 'SMALL DAT A'; call SysFileDelete f
exit
syntax: say 'Error' condition('o')~code sigl; call SysFileDelete f; exit
::class test
::method go
return 'ran'
