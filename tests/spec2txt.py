#!/usr/bin/env python3
"""Turns the JSON of wast2json into the plain script that wspec runs.
Usage: spec2txt.py [-c] file.json > file.txt   (module names: next to the JSON)
With -c, for CMS: the modules go inside, in hex, and no line is over 72 columns.
  M file          load, instantiate, make current      N name    name it
  B file kind     must fail: malformed invalid unlinkable uninstantiable
  R mod as        register      (names in hex; - is the current module)
  I mod field nargs t:v... kind [n t:v...]     kind: = ! (trap) * (any)
  G mod field = 1 t:v
"""
import json,sys,os
def hx(s): return s.encode('utf-8').hex() or '.'
def val(v):
    t=v['type'];x=v.get('value')
    if t in('i32','f32'):
        return t+':'+(x[4]+'n' if x.startswith('nan') else '%08X'%int(x))
    if t in('i64','f64'):
        return t+':'+(x[4]+'n' if x.startswith('nan') else '%016X'%int(x))
    if t in('funcref','externref'):
        return t[:3]+':'+('null' if x=='null' else '%08X'%int(x) if x else 'any')
    raise KeyError(t)
CARDS='-c' in sys.argv
def fil(p,f):
    return '#'+open(os.path.join(os.path.dirname(p),f),'rb').read().hex() if CARDS else f
def out(s):
    for l in s.split('\n'):
        while CARDS and len(l)>72: print(l[:71]+'\\'); l=l[71:]
        print(l)
def mod(c): return hx(c['module']) if 'module' in c else '-'
def main(p):
    for c in json.load(open(p))['commands']:
        k=c['type'];o=None
        if k=='module':
            o='M '+fil(p,c['filename'])
            if 'name' in c: o+='\nN '+hx(c['name'])
        elif k in('assert_malformed','assert_invalid','assert_unlinkable','assert_uninstantiable'):
            if c['module_type']!='binary' or c['filename'].endswith('.wat'): continue
            o='B %s %s'%(fil(p,c['filename']),k[7:])
        elif k=='register': o='R %s %s'%(hx(c['name']) if 'name' in c else '-',hx(c['as']))
        else:
            a=c['action']
            if a['type']=='get': o='G %s %s'%(mod(a),hx(a['field']))
            else: o='I %s %s %d'%(mod(a),hx(a['field']),len(a['args']))+''.join(' '+val(v) for v in a['args'])
            if k=='assert_return': o+=' = %d'%len(c['expected'])+''.join(' '+val(v) for v in c['expected'])
            elif k in('assert_trap','assert_exhaustion'): o+=' !'
            elif k=='assert_exception': o+=' ^'
            else: o+=' *'
        out('L %d\n%s'%(c['line'],o))
main(sys.argv[-1])
