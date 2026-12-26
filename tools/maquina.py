import sys,time,importlib.util
sp=importlib.util.spec_from_file_location('cms','/home/claude/project/tools/vm370/cms.py')
cms=importlib.util.module_from_spec(sp); sp.loader.exec_module(cms)
t=cms.T(); cms.logon(t)
def run(cmd,k):
    t.x('Clear()'); time.sleep(.3); t.send('define storage %dk'%k); time.sleep(1); t.x('Clear()'); t.send('ipl cms'); time.sleep(1.5); t.x('Clear()'); t.send(''); time.sleep(2); t.x('Clear()'); time.sleep(.3)
    t.send(cmd); t0=time.time()
    while time.time()-t0<40:
        time.sleep(.4); s='\n'.join(t.scr())
        if 'ABEND' in s or 'EXCEPTION' in s or 'EXCEEDED' in s or 'INSUFF' in s or 'STORAGE' in s.upper(): r=False; break
        if 'Ready;' in s: r=True; break
        if 'Ready(' in s: r=False; break
    else: r=None
    print(cmd,k,r,'' if r else ' | '.join(l for l in s.split('\n') if l.strip())[:200],flush=True); 
    if r is not True: t.x('PA(1)'); time.sleep(.5)
    return r
for cmd in sys.argv[1:]:
    lo,hi=1024,15360
    while hi-lo>256:
        m=(lo+hi)//2//64*64
        if run(cmd,m): hi=m
        else: lo=m
    print('***',cmd,'necesita una maquina de',hi,'K',flush=True)
t.x('Clear()'); t.send('define storage 15360k'); time.sleep(1); t.x('Clear()'); t.send('ipl cms'); time.sleep(2); t.send(''); time.sleep(1); t.x('Clear()'); t.send('logoff'); time.sleep(1)
