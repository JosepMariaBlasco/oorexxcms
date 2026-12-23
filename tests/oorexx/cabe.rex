/* how many strings of 100 characters fit in an array: ends in Error 5 */
a = .array~new
do i = 1 to 400000
  a[i] = right(i, 100)
  if i // 5000 = 0 then say i
end
