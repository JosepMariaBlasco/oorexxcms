"""The one TEXT again, with a few CSECTs that have changed: newtext.py OLD.text punch.txt OUT.text
punch.txt: HEXP OUT (kit/hexp.c) of the TEXT of those which changed."""
import re,sys
e=lambda b:b.decode('cp037')
def decks(C):
    o=[];c=[]
    for x in C:
        if x[0]!=2 or e(x[1:4]) not in ('ESD','TXT','RLD','END'): continue
        c.append(x)
        if e(x[1:4])=='END': o.append(c);c=[]
    return o
L=[l.rstrip() for l in open(sys.argv[2],errors='replace')]; L=[l for l in L if re.fullmatch('[0-9A-F]{80}',l)]
new=decks([bytes.fromhex(a+b) for a,b in zip(L[::2],L[1::2])])
t=open(sys.argv[1],'rb').read(); old=decks([t[i:i+80] for i in range(0,len(t),80)])
name=lambda d:e(d[0][16:24]).strip()
N={name(d):d for d in new}; print('new:',{k:len(v) for k,v in N.items()})
out=[N.pop(name(d),d) for d in old]; assert N=={},N.keys()
D=set();R=set()
for d in out:
    for c in d:
        if e(c[1:4])=='ESD':
            for k in range(0,int.from_bytes(c[10:12],'big'),16): (R if c[24+k] in (2,10) else D).add(e(c[16+k:24+k]).strip())
assert not R-D,R-D
b=b''.join(c for d in out for c in d); open(sys.argv[3],'wb').write(b); print(len(b)//80,'cards')
