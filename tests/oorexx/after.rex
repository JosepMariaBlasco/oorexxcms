/* a big file after a command, and threads */
'state hello rex a'; signal on syntax
call lineout 'BIG TXT A', copies('abcdefghi ', 7), 1
do i=2 to 6000; call lineout 'BIG TXT A', copies('abcdefghi ', 7); end
say 'close' lineout('BIG TXT A'); n=0
do while lines('BIG TXT A')>0; n+=length(linein('BIG TXT A')); end
say 'read' n; call lineout 'BIG TXT A'; call SysFileDelete 'BIG TXT A'
do n=1 to 12; o.n=.t~new; x=o.n~go(n); end
say 'threads:' n-1; exit
syntax: say n condition('o')~message; exit
::class t
::method go unguarded; use arg n; reply n; call SysSleep 1
