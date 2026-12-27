q = .array~new
q~append("CP QUERY VIRTUAL"); q~append("CP QUERY USERID")
q~append("CP QUERY TIME"); q~append("CP QUERY CPLEVEL")
q~append("CP QUERY FILES"); q~append("CP QUERY RDR ALL")
q~append("CP QUERY SET"); q~append("CP QUERY NAMES")
q~append("CP QUERY VIRTUAL STORAGE"); q~append("CP QUERY VIRTUAL 191")
q~append("QUERY DISK A"); q~append("QUERY DISK *")
q~append("QUERY SEARCH"); q~append("QUERY CMSLEVEL")
q~append("LISTFILE * REX A (LABEL"); q~append("LISTFILE * REX A (DATE")
q~append("LISTFILE HELLO REX A (ALLOC"); q~append("LISTFILE NONE NONE A")
q~append("QUERY FILEDEF"); q~append("IDENTIFY")
q~append("SENTRIES"); q~append("MAKEBUF"); q~append("DROPBUF")
do c over q
  o = .array~new
  address cms c with output using (o)
  say "==" c "-> rc" rc "," o~items "lines"
  do l over o; say "|"l"|"; end
end
