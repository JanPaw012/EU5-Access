"""Read-only MSVC RTTI links for named classes of the exact supported EU5 PE."""
import argparse, hashlib, pathlib, struct
p = argparse.ArgumentParser()
p.add_argument('exe', type=pathlib.Path)
p.add_argument('--name', action='append', required=True)
p.add_argument('--out', type=pathlib.Path, required=True)
a = p.parse_args()
d = a.exe.read_bytes()
digest = hashlib.sha256(d).hexdigest().upper()
if digest != 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF':
    raise SystemExit('Unsupported EXE')
pe = struct.unpack_from('<I', d, 60)[0]
base = struct.unpack_from('<Q', d, pe+48)[0]
sections=[]
for i in range(struct.unpack_from('<H', d, pe+6)[0]):
    o=pe+24+struct.unpack_from('<H', d, pe+20)[0]+40*i
    vs,va,rs,rp=struct.unpack_from('<IIII',d,o+8)
    sections.append((va,rs,rp))
def rva(off):
    for va,rs,rp in sections:
        if rp<=off<rp+rs: return va+off-rp
    raise ValueError(off)
lines=['EXE_SHA256='+digest]
for name in a.name:
    needle=name.encode()+b'\0'
    at=d.find(needle)
    if at<16: raise SystemExit('Missing RTTI '+name)
    td=rva(at-16)
    lines.append(f'TYPE name={name} descriptor={td:X}')
    q=struct.pack('<I',td)
    off=d.find(q)
    while off>=0:
        col=off-12
        if col>=0 and struct.unpack_from('<I',d,col)[0]==1:
            cr=rva(col)
            if struct.unpack_from('<I',d,col+20)[0]==cr:
                ptr=struct.pack('<Q',base+cr)
                v=d.find(ptr)
                while v>=0:
                    vr=rva(v+8)
                    offset=struct.unpack_from('<I',d,col+4)[0]
                    methods=[hex(struct.unpack_from('<Q',d,v+8+j*8)[0]-base) for j in range(12)]
                    lines.append(f'VTABLE rva={vr:X} object_offset={offset:X} col={cr:X} methods={",".join(methods)}')
                    v=d.find(ptr,v+1)
        off=d.find(q,off+1)
a.out.write_text('\n'.join(lines)+'\n',encoding='utf-8')
print('\n'.join(lines))
