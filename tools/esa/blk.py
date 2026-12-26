import re,sys
sy={l.split()[1]:int(l.split()[0],16) for l in open('syms.out') if len(l.split())>1}; wf=sy['WFAST']
P={int(l.split()[0],16):(int(l.split()[1]),l.split()[2]) for l in open('prof.out')}
ln=lambda x:2 if int(x[:2],16)<0x40 else 4 if int(x[:2],16)<0xC0 else 6
R=[];cur=None
for a in sorted(P):
    n,x=P[a]
    if not wf<=a<wf+0x2300: continue
    if cur and cur[1]==a and abs(cur[2]-n)<=n*.02: cur[1]=a+ln(x); cur[3]+=1
    else: cur=[a,a+ln(x),n,1,x]; R.append(cur)
R.sort(key=lambda r:-r[2]*r[3])
for r in R[:int(sys.argv[1])]: print('%04X-%04X %9d x%3d = %5.1fM  %s'%(r[0]-wf,r[1]-wf,r[2],r[3],r[2]*r[3]/1e6,r[4]))
