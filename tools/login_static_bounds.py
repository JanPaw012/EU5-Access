"""Read only metadata/instructions for the supported EXE, never process memory."""
import argparse, bisect, hashlib, pathlib, struct, sys
p = argparse.ArgumentParser()
p.add_argument('--rva', action='append', required=True)
p.add_argument('--out', type=pathlib.Path, required=True)
p.add_argument('--disasm', action='store_true')
p.add_argument('--span', type=lambda x:int(x,16), default=0, help='Optional bounded raw instruction span for leaf functions missing pdata')
a=p.parse_args()
d=pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe').read_bytes()
h=hashlib.sha256(d).hexdigest().upper()
assert h=='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
pe=struct.unpack_from('<I',d,60)[0]; base=struct.unpack_from('<Q',d,pe+48)[0]
secs=[]
for i in range(struct.unpack_from('<H',d,pe+6)[0]):
 o=pe+24+struct.unpack_from('<H',d,pe+20)[0]+40*i
 vs,va,rs,rp=struct.unpack_from('<IIII',d,o+8); secs.append((va,rs,rp))
def raw(r):
 for va,rs,rp in secs:
  if va<=r<va+rs:return rp+r-va
 raise ValueError(r)
pv,psz=struct.unpack_from('<II',d,pe+24+112+24)
ranges=[struct.unpack_from('<III',d,raw(pv)+i)[:2] for i in range(0,psz,12)]
starts=[x[0] for x in ranges]
if a.disasm:
 sys.path.insert(0,str(pathlib.Path('build/tools/capstone-local').resolve()))
 from capstone import Cs,CS_ARCH_X86,CS_MODE_64
 md=Cs(CS_ARCH_X86,CS_MODE_64)
out=['EXE_SHA256='+h]
for s in a.rva:
 r=int(s,16); idx=bisect.bisect_right(starts,r)-1
 lo,hi=ranges[idx] if idx>=0 and r<ranges[idx][1] else (r,r+16)
 if a.span:
  assert 0<a.span<=512
  lo,hi=r,r+a.span
 out.append(f'RVA={r:X} START={lo:X} END={hi:X} LENGTH={hi-lo:X}')
 if a.disasm:
  out.extend(f'{x.address-base:08X} {x.mnemonic} {x.op_str}' for x in md.disasm(d[raw(lo):raw(lo)+hi-lo],base+lo))
a.out.write_text('\n'.join(out)+'\n',encoding='utf-8')
print('\n'.join(x for x in out if x.startswith('RVA=')))
