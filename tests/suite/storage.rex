/* keeps nearly all, and asks again and again near the end */
parse arg n .
keep = .array~new
signal on syntax name first
a = .nil
do i = 1; a = .link~new(a, i); end
first:
say 'first' condition('o')~code
do k = 1 to n
  call more
end
say 'end'; exit
more: procedure expose a k
  signal on syntax name again
  do forever; a = .link~new(a, 0); end
again:
  if k < 6 | k // 10 = 0 then say k condition('o')~code
  return
::class link
::method init; expose n v; use arg n, v
