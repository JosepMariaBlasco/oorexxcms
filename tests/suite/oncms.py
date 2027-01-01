"""The groups on VM/370: CMSPY=cms.py oncms.py OUT OPTIONS g001 g002...     OPTIONS: "" or MEM=n; results in OUT/cms
Before: cards.py OUT/cards OUT/files/*, and on the disk A, as they are (send.py -b), OOTEST FRM, OOREXXU CLS, FILEUTIL CLS and
the ZT* CLS; as text, the REX of OUT/files; ZQCMD EXEC (zqcmd.exec, for tocms.py); and ECHO, SET, SLEEP and TYPE EXEC, which only do EXIT 127: those are commands
of CP, and the suite thinks of a shell (ECHO takes the terminal)."""
import subprocess,sys,re,time,os     # then: compare.py OUT, and why.py OUT
S,opt=sys.argv[1:3]; D=S+'/cms'; gs=sys.argv[3:]; C=os.environ['CMSPY']; H=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); os.makedirs(D,exist_ok=True)
run=lambda *a:subprocess.run(['python3','-I',C,'-t','900',*a],capture_output=True,text=True,errors='replace').stdout
B=12
old=[]
run('purge reader all')
for i in range(0,len(gs),B):
    b=gs[i:i+B]; subprocess.run(['python3','-I',H+'/cms/send.py','-b']+[S+'/cards/%s.tst'%g for g in b])
    o=run(*['erase %s tst a'%g for g in old],*['readcard %s tst a'%g for g in b],*['wasm (%s tst frm cls) rexx %s.tst'%(opt,g) for g in b]); old=b
    for p in re.split(r'(?m)^(?=wasm \()',o)[1:]:
        g=re.search(r'rexx (g\d+)\.tst',p)[1]; open(D+'/%s.txt'%g,'w').write(p)
        print(time.strftime('%H:%M:%S'),g,' '.join(re.findall(r'(?:Tests ran|Failures|Errors):\s+\d+|Trap.*|DMS\S+ .*|\*\*\*.*|Ready.*',p)),flush=True)
run(*['erase %s tst a'%g for g in old])
