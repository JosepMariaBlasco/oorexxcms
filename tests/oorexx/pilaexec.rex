/* The stack between ooRexx, the EXECs and the commands of CMS */
'EXEC APILA'; say 'an EXEC left' queued()
do queued(); pull l; say '['l']'; end
'LISTFILE HOLA * A (STACK'; say 'LISTFILE left' queued()
do queued(); pull fn ft fm; say fn'.'ft; end
queue 'uno dos'; queue 'tres'
'EXEC DESAPILA'; say 'after the EXEC' queued()
/* the answers of a command: COPYFILE asks for its specifications */
queue '1-3 1'
'COPYFILE HOLA REX A NUEVO REX A (SPECS NOPROMPT'; say 'rc' rc
'TYPE NUEVO REX A'; 'ERASE NUEVO REX A'
address command 'EXEC DESAPILA' with input using (.array~of('a b', 'c'))
