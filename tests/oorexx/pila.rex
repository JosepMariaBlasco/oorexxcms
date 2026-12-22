/* The queue of ooRexx is the program stack of CMS */
say 'at the start' queued()
queue 'Uno Mixto'; queue 'dos  '; queue ''; push 'primero'
say queued() .stdque~queued
do while queued() > 0; parse pull l; say '['l']'; end
queue 'camión, ñandú'; parse pull l; say l (l == 'camión, ñandú')
signal on syntax name long
queue copies('x', 131)
say 'not here'
long: say 'too long:' condition('o')~message
signal on syntax name char
queue 'x' || '20AC'x
say 'not here'
char: say 'not in EBCDIC:' condition('o')~message queued()
/* a queue with a name is still of ooRexx */
q = rxqueue('Create', 'OTRA'); o = rxqueue('Set', q)
queue copies('y', 500); parse pull l; say q length(l)
call rxqueue 'Set', o; call rxqueue 'Delete', q
q = .rexxQueue~new; q~queue('por la clase'); say q~get '-' q~pull; q~queue('x')
q~empty; say q~queued
