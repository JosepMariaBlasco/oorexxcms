"""A snapshot: rexx.wasm with its memory as it is after reading rexx.img, which is not needed then.
WASMSNAP=mem.bin wasm rexx.wasm x        (WASM/CMS on Linux, where rexx.img is)
snapshot.py rexx.wasm mem.bin OUT.wasm
And, with functions already translated: run programs with that one and WASMCODE=code.bin, and then
snapshot.py rexx.wasm mem.bin OUT.wasm code.bin"""
import sys
w=open(sys.argv[1],'rb').read(); s=open(sys.argv[2],'rb').read()
h,s=s.split(b'\n',1); pages,have,ngl,*gl=map(int,h.split()); assert len(s)==have and len(gl)==ngl
def leb(b,i):
    v=k=0
    while True:
        c=b[i]; i+=1; v|=(c&127)<<k; k+=7
        if c<128: return v,i
def ul(v):
    o=b''
    while True:
        c=v&127; v>>=7
        if v: o+=bytes([c|128])
        else: return o+bytes([c])
def sl(v):
    if v>=1<<31: v-=1<<32
    o=b''
    while True:
        c=v&127; v>>=7
        if (v==0 and not c&64) or (v==-1 and c&64): return o+bytes([c])
        o+=bytes([c|128])
S=[];i=8
while i<len(w):
    t=w[i]; n,i=leb(w,i+1); S.append([t,w[i:i+n]]); i+=n
def name(b,i): n,i=leb(b,i); return b[i:i+n],i+n
for x in S:
    t,b=x
    if t==2:                                     # the memory: as many pages as it had
        n,i=leb(b,0); o=ul(n)
        for _ in range(n):
            a=i; m,i=name(b,i); f,i=name(b,i); k=b[i]; i+=1
            if k==0: _v,i=leb(b,i)
            elif k==2:
                j=i; fl=b[i]; mn,i=leb(b,i+1); assert mn<=pages
                o+=b[a:j+1]+ul(pages)
                if fl&1: a=i; _v,i=leb(b,i); o+=b[a:i]
                continue
            else: raise SystemExit('an import that is not known')
            o+=b[a:i]
        x[1]=o
    elif t==6:                                   # the globals: all i32
        n,i=leb(b,0); assert n==ngl; o=ul(n)
        for g in gl:
            assert b[i]==0x7F and b[i+2]==0x41; mu=b[i+1]
            while b[i+3]>127: i+=1
            i+=4; assert b[i]==0x0B; i+=1; o+=bytes([0x7F,mu,0x41])+sl(g)+b'\x0b'
        assert i==len(b); x[1]=o
    elif t==7:                                   # _start is resume
        n,i=leb(b,0); e={}
        for _ in range(n): nm,i=name(b,i); k=b[i]; v,i=leb(b,i+1); e[nm]=(k,v)
        e[b'_start']=e.pop(b'resume')
        x[1]=ul(len(e))+b''.join(ul(len(a))+a+bytes([k])+ul(v) for a,(k,v) in e.items())
    elif t==11:                                  # the data: they are in the memory
        n,i=leb(b,0); o=ul(n)                    # but each thread copies one, its own variables
        for _ in range(n):
            assert b[i]==1; k,i=leb(b,i+1); d=b[i:i+k]; i+=k
            keep=k<=1024; print('data segment of',k,'kept' if keep else 'left out')
            o+=b'\x01'+(ul(k)+d if keep else b'\x00')
        x[1]=o
R=[];i=0;G=64                                    # pieces, with no more than G zeros inside
z=bytes(G)
while i<have:
    if s[i:i+4]==z[:4]:
        i+=4
        while i%4096==0 and s[i:i+4096]==bytes(4096) and i<have: i+=4096
        continue
    j=i
    while j<have and s[j:j+G]!=z[:len(s[j:j+G])]: j+=4
    R.append((i,j-i)); i=j
le=lambda v:v.to_bytes(4,'little')
d=bytearray(b''.join(s[a:a+l] for a,l in R)); d[0::4],d[1::4],d[2::4],d[3::4]=d[3::4],d[2::4],d[1::4],d[0::4]
img=ul(13)+b'wasmcms.image'+le(len(R))+b''.join(le(a)+le(l) for a,l in R)+bytes(d)
code=lambda:w[:8]+b''.join(bytes([t])+ul(len(b))+b for t,b in S)
o=code()
if len(sys.argv)>4:                              # each function once, in order
    c=open(sys.argv[4],'rb').read(); F={}; i=0; be=lambda v:v.to_bytes(4,'big'); g=lambda i:int.from_bytes(c[i:i+4],'big')
    while i<len(c):
        a=i; nc,nt,nm=g(i+4),g(i+16),g(i+20); i+=24
        for _ in range(nt): i+=16+12*g(i+12)
        i+=(nm+3&~3)+(nc*2+3&~3); r=c[a+4:i]
        assert F.setdefault(g(a),r)==r
    for x in S:
        if x[0]==10:                             # and what they were, out: only `unreachable`
            b=x[1]; n,i=leb(b,0); y=ul(n)
            for k in range(n):
                l,j=leb(b,i); y+=b'\3\0\0\x0b' if k in F else b[i:j+l]; i=j+l
            print('code',len(b),'to',len(y)); x[1]=y
    o=code()
    t=b'';p=4+8*len(F);q=b''.join(F[k] for k in sorted(F))
    for k in sorted(F): t+=be(k)+be(p); p+=len(F[k])
    b=be(len(F))+t+q; nm=ul(12)+b'wasmcms.code'
    for pad in range(4):                         # words in their places in the file
        x=nm+bytes([pad])+bytes(pad)+b; h=b'\0'+ul(len(x))
        if (len(o)+len(h)+len(nm)+1+pad)%4==0: break
    o+=h+x; print(len(F),'functions translated,',len(b),'bytes')
o+=b'\0'+ul(len(img))+img
open(sys.argv[3],'wb').write(o)
print(len(o),'bytes; memory',len(d),'in',len(R),'pieces; up to %.1f MB'%((R[-1][0]+R[-1][1])/2**20),'pages',pages)
