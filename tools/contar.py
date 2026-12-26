import sys,re
nm={}
for l in open('/home/claude/project/src/wops.h'):
    m=re.match(r'#define O_(\w+)\s+(\d+)',l)
    if m: nm[int(m[2])]=m[1]
B='eq ne lts ltu gts gtu les leu ges geu add sub mul and or xor shl shr shu'.split()
def n(x):
    for b,p in ((400,'jc_'),(384,'jr_'),(352,'c_'),(320,'r_')):
        if x>=b: return p+B[x-b]
    if 288<=x<296: return 'ld%02X'%(x-288+0x28)
    if 296<=x<303: return 'st%02X'%(x-296+0x36)
    return nm.get(x,'%02X'%x)
b={}
def rd(f):
    d={}
    for l in open(f):
        p=l.split(); d[tuple(map(int,p[1:-1]))+((p[0],) if p[0]=='N' else ())]=int(p[-1])
    return d
a=rd(sys.argv[1]); h=rd(sys.argv[2]); d={k:v-h.get(k,0) for k,v in a.items()}
N=d.pop(('N',)); print('N',N)
s={}
for k,v in d.items():
    if len(k)==2: s[k[1]]=s.get(k[1],0)+v
for t,c,m in (('1',{(k,):v for k,v in s.items()},38),('2',{k:v for k,v in d.items() if len(k)==2},60),('3',{k:v for k,v in d.items() if len(k)==3},50)):
    print(t); print('  '.join('%s %.2f'%('+'.join(map(n,k)),100*v/N) for k,v in sorted(c.items(),key=lambda x:-x[1])[:m]))
