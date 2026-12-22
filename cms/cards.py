#!/usr/bin/env python3
"""Prepares the C sources for CMS: each one with its own includes expanded, so that the
compiler needs no header files of ours. Usage: cards.py outdir file.c ..."""
import sys,os,re
here=os.path.dirname(os.path.abspath(__file__)); src=os.path.join(here,'..','src')
def expand(p,seen):
    o=[]
    for l in open(p).read().split('\n'):
        m=re.match(r'\s*#include "(\w+\.h)"',l)
        if m:
            if m.group(1) not in seen: seen.add(m.group(1)); o+=expand(os.path.join(src,m.group(1)),seen)
        else: o.append(l.rstrip())
    return o
for f in sys.argv[2:]:
    o=[l for l in expand(f,set()) if l]
    for l in o:
        assert len(l)<=80 and l.isascii(),(f,l)
    open(os.path.join(sys.argv[1],os.path.basename(f)),'w').write('\n'.join(o)+'\n')
