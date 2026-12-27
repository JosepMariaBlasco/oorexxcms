# commands with answers, without IPL
import sys,time,importlib.util
sp=importlib.util.spec_from_file_location('cms','/home/claude/project/tools/vm370/cms.py')
cms=importlib.util.module_from_spec(sp); sp.loader.exec_module(cms)
t=cms.T(); cms.logon(t); cms.recover(t)
for o in sys.argv[1:]:
    o,*ans=o.split('|'); t.x('Clear()'); time.sleep(.3); t.send(o); t0=time.time()
    while time.time()-t0<60:
        time.sleep(.4); c=t.scr(); st=' '.join(c[-2:])
        if 'MORE' in st or 'HOLDING' in st: cms.show(c); t.x('Clear()'); time.sleep(.3); continue
        if any(l.startswith('Ready') for l in c) or any('Invalid CMS' in l for l in c): cms.show(c); break
        if 'READ' in st:
            time.sleep(.6)
            if ans: t.send(ans.pop(0)); time.sleep(.5)
            else: cms.show(t.scr()); break
t.x('Clear()'); t.send('logoff'); time.sleep(1)
