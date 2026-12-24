#!/usr/bin/env python3
"""A random program for the instructions of WFAST, which the tests on Linux do not touch.
Usage: fuzz.py SEED [PAGES] > x.wat; wat2wasm x.wat. It must write the same on CMS (send.py -b,
READCARD, WASM X), with the interpreter on Linux and with Wasmtime.
With 8 pages or more, on esa or in a later CMS, the memory goes over the 16 MB."""
import random,sys
random.seed(int(sys.argv[1])); r=random
K=[0,1,-1,2,3,7,8,31,32,33,100,255,256,-128,127,32767,-32768,-32767,65535,65536,2147483647,-2147483648,-65536,12345678]
B='add sub mul and or xor shl shr_s shr_u eq ne lt_s lt_u gt_s gt_u le_s le_u ge_s ge_u rotl'.split()
NL=6
def leaf():
    x=r.random()
    return '(local.get %d)'%r.randrange(NL) if x<.6 else '(i32.const %d)'%r.choice(K)
def addr(): return '(i32.and %s (i32.const %d))'%(ex(1),r.choice([4092,4095,4094,16380]))
def ex(d):
    if d<=0 or r.random()<.15: return leaf()
    x=r.random()
    if x<.55: return '(i32.%s %s %s)'%(r.choice(B),ex(d-1),ex(d-1))
    if x<.62: return '(i32.eqz %s)'%ex(d-1)
    if x<.70: return '(select %s %s %s)'%(ex(d-1),ex(d-1),ex(d-1))
    if x<.80:
        o=r.choice(['load','load8_s','load8_u','load16_s','load16_u'])
        return '(i32.%s offset=%d %s)'%(o,r.choice([0,1,2,4,8,40000]),addr() if r.random()<.8 else '(i32.const %d)'%r.choice([0,4,5,64,1000]))
    if x<.86: return '(local.tee %d %s)'%(r.randrange(NL),ex(d-1))
    if x<.89: return '(i32.extend%s_s %s)'%(r.choice(['8','16']),ex(d-1))
    if x<.92: return '(i32.div_s %s (i32.or (i32.const 1) (i32.and %s (i32.const 255))))'%(ex(d-1),ex(d-1))
    if x<.95: return '(global.get %d)'%r.randrange(2)
    if x<.97: return '(i32.wrap_i64 (i64.add (i64.extend_i32_s %s) (i64.load offset=%d %s)))'%(ex(d-1),r.choice([0,4,8]),addr())
    if x<.98: return '(block (result i32) (br_if 0 %s %s))'%(ex(d-1),ex(d-1))
    return '(call $g%d %s %s)'%(r.randrange(3),ex(d-1),ex(d-1))
def st(d):
    x=r.random()
    if x<.35: return '(local.set %d %s)'%(r.randrange(NL),ex(3))
    if x<.5: return '(i32.%s offset=%d %s %s)'%(r.choice(['store','store8','store16']),r.choice([0,1,2,4,40000]),addr() if r.random()<.8 else '(i32.const %d)'%r.choice([0,4,5,64]),ex(2))
    if x<.55: return '(global.set %d %s)'%(r.randrange(2),ex(2))
    if x<.6: return '(i64.store offset=%d %s (i64.extend_i32_s %s))'%(r.choice([0,4,8,3]),addr(),ex(2))
    if x<.64:
        b=r.choice([0,64,30000]); n=r.choice(['(i32.const %d)'%r.choice([1,2,3,4,5,7,8,20,56,300,1000]),'(i32.and %s (i32.const 127))'%ex(1)])
        if r.random()<.35: return '(memory.fill %s %s %s)'%(addr(),ex(1),n)
        q=addr() if r.random()<.5 else '(i32.add (i32.const %d) (i32.and %s (i32.const 31)))'%(b,ex(1))
        t=addr() if r.random()<.5 else '(i32.add (i32.const %d) (i32.and %s (i32.const 31)))'%(b,ex(1))
        return '(memory.copy %s %s %s)'%(q,t,n)
    if d<=0: return '(local.set %d %s)'%(r.randrange(NL),ex(2))
    if x<.8: return '(if %s (then %s) (else %s))'%(ex(2),st(d-1),st(d-1))
    if x<.9: return '(block (br_if 0 %s) %s)'%(ex(2),st(d-1))
    return '(block (block (block (br_table 0 1 2 1 %s)) %s (br 1)) %s)'%(ex(2),st(d-1),st(d-1))
o=['(module (import "wasi_snapshot_preview1" "fd_write" (func $w (param i32 i32 i32 i32) (result i32)))','(memory (export "memory") %s)(global (mut i32) (i32.const 5))(global (mut i32) (i32.const -9))(table funcref (elem $f0 $f1 $f2 $f3))(type $t (func (param i32 i32) (result i32)))'%(sys.argv+['2'])[2]]
for i in range(3): o.append('(func $g%d (param i32 i32) (result i32) (local i32 i32) (local.set 2 (i32.add (local.get 0) (local.get 3))) (i32.%s (local.get 2) (local.get 1)))'%(i,r.choice(B)))
NF=24
for i in range(NF): o.append('(func $f%d (param i32 i32) (result i32) (local i32 i32 i32 i32)\n %s\n %s)'%(i,'\n '.join(st(2) for _ in range(14)),ex(3)))
o.append('''(func $hex (param i32) (local i32)
 (loop (i32.store8 (i32.add (i32.const 100000) (local.get 1)) (i32.add (i32.const 65) (i32.and (i32.shr_u (local.get 0) (i32.shl (local.get 1) (i32.const 2))) (i32.const 15))))
 (br_if 0 (i32.lt_u (local.tee 1 (i32.add (local.get 1) (i32.const 1))) (i32.const 8))))
 (i32.store8 (i32.const 100008) (i32.const 10)) (i32.store (i32.const 100016) (i32.const 100000)) (i32.store (i32.const 100020) (i32.const 9))
 (drop (call $w (i32.const 1) (i32.const 100016) (i32.const 1) (i32.const 100032))))
(func (export "_start") (local i32 i32)''')
for i in range(NF):
    o.append('(local.set 0 (i32.const 0)) (loop (local.set 1 (i32.xor (i32.mul (local.get 1) (i32.const 31)) (call $f%d (i32.mul (local.get 0) (i32.const 1234567)) (local.get 1)))) (local.set 1 (i32.add (local.get 1) (call_indirect (type $t) (local.get 0) (local.get 1) (i32.and (local.get 0) (i32.const 3))))) (br_if 0 (i32.lt_s (local.tee 0 (i32.add (local.get 0) (i32.const 1))) (i32.const 25)))) (call $hex (local.get 1))'%i)
o.append('))')
print('\n'.join(o))
