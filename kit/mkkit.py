"""Makes WASMKIT BIN: a card *WASMKIT n, n cards with the
files, and the files, all in cards of 80. RUN: where rexx.wasm is, a snapshot. Usage: mkkit.py wasm.text RUN OUT [no-cps]
no-cps: without REXXCPS, which is not ours and says no licence: for what is given to others"""
import sys,os,importlib.util
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/'
sp=importlib.util.spec_from_file_location('s',H+'cms/send.py'); s=importlib.util.module_from_spec(sp); sp.loader.exec_module(s)
text,run,out=sys.argv[1:4]
F=[('WASM','TEXT',open(text,'rb').read())]
for n in ('hola','hilos','primos'): F.append((n,'WASM',open(H+'examples/%s.wasm'%n,'rb').read()))
F.append(('REXX','WASM',open(run+'/rexx.wasm','rb').read()))
for n in ('hola.rex','fich.rex','nombres.rex','dir.rex','ordenes.rex','reloj.rex','cps.rex','holaexec.exec'):
    if n=='cps.rex' and sys.argv[4:]==['no-cps']: continue
    a,b=n.split('.'); F.append((a,b,s.cards(open(H+'tests/oorexx/'+n,encoding='utf-8').read().rstrip('\n').split('\n'))))
F.append(('OOREXX','EXEC',s.cards(open(H+'kit/oorexx.exec').read().rstrip('\n').split('\n'))))
F=[(a.upper(),b.upper(),d+b'\0'*(-len(d)%80)) for a,b,d in F]
o=s.cards(['*WASMKIT %d'%len(F)]+['%-8s %-8s %d'%(a,b,len(d)//80) for a,b,d in F])+b''.join(d for a,b,d in F)
open(out,'wb').write(o); print(len(o),len(o)//80); [print(a,b,len(d)//80) for a,b,d in F]
