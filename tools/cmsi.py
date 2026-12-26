"""Como cms.py, con respuestas: cmsi.py "orden|respuesta 1|respuesta 2" ...
Contesta a cada VM READ con la siguiente. Uso: python3 -I cmsi.py ..."""
import sys,time,importlib.util
sp=importlib.util.spec_from_file_location('cms','/home/claude/project/tools/vm370/cms.py')
cms=importlib.util.module_from_spec(sp); sp.loader.exec_module(cms)
def step(t,o,maxs=150):
    o,*ans=o.split('|'); t.x('Clear()'); time.sleep(.3); t.send(o); t0=time.time()
    while time.time()-t0<maxs:
        time.sleep(.4); c=t.scr(); st=' '.join(c[-2:])
        if 'MORE' in st or 'HOLDING' in st: cms.show(c); t.x('Clear()'); time.sleep(.3); continue
        if any(l.startswith('Ready') for l in c): cms.show(c); return True
        if 'READ' in st:
            time.sleep(.6); c=t.scr()
            if 'READ' not in ' '.join(c[-2:]) or any(l.startswith('Ready') for l in c): continue
            if not ans: cms.show(c); print('*** espera respuesta'); return False
            t.send(ans.pop(0)); time.sleep(.5)
    cms.show(t.scr()); print('*** tiempo agotado'); return False
t=cms.T(); cms.logon(t)
for o in sys.argv[1:]:
    if not step(t,o): cms.recover(t)
t.x('Clear()'); time.sleep(.3); t.send('logoff'); time.sleep(1)
