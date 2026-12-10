"""One bounded read-only tooltip diagnosis; no strings, input, writes or game calls."""
import ctypes as c
from ctypes import wintypes as w
import hashlib
import pathlib
import struct

PID = 52084
CREATION = 134358887234585396
EXE = pathlib.Path(r'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe')
HASH = 'C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF'
CONTEXT = 0x4eef4157700
SOURCES = (0x4efa3b11200, 0x4efa3b13c00, 0x4efa3b16600, 0x4efa3b17200)
k = c.WinDLL('kernel32', use_last_error=True)
k.OpenProcess.argtypes = [w.DWORD, w.BOOL, w.DWORD]
k.OpenProcess.restype = w.HANDLE
k.ReadProcessMemory.argtypes = [w.HANDLE, c.c_void_p, c.c_void_p, c.c_size_t, c.POINTER(c.c_size_t)]
k.GetProcessTimes.argtypes = [w.HANDLE, c.POINTER(w.FILETIME), c.POINTER(w.FILETIME), c.POINTER(w.FILETIME), c.POINTER(w.FILETIME)]
k.CloseHandle.argtypes = [w.HANDLE]
k.QueryFullProcessImageNameW.argtypes = [w.HANDLE, w.DWORD, w.LPWSTR, c.POINTER(w.DWORD)]
assert hashlib.file_digest(EXE.open('rb'), 'sha256').hexdigest().upper() == HASH
p = k.OpenProcess(0x1010, False, PID)
if not p:
    raise c.WinError(c.get_last_error())
lines = [f'TT_METADATA pid={PID} creation={CREATION} exe_sha256={HASH} payloads=0 writes=0 game_calls=0']
def emit(s):
    lines.append(s)
def read(at, size):
    assert 0x10000 <= at <= 0x7fffffffffff and size <= 0x2000
    b = c.create_string_buffer(size)
    n = c.c_size_t()
    if not k.ReadProcessMemory(p, at, b, size, c.byref(n)) or n.value != size:
        raise c.WinError(c.get_last_error())
    return b.raw
def u64(at):
    return struct.unpack('<Q', read(at, 8))[0]
def u32(at):
    return struct.unpack('<I', read(at, 4))[0]
