/* directories: File~list, erasing while going round, a file still open */
say .file~new("/a")~list~items "in /a;" .file~new("/")~list~items "in /"
do i = 1 to 45; n = "erase"i".tmp"
  call lineout n, "x"; call lineout n; end
call SysFileTree "erase*.tmp", "f.", "FO"; say f.0 "written"
do i = 1 to f.0 by 2; call SysFileDelete f.i; end
call SysFileTree "erase*.tmp", "f.", "FO"; say f.0 "left"
do i = 1 to f.0; if SysFileDelete(f.i) <> 0 then say "?" f.i; end
call SysFileTree "erase*.tmp", "f.", "FO"; say f.0 "left"
call lineout "new.tmp", "open"
call SysFileTree "new.tmp", "f.", "FO"; say f.0 "still open"
call lineout "new.tmp"
call SysFileTree "new.tmp", "f.", "F"; say f.0 "closed," word(f.1, 3) "bytes"
call SysFileDelete "new.tmp"
say .file~new("Hello.Rex")~exists .file~isCaseSensitive
