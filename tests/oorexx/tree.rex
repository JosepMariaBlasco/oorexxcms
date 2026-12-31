/* SysFileTree: tree.rex SPEC OPTIONS; SPEC, in quotes: '* REX A' FO */
parse arg spec opt
if spec~startsWith("'") then parse arg "'" spec "'" opt; opt = opt~strip
if spec = "" then spec = "* * A"
call time "R"
call SysFileTree spec, "f.", opt
say f.0 "for" spec opt "in" time("E") "seconds"
do i = 1 to min(f.0, 12); say f.i; end
