"""Names for the lines BT f123 of an interpreter with traps.diff: names.py REXX_WITH_NAMES < errors   (WORKDIR/build/bin/rexx, not stripped;
38 is how many functions rexx.wasm imports: look, if they change)"""
import sys,re
b=open(sys.argv[1],'rb').read()
def leb(i):
    v=s=0
    while 1:
        c=b[i];i+=1;v|=(c&127)<<s;s+=7
        if c<128:return v,i
i=8;N={}
while i<len(b):
    k=b[i];n,j=leb(i+1);e=j+n
    if k==0:
        l,j=leb(j)
        if b[j:j+l]==b'name':
            j+=l
            while j<e:
                t=b[j];m,j=leb(j+1);q=j+m
                if t==1:
                    c,j=leb(j)
                    for _ in range(c):
                        x,j=leb(j);l,j=leb(j);N[x]=b[j:j+l].decode();j+=l
                j=q
    i=e
import subprocess
for L in sys.stdin:
    m=re.match(r'BT f(\d+)(.*)',L)
    print('  %s %s'%(N.get(int(m[1])+38,m[1]),m[2]) if m else L.rstrip())
