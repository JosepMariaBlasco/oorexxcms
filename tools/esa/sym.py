import bisect,collections,sys
sy=sorted((int(l.split()[0],16),(l.split()+['?'])[1]) for l in open('syms.out')); A=[a for a,_ in sy]
c=collections.Counter(); t=0
for l in open('prof.out'):
    a,n,_=l.split(); a=int(a,16); n=int(n); t+=n
    c['(code of the 370)' if a>A[-1]+0x3000 or a<0x200000 else sy[bisect.bisect_right(A,a)-1][1]]+=n
print('%.0fM'%(t/1e6),' '.join('%s %.1f%%'%(k,100*v/t) for k,v in c.most_common(int(sys.argv[1]))))
