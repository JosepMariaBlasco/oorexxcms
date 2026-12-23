/* the stack and the terminal */
queue "Stack one"; push "Stack zero"
say "LINES" lines() "CHARS" chars() "QUEUED" queued()
say "terminal:" linein()
say "terminal:" linein()
parse pull x; say "stack:" x; parse pull x; say "stack:" x
parse pull x; say "empty stack, so terminal:" x
address command "CP NADA"; say rc; address cp "Q T"; say rc
