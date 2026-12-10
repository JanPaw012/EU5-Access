"""Exact-build bounded instruction evidence for DLC/model registrations."""
import argparse, hashlib, pathlib, struct, sys, bisect
p=argparse.ArgumentParser()
p.add_argument('--out',required=True)
p.add_argument('rvas',nargs='+')
a=p.parse_args()
sys.path.insert(0,str(pathlib.Path('build/tools/capstone-local').resolve()))
from capstone import Cs,CS_ARCH_X86,CS_MODE_64,CS_OP_MEM
from capstone.x86_const import X86_REG_RIP
d=pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe').read_bytes()
assert hashlib.sha256(d).hexdigest().upper()=='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
pe=struct.unpack_from('<I',d,0x3c)[0]; opt=struct.unpack_from('<H',d,pe+20)[0]; base=struct.unpack_from('<Q',d,pe+48)[0]
sections=[]
for i in range(struct.unpack_from('<H',d,pe+6)[0]):
 o=pe+24+opt+40*i; vs,va,rs,rp=struct.unpack_from('<IIII',d,o+8); sections.append((va,rs,rp))
def raw(rva):
 return next(rp+rva-va for va,rs,rp in sections if va<=rva<va+rs)
pv,psz=struct.unpack_from('<II',d,pe+24+112+3*8)
ranges=[struct.unpack_from('<III',d,raw(pv)+i)[:2] for i in range(0,psz,12)]; starts=[s for s,e in ranges]
md=Cs(CS_ARCH_X86,CS_MODE_64); md.detail=True; lines=[]
for spec in a.rvas:
 if spec.startswith('literal:'):
  parts=spec.split(':'); at=int(parts[1],16); size=int(parts[2],16)
  assert 0<size<=256
  value=d[raw(at):raw(at)+size].decode('utf-8',errors='strict')
  lines.append(f'PUBLIC_LITERAL {at:X} length={size:X} value={value!r}')
  continue
 if spec.startswith('@'):
  parts=spec[1:].split(':'); at=int(parts[0],16); count=int(parts[1])
  assert 0<count<=16
  lines.append(f'VTABLE {at:X}')
  for i in range(count): lines.append(f'SLOT {i*8:X} RVA={struct.unpack_from("<Q",d,raw(at)+i*8)[0]-base:X}')
  continue
 parts=spec.split(':'); at=int(parts[0],16); index=bisect.bisect_right(starts,at)-1
 if len(parts)>1: end=at+int(parts[1],16)
 else:
  lo,end=ranges[index]
  if lo!=at or end-at>16384:
   print(f'NEEDS_SPAN {at:X} preceding={lo:X}:{end:X}'); continue
 lines.append(f'FUNCTION {at:X} span={end-at:X}')
 for ins in md.disasm(d[raw(at):raw(at)+end-at],base+at):
  targets=[f'{ins.address+ins.size+op.mem.disp-base:X}' for op in ins.operands if op.type==CS_OP_MEM and op.mem.base==X86_REG_RIP]
  lines.append(f'{ins.address-base:08X} {ins.mnemonic} {ins.op_str}'+(' ; RIP='+','.join(targets) if targets else ''))
pathlib.Path(a.out).write_text('\n'.join(lines)+'\n',encoding='utf-8')
print(f'INSTRUCTION_REPORT={a.out}; functions={len(a.rvas)}')
