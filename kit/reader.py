"""For Hercules without a socket reader (Windows): puts before a file of cards the one which says for whom it is.
Usage: reader.py USER WASMKIT.BIN WASMKIT.RDR   or an EXEC, which goes to EBCDIC. In the console of Hercules:
  devinit 00c io/WASMKIT.RDR ebcdic eof
  /start 00c                                    only the first time; then, the other files the same
In CMS, as USER: READCARD WASMKIT BIN A, READCARD CMS15 EXEC A, and CMS15. Tried with SDL Hercules 4.9.1."""
import sys,os,importlib.util
H=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/'
sp=importlib.util.spec_from_file_location('s',H+'cms/send.py'); s=importlib.util.module_from_spec(sp); sp.loader.exec_module(s)
user,a,b=sys.argv[1:]; d=open(a,'rb').read()
if a.lower().endswith('.exec'): d=s.cards(d.decode('utf-8').rstrip('\n').split('\n'))
assert len(d)%80==0
open(b,'wb').write(s.cards(['USERID  '+user])+d)
