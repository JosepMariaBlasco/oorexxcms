"""What each group gave on CMS, and where it is not the same as on Linux: compare.py OUT"""
import re,os,sys
def load(p):
    t=open(p,errors='replace').read(); s=set(); n=re.search(r'Tests ran:\s+(\d+)',t); a=re.search(r'Assertions:\s+(\d+)',t)
    for b in re.split(r'(?m)^\[(?=failure|error)',t)[1:]:
        m=re.search(r'Test:\s+(\S+)',b); s|={m[1]} if m else set()
    f=re.search(r'Failures:\s+(\d+)',t); e=re.search(r'Errors:\s+(\d+)',t)
    return (int(n[1]),int(a[1]) if a else 0,int(f[1]),int(e[1]),s) if n and f and e else None
os.chdir(sys.argv[1]); I=[l.split() for l in open('index.txt')]; T=[0]*4; good=bad=0; no=[]; only=[]
for g,n in I:
    p='cms/%s.txt'%g
    if not os.path.exists(p): no.append((g,n,'not run')); continue
    c=load(p); l=load('lin/%s.txt'%g)
    if not c: no.append((g,n,re.findall(r'Trap.*|\*\*\*.*',open(p).read()))); continue
    T=[x+y for x,y in zip(T,c)]
    if c[2]+c[3]: bad+=1
    else: good+=1
    if l and (c[4]!=l[4] or c[:2]!=l[:2]): only.append((g,n,'cms',c[:4],'linux',l[:4],'only cms',sorted(c[4]-l[4])[:9],'only linux',sorted(l[4]-c[4])[:9]))
print(good,'good',bad,'with failures; tests, assertions, failures, errors',T); print('NO RESULT'); [print(*x) for x in no]; print('DIFFERENT'); [print(*x) for x in only]
