/* The stack between ooRexx, the EXECs and the commands of CMS */
'EXEC PUTSTK'; say 'an EXEC left' queued()
do queued(); pull l; say '['l']'; end
'LISTFILE HELLO * A (STACK'; say 'LISTFILE left' queued()
do queued(); pull fn ft fm; say fn'.'ft; end
queue 'one two'; queue 'three'
'EXEC GETSTK'; say 'after the EXEC' queued()
/* the answers of a command: COPYFILE asks for its specifications */
queue '1-3 1'
'COPYFILE HELLO REX A NEW REX A (SPECS NOPROMPT'; say 'rc' rc
'TYPE NEW REX A'; 'ERASE NEW REX A'
address command 'EXEC GETSTK' with input using (.array~of('a b', 'c'))
