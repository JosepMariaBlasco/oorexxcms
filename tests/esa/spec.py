"""The official tests with what GCC 3.2.3 made, on esa: spec.py OUT WSPEC.text ["HI|LO CALLS"]
OUT, of tests/prepare.sh. WSPEC.text: the TEXT of WSPEC, and after it WASM TEXT. ESA: the program"""
import subprocess,glob,os,re,sys
from concurrent.futures import ThreadPoolExecutor
O,T=sys.argv[1:3]; hi=(sys.argv+['-'])[3]; H=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); E=os.environ.get('ESA','./esa'); os.makedirs('sc',exist_ok=True); js=[(d,j) for d in ('js','eh','tail','thr') for j in sorted(glob.glob(O+'/%s/*/*.json'%d))]
def one(x):
    i,(d,j)=x; f='sc/T%03d'%i
    if not os.path.exists(f): open(f,'w').write(subprocess.run(['python3',H+'/tests/spec2txt.py','-c',j],capture_output=True,text=True).stdout)
    if not os.path.getsize(f): return d,j,0,0,''
    r=subprocess.run([E,'-m','512','-x',f+'=T.SCRIPT',T,'wspec','T','SCRIPT','A']+([] if hi=='-' else hi.split()),capture_output=True,text=True)
    m=re.search(r'(\d+) good, (\d+) bad',r.stdout); a=re.search(r'(\d+) accesses over',r.stderr)
    if not m: return d,j,0,-1,(r.stdout[-300:]+'\n'.join(l for l in r.stderr.split('\n') if 'SVC' not in l))[-900:]
    return d,j,int(m[1]),int(m[2]),a and int(a[1]) or 0
t={};hiac=0
with ThreadPoolExecutor(2) as p:
    for d,j,g,b,x in p.map(one,enumerate(js)):
        if b<0: print('FAILS',j,x)
        else: hiac+=x or 0
        a=t.setdefault(d,[0,0]); a[0]+=g; a[1]+=max(b,0)
print(hi,t,'accesses over 16 MB',hiac)
