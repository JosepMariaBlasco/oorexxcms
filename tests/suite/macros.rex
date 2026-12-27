/* How many macros fit in the macrospace: macros.rex N PROGRAM        */
/* and if they can be saved. results/2026-12-27-suite.txt             */
parse arg n src .
call SysClearRexxMacroSpace
do i = 1 to n
  r = SysAddRexxMacro('macro_'i, src)
  if r \= 0 then leave
end
f = 'macros.img'
say 'added' i - 1 'of' n', the last RC' r
s = SysSaveRexxMacroSpace(f)
say 'save' s', size' stream(f, 'c', 'query size')
say 'clear' SysClearRexxMacroSpace()', load' SysLoadRexxMacroSpace(f)
call SysFileDelete f
