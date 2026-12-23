/* directories: File~list, erasing while going round, a file still open */
say .file~new("/a")~list~items "in /a;" .file~new("/")~list~items "in /"
do i = 1 to 45; n = "borra"i".tmp"
  call lineout n, "x"; call lineout n; end
call SysFileTree "borra*.tmp", "f.", "FO"; say f.0 "written"
do i = 1 to f.0 by 2; call SysFileDelete f.i; end
call SysFileTree "borra*.tmp", "f.", "FO"; say f.0 "left"
do i = 1 to f.0; if SysFileDelete(f.i) <> 0 then say "?" f.i; end
call SysFileTree "borra*.tmp", "f.", "FO"; say f.0 "left"
call lineout "nuevo.tmp", "open"
call SysFileTree "nuevo.tmp", "f.", "FO"; say f.0 "still open"
call lineout "nuevo.tmp"
call SysFileTree "nuevo.tmp", "f.", "F"; say f.0 "closed," word(f.1, 3) "bytes"
call SysFileDelete "nuevo.tmp"
say .file~new("Hola.Rex")~exists .file~isCaseSensitive
