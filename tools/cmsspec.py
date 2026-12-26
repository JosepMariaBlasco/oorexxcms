import subprocess,sys,os,glob,json,re
sys.argv=['x','-b'] ; H='/home/claude/'
sys.path.insert(0,H+'project/cms'); 
import importlib.util
sp=importlib.util.spec_from_file_location('snd',H+'project/cms/send.py'); snd=importlib.util.module_from_spec(sp); sp.loader.exec_module(snd)
sp=importlib.util.spec_from_file_location('cms',H+'project/tools/vm370/cms.py'); cms=importlib.util.module_from_spec(sp); sp.loader.exec_module(cms)
os.makedirs('/tmp/sc',exist_ok=True)
js=[]
for d in ('js','eh','tail','thr'):
    for j in sorted(glob.glob(H+'spec/out/%s/*/*.json'%d)): js.append((d,j))
subprocess.run(['python3',H+'project/cms/cards.py','/tmp/sc',H+'project/tests/wspec.c'],check=True)
snd.send('/tmp/sc/wspec.c')
t=cms.T(); cms.logon(t)
O="w64 wfloat wload wcomp wmem winst wexec wcode watom wsched wfile wcmd wasi wfast"
for o in ("readcard wspec c a","gcc wspec (csect cms parm o1","global txtlib gccres","load wspec "+O,"genmod wspec","erase wspec text a"): cms.step(t,o,200)
for i,(d,j) in enumerate(js):
    n='T%03d'%i; f='/tmp/sc/'+n
    r=subprocess.run(['python3',H+'project/tests/spec2txt.py','-c',j],capture_output=True,text=True)
    open(f,'w').write(r.stdout)
    if not r.stdout.strip(): continue
    print('##',d,os.path.basename(j)[:-5],flush=True)
    snd.send(f)
    cms.step(t,'readcard %s script a'%n,120); cms.step(t,'wspec %s script a'%n,400); cms.step(t,'erase %s script a'%n,60)
t.x('Clear()'); t.send('logoff'); 
