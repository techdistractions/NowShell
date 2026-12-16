#!/usr/bin/env python3
"""Reproduce NowShell b127 P1, entirely from checked-in source and token choices."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
BUILD = ROOT / 'BUILD'
BIN = ROOT / 'BIN'
EXPECTED = '4e74ccf459b8a47b71beb80ec8e408f648bffbb6bddad32114dd19cb2bcf1741'
SITES = (1, 17, 29, 123, 148)

def readhex(name):
    return bytes.fromhex(' '.join(line.split('#', 1)[0] for line in (HERE/name).read_text().splitlines()))

def assemble(name, entry):
    obj = BUILD / (name + '.o')
    elf = BUILD / (name + '.elf')
    out = BUILD / (name + '.bin')
    def tool(var, default):
        return os.environ.get(var) or default
    subprocess.run([tool('AS','as'), '--32', '-I', str(HERE), '-o', str(obj), str(HERE/(name+'.s'))], check=True)
    subprocess.run([tool('LD','ld'), '-m', 'elf_i386', '-Ttext=0', '-e', entry, '-o', str(elf), str(obj)], check=True)
    subprocess.run([tool('OBJCOPY','objcopy'), '-O','binary','-j','.text',str(elf),str(out)],check=True)
    return out.read_bytes()

def filter_calls(raw, code_size):
    data = bytearray(raw)
    i = 0x98
    while i < code_size - 2:
        op = data[i]
        i += 1
        if op & 0xfe == 0xe8:
            value = struct.unpack_from('<H',data,i)[0]
            i += 2
            struct.pack_into('<H',data,i-2,(value+i)&0xffff)
    return data

def encode(data):
    # Context-adaptive rANS encoder. Replay the winning token parse rather than
    # rerunning the lengthy stochastic optimizer. Validate every token's content.
    prob = [128] * (5 * 256 + 82)
    events = []
    T = 5*256
    def bit(ctx, v):
        p = prob[ctx]
        events.append((p,v))
        prob[ctx] = p-(p>>4) if v else p+((256-p)>>4)
    def number(ctx, n):
        assert n > 0
        for v in bin(n)[3:]:
            bit(ctx,1); bit(ctx+1,int(v)); ctx += 2
        bit(ctx,0)
    def group(i):
        if i < 0x9a: return 0
        p,q = data[i-1],data[i-2]
        if q&0xf8==0xb8 or q&0xfe==0xe8:return 1
        if p&0xf8==0xb8 or p&0xfe==0xe8:return 2
        if p&0xf0==0x80:return 3
        if p&0xf0==0x70 or p==0xeb:return 4
        return 0
    pos,last = 0,0
    sites=set()
    for line in (HERE/'final.tokens').read_text().splitlines():
        i,n,d,t = map(int,line.split())
        assert i==pos and n>0 and i+n<=len(data)
        g=group(i); c=g*256
        if t==2:
            assert i in SITES and n==4
            sites.add(i)
            bit(c,1);bit(T+1,1)
        elif t==1:
            assert n>=2 and 0<d<=i
            assert data[i:i+n]==data[i-d:i-d+n]
            bit(c,1);bit(T+1,0)
            number(T+2,n-1);number(T+42,1 if d==last else d+1)
            last=d
        else:
            assert t==0 and n==1 and d==data[i]
            bit(c,0)
            k=1
            for j in range(7,-1,-1):
                v=(d>>j)&1
                bit(c+k,v);k=2*k+v
        pos+=n
    assert pos==len(data) and sites==set(SITES)
    x=256
    rev=bytearray()
    for p,v in reversed(events):
        z=256-p if v else p
        while x>=z*256:
            rev.append(x&255);x>>=8
        x=x//z*256+x%z+(p if v else 0)
    return struct.pack('<H',x)+bytes(reversed(rev))

def build():
    BUILD.mkdir(exist_ok=True); BIN.mkdir(exist_ok=True)
    code=assemble('shell','L0000')
    raw=code+readhex('data.hex')
    filt=filter_calls(raw,len(code))
    stream=encode(filt)
    stub=assemble('stub','start')
    assert (len(code),len(raw),len(stream),len(stub))==(3904,4172,3205,318)
    exe=(readhex('header.hex')+stub+readhex('data_prefix.hex')+stream+
         readhex('import_slots.hex')+readhex('relocations.hex')+readhex('resources.hex'))
    assert len(exe)==4096
    actual=hashlib.sha256(exe).hexdigest()
    assert actual==EXPECTED, ('Release hash mismatch',actual)
    (BUILD/'raw.bin').write_bytes(raw)
    (BUILD/'code.bin').write_bytes(code)
    (BUILD/'ctx.stream').write_bytes(stream)
    (BIN/'NOWSHL.EXE').write_bytes(exe)
    print(f'PASS: {len(exe)} bytes; SHA-256 {actual}')
if __name__=='__main__':
    build()
