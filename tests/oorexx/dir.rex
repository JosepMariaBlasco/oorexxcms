/* the files of a disk: SysFileTree with a pattern of fileids; erasing  */
/* while going round, and a file still open                            */
say .file~new("/")~list~items "in /"
do i = 1 to 45; n = "ERASE"i "TMP A"
  call lineout n, "x"; call lineout n; end
call SysFileTree "ERASE* TMP A", "f.", "FO"; say f.0 "written, the first" f.1
do i = 1 to f.0 by 2; call SysFileDelete f.i; end
call SysFileTree "ERASE* TMP A", "f.", "FO"; say f.0 "left"
do i = 1 to f.0; if SysFileDelete(f.i) <> 0 then say "?" f.i; end
call SysFileTree "ERASE* TMP A", "f.", "FO"; say f.0 "left"
call lineout "NEW TMP A", "open"
call SysFileTree "NEW TMP A", "f.", "FO"; say f.0 "still open"
call lineout "NEW TMP A"
call SysFileTree "NEW TMP", "f.", "F"; 
say f.0 "closed," word(f.1, 3) "bytes," subword(f.1, 5)
call SysFileTree "new tmp a", "f.", "FO"; say f.0 "in small letters"
call SysFileTree "new tm? *", "f.", "FOI"; say f.0 "with I"
call SysFileDelete "NEW TMP A"
do s over .array~of("*", "*.*", "/*", "/a/*", "new.tmp", "* TMP A X", ,
  "* TMP AA", "* TMP 1", "NO.X TMP A")
  call SysFileTree s, "f.", "BO"; say left('"'s'"', 14) f.0; end
