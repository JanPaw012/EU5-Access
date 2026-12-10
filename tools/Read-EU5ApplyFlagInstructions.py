"""Bounded, exact-build controller field references; no game bytes saved."""
import hashlib, pathlib, struct, sys
sys.path.insert(0,str(pathlib.Path('build/tools/capstone-local').resolve()))
from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM
data=pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe').read_bytes()
assert hashlib.sha256(data).hexdigest().upper()=='C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
pe=struct.unpack_from('<I',data,0x3c)[0]; size=struct.unpack_from('<H',data,pe+20)[0]
sections=[struct.unpack_from('<IIII',data,pe+24+size+40*i+8) for i in range(struct.unpack_from('<H',data,pe+6)[0])]
def raw(rva):
 return next(rp+rva-va for vs,va,rs,rp in sections if va<=rva<va+rs)
md=Cs(CS_ARCH_X86,CS_MODE_64);md.detail=True
lines=[]
for ins in md.disasm(data[raw(0x2B7A000):raw(0x2B7C000)],0x2B7A000):
 if any(op.type==CS_OP_MEM and 0x148<=op.mem.disp<=0x14c for op in ins.operands):
  lines.append(f'{ins.address:X} {ins.mnemonic} {ins.op_str}')
pathlib.Path('build/reports/dlc-apply-flag-refs-20261006.txt').write_text('\n'.join(lines)+'\n')
print('\n'.join(lines))
