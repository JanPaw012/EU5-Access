"""Own read-only bounded PE metadata/disassembly; never runs or copies EU5."""
import argparse, bisect, hashlib, pathlib, struct, sys
p=argparse.ArgumentParser()
p.add_argument('--rva',action='append',default=[])
p.add_argument('--strings',action='append',default=[])
p.add_argument('--table',action='append',default=[])
p.add_argument('--u32',action='append',default=[])
p.add_argument('--region',action='append',default=[])
p.add_argument('--jump',action='append',default=[])
p.add_argument('--cstr',action='append',default=[])
p.add_argument('--property',action='append',default=[])
p.add_argument('--ptrrefs',action='append',default=[])
p.add_argument('--out',required=True)
a=p.parse_args()
sys.path.insert(0,str(pathlib.Path('build/tools/capstone-local').resolve()))
from capstone import Cs,CS_ARCH_X86,CS_MODE_64
d=pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe').read_bytes()
h=hashlib.sha256(d).hexdigest().upper()
assert h=='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
pe=struct.unpack_from('<I',d,60)[0];base=struct.unpack_from('<Q',d,pe+48)[0]
secs=[]
for i in range(struct.unpack_from('<H',d,pe+6)[0]):
 o=pe+24+struct.unpack_from('<H',d,pe+20)[0]+40*i
 vsize,r,size,raw=struct.unpack_from('<IIII',d,o+8)
 secs.append((r,size,raw,d[o:o+8].split(b'\0')[0].decode()))
def ro(r):
 for va,size,raw,_ in secs:
  if va<=r<va+size:return raw+r-va
 raise ValueError(hex(r))
def rv(o):
 for va,size,raw,_ in secs:
  if raw<=o<raw+size:return va+o-raw
 raise ValueError(hex(o))
pv,sz=struct.unpack_from('<II',d,pe+24+112+24)
ranges=[struct.unpack_from('<III',d,ro(pv)+i)[:2] for i in range(0,sz,12)]
starts=[r for r,_ in ranges]
md=Cs(CS_ARCH_X86,CS_MODE_64)
out=['EXE_SHA256='+h,'SOURCE=PE/Capstone; not Ghidra/runtime']
for value in a.ptrrefs:
 target=int(value,16);needle=struct.pack('<Q',base+target);at=d.find(needle);count=0
 while at>=0:
  try:out.append(f'POINTER_REF TARGET={target:X} RVA={rv(at):X}')
  except ValueError:pass
  count+=1
  if count>=64:break
  at=d.find(needle,at+8)
for value in a.cstr:
 r=int(value,16);start=ro(r);end=d.find(b'\0',start,start+4096)
 assert end>=start
 out.append(f'CSTRING {r:X} '+repr(d[start:end].decode('utf-8')))
for value in a.property:
 ident=int(value,16)
 for r in range(0x66D4618,0x66DA178,16):
  ptr,token=struct.unpack_from('<QQ',d,ro(r))
  if token!=ident+1 or not base<=ptr<base+len(d):continue
  start=ro(ptr-base);end=d.find(b'\0',start,start+256)
  if end>=start:
   out.append(f'PROPERTY {ident:X} TOKEN={token:X} NAME='+repr(d[start:end].decode('ascii')))
for needle in a.strings:
 at=d.find(needle.encode())
 count=0
 while at>=0:
  lo=max(d.rfind(b'\0',max(0,at-200),at)+1,at-200)
  end=d.find(b'\0',at,at+300)
  if end>=0:
   s=d[lo:end]
   if all(c==9 or c==10 or 32<=c<127 for c in s):out.append(f'STRING {rv(lo):X} '+s.decode())
  at=d.find(needle.encode(),at+len(needle));count+=1
  if count>1500:break
for t in a.table:
 r,n=(int(x,16) for x in t.split(':'))
 assert 0<n<=256
 for i in range(n):
  v=struct.unpack_from('<Q',d,ro(r)+8*i)[0]
  out.append(f'TABLE {r+8*i:X} VALUE={v:X} RVA={v-base:X}')
for t in a.u32:
 r,n=(int(x,16) for x in t.split(':'))
 assert 0<n<=256
 for i in range(n):out.append(f'U32 {r+4*i:X} VALUE={struct.unpack_from("<I",d,ro(r)+4*i)[0]:X}')
for t in a.jump:
 ident,minimum,bytemap,dwordmap=(int(x,16) for x in t.split(':'))
 assert 0<=ident-minimum<1024
 index=d[ro(bytemap)+ident-minimum]
 target=struct.unpack_from('<I',d,ro(dwordmap)+index*4)[0]
 out.append(f'JUMP PROPERTY={ident:X} INDEX={index:X} TARGET={target:X}')
for value in a.rva:
 r=int(value,16);i=bisect.bisect_right(starts,r)-1
 if i<0 or not starts[i]<=r<ranges[i][1]:out.append(f'NO_BOUND {r:X}');continue
 lo,end=ranges[i]
 assert end-lo<=0x10000
 out.append(f'FUNCTION {lo:X}:{end-lo:X} END={end:X}')
 out.extend(f'{x.address-base:08X} {x.bytes.hex():24} {x.mnemonic:8} {x.op_str}' for x in md.disasm(d[ro(lo):ro(lo)+end-lo],base+lo))
for value in a.region:
 lo,n=(int(x,16) for x in value.split(':'));assert 0<n<=0x1000
 out.append(f'BOUNDED_REGION {lo:X}:{n:X}; not guaranteed function')
 out.extend(f'{x.address-base:08X} {x.bytes.hex():24} {x.mnemonic:8} {x.op_str}' for x in md.disasm(d[ro(lo):ro(lo)+n],base+lo))
pathlib.Path(a.out).write_text('\n'.join(out)+'\n',encoding='utf-8')
print(a.out)
