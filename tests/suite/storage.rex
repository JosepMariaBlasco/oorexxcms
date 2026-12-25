/* out of storage, trapped, and out of storage again */
a = .nil
signal on syntax name first
do forever; a = .link~new(a, 0); end
first:
say 'first' condition('o')~code
do k = 1 to 30
  call more
  say k
end
say 'end'
exit
more: procedure expose a
  signal on syntax name trapped
  do forever; a = .link~new(a, 0); end
trapped:
  return
::class link
::method init; expose n v; use arg n, v
