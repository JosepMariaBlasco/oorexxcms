/* MAKEBUF: the terminal, with lines in two buffers of the stack */
queue "Old one"; "MAKEBUF"; say "makebuf" rc; queue "New one"
say "terminal:" linein(); say queued()
parse pull x; say "stack:" x
say "terminal, one left below:" linein(); say queued()
parse pull x; say "stack:" x; "DROPBUF"; say "dropbuf" rc queued()
