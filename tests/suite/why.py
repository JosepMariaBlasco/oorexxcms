"""Why each test failed, as far as its message says: why.py OUT [cms|lin]     Counts, and one line for each of the others"""
import re,sys,os
O,D=sys.argv[1],(sys.argv+['cms'])[2]; C={}; rest=[]
RULE=[('storage',r'SYNTAX 5\.0 raised'),('no shell, no other rexx',r'code -3|Actual: -3|OUT\.[01]"|raises (ERROR|FAILURE)|"exit 1"|error -3 98|FAILURE -3|'
  r'Expected: ERROR Actual: FAILURE|Expected: sh Actual|NULL\.1|did not return a result|SYNTAX 42\.3 Actual: Not raised'),('a library that is not here',r'rxsock')]
for l in open(O+'/index.txt'):
    g,n=l.split(); p='%s/%s/%s.txt'%(O,D,g)
    if not os.path.exists(p): continue
    for b in re.split(r'(?m)^\[(?=failure\]|error\])',open(p,errors='replace').read())[1:]:
        b=re.split(r'(?m)^Interpreter:|^={5}|^Test execution:',b)[0]; s=' '.join(b.split()); t=re.search(r'Test: (\S+)',s)
        w=next((w for w,r in RULE if re.search(r,s)),None)
        if w: C[w]=C.get(w,0)+1
        else: rest.append((g,n,t and t[1],re.sub(r'^.*?(?=Failed:|Event:)','',s)[:200]))
print(C,'others',len(rest)); [print(*r) for r in rest]
