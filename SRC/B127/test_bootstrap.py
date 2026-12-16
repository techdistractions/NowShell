"""Instruction-level execution model of emitted 8086 bootstrap; not a native Windows test."""
from pathlib import Path
import struct, subprocess, re, json, os
ROOT=Path(__file__).resolve().parents[2]; P=ROOT/'BUILD'
W=lambda b,i:struct.unpack_from('<H',b,i)[0]
def test(seed,protected=False):
 b=(ROOT/'BIN/NOWSHL.EXE').read_bytes(); raw=(P/'raw.bin').read_bytes(); code=(P/'code.bin').read_bytes();stub=(P/'stub.bin').read_bytes()
 h=W(b,60);st=h+W(b,h+34);co=W(b,st)*2;cn=W(b,st+2);da=W(b,st+8)*2;dn=W(b,st+10)
 assert b[co:co+cn]==stub
 ins={}
 for line in subprocess.check_output([os.environ.get('OBJDUMP','objdump'),'-D','-b','binary','-m','i8086','-M','intel',str(P/'stub.bin')],text=True).splitlines():
  m=re.match(r'\s*([0-9a-f]+):\s*((?:[0-9a-f]{2}\s+)+)\s*(.*)',line)
  if m:ins[int(m[1],16)]=(bytes.fromhex(m[2]),m[3].strip())
 sy={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output([os.environ.get('NM','nm'),'-n',str(P/'stub.elf')],text=True).splitlines() if len(l.split())==3}
 tramp=sy['tramp'];outsize=len(raw);M={i:bytearray(65536) for i in range(1,5)};M[1][:len(stub)]=stub;M[2][:dn]=b[da:da+dn];prefix=bytes((seed*11+i*7)&255 for i in range(16));M[2][:16]=prefix;expected=bytearray(raw)
 for i,site in enumerate([1,17,29,123,148]):
  p=da+dn+2+i*8; slot=W(b,p+2);assert slot==dn-20+4*i
  pat=bytes((seed*71+i*29+j*17)&255 for j in range(4));M[2][slot:slot+4]=pat;expected[site:site+4]=pat
 regs={k:(seed*1777+i*2197+0xa531)&65535 for i,k in enumerate('ax bx cx dx si di bp sp'.split())};regs.update(sp=0x6000,cs=1,ss=2,ds=3 if seed&2 else 2,es=4);orig=regs.copy();flags=0x202|(0x401 if seed&1 else 0);origflags=flags;ip=0;steps=0
 def get(k):
  if k in regs:return regs[k]
  if k in ('al','ah','bl','bh','cl','ch','dl','dh'):return (regs[k[0]+'x']>>(8 if k[1]=='h' else 0))&255
  if '[' in k or re.match(r'^(?:WORD PTR |BYTE PTR )?ds:0x',k):
   bank,addr,n=memarg(k);return int.from_bytes(M[bank][addr:addr+n],'little')
  return int(k,0)
 def memarg(k):
  n=1 if k.startswith('BYTE') else 2;k=k.replace('BYTE PTR ','').replace('WORD PTR ','');seg='ds'
  if ':' in k:seg,k=k.split(':',1)
  if '[' in k:
   expr=k[1:-1];addr=sum((-1 if x.startswith('-') else 1)*get(x.lstrip('+-')) for x in re.findall(r'[+-]?[^+-]+',expr))&65535
  else:addr=int(k,0)
  return regs[seg],addr,n
 def put(k,v):
  if k in regs:regs[k]=v&65535;return
  if k in ('al','ah','bl','bh','cl','ch','dl','dh'):
   sh=8 if k[1]=='h' else 0;q=k[0]+'x';regs[q]=(regs[q]&~(255<<sh))|((v&255)<<sh);return
  bank,addr,n=memarg(k);M[bank][addr:addr+n]=(v&((1<<(8*n))-1)).to_bytes(n,'little')
 def push(v):regs['sp']=(regs['sp']-2)&65535;struct.pack_into('<H',M[regs['ss']],regs['sp'],v&65535)
 def pop():v=W(M[regs['ss']],regs['sp']);regs['sp']=(regs['sp']+2)&65535;return v
 def sz(k):return 8 if k in ('al','ah','bl','bh','cl','ch','dl','dh') or k.startswith('BYTE') else 16
 def fl(v,n,c=None):
  nonlocal flags
  flags=(flags&~0x40)|(0x40 if v&((1<<n)-1)==0 else 0)
  if c is not None:flags=(flags&~1)|int(bool(c))
 while True:
  steps+=1;assert steps<2000000
  src=ip if ip<outsize else ip-outsize+tramp;assert src in ins,(ip,src);enc,asm=ins[src];assert M[1][ip:ip+len(enc)]==enc,(ip,asm)
  base=ip-src;ip+=len(enc);op,_,args=asm.partition(' ');args=args.strip();a,_,c=args.partition(',');a=a.strip();c=c.strip()
  if op=='push':push(get(a))
  elif op=='pop':put(a,pop())
  elif op=='pushf':push(flags)
  elif op=='popf':flags=pop()
  elif op=='cld':flags&=~0x400
  elif op=='cmc':flags^=1
  elif op=='mov':put(a,get(c))
  elif op=='xchg':x,y=get(a),get(c);put(a,y);put(c,x)
  elif op in ('xor','or','and','add','adc','sub','cmp','inc','dec','neg','shr'):
   x=get(a);y=get(c) if c else 0;n=sz(a);mask=(1<<n)-1;cf=0
   if op=='xor':v=x^y
   elif op=='or':v=x|y
   elif op=='and':v=x&y
   elif op in ('add','adc'):v=x+y+(flags&1 if op=='adc' else 0);cf=v>mask
   elif op in ('sub','cmp'):v=x-y;cf=x<y
   elif op=='inc':v=x+1;cf=None
   elif op=='dec':v=x-1;cf=None
   elif op=='neg':v=-x;cf=x!=0
   else:v=x>>y;cf=(x>>(y-1))&1
   fl(v,n,cf)
   if op!='cmp':put(a,v)
  elif op=='mul':regs['ax']=get('al')*get(a);flags=(flags&~1)|int(regs['ax']>255)
  elif op in ('call','jmp','je','jne','jb','jae','jcxz','loop'):
   dst=(base+int(a,16))&65535;take={'call':True,'jmp':True,'je':bool(flags&0x40),'jne':not(flags&0x40),'jb':bool(flags&1),'jae':not(flags&1),'jcxz':regs['cx']==0,'loop':False}[op]
   if op=='loop':regs['cx']=(regs['cx']-1)&65535;take=regs['cx']!=0
   if take:
    if op=='call':push(ip)
    ip=dst
  elif op=='ret':ip=pop()
  elif op=='int':
   if int(a,0)==0x2f:
    assert regs['ax']==0x1686
    if protected:regs['ax']=0
   else:assert protected and int(a,0)==0x21 and regs['ax']==0x4c01;return steps
  elif op in ('rep','movs','stos','lods'):
   rep=op=='rep';actual=args.split()[0] if rep else op;n=2 if 'WORD PTR' in asm and 'BYTE PTR' not in asm else 1;cnt=regs['cx'] if rep else 1;delta=-n if flags&0x400 else n
   for _ in range(cnt):
    if actual in ('movs','lods'):
     sb=regs['es'] if 'es:[si]' in asm else regs['ds'];p=regs['si'];v=int.from_bytes(M[sb][p:p+n],'little');regs['si']=(p+delta)&65535
    else:v=get('ax' if n==2 else 'al')
    if actual=='lods':put('ax' if n==2 else 'al',v)
    else:
     p=regs['di'];M[regs['es']][p:p+n]=v.to_bytes(n,'little');regs['di']=(p+delta)&65535
   if rep:regs['cx']=0
  else:raise AssertionError((src,asm))
  if ip==0:
   assert not protected
   assert regs==orig,(regs,orig)
   assert flags==origflags,(flags,origflags)
   assert M[1][:len(code)]==expected[:len(code)]
   assert M[2][:16]==prefix
   assert M[2][16:16+len(raw)-len(code)]==expected[len(code):]
   assert not any(M[2][16+len(raw)-len(code):20480]);return steps
results=[]
for seed in range(4):results.append({'seed':seed,'instructions':test(seed)})
results.append({'protected_mode_rejected':True,'instructions':test(4,True)})
print(json.dumps(results,indent=2))
