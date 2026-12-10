"""Prepare bounded Ghidra targets from PE unwind metadata, without game copies."""
import argparse
import json
from pathlib import Path
import re
from compat_pe_20261111 import PE, ROOT, require, sha_bytes

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True)
    parser.add_argument('--sha256',required=True)
    parser.add_argument('--target',action='append',required=True,help='RVA:OwnLabel')
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();out=args.output.resolve()
    require(out.is_relative_to(ROOT.resolve()) and not out.exists(),'NEW_WORKSPACE_OUTPUT_REQUIRED')
    require(re.fullmatch('[A-Fa-f0-9]{64}',args.sha256) and 0<len(args.target)<=32,'INPUT_FORMAT')
    data=args.exe.read_bytes();require(sha_bytes(data)==args.sha256.upper(),'EXE_HASH');p=PE(data)
    rows=[];seen=set();total=0
    for entry in args.target:
        require(re.fullmatch('[A-Fa-f0-9]{1,8}:[A-Za-z][A-Za-z0-9_]{0,79}',entry),'TARGET_FORMAT')
        rva,label=entry.split(':');rva=int(rva,16)
        require(rva not in seen,'DUPLICATE_TARGET');seen.add(rva)
        f=p.function_range(rva)
        require(f and f['target_is_begin'] and 0<f['bytes']<=65536,'MISSING_EXACT_UNWIND_RANGE:'+label)
        total+=f['bytes'];require(total<=196608,'TOTAL_BOUND')
        rows.append(f'{rva:X}:{f["bytes"]:X}:{label}')
    require(sha_bytes(args.exe.read_bytes())==args.sha256.upper(),'EXE_CHANGED')
    out.parent.mkdir(parents=True,exist_ok=True)
    with out.open('x',encoding='ascii') as stream:stream.write('\n'.join(rows)+'\n')
    print(json.dumps(dict(targets=len(rows),bytes=total,output=str(out),process_reads=0,game_calls=0)))

if __name__=='__main__':main()
