import subprocess as S,sys,re,os
from concurrent.futures import ThreadPoolExecutor as T
os.makedirs('/tmp/fz',exist_ok=True); W='/home/claude/project/'
tot=[0,0,0]
def one(i):
    b='/tmp/fz/%d'%i
    try:
        open(b+'.wat','w').write(S.run(['python3',W+'tests/fuzz.py',str(i),'16'],capture_output=True,text=True,check=True).stdout)
        S.run(['wat2wasm',b+'.wat','-o',b+'.wasm'],check=True)
        l=S.run(['/tmp/w',b+'.wasm'],capture_output=True,text=True,timeout=100)
        r=[S.run(['/home/claude/esa/esa','-m',m,'-t',b+'.wasm=F.WASM','/home/claude/esa/wasm14.text','wasm','(HEAT=%s)'%h,'f'],capture_output=True,text=True,timeout=200) for m,h in (('16','1'),('32','1'),('32','0'),('32','3'))]
        hi=int(re.search(r'(\d+) accesses over',r[1].stderr)[1])
        ok=[x.stdout==l.stdout and x.returncode==l.returncode&255 for x in r]
        for x in range(4):
            if not ok[x]: print(i,x,l.stdout[:80],l.stderr[-200:],r[x].stdout[:80],r[x].stderr[-300:])
        ins=[int(re.search(r'(\d+) instr',x.stderr)[1]) for x in r]; tot[0]+=ins[2]; tot[1]+=ins[1]; tot[2]+=ins[3]; return all(ok),hi,len(l.stdout.split())
    except Exception as e: print(i,repr(e)[:300]); return False,0,0
a,b=map(int,sys.argv[1:3])
with T(2) as p: q=list(p.map(one,range(a,b)))
print('equal',sum(x[0] for x in q),'of',len(q),'accesses over 16 MB',sum(x[1] for x in q),'results',sum(x[2] for x in q))
print('instructions: interpreted, all translated, from the 3rd call',tot)
