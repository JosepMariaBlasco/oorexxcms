/* how many strings of 100 characters fit */
a = .array~new
do i = 1 to 200000
  a[i] = right(i, 100)
  if i // 250 = 0 then say i
end
