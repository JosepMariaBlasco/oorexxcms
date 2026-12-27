push "MINE"                          -- a line of the user, that must stay
q = .array~new
q~append("QUERY DISK A (STACK LIFO"); q~append("QUERY DISK * (STACK LIFO")
q~append("QUERY SEARCH (STACK LIFO"); q~append("QUERY CMSLEVEL (STACK LIFO")
q~append("LISTFILE HELLO REX A (LABEL STACK LIFO")
q~append("LISTFILE HELLO * A (LABEL STACK LIFO")
q~append("LISTFILE HELLO * * (LABEL STACK LIFO")
q~append("LISTFILE NONE NONE A (LABEL STACK LIFO")
q~append("QUERY DISK Q (STACK LIFO")
q~append("IDENTIFY (STACK LIFO")
q~append("IDENTIFY (LIFO"); q~append("GLOBALV LIST")
q~append("GLOBALV SELECT ZQ SET A one two")
q~append("GLOBALV SELECT ZQ STACK A")
q~append("GLOBALV SELECT ZQ LIST")
q~append("CP SPOOL PUNCH TO *"); q~append("PUNCH HELLO REX A")
q~append("CP SPOOL PUNCH OFF CLOSE"); q~append("CP QUERY RDR ALL")
q~append("CP QUERY FILES"); q~append("CP QUERY PUNCH")
q~append("CP QUERY VIRTUAL 00D"); q~append("CP QUERY PUN ALL")
q~append("READCARD ZQNEW DATA A"); q~append("LISTFILE ZQNEW DATA A (L")
q~append("ERASE ZQNEW DATA A"); q~append("ERASE ZQNEW DATA A")
q~append("STATEW HELLO REX A"); q~append("STATE HELLO REX S")
q~append("CP MSG * hello"); q~append("CP QUERY ZQNONE")
q~append("CP DISPLAY PSW"); q~append("CP INDICATE LOAD")
q~append("CP INDICATE USER"); q~append("RELEASE G"); q~append("QUERY SEARCH")
q~append("ACCESS 195 G"); q~append("ACCESS 777 H")
q~append("SENDFILE HELLO REX A TO *"); q~append("SENDFILE HELLO REX A CMSUSER")
q~append("NAMEFIND"); q~append("CP QUERY RDR ALL")
do c over q
  b = queued(); o = .array~new; s = .array~new
  address command c with output using (o) error using (o)
  r = rc; do queued() - b; parse pull l; s~append(l); end
  say "==" c "-> rc" r "console" o~items "stack" s~items
  do l over o; say "C|"l"|"; end
  do l over s; say "S|"l"|"; end
end
parse pull l; say "left:" l
