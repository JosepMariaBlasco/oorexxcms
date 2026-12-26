/* BIFCMS REX: BIFCMS EXEC, for ooRexx, with the package                  */
/* Copyright (c) 2026 Josep Maria Blasco. All rights reserved.            */
/* Under the Common Public License 1.0:                                   */
/* https://www.oorexx.org/license.html                                    */
parse version v; say 'version:' v
call s 'find 1', find('now is the time', 'is the time')
call s 'find 2', find('now is  the time', 'is    the')
call s 'find 3', find('now is the time', 'is  time ')
call s 'find 4', find('now is the time', '')
call s 'find 5', find('', 'a')
call s 'index 1', index('abcdef', 'cd')
call s 'index 2', index('abcdef', 'bc', 3)
call s 'index 3', index('abcdef', '')
call s 'index 4', index('abcdef', 'f', 9)
call s 'justify 1', justify('The blue sky', 14)
call s 'justify 2', justify('The blue sky', 8)
call s 'justify 3', justify('The blue sky', 9)
call s 'justify 4', justify('The blue sky', 9, '+')
call s 'justify 5', justify('  a  b c   d ', 12, '.')
call s 'justify 6', justify('a b c d', 11, '.')
call s 'justify 7', justify('a b c d', 12, '.')
call s 'justify 8', justify('word', 10, '.')
call s 'justify 9', justify('', 5, '.')
call s 'justify 10', justify('a b', 0)
call s 'justify 11', justify('longword b', 3)
call s 'justify 12', justify('ab cd ef', 6, '.')
call s 'storage', storage()
x = diag(8, 'QUERY USERID')
call s 'its last byte', c2x(right(x, 1))
call s 'its lines', translate(x, '!', '15'x)
x = diag(8, 'QUERY VIRTUAL STORAGE'||'15'x||'QUERY USERID')
call s 'two commands', translate(x, '!', '15'x)
call s 'an unknown one', diag(8, 'ZQNADA')
call s 'capitals', diag(8, 'query userid')
call s 'short', diag(8, 'QUERY USERID', 4)
call s 'none', diag(8, 'QUERY USERID', 0)
call s 'rc 1', translate(diagrc(8, 'QUERY USERID'), '!', '15'x)
call s 'rc 2', translate(diagrc(8, 'ZQNADA'), '!', '15'x)
call s 'rc 3', translate(diagrc(8, 'QUERY USERID', 4), '!', '15'x)
call s 'rc 4', translate(diagrc(8, 'QUERY VIRTUAL 777'), '!', '15'x)
call s 'rc 5', translate(diagrc('08', 'QUERY USERID'), '!', '15'x)
exit
s: say arg(1)': <'arg(2)'>'
return
::requires "cmssystm.cls"
