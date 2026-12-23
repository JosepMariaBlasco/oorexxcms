"""One TEXT with all that WASM needs, also the C library: only VM/370 has it resident.
On VM/370: HEXP (kit/hexp.c) of WMAIN TEXT and of the others in the order of LOAD, then WSPEC, then
GCCLIB TXTLIB Y, and PUNCH HEXP OUT A (NOHEADER. Usage: deck.py punch.txt OUT.text"""
import re,sys
L=[l.rstrip() for l in open(sys.argv[1],errors='replace')]
L=[l for l in L if re.fullmatch('[0-9A-F]{80}',l)]
C=[bytes.fromhex(a+b) for a,b in zip(L[::2],L[1::2])]
print(len(C),'cards')
e=lambda b:b.decode('cp037')
# modules end with END cards
decks=[];cur=[]
i=0
while i<len(C):
    c=C[i]
    if e(c[:3])=='LIB' and c[0]!=2 or e(c[:6])=='PDSLIB': print('lib header at',i,e(c[:12]),c[:16].hex()); break
    cur.append(c)
    if c[0]==2 and e(c[1:4])=='END': decks.append(cur);cur=[]
    i+=1
print(len(decks),'decks',len(cur))
members=[[c for c in d if c[0]==2 and e(c[1:4]) in ('ESD','TXT','RLD','END')] for d in decks[16:]]
print([bytes(c[:12]).hex() for d in decks[16:] for c in d if c[0]!=2][:4], 'left', [e(c[:8]) for c in cur][:3])
def esd(d):
    defs=[];refs=[]
    for c in d:
        if c[0]==2 and e(c[1:4])=='ESD':
            n=int.from_bytes(c[10:12],'big')
            for k in range(0,n,16):
                x=c[16+k:32+k]; ty=x[8]; nm=e(x[:8]).strip()
                (refs if ty in(2,0xA) else defs).append((nm,ty))
    return defs,refs
def need(ds):
    out=list(ds); have=set(); want=[]
    def put(d):
        a,b=esd(d); have.update(n for n,t in a if n); want.extend(n for n,t in b)
    for d in ds: put(d)
    left=list(members)
    while True:
        w=[n for n in want if n not in have]
        if not w: break
        for m in left:
            if any(n==w[0] for n,t in esd(m)[0]): out.append(m); left.remove(m); put(m); break
        else: print('UNRESOLVED',w[0]); have.add(w[0])
    return out
o=need(decks[:15])
print(len(o),'csects',sum(map(len,o)),'cards')
open(sys.argv[2],'wb').write(b''.join(c for d in o for c in d))
