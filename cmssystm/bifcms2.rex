/* BIFCMS2 EXEC: where JUSTIFY puts the blanks that are left over.  For   */
/* each number of gaps, the width of each one, with 1, 2, 3... to spare.  */
do gaps = 2 to 9
  text = 'a'copies(' a', gaps)
  line = ''
  do more = 1 to gaps - 1
    j = translate(justify(text, length(text) + more, '.'), ' ', 'a')
    w = ''
    do k = 1 to gaps; w = w || length(word(j, k)); end
    line = line w
  end
  say gaps':'line
end
say 'end'
::requires "cmssystm.cls"
