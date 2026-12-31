/* Commands of CMS and CP from ooRexx */
say 'Address' address()
'LISTFILE HELLO * A (L'; say 'rc' rc
'state no file a'; say 'rc' rc
'query time'; say 'rc' rc
'hiexec one'; say 'rc' rc
address command 'EXEC HIEXEC TWO'; say 'rc' rc
address command 'CP QUERY VIRTUAL 191' with output stem o.
say o.0 '['o.1']'
address cms 'LISTFILE * REX A' with output stem o.
do i = 1 to o.0; say i '['o.i']'; end
address cms 'EXEC HIEXEC THREE' with output stem o.
say o.0 '['o.1']' rc
'LISTFILE HELLO REX A (STACK'
pull l; say 'stack: ['l']'
s = .stream~new('NEW TXT A'); s~lineout('from ooRexx'); s~flush
'TYPE NEW TXT A'
s~close; 'ERASE NEW TXT A'; say 'rc' rc
signal on failure
'NONSUCH THING'
say 'not here'
failure: say 'failure' rc 'in' condition('d')
