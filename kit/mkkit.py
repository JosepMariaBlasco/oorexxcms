"""Makes WASMKIT BIN: a card *WASMKIT n length-of-rexx.img, n cards with the
files, and the files, all in cards of 80. Usage: mkkit.py wasm.text RUN OUT"""
import sys,os,importlib.util
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/'
sp=importlib.util.spec_from_file_location('s',H+'cms/send.py'); s=importlib.util.module_from_spec(sp); sp.loader.exec_module(s)
text,run,out=sys.argv[1:]
F=[('WASM','TEXT',open(text,'rb').read())]
for n in ('hola','hilos','primos','trim'): F.append((n,'WASM',open(H+'examples/%s.wasm'%n,'rb').read()))
F.append(('REXX','WASM',open(run+'/rexx.wasm','rb').read())); img=open(run+'/rexx.img','rb').read(); F.append(('REXX','IMG',img))
for n in ('hola.rex','fich.rex','nombres.rex','dir.rex','ordenes.rex','cps.rex','holaexec.exec'):
    a,b=n.split('.'); F.append((a,b,s.cards(open(H+'tests/oorexx/'+n,encoding='utf-8').read().rstrip('\n').split('\n'))))
F=[(a.upper(),b.upper(),d+b'\0'*(-len(d)%80)) for a,b,d in F]
o=s.cards(['*WASMKIT %d %d'%(len(F),len(img))]+['%-8s %-8s %d'%(a,b,len(d)//80) for a,b,d in F])+b''.join(d for a,b,d in F)
open(out,'wb').write(o); print(len(o),len(o)//80); [print(a,b,len(d)//80) for a,b,d in F]
