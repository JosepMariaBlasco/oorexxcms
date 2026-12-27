/* SysFileTree: tree.rex SPEC OPTIONS  */
parse arg spec opt; if spec = "" then spec = "*.*"
call time "R"
call SysFileTree spec, "f.", opt
say f.0 "for" spec opt "in" time("E") "seconds"
do i = 1 to min(f.0, 12); say f.i; end
