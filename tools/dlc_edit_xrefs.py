"""Bounded named registration evidence; no executable bytes are copied."""
import hashlib, pathlib, struct, sys, bisect
sys.path.insert(0,str(pathlib.Path('build/tools/capstone-local').resolve()))
from capstone import Cs,CS_ARCH_X86,CS_MODE_64,CS_OP_MEM
from capstone.x86_const import X86_REG_RIP
d=pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe').read_bytes()
assert hashlib.sha256(d).hexdigest().upper()=='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
pe=struct.unpack_from('<I',d,0x3c)[0];opt=struct.unpack_from('<H',d,pe+20)[0];base=struct.unpack_from('<Q',d,pe+48)[0]
ss=[]
for i in range(struct.unpack_from('<H',d,pe+6)[0]):
 o=pe+24+opt+40*i;name=d[o:o+8].split(b'\0')[0];vs,va,rs,rp=struct.unpack_from('<IIII',d,o+8);ss.append((name,va,rs,rp))
def raw(r):return next(rp+r-va for n,va,rs,rp in ss if va<=r<va+rs)
pv,psz=struct.unpack_from('<II',d,pe+24+112+24);ranges=[struct.unpack_from('<III',d,raw(pv)+i)[:2] for i in range(0,psz,12)];starts=[s for s,e in ranges]
md=Cs(CS_ARCH_X86,CS_MODE_64);md.detail=True;targets={}
for term in sys.argv[1:]:
 b=term.encode()+b'\0';at=0
 while True:
  at=d.find(b,at)
  if at<0:break
  for n,va,rs,rp in ss:
   if rp<=at<rp+rs:targets[va+at-rp]=term
  at+=len(b)
for n,va,rs,rp in ss:
 if n!=b'.text':continue
 # RIP operands use disp32; locate its byte representation before disassembly.
 for at in range(rp,rp+rs-7):
  if d[at:at+2] not in (b'\x48\x8d',b'\x4c\x8d') or d[at+2]&0xc7!=5:continue
  r=va+at-rp;target=r+7+struct.unpack_from('<i',d,at+3)[0]
  if target not in targets:continue
  s,e=ranges[bisect.bisect_right(starts,r)-1]
  print(f'REG {targets[target]} string={target:X} xref={r:X} function={s:X}:{e-s:X}')
  for ins in md.disasm(d[raw(s):raw(e)],base+s):
   if ins.mnemonic in ('lea','call'):
    refs=[f'{ins.address+ins.size+op.mem.disp-base:X}' for op in ins.operands if op.type==CS_OP_MEM and op.mem.base==X86_REG_RIP]
    print(f'{ins.address-base:X} {ins.mnemonic} {ins.op_str} RIP='+','.join(refs))
