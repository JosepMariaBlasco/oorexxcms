"""Entra en CMS como CMSUSER, da las órdenes que se le pasan y sale (LOGOFF).
Si una sesión anterior quedó a medias, la recupera con IPL CMS (el disco A se conserva).
Uso: python3 -I cms.py [-t segundos por orden] "orden 1" "orden 2" ..."""
import subprocess,sys,time
class T:
    def __init__(s,model='3279-4'):
        s.p=subprocess.Popen(['s3270','-model',model,'127.0.0.1:3270'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
        time.sleep(1.5)
    def x(s,c):
        s.p.stdin.write(c+'\n');s.p.stdin.flush();out=[]
        while True:
            l=s.p.stdout.readline()
            if not l: raise EOFError
            l=l.rstrip('\n')
            if l in('ok','error'): return out[:-1],l
            out.append(l[6:] if l.startswith('data:') else l)
    def scr(s): return [l.rstrip() for l in s.x('Ascii()')[0]]
    def send(s,t):
        s.x('EraseInput()')
        if t: s.x('String("%s")'%t.replace('\\','\\\\').replace('"','\\"'))
        s.x('Enter()')
def show(c):
    print('\n'.join(l for l in c if l.strip() and not l.startswith(' '*55)),flush=True)
def step(t,o,maxs):
    """Una orden, hasta su Ready. Devuelve False si se acaba el tiempo o el programa cae."""
    t.x('Clear()'); time.sleep(.3); t.send(o); t0=time.time()
    while time.time()-t0<maxs:
        time.sleep(.3); c=t.scr(); st=' '.join(c[-2:])
        if 'MORE' in st or 'HOLDING' in st: show(c); t.x('Clear()'); time.sleep(.3); continue
        if any(l.startswith('Ready') for l in c) or any('Unknown CP/CMS' in l or 'Invalid CMS command' in l for l in c): show(c); return True
        if 'VM READ' in st or 'CP READ' in st:
            time.sleep(1); c=t.scr()
            if 'READ' in ' '.join(c[-2:]) and not any(l.startswith('Ready') for l in c): show(c); print('*** se queda en',st.strip()); return False
    show(t.scr()); print('*** tiempo agotado'); return False
def logon(t):
    t.x('Clear()'); time.sleep(.6); t.send('logon cmsuser cmsuser'); time.sleep(2)
    if any('RECONNECTED' in l for l in t.scr()): recover(t)
    else: t.send(''); time.sleep(3)
def recover(t):
    t.x('Clear()'); time.sleep(.3); t.x('PA(1)'); time.sleep(.5); t.send('ipl cms'); time.sleep(2); t.x('Clear()'); t.send(''); time.sleep(3)
if __name__=='__main__':
    a=sys.argv[1:]; maxs=90
    if a and a[0]=='-t': maxs=float(a[1]); a=a[2:]
    t=T(); logon(t)
    for o in a:
        if not step(t,o,maxs): recover(t)
    t.x('Clear()'); time.sleep(.3); t.send('logoff'); time.sleep(1)
