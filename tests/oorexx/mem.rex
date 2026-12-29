/* How much storage a program can have: MEM.REX MAX(MB) */
parse arg max .; if max = '' then max = 40
a = .array~new; b = xrange('00'x, 'ff'x)~copies(4096)
do i = 1 to max
  a[i] = i~right(8) || b~substr(9)
  if i // 10 = 0 then say i 'MB'
end
ok = 1
t = b~substr(9)
do i = 1 to max
  if a[i]~left(8) \= i | a[i]~substr(9) \== t then ok = 0
end
say 'held' max 'MB, all the same:' ok
