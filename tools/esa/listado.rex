f = 'WFAST LISTING A'; p = ''; q = ''; on = 0
do while lines(f) > 0
  l = linein(f)
  if pos('DIAGNOSTICS', l) > 0 then on = 1
  if on then say left(strip(l), 78)
  else if pos('ERROR ***', l) > 0 then do
    say left(strip(q), 78); say left(strip(p), 78)
  end
  q = p; p = l
end
