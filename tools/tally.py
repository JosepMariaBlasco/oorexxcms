import re,os,sys
def I(s): return {l.split()[1]:l.split()[0] for l in open(s+'/index.txt')}
def load(p):
    if not os.path.exists(p): return None
    t=open(p,errors='replace').read(); m=[re.search(k+r':\s+(\d+)',t) for k in('Tests ran','Failures','Errors')]
    s={x for b in re.split(r'(?m)^\[(?=failure|error)',t)[1:] for x in re.findall(r'Test:\s+(\S+)',b)[:1]}
    return tuple(int(x[1]) for x in m)+(s,) if all(m) else None
r=[]
for a in sys.argv[1:]:
    s,d=a.split(':'); x={n:load(f'{d}/{g}.txt') for n,g in I(s).items()}; r.append(x); k=[v for v in x.values() if v]
    print(a,len(k),'no failures',sum(v[1]+v[2]==0 for v in k),'tests',sum(v[0] for v in k),'failures+errors',sum(v[1]+v[2] for v in k),'without',[n for n in x if not x[n]])
a,b=r
for n in b:
    if a.get(n)!=b[n]: x,y=a.get(n),b[n]; print(' ',n,x and x[:3],y and y[:3],'only 1',sorted((x[3] if x else set())-(y[3] if y else set()))[:8],'only 2',sorted((y[3] if y else set())-(x[3] if x else set()))[:8])
