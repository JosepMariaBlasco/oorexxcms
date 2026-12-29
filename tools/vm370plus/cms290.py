"""Like cms.py, for the EC-mode CMS of VM/370+: logon noipl, DEF STOR, IPL 290. cms290.py [-v] [-m MB] [-t sec] cmd ..."""
import os,sys,time
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','vm370'))
from cms import T,step,show
a=sys.argv[1:]; maxs=90; mb='128'
while a and a[0] in('-t','-m'):
    if a[0]=='-t': maxs=float(a[1])
    else: mb=a[1]
    a=a[2:]
t=T(); t.x('Clear()'); time.sleep(.6); t.send('logon cmsuser cmsuser noipl'); time.sleep(2)
if any('RECONNECTED' in l for l in t.scr()): t.x('PA(1)'); time.sleep(.5)
def boot(v=False):
    for c in ('cp def stor %sm'%mb,'cp link maint 290 290 rr','ipl 290'):
        t.send(c); time.sleep(2)
        if v: show(t.scr())
    t.x('Clear()'); time.sleep(.3); t.send(''); time.sleep(4)
    if v: show(t.scr())
boot('-v' in a); a=[c for c in a if c!='-v']
for o in a:
    if not step(t,o,maxs):
        t.x('Clear()'); time.sleep(.3); t.x('PA(1)'); time.sleep(.5); boot()
t.x('Clear()'); time.sleep(.3); t.send('cp logoff'); time.sleep(1)
