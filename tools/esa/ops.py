import re,struct,collections
W='/home/claude/project/'
src=open(W+'cms/wfast.asm').read()
name={int(m[2]):m[1] for m in re.finditer(r'^(\w+)\s+OP\s+(\d+)',src,re.M)}
sy={l.split()[1]:int(l.split()[0],16) for l in open('syms.out') if len(l.split())>1}
wf=sy['WFAST']; M=open('mem.out','rb').read(); g=lambda a:struct.unpack('>H',M[a-0x200000:a-0x200000+2])[0]
P={}
for l in open('prof.out'):
    a,n,x=l.split(); P[int(a,16)]=(int(n),x)
# TAB: relative to WFTAB, L 15,=A(TAB-8)
E=[]
for a in range(wf,wf+0x2000,2):
    if a in P and g(a-2)%4==0 and g(a-2)//4 in name: 
        E.append((a,g(a-2)//4))
# keep the ones in the order of the source
order=[int(m[1]) for m in re.finditer(r'^\w+\s+OP\s+(\d+)',src,re.M)]
ent={}
i=wf
start=wf
pos=start
for op in order:
    a=pos
    while True:
        a+=2
        if g(a-2)==4*op and (g(a)>>8) in (0x48,0x58,0x5a,0xD5): break
        if a>wf+0x2100: raise SystemExit('no %d'%op)
    ent[op]=a; pos=a
T=sum(n for n,_ in P.values())
L=sorted(ent.items(),key=lambda t:t[1]); res=[]
for k,(op,a) in enumerate(L):
    e=L[k+1][1]-2 if k+1<len(L) else wf+0x2100
    c=sum(n for x,(n,_) in P.items() if a<=x<e); res.append((c,P.get(a,(0,))[0],name[op],op))
res.sort(reverse=True); tot=sum(r[1] for r in res)
print('total',T,'ops',tot,'per op',sum(r[0] for r in res)/tot)
for c,n,nm,op in res[:46]: print('%-6s %3d %10d %5.1f%%  instr %5.2f%%  %4.1f each'%(nm,op,n,100*n/tot,100*c/T,c/max(n,1)))
# what each one would take as code of the 370
J={'LD28':8,'LD29':10,'LDA':4,'STA':4,'ST36':8,'ST37':10,'LD2D':9,'LD2C':11,'LD2E':10,'LD2F':11,'ST3A':8,'ST3B':9,'CALL':34,'CALLI':44,'RET0':12,'RET1':14,'MOV':2,'MOV2':1,'MOVV':4,'C16':2,'C32':2,'C64':1,'BR':1,'BRN':3,'BRZ':3,'BRTAB':8,'GG1':3,'GS1':3,'LOOP':4,'SEL1':6,'ATOM':10,'B28':10,'B2D':11,'B2C':12,'COPY':55,'FILL':55}
t=0
for c,n,nm,op in res: t+=n*(J.get(nm) or (3 if nm[0] in 'JK' else 6 if op in range(320,330) or op in range(352,362) else 5 if op in (109,192,193) else 3.5))
print('WFAST now %.0fM; as code of the 370 %.0fM; the rest %.0fM'%(sum(P[a][0] for a in P if wf<=a<wf+0x2100)/1e6,t/1e6,(T-sum(P[a][0] for a in P if wf<=a<wf+0x2100))/1e6))
