/* does the clock go back, or jump? */
call time 'r'; p=0; back=0; jump=0
do i=1 to 20000 until t>5
  t=time('e'); d=t-p
  if d<0 then do; back+=1; if back<4 then say 'back' p t; end
  if d>0.3 then do; jump+=1; if jump<4 then say 'jump' p t; end
  p=t
end
say i 'back' back 'jump' jump
