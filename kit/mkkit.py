"""Makes WASMKIT BIN: a card *WASMKIT n, n cards with the
files, and the files, all in cards of 80. RUN: where rexx.wasm is, a snapshot. Usage: mkkit.py wasm.text RUN OUT"""
import sys,os,importlib.util
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/'
sp=importlib.util.spec_from_file_location('s',H+'cms/send.py'); s=importlib.util.module_from_spec(sp); sp.loader.exec_module(s)
text,run,out=sys.argv[1:4]
F=[('WASM','TEXT',open(text,'rb').read())]
for n in ('hello','threads','primes'): F.append((n,'WASM',open(H+'examples/%s.wasm'%n,'rb').read()))
F.append(('REXX','WASM',open(run+'/rexx.wasm','rb').read()))
for n in ('hello.rex','files.rex','names.rex','dir.rex','commands.rex','clock.rex','cps.rex','hiexec.exec'):
    a,b=n.split('.'); F.append((a,b,s.cards(open(H+'tests/oorexx/'+n,encoding='utf-8').read().rstrip('\n').split('\n'))))
for a,b in (('cmssystm','cls'),('cmstest','rex')):
    F.append((a,b,s.cards(open(H+'cmssystm/%s.%s'%(a,b)).read().rstrip('\n').split('\n'))))
F.append(('OOREXX','EXEC',s.cards(open(H+'kit/oorexx.exec').read().rstrip('\n').split('\n'))))
F=[(a.upper(),b.upper(),d+b'\0'*(-len(d)%80)) for a,b,d in F]
o=s.cards(['*WASMKIT %d'%len(F)]+['%-8s %-8s %d'%(a,b,len(d)//80) for a,b,d in F])+b''.join(d for a,b,d in F)
open(out,'wb').write(o); print(len(o),len(o)//80); [print(a,b,len(d)//80) for a,b,d in F]
