"""Prepare one bounded static target from exact DB67 PE unwind metadata."""
from compat_pe_20261111 import EXE, EXPECTED, ROOT, PE, require, sha_bytes
data=EXE.read_bytes()
require(sha_bytes(data)==EXPECTED, 'EXE_HASH')
p=PE(data);f=p.function_range(0x5BA1230)
require(f and f['target_is_begin'] and f['bytes']<65536, 'FUNCTION_RANGE')
dest=ROOT/'build/reports/credits-context-targets-20261112.txt'
require(not dest.exists(), 'TARGET_EXISTS')
dest.write_text(f"5BA1230:{f['bytes']:X}:ContextRemoveRelationCandidate\n",encoding='ascii')
print(dest.read_text())
