/* USERID() is the user of the virtual machine, as CP says it, and does not
   touch the stack or what a command wrote */
queue 'one'
u = userid()
parse value userid() with again .
address command 'CP QUERY USERID' with output stem o.
parse var o.1 cp .
say 'userid:' u
if u == cp & u == again then say 'as CP: yes'; else say 'as CP: no,' cp again
pull line; say 'stack:' line queued()