try:
    ft = [w.FILETIME() for _ in range(4)]
    assert k.GetProcessTimes(p, *[c.byref(t) for t in ft])
    assert ft[0].dwLowDateTime + (ft[0].dwHighDateTime << 32) == CREATION
    image = c.create_unicode_buffer(32768)
    length = w.DWORD(len(image))
    assert k.QueryFullProcessImageNameW(p, 0, image, c.byref(length))
    assert pathlib.Path(image.value) == EXE
    # Image base is obtained through the process' explicitly requested module.
    ps = c.WinDLL('psapi', use_last_error=True)
    ps.EnumProcessModules.argtypes = [w.HANDLE, c.POINTER(c.c_void_p), w.DWORD, c.POINTER(w.DWORD)]
    modules = (c.c_void_p * 1)()
    needed = w.DWORD()
    assert ps.EnumProcessModules(p, modules, c.sizeof(modules), c.byref(needed))
    base = modules[0]
    emit(f'BASE {base:x}')
    array = u64(CONTEXT + 0x260)
    capacity, count = u32(CONTEXT + 0x268), u32(CONTEXT + 0x26c)
    emit(f'CALLBACK_HEADER array={array:x} capacity={capacity} count={count} candidates={u32(CONTEXT+0x1cc)}')
    if count <= capacity <= 256 and count <= 32:
        for i in range(count):
            at = array + i * 0x50
            owner, functor = u64(at), u64(at + 0x40)
            owner_vt, functor_vt, bound = 0, 0, 0
            if owner:
                owner_vt = u64(owner) - base
            if functor:
                functor_vt, bound = u64(functor) - base, u64(functor+8)
            emit(f'CALLBACK index={i} owner={owner:x} owner_vt={owner_vt:x} functor={functor:x} functor_vt={functor_vt:x} bound_owner={bound:x}')
            if owner and owner_vt == 0x62f0648 and functor_vt == 0x642db60 and bound == owner:
                registry, cache, sentinel = u64(owner+0x10), u64(owner+0x28), u64(owner+0x88)
                emit(f'MANAGER registry={registry:x} capacity={u32(owner+0x18)} count={u32(owner+0x1c)} cache_vector={cache:x} sentinel={sentinel:x}')
                if cache:
                    emit(f'MANAGER_CACHE array={u64(cache):x} capacity={u32(cache+8)} count={u32(cache+0xc)} allocator={u64(cache+0x10)-base:x}')
                if sentinel:
                    emit(f'MANAGER_SENTINEL index={u32(sentinel)} widget={u64(sentinel+8):x} manager={u64(sentinel+0x10):x} stable={int(read(sentinel,24)==read(sentinel,24))}')
    for source in SOURCES:
        vt, context = u64(source), u64(source + 0xe0)
        definition, text = u64(source + 0x1d8), u64(source + 0x1d0)
        cache = u64(definition + 0x58) if definition else 0
        emit(f'SOURCE widget={source:x} vt={vt-base:x} context={context:x} same_context={int(context==CONTEXT)} flags={u32(source+0xd8):x} text_ref={text:x} definition={definition:x} cache={cache:x}')
        table, used, mask = u64(source+0x1b0), u32(source+0x1b8), u32(source+0x1bc)
        probe = read(source+0x1c0, 1)[0]
        matches = 0
        if table and mask < 1024 and used <= mask+1 and mask+1+probe <= 1024:
            for slot in range(mask+1+probe):
                at = table + slot*0x30
                occupied = read(at+4, 1)[0]
                if occupied in (0, 255):
                    continue
                tag = u64(at+8)
                if tag & ~1 != base+0x75ed6e8:
                    continue
                matches += 1
                payload = u64(at+0x10) if tag & 1 else at+0x10
                extra_ref = u64(payload+0x10)
                emit(f'SOURCE_EXTRA source={source:x} slot={slot} type_rva=75ed6e8 ref={extra_ref:x}')
                if extra_ref:
                    fn48, fn88 = u64(extra_ref+0x48), u64(extra_ref+0x88)
                    emit(f'SOURCE_EXTRA_REF source={source:x} vt={u64(extra_ref)-base:x} refcount={u32(extra_ref+8)} widget_callable_present={int(bool(fn48))} args_callable_present={int(bool(fn88))} callable_vt48={u64(fn48)-base if fn48 else 0:x} callable_vt88={u64(fn88)-base if fn88 else 0:x} stored_fn48={u64(fn48+8)-base if fn48 else 0:x} stored_fn88={u64(fn88+8)-base if fn88 else 0:x}')
        emit(f'SOURCE_EXTRA_END source={source:x} matches={matches} table_stable={int(table==u64(source+0x1b0) and used==u32(source+0x1b8) and mask==u32(source+0x1bc) and probe==read(source+0x1c0,1)[0])}')
        if cache:
            supply = u64(cache + 0xe8)
            emit(f'CACHE widget={cache:x} vt={u64(cache)-base:x} context={u64(cache+0xe0):x} parent={u64(cache+0xf0):x} flags={u32(cache+0xd8):x} supply={supply:x} bound_source={u64(supply+0xf8) if supply else 0:x} children={u32(cache+0x104)}')
    emit(f'END callback_header_stable={int(array==u64(CONTEXT+0x260) and capacity==u32(CONTEXT+0x268) and count==u32(CONTEXT+0x26c))}')
finally:
    k.CloseHandle(p)
report = pathlib.Path('build/reports/tooltip-runtime-metadata-52084-20261008.txt')
report.write_text('\n'.join(lines)+'\n', encoding='utf-8')
print('\n'.join(lines))
