/* do 30,000 strings of 100 characters fit in an array? Below the     */
/* 16 MB, 15,250 and Error 5; over them, all, if the machine has 32   */
a = .array~new
do i = 1 to 30000
  a[i] = right(i, 100)
  if i // 5000 = 0 then say i
end
say 'All of them fit'
