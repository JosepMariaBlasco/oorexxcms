"""The test suite of ooRexx (test/trunk, exported with svn) for a system with names of eight letters:
prep.py TESTTRUNK OUT      makes OUT/files: g001.tst..., with the framework, and OUT/index.txt: name, group.
What changes, always with the same number of lines before: the names of the files in ::requires; no rxregexp, a library which only
looks for files; the directory of the framework; CMS is one more host which is neither Unix nor Windows;
and the commands (tocms.py, a hack), with the tests which are not for CMS (notcms.txt), not run.
And the names of the files that the tests make: those written in them, here, always the same for each (LONG); the
others, when they are made (shortName). Then, those which are files and not programs to be looked for, as fileids: 'ZT0001 DAT A',
as a name with no blank is a path (fid)."""
import sys,os,re,importlib.util
sp=importlib.util.spec_from_file_location('c',os.path.dirname(os.path.abspath(__file__))+'/tocms.py'); c=importlib.util.module_from_spec(sp); sp.loader.exec_module(c)
T,O=sys.argv[1:]; F=O+'/files'; os.makedirs(F,exist_ok=True)
rd=lambda p:open(p,'rb').read()
def sub(b,*rs):
    for a,c in rs:
        n=b.count(b'\n'); b,k=re.subn(a,c,b); assert k and b.count(b'\n')==n,a
    return b
NAMES=[(b'ooTest.frm',b'ootest.frm'),(b'OOREXXUNIT.CLS',b'oorexxu.cls'),(b'FileUtils.cls',b'fileutil.cls')]
def req(b):
    def one(m):
        l=m.group(0)
        for a,c in NAMES: l=re.sub(re.escape(a),c,l,flags=re.I)
        return l
    return re.sub(rb'(?im)^[ \t]*::[ \t]*requires[^\n]*',one,b)
LONG={}                  # a name with an extension which is not eight and eight, wherever it is written
ok=lambda n:re.fullmatch(rb'[A-Za-z0-9+_-]{1,8}\.[A-Za-z0-9+_-]{1,8}',n)
def names(b):
    def one(m):
        n=m.group(0)
        if ok(n) or n.lower() in (b'ootest.frm',b'rxregexp.cls',b'oorexxu.cls',b'fileutil.cls'): return n
        k=n.lower(); LONG.setdefault(k,b'zt%04d.'%len(LONG)+n.rsplit(b'.',1)[1]); return LONG[k]
    def bare(m):         # 'delMe_x', "delMe.test_x", 'streamTest.delMe': none of them is a filetype
        k=m.group(2).strip().lower(); LONG.setdefault(k,b'zt%04d.dat'%len(LONG)); return m.group(1)+LONG[k]+m.group(1)
    b=re.sub(rb'''(?i)(['"])(delme[._][\w.-]+ *|\w+\.(?:delme|deleteme))\1''',bare,b)
    b=re.sub(rb"(?i)(\bpath'SCI\w+)'",rb"\1.REX'",b)       # CALL, IF and DO: programs with no type
    return re.sub(rb'(?im)(?<![\w.~/\\-])[a-z][\w+-]*(?:\.[\w+-]+)*\.(?:cls|rex|txt|out|dat|tmp|cmd|inp|log|cat|msg|norex|img)(?=_expected|[^\w.(]|$)',one,b)
EXT=rb'cls|rex|txt|out|dat|tmp|cmd|inp|log|cat|msg|norex|img|test'
def fid(b):              # 'name.ext', the whole string (not '_a.rex', the end of a name), but in CALL, which looks for a program
    return re.sub(rb"""(?i)(?<!call )(?<!call  )(['"])(?!_)([\w+-]{1,8})\.(%s)\1(?!\s*\()"""%EXT,
        lambda m:m[0] if m[2].lower() in (b'ootest',b'oorexxu',b'fileutil',b'rxregexp',b'rexx') else m[1]+m[2].upper()+b' '+m[3].upper()+b' A'+m[1],b)
NOFID=rb'''(?i)\s*::\s*requires|  do name over "\.\.a"|  do counter c1 name over|.*template\('''      # not files: a program, a name to be cut...
def body(b): return b''.join(x if re.match(NOFID,x) else fid(x) for x in b.splitlines(True))
SHORT=b"""
/* WASM/CMS: the name of a file, as a fileid, and if it is not eight and eight, another: always the same one */
::routine shortName public
  use strict arg name
  if \\name~isA(.string) then return name
  parse var name fn '.' ft
  if fn~length <= 8, ft~length <= 8, ft~pos('.') = 0, name~verify('/\\ ', 'M') = 0, fn \\== '', ft \\== '' then return fn~upper ft~upper 'A'
  if name~verify('/\\ ', 'M') > 0 then return name
  if \\.local~hasEntry('SHORT.NAMES') then .local['SHORT.NAMES'] = .stringTable~new
  t = .local['SHORT.NAMES']
  if \\t~hasIndex(name~upper) then do
    ft = name~substr(name~lastPos('.') + 1)
    if name~pos('.') = 0 | ft~length > 8 | ft == '' then ft = 'dat'
    t[name~upper] = 'ZR' || (t~items + 1)~right(4, 0) ft~upper 'A'
  end
  return t[name~upper]
"""
out={}
out['ootest.frm']=sub(req(rd(T+'/ooTest.frm')),(rb'(?m)^::requires "rxregexp.cls"',b'-- rxregexp: not here'),
  (rb'fileSpec~left\(fileSpec~caseLessPos\("ooTest.frm"\) - 2 \)',b'"/"'))    # it is OOTEST FRM A1: no directory
out['oorexxu.cls']=sub(req(rd(T+'/framework/OOREXXUNIT.CLS')),
  (rb'"EMSCRIPTEN", "WASI"\)',b'"EMSCRIPTEN", "WASI", "CMS")'),
  (rb'(?m)^  self~init:super\(name, dir\)',b'  self~init:super(shortName(name), dir)'),
  (rb'fileSpec~left\(fileSpec~caseLessPos\("OOREXXUNIT.CLS"\) - 2 \)',b'"/"'))+SHORT
out['fileutil.cls']=sub(req(rd(T+'/framework/FileUtils.cls')),(rb'(?m)^  fsObj = .stream~new\(name\)',b'  fsObj = .stream~new(shortName(name))'))
B=T+'/ooRexx/base'; L=[]
for d,_,fs in os.walk(B): L+=[os.path.relpath(d+'/'+f,B) for f in fs if f.endswith('.testGroup')]
ix=open(O+'/index.txt','w')
for i,g in enumerate(sorted(L),1):
    n='g%03d'%i; out[n+'.tst']=body(names(req(c.adapt(g,rd(B+'/'+g).replace(b'\r\n',b'\n'))))); ix.write('%s %s\n'%(n,g))
for n,b in out.items(): open(F+'/'+n,'wb').write(b.replace(b'\r\n',b'\n'))
for d,_,fs in os.walk(B):    # and the few files that come with them
    for f in fs:
        n=names(f.encode()).decode()
        if not f.endswith('.testGroup') and ok(n.encode()): n=n.lower(); out[n]=body(names(rd(d+'/'+f))); open(F+'/'+n,'wb').write(out[n]); print(f,n)
open(O+'/names.txt','wb').write(b''.join(v+b' '+k+b'\n' for k,v in LONG.items()))
print(len(L),'groups,',len(LONG),'names,',sum(map(len,c.NOT.values())),'tests not for CMS')
