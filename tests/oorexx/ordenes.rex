/* Commands of CMS and CP from ooRexx */
say 'Address' address()
'LISTFILE HOLA * A (L'; say 'rc' rc
'state no file a'; say 'rc' rc
'query time'; say 'rc' rc
'holaexec uno'; say 'rc' rc
address command 'EXEC HOLAEXEC DOS'; say 'rc' rc
address command 'CP QUERY VIRTUAL 191' with output stem o.
say o.0 '['o.1']'
address cms 'LISTFILE * REX A' with output stem o.
do i = 1 to o.0; say i '['o.i']'; end
address cms 'EXEC HOLAEXEC TRES' with output stem o.
say o.0 '['o.1']' rc
'LISTFILE HOLA REX A (STACK'
pull l; say 'stack: ['l']'
s = .stream~new('nuevo.txt'); s~lineout('desde ooRexx'); s~flush
'TYPE NUEVO TXT A'
s~close; 'ERASE NUEVO TXT A'; say 'rc' rc
signal on failure
'NONSUCH THING'
say 'not here'
failure: say 'failure' rc 'in' condition('d')
