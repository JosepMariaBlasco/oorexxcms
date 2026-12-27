"""The tests that give a command, for CMS: adapt(group, text), for prep.py.
The suite asks .File~separator where it is: "\\" is Windows, and all the rest, Unix. Ours is "/", so it gives commands of a Unix shell.
THIS IS A HACK: the suite should ask for the system, and for what it has. Here, what a test asks of a command that CMS can do is
asked of ZQCMD EXEC; what CMS answers in another way (-3, the environment CMS) is what is expected; and the tests of what is not
here (notcms.txt: the group, the test, why) are not run. Everything is checked: if the suite changes, this stops."""
import os,re
NOT={}
for l in open(os.path.dirname(os.path.abspath(__file__))+'/notcms.txt'):
    if l.strip() and l[0]!='#': g,t,w=l.split(); NOT.setdefault(g,[]).append((t,w))
Z=rb'EXEC ZQCMD '
EXIT=(rb'''(?<=['"])exit (?=\d+['"])''',Z+rb'RC ')
def cut(a,z): return ('cut',a,z)            # the lines from a to the one before z, empty
R={
'bif/LINEIN.testGroup':[(rb"'echo hello (hello|hell)>' (file\d)",b"'"+Z+rb"WRITE' \2 'hello \1'")],   # a file that another program writes
'runtime.objects/environmentEntries.testGroup':[(rb'(?<=address "" ")exit(?=")',Z+rb'RC 0'),(rb'(?<=address "" ")exit (?=\d")',Z+rb'RC ')],
'bif/ADDRESS.testGroup':[(rb'assertSame\("sh"',b'assertSame("CMS"')],
'bif/CONDITION.testGroup':[EXIT,(rb'assertSame\(30, rc\)',b'assertSame(-3, rc)')],
'class/CommandHandler.testGroup':[(rb'"exit 3"',b'"'+Z+b'RC 3"'),(rb'assertSame\(30, failed\)',b'assertSame(-3, failed)')],
'keyword/CATCH.testGroup':[EXIT],
'keyword/SIGNAL.testGroup':[EXIT],
'keyword/TRACE.testGroup':[(rb'RC\(30\)',b'RC(-3)')],
'directives/OPTIONS.testGroup':[EXIT,(rb"'exit'",b"'"+Z+b"RC 0'"),(rb'assertSame\(30,',b'assertSame(-3,'),(rb', 30\)',b', -3)'),
  (rb'"FAILURE 30"',b'"FAILURE -3"'),(rb'"3 30 1 CHAR',b'"3 -3 1 CHAR'),(rb', 127\)',b', -3)'),
  (rb"address 'path' ''",b"address 'COMMAND' 'NONSUCH'"),(rb"address 'path' '/'",b"address 'COMMAND' 'NONSUCH'"),   # a name that cannot be, as /, is -4 in CMS
  (rb"address 'path'",b"address 'COMMAND'")],
'keyword/ADDRESS.testGroup':[
  (rb'command_exists "exit"',b'command_exists "'+Z+b'RC 0"'),(rb'command_exists_rc_2 "exit 2"',b'command_exists_rc_2 "'+Z+b'RC 2"'),
  (rb'"command_not_exists 2>/dev/null"',b'"NONSUCH"'),(rb'return "#"',b'return "'+Z+b'RC 0"'),
  (rb"""return address\(\) '-c ""'""",b'return "'+Z+b'RC 0"'),(rb'return 127 ',b'return -3 '),(rb'assertSame\(30, rc\)',b'assertSame(-3, rc)'),
  (rb'"command", "system"',b'"command", "cms"'),(rb'assertSame\("sh", address',b'assertSame("CMS", address'),
  (rb'(?m)^   address "path"\n',b'   address "COMMAND"\n'),(rb'assertSame\("path", address',b'assertSame("COMMAND", address'),
  (rb'address path self~command_noshell',b'address command self~command_noshell'),
  (rb'address "path" self~inputToOutput',b'address "command" self~inputToOutput'),
  (rb'return "cat"',b'return "'+Z+b'CAT"'),(rb'return "grep \."',b'return "'+Z+b'GREP"'),(rb'(?m)^  "sort"',b'  "'+Z+b'SORT"'),
  (rb'"echo x"',b'"'+Z+b'SAY x"'),
  # a line of the stack has 130, and one of the console of VM/370, 80
  (rb'do length = 4095 - \.endofline~length for 3',b'do length = 78 for 3'),
  (rb'\.Array~new\(655\)~~fill\("-"~copies\(100 - eol\)\)',b'.Array~new(819)~~fill("-"~copies(80 - eol))'),
  (rb'"-"~copies\(35 - eol\)',b'"-"~copies(15 - eol)'),
  # CMS has no output for errors of its own
  cut(b'-- same tests using ERROR',b'in.0 = 1'),cut(b'-- test source input, and target error',b'-- same as above, with append'),
  cut(b'-- a command issued to this environment without using ADDRESS',b'drop a. b.')]}
def adapt(g,b):
    n=b.count(b'\n')
    for r in R.get(g,()):
        if r[0]=='cut':
            i=b.index(r[1]); j=b.index(r[2],i); assert b.count(r[1])==1,r; b=b[:i]+b'\n'*b.count(b'\n',i,j)+b[j:]
        else:
            b,k=re.subn(r[0],r[1],b); assert k,(g,r)
    for t,_ in NOT.get(g,()):
        assert t[:4]=='TEST'
        b,k=re.subn(rb'''(?im)^(::method\s+["']?)test(?=%s\b)'''%re.escape(t[4:].encode()),rb'\1nocms',b); assert k==1,(g,t,k)
    assert b.count(b'\n')==n; return b
