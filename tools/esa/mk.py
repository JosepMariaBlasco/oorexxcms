"""mk.py OLD.text OUT.text WSPEC.text: puts in the decks of punch.txt; a new one, after WEXEC"""
import re,sys
e=lambda b:b.decode('cp037')
def decks(C):
    D=[];c=[]
    for x in C:
        c.append(x)
        if x[0]==2 and e(x[1:4])=='END': D.append(c);c=[]
    return D
nm=lambda d:e(d[0][16:24]).strip()
L=[l.rstrip() for l in open('punch.txt',errors='replace')]; L=[l for l in L if re.fullmatch('[0-9A-F]{80}',l)]
N={nm(d):[x for x in d if x[0]==2] for d in decks([bytes.fromhex(a+b) for a,b in zip(L[::2],L[1::2])])}
t=open(sys.argv[1],'rb').read(); O=decks([t[i:i+80] for i in range(0,len(t),80)])
sp=N.pop('WSPEC@@@',None); print(sorted(N)); out=[]; H={nm(d) for d in O}
for d in O:
    out+=N.get(nm(d),d)
    if nm(d)=='WEXEC@@@' and 'WJIT@@@@' in N and 'WJIT@@@@' not in H: out+=N['WJIT@@@@']
miss=set(N)-H-{'WJIT@@@@'}; assert not miss,miss
open(sys.argv[2],'wb').write(b''.join(out))
if sp: open('wspec.obj','wb').write(b''.join(sp))
open(sys.argv[3],'wb').write(open('wspec.obj','rb').read()+b''.join(out)); print(len(out),'cards')
