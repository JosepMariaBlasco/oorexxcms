#!/usr/bin/env python3
"""Mete ficheros en la lectora del VM/370 (puerto 3505), para CMSUSER; en CMS, READCARD.
Texto: a EBCDIC 1047, en tarjetas de 80. Con -b, binario: tal cual, relleno de ceros.
Uso: enviar.py [-b] fichero ... """
import socket,sys,time
T=bytearray(bytes(range(256)).decode('latin-1').encode('cp037'))
for c,e in zip('[]^¬Ý¨',(0xAD,0xBD,0x5F,0xB0,0xBA,0xBB)): T[ord(c)]=e
def cards(s): return b''.join(l.encode('latin-1','replace').translate(T).ljust(80,b'\x40')[:80] for l in s)
def send(name,binary=False,wait=None):
    d=open(name,'rb').read()
    if binary: d+=b'\0'*(-len(d)%80)
    else:
        try: t=d.decode('utf-8')
        except UnicodeDecodeError: t=d.decode('latin-1')
        ls=t.rstrip('\n').split('\n'); bad=[i+1 for i,l in enumerate(ls) if len(l)>80]
        if bad: sys.exit('%s: líneas de más de 80: %s'%(name,bad[:5]))
        d=cards(ls)
    s=socket.create_connection(('127.0.0.1',3505)); s.sendall(cards(['USERID  CMSUSER'])+d); s.close()
    time.sleep(wait if wait is not None else .7+len(d)/200000)
if __name__=='__main__':
    a=sys.argv[1:]; b=a[:1]==['-b']
    for f in a[b:]: send(f,b)
