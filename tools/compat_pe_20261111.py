"""Bounded metadata-only PE/RTTI compatibility survey for EU5 build 26377361.

Reads the installed image in place. No game/code-body copies, process reads,
imports of game modules, execution, installation or runtime admission.
"""
from __future__ import annotations
import argparse
import collections
import datetime
import hashlib
import json
from pathlib import Path
import re
import struct

ROOT = Path(__file__).resolve().parent.parent
EXPECTED = "DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33"
OLD = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
EXE = Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
OLD_FAMILIES = ROOT / 'build/reports/tooltip-class-families-20261020-181506-748317-10e842ad.json'
OLD_START = ROOT / 'build/reports/diagnostic-bridge-start-20261028-63.json'
OLD_FRONT = ROOT / 'build/reports/new-game-rtti-20261003.txt'
TARGETS = {
    'Widget_and_root_layer': '.?AVCPdxGuiWidget@@',
    'Window': '.?AVCPdxGuiWindow@@',
    'Container': '.?AVCPdxGuiContainer@@',
    'ButtonBase': '.?AVCPdxGuiButtonBase@@',
    'Button': '.?AVCPdxGuiUberButton@@',
    'Textbox': '.?AVCPdxGuiUberTextbox@@',
    'TextboxBase': '.?AVCPdxGuiTextbox@@',
    'UberWidget_mainmenu_and_credits_windows': '.?AV?$CPdxGuiUberWidget@VCPdxGuiWidget@@@@',
    'UberTextboxTemplate': '.?AV?$CPdxGuiUberWidget@VCPdxGuiTextbox@@@@',
    'HBoxLayout': '.?AVCPdxGuiUberHBoxLayout@@',
    'VBoxLayout': '.?AVCPdxGuiUberVBoxLayout@@',
    'FrontEndMainView_model': '.?AVCFrontEndMainView@@',
    'CreditsWindow_model': '.?AVCJominiCreditsWindow@@',
    'CreditsView_model': '.?AVCJominiFrontEndCreditsView@@',
    'ContextMenu': '.?AVCPdxGuiContextMenu@@',
    'ScrollAreaBase': '.?AVCPdxGuiScrollArea@@',
    'ScrollArea': '.?AVCPdxGuiUberScrollArea@@',
    'UberScrollAreaTemplate': '.?AV?$CPdxGuiUberWidget@VCPdxGuiScrollArea@@@@',
    'GuiContext_candidate': '.?AUGuiContextGUI@@',
}


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def sha_bytes(data):
    return hashlib.sha256(data).hexdigest().upper()


def hexv(value):
    return f'{value:X}'


class PE:
    def __init__(self, data):
        self.data = data
        require(data[:2] == b'MZ', 'MZ')
        pe = self.at(0x3c, '<I')[0]
        require(data[pe:pe+4] == b'PE\0\0', 'PE_SIGNATURE')
        machine, count, stamp, _, _, opts, characteristics = self.at(pe+4, '<HHIIIHH')
        opt = pe+24
        require(machine == 0x8664 and self.at(opt, '<H')[0] == 0x20b, 'AMD64_PE32_PLUS')
        require(1 <= count <= 96 and opts >= 240, 'PE_COUNTS')
        self.base = self.at(opt+24, '<Q')[0]
        self.image_size, self.header_size = self.at(opt+56, '<II')
        self.sections = []
        for i in range(count):
            at = opt+opts+i*40
            name = data[at:at+8].split(b'\0')[0].decode('ascii')
            virtual_size, rva, raw_size, raw_offset = self.at(at+8, '<IIII')
            flags = self.at(at+36, '<I')[0]
            require(raw_offset+raw_size <= len(data), 'SECTION_FILE_BOUND')
            self.sections.append(dict(name=name, rva=rva, virtual_size=virtual_size,
                                      raw_size=raw_size, raw_offset=raw_offset, characteristics=flags))
        number = self.at(opt+108, '<I')[0]
        require(number >= 16, 'DIRECTORIES')
        self.directories = [self.at(opt+112+i*8, '<II') for i in range(16)]
        self.metadata = dict(machine=hexv(machine), optional_magic='20B', image_base=hexv(self.base),
            image_size=self.image_size, file_size=len(data), entry_rva=hexv(self.at(opt+16, '<I')[0]),
            coff_timestamp=stamp, linker_version=list(data[opt+2:opt+4]), characteristics=hexv(characteristics),
            subsystem=self.at(opt+68, '<H')[0], dll_characteristics=hexv(self.at(opt+70, '<H')[0]),
            sections=[{k: hexv(v) if k in ('rva','characteristics') else v for k,v in s.items()} for s in self.sections])

    def at(self, offset, fmt):
        require(0 <= offset <= len(self.data)-struct.calcsize(fmt), 'FILE_BOUND')
        return struct.unpack_from(fmt, self.data, offset)

    def raw(self, rva, size=1):
        matches = [s['raw_offset']+rva-s['rva'] for s in self.sections
                   if s['rva'] <= rva and 0 < size <= s['raw_size']-(rva-s['rva'])]
        if not matches and 0 <= rva and rva+size <= self.header_size:
            return rva
        require(len(matches) == 1, 'RVA_BOUND')
        return matches[0]

    def fields(self, rva, fmt):
        return self.at(self.raw(rva, struct.calcsize(fmt)), fmt)

    def string(self, rva, limit=512):
        start = self.raw(rva)
        end = self.data.find(b'\0', start, min(start+limit, len(self.data)))
        require(end >= start, 'STRING_BOUND')
        self.raw(rva, end-start+1)
        return self.data[start:end].decode('ascii')

    def executable(self, rva):
        return any(s['rva'] <= rva < s['rva']+s['virtual_size'] and s['characteristics'] & 0x20000000 for s in self.sections)

    def find(self, needle, section_names):
        hits = []
        for s in self.sections:
            if s['name'] not in section_names:
                continue
            start, end = s['raw_offset'], s['raw_offset']+s['raw_size']
            pos = self.data.find(needle, start, end)
            while pos >= 0:
                hits.append(s['rva']+pos-start)
                require(len(hits) <= 8192, 'SEARCH_HIT_LIMIT')
                pos = self.data.find(needle, pos+1, end)
        return hits

    def type_name(self, td):
        name = self.string(td+16)
        require(name.startswith(('.?AV', '.?AU')), 'RTTI_NAME')
        return name

    def hierarchy(self, rva):
        signature, attributes, count, array = self.fields(rva, '<IIII')
        require(signature == 0 and 0 < count <= 128, 'RTTI_HIERARCHY')
        rows = []
        for i in range(count):
            descriptor = self.fields(array+i*4, '<I')[0]
            td, contained, mdisp, pdisp, vdisp, attrs = self.fields(descriptor, '<IIiiiI')
            require(contained < count, 'RTTI_BASE_COUNT')
            rows.append(dict(name=self.type_name(td), descriptor_rva=hexv(td),
                             contained=contained, pmd=[mdisp,pdisp,vdisp], attributes=attrs))
        return dict(attributes=attributes, bases=rows)

    def locate_type(self, exact_name):
        td_list = [rva-16 for rva in self.find(exact_name.encode()+b'\0', ('.data','.rdata'))]
        descriptors = []
        rejected = collections.Counter()
        for td in td_list:
            require(self.type_name(td) == exact_name, 'TYPE_DESCRIPTOR_NAME')
            candidates = []
            for hit in self.find(struct.pack('<I', td), ('.rdata',)):
                col = hit-12
                try:
                    sig, offset, cd, own_td, hierarchy, own = self.fields(col, '<IIIIII')
                    if sig != 1 or own != col or own_td != td:
                        continue
                    bases = self.hierarchy(hierarchy)
                    require(bases['bases'][0]['name'] == exact_name, 'RTTI_FIRST_BASE')
                    for entry in self.find(struct.pack('<Q', self.base+col), ('.rdata',)):
                        vt = entry+8
                        require(vt % 8 == 0, 'VT_ALIGNMENT')
                        slots = []
                        for i in range(512):
                            target = self.fields(vt+i*8, '<Q')[0]-self.base
                            if not self.executable(target):
                                break
                            slots.append(dict(offset=hexv(i*8), rva=hexv(target), pdata=self.function_range(target)))
                        require(slots, 'VT_NO_EXECUTABLE_SLOTS')
                        candidates.append(dict(vtable_rva=hexv(vt), col_rva=hexv(col),
                            object_offset=offset, constructor_displacement_offset=cd,
                            hierarchy_rva=hexv(hierarchy), hierarchy=bases,
                            executable_slot_count=len(slots), slot_scan_limit_reached=len(slots)==512,
                            slots=slots))
                except (ValueError, UnicodeError, struct.error) as error:
                    rejected[str(error)] += 1
            unique = {row['vtable_rva']: row for row in candidates}
            descriptors.append(dict(type_descriptor_rva=hexv(td), tables=list(sorted(unique.values(), key=lambda row:int(row['vtable_rva'],16)))))
        primary = [row for d in descriptors for row in d['tables'] if row['object_offset'] == 0 and row['constructor_displacement_offset'] == 0]
        return dict(name=exact_name, descriptor_count=len(descriptors), descriptors=descriptors,
                    primary_vtable_count=len(primary), primary_vtable_rvas=[row['vtable_rva'] for row in primary],
                    unique_primary_anchor=len(descriptors)==1 and len(primary)==1,
                    rejected_candidate_reasons=dict(rejected))

    def function_range(self, target):
        rva, size = self.directories[3]
        require(size % 12 == 0, 'PDATA_SIZE')
        start = self.raw(rva,size)
        lo, hi = 0, size//12
        while lo < hi:
            mid = (lo+hi)//2
            begin = self.at(start+mid*12,'<I')[0]
            if begin <= target:
                lo = mid+1
            else:
                hi = mid
        if not lo:
            return None
        begin, end, unwind = self.at(start+(lo-1)*12,'<III')
        if begin <= target < end:
            return dict(begin_rva=hexv(begin),end_rva=hexv(end),unwind_rva=hexv(unwind),
                        target_is_begin=begin==target,bytes=end-begin)
        return None

    def imports(self):
        output = []
        for kind, index, descriptor_size in [('normal',1,20),('delay',13,32)]:
            rva, size = self.directories[index]
            if not rva:
                continue
            require(descriptor_size <= size <= 1024*1024, 'IMPORT_DIRECTORY_BOUND')
            for i in range(min(size//descriptor_size, 1024)):
                values = self.fields(rva+i*descriptor_size, '<'+'I'*(descriptor_size//4))
                if not any(values):
                    break
                if kind == 'normal':
                    lookup, timestamp, forwarder, name, iat = values
                    lookup = lookup or iat
                else:
                    attributes, name, module, iat, lookup, bound, unload, timestamp = values
                    require(attributes & 1, 'DELAY_IMPORT_NOT_RVA')
                dll = self.string(name,256)
                symbols = []
                for n in range(8192):
                    thunk = self.fields(lookup+n*8, '<Q')[0]
                    if not thunk:
                        break
                    if thunk >> 63:
                        symbols.append(dict(ordinal=thunk & 0xffff, iat_rva=hexv(iat+n*8)))
                    else:
                        hint = self.fields(thunk,'<H')[0]
                        symbols.append(dict(name=self.string(thunk+2,512), hint=hint, iat_rva=hexv(iat+n*8)))
                else:
                    raise ValueError('IMPORT_SYMBOL_LIMIT')
                output.append(dict(kind=kind, dll=dll, descriptor_rva=hexv(rva+i*descriptor_size), symbol_count=len(symbols), symbols=symbols))
            else:
                raise ValueError('IMPORT_DESCRIPTOR_TERMINATOR')
        return output


def instruction_anchors(pe, names):
    import sys
    local = (ROOT/'build/tools/capstone-local').resolve()
    sys.path.insert(0,str(local))
    import capstone
    from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM, CS_OP_IMM, CS_AC_WRITE
    from capstone.x86_const import X86_REG_RIP
    module = Path(capstone.__file__).resolve()
    require(module.is_relative_to(local),'CAPSTONE_ORIGIN')
    decoder = Cs(CS_ARCH_X86,CS_MODE_64)
    decoder.detail = True
    targets = collections.defaultdict(list)
    for name in names:
        for target in pe.find(name.encode()+b'\0',('.rdata','.data')):
            targets[target].append(name)
    references = []
    code_sections = [s for s in pe.sections if s['characteristics'] & 0x20000000]
    # Decode only candidate x64 RIP-relative LEAs that point at the six named seeds.
    pattern = re.compile(rb'[\x48\x4c]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d]....',re.S)
    for section in code_sections:
        code = pe.data[section['raw_offset']:section['raw_offset']+section['raw_size']]
        for match in pattern.finditer(code):
            at = section['rva']+match.start()
            target = at+7+struct.unpack_from('<i',match[0],3)[0]
            if target not in targets:
                continue
            decoded = list(decoder.disasm(match[0],pe.base+at,count=1))
            require(len(decoded)==1 and decoded[0].mnemonic=='lea' and decoded[0].size==7,'XREF_DECODE')
            ins = decoded[0]
            require(any(o.type==CS_OP_MEM and o.mem.base==X86_REG_RIP and ins.address+ins.size+o.mem.disp-pe.base==target for o in ins.operands),'XREF_OPERAND')
            references.append(dict(instruction_rva=hexv(at),target_rva=hexv(target),seed_names=targets[target],
                                   reference_kind='rip_relative_lea',pdata=pe.function_range(at)))
            require(len(references)<=1024,'XREF_LIMIT')
    functions = {}
    for ref in references:
        if ref['pdata']:
            functions[ref['pdata']['begin_rva']]=ref['pdata']
    summaries = []
    for key, function in sorted(functions.items(),key=lambda item:int(item[0],16)):
        begin,end = int(function['begin_rva'],16),int(function['end_rva'],16)
        if end-begin>65536:
            summaries.append(dict(pdata=function,decoded=False,reason='function_exceeds_64KiB_bound'))
            continue
        blob = pe.data[pe.raw(begin,end-begin):pe.raw(begin,end-begin)+end-begin]
        decoded = list(decoder.disasm(blob,pe.base+begin))
        require(len(decoded)<=32768,'FUNCTION_INSTRUCTION_LIMIT')
        coverage = sum(i.size for i in decoded)
        fields = collections.Counter()
        rip_targets = collections.defaultdict(set)
        calls = collections.Counter()
        for ins in decoded:
            for operand in ins.operands:
                if operand.type == CS_OP_MEM:
                    if operand.mem.base == X86_REG_RIP:
                        target = ins.address+ins.size+operand.mem.disp-pe.base
                        if 0 <= target < pe.image_size:
                            rip_targets[hexv(target)].add('write' if operand.access & CS_AC_WRITE else 'read_or_address')
                    elif operand.access & CS_AC_WRITE and operand.mem.base and not operand.mem.index:
                        base_name = ins.reg_name(operand.mem.base)
                        if base_name not in ('rsp','rbp') and 0 <= operand.mem.disp <= 0x1000:
                            fields[(base_name,hexv(operand.mem.disp),operand.size)] += 1
                elif ins.mnemonic=='call' and operand.type==CS_OP_IMM:
                    target = operand.imm-pe.base
                    if pe.executable(target):
                        calls[hexv(target)] += 1
        summaries.append(dict(pdata=function,decoded=True,linear_decode_complete=coverage==len(blob),
            instruction_count=len(decoded),object_memory_write_shapes=[dict(base=key[0],offset=key[1],width=key[2],count=value) for key,value in sorted(fields.items())],
            rip_data_references=[dict(rva=key,access=sorted(value)) for key,value in sorted(rip_targets.items(),key=lambda item:int(item[0],16))],
            direct_call_targets=[dict(rva=key,count=value,pdata=pe.function_range(int(key,16))) for key,value in sorted(calls.items(),key=lambda item:int(item[0],16))]))
    return dict(source='Capstone candidate verification and bounded metadata summaries, not Ghidra',
                capstone_version=capstone.__version__,capstone_module=str(module.relative_to(ROOT)),capstone_module_sha256=sha_bytes(module.read_bytes()),
                reference_count=len(references),references=references,functions=summaries,
                limitations=['LEA byte pattern hits are candidate references; enclosing .pdata and linear decode do not alone establish control flow.',
                             'Memory write shapes are register-relative observations, not proven object fields or ownership.',
                             'Other instruction encodings and indirect references are outside this bounded search.'])



def layout_evidence(pe):
    """Verify manually interpreted field witnesses, export metadata only."""
    import sys
    local = (ROOT/'build/tools/capstone-local').resolve()
    sys.path.insert(0, str(local))
    import capstone
    from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_MEM, CS_OP_IMM
    from capstone.x86_const import X86_REG_RIP
    require(Path(capstone.__file__).resolve().is_relative_to(local), 'CAPSTONE_ORIGIN')
    decoder = Cs(CS_ARCH_X86, CS_MODE_64)
    decoder.detail = True
    cache = {}
    def instruction(at):
        if at not in cache:
            # These witnesses are established instruction boundaries, not scans.
            off = pe.raw(at, 15)
            rows = list(decoder.disasm(pe.data[off:off+15], pe.base+at, count=1))
            require(len(rows) == 1, 'LAYOUT_DECODE')
            cache[at] = rows[0]
        return cache[at]
    def mem(at, operation, base, offset, width, index=None, target=None):
        ins = instruction(at)
        require(ins.mnemonic == operation, 'LAYOUT_OPERATION_'+hexv(at))
        matches = [o for o in ins.operands if o.type == CS_OP_MEM and
                   ins.reg_name(o.mem.base) == base and o.mem.disp == offset and
                   o.size == width and (index is None or ins.reg_name(o.mem.index) == index)]
        require(len(matches) == 1, 'LAYOUT_MEMORY_'+hexv(at))
        if target is not None:
            require(matches[0].mem.base == X86_REG_RIP and ins.address+ins.size+offset-pe.base == target, 'LAYOUT_RIP')
        return dict(instruction_rva=hexv(at), field_offset=hexv(offset) if base != 'rip' else None,
                    width=width, register_base=base, index_register=index,
                    global_rva=hexv(target) if target is not None else None,
                    pdata=pe.function_range(at), instruction_validated=True)
    def rip(at, target):
        ins = instruction(at)
        ops = [o for o in ins.operands if o.type == CS_OP_MEM and o.mem.base == X86_REG_RIP]
        require(len(ops) == 1, 'LAYOUT_RIP_OPERAND')
        return mem(at, 'lea', 'rip', ops[0].mem.disp, ops[0].size, target=target)
    def immediate(at, operation, value):
        ins = instruction(at)
        require(ins.mnemonic == operation and any(o.type == CS_OP_IMM and o.imm == value for o in ins.operands), 'LAYOUT_IMMEDIATE')
        return dict(instruction_rva=hexv(at), constant=hexv(value), instruction_validated=True,
                    pdata=pe.function_range(at))
    def fact(name, offset, evidence, interpretation, historical_offset=None):
        return dict(name=name, offset_hex=offset, historical_offset_hex=historical_offset,
                    evidence=evidence, interpretation=interpretation, proof_kind='static_instruction_and_dataflow', runtime_confirmed=False)
    facts = [
        fact('gui_context_registry', 'FB86328',
             [rip(x,0xFB86310) for x in [0x6AC333,0x6AC859,0xB0A7C5,0x5ABD644]] +
             [immediate(0x5B00F49,'cmp',16),immediate(0x5B0122E,'shl',4),
              mem(0x5B012B8,'mov','rsi',0x18,8,'rbx'),mem(0x5B012BD,'mov','rsi',0x20,1,'rbx'),
              mem(0x5B012AC,'mov','rsi',0x20,1,'rbx'),mem(0x5ABD745,'cmp','rsi',0x20,1,'rax')],
             'Four callers pass manager FB86310 to resolver 5ABD660. Its first argument is forwarded to bounded registrar 5B00F20 and writer 5B01100. Records start at manager+18, stride10 hex; pointer+0 and occupied byte+8. The registrar tests index <16. Occupancy is allocation/lifetime metadata, not visibility.', '75DE0A8'),
        fact('context_root', 'D8', [mem(0x5B91F36,'mov','rbx',0xD8,8)],
             'Constructor writes the newly constructed CPdxGuiWidget later assigned _root_ into original context +D8. Ghidra identity interpretation independently checked against constructor instructions.', 'D8'),
        fact('context_tooltip_root', 'E0', [mem(0x5B921D7,'mov','rsi',0xE0,8)],
             'Constructor writes a separately constructed CPdxGuiWidget later assigned _tooltip_root_ into context +E0.', 'E0'),
        fact('widget_context', 'E0', [mem(0x90B929D,'mov','rax',0xE0,8)],
             'Widget constructor preserves this in RAX and stores its second argument RDX at +E0; both root constructors pass their context there.', 'E0'),
        fact('widget_name', '198', [mem(0x5B94E7B,'lea','r12',0x198,8)],
             'Layer creator passes widget+198 to CString assignment with requested layer name or _layer_; Ghidra also shows root names assigned at +198.', '198'),
        fact('widget_parent', 'F0', [mem(0x90C39A6,'cmp','rcx',0xF0,8),mem(0x90C3BED,'mov','rsi',0xF0,8)],
             'Attachment routine 90C3990 compares old parent with second argument, removes child from old parent array, stores new parent, then appends this to the new parent children.', 'F0'),
        fact('children_pointer', 'F8', [mem(0x90C39F9,'mov','rdx',0xF8,8),mem(0x90C3CF9,'mov','rdi',0xF8,8)],
             'Parent child list pointer, used with eight-byte entries by attachment/removal routine.', 'F8'),
        fact('children_capacity', '100', [mem(0x90C3C22,'cmp','rdi',0x100,4),mem(0x90C3D00,'mov','rdi',0x100,4)],
             'Child count compared against capacity before growth; growth stores new capacity.', '100'),
        fact('children_count', '104', [mem(0x90C39EF,'mov','rdx',0x104,4),mem(0x90C3D09,'mov','rdi',0x104,4)],
             'Bound for child iteration and append/removal count.', '104'),
        fact('widget_flags', 'D8', [mem(0x90B9277,'mov','rax',0xD8,2),mem(0x90C63EA,'movzx','rcx',0xD8,1),mem(0x90C6406,'mov','rsi',0xD8,1)],
             'Widget constructor initializes low flag bits; show/hide routine tests and changes low flag byte. This does not prove all historic state combinations or runtime visibility.', 'D8'),
        fact('widget_alpha_initialization', '110', [mem(0x90B92C0,'vmovups','rax',0x110,16)],
             'Constructor broadcasts float 1.0 from BE12058 and initializes four float positions starting +110. Runtime meaning of each alpha field still needs confirmation.', '110'),
        fact('textbox_text', '3C0', [mem(0x53E9580,'lea','rcx',0x3C0,8),mem(0x53D07A7,'movzx','rsi',0x3CF,1),mem(0x53D07B4,'mov','rsi',0x3C8,4),mem(0x53D07D5,'lea','rsi',0x3C0,8)],
             'Textbox slot258 returns this+3C0 directly. Setter slot278 reads tag at string+F and heap length at string+8 before processing this+3C0. This is a changed field and changed late vtable slot compared with historical text setter slot280.', '3C8'),
        fact('button_child_caption_candidate', '900', [mem(0xA0B8D97,'mov','rcx',0x900,8),mem(0xA0B91FC,'mov','rsi',0x900,8),mem(0xA0B920D,'mov','rsi',0x900,8)],
             'Button callback reads the retained child at +900; slot218 detaches the previous child and stores its replacement. Type, name and stable live association still need confirmation; no first-Textbox substitution is authorized.', '908'),
    ]
    require(pe.fields(0xBE12058,'<f')[0] == 1.0, 'ALPHA_CONSTANT')
    ghidra = (Path.home() / 'AppData/Local/Temp/eu5-ghidra-static' / 'compat-db67-20261111-020704-f4ff224db16d4092a0af7176580f9163/targets.txt')
    source = dict(path=str(ghidra),sha256=sha_bytes(ghidra.read_bytes()),
                  used_sections=['GuiContextConstructor','GuiLayerCreate'],
                  note='Only decompilation used; first report instruction section is incomplete. Exact witnesses independently checked with Capstone.') if ghidra.exists() else None
    ranges = [dict(rva=hexv(x),pdata=pe.function_range(x)) for x in [0x5ABD640,0x5ABD660,0x5B00F20,0x5B01100,0x90B91C0,0x90C3990,0x90C63E0,0x53D0660,0xA0B9170,0xA0B2FB0]]
    return dict(kind='CompatibilityLayout20261111',exe_sha256=EXPECTED,source='PE and bounded Capstone verification plus cited transient Ghidra decompilation',
                facts=facts,related_functions=ranges,ghidra_source=source,
                button_block_leaf=dict(begin_rva='A0B7BF0',next_pdata_begin_rva='A0B7E50',pdata=None,
                    note='First RET is not function end; branches reach A0B7E3A. The interval is an analysis bound, not a proven exact function body.'),
                limitations=['Static offsets do not authorize production calls or replace live identity/state/parent-child checks.',
                    'The old EXE is unavailable; historical offsets are repository contracts, not a newly decoded old image.',
                    'The registry bound comparison has a signed form; callers and runtime code must separately reject negative or out-of-range indexes.',
                    'RTTI CTagTooltipHelper shifts by -8 in Uber variants; base widget fields above retain their prior offsets. No global layout delta is assumed.'],
                process_reads=0,native_calls=0,game_started=False,code_body_export_bytes=0)

def historical():
    families = json.loads(OLD_FAMILIES.read_text(encoding='utf-8-sig'))
    start = json.loads(OLD_START.read_text(encoding='utf-8-sig'))
    front = OLD_FRONT.read_text(encoding='utf-8-sig')
    require(families['exe_sha256'] == OLD and start['ExeHash'] == OLD and 'EXE_SHA256='+OLD in front, 'HISTORICAL_PROVENANCE')
    return families, dict(exe_sha256=OLD, steam_build_id='24187685',
        image_size=start['LoadedExeSize'], image_size_origin='historical_loaded_module_not_fresh_PE_read',
        file_version=start['ExeVersion'], pe_headers_imports_available_in_selected_reports=False,
        references=[dict(path=str(p.relative_to(ROOT)),sha256=sha_bytes(p.read_bytes())) for p in (OLD_FAMILIES,OLD_START,OLD_FRONT)]), front


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,default=EXE)
    parser.add_argument('--out',type=Path,default=ROOT/'build/reports/compat-pe-20261111.json')
    args = parser.parse_args()
    before = args.exe.stat()
    data = args.exe.read_bytes()
    require(sha_bytes(data) == EXPECTED, 'EXE_HASH')
    pe = PE(data)
    family, old, front = historical()
    old_by_name = collections.defaultdict(list)
    for row in family['rows']:
        old_by_name[row['name']].append(row)
    records = []
    for role,name in TARGETS.items():
        row = pe.locate_type(name)
        row['role'] = role
        row['historical_vtables'] = [oldrow['vtable'] for oldrow in old_by_name[name]]
        if name == '.?AVCFrontEndMainView@@':
            row['historical_vtables'] = re.findall(r'VTABLE rva=([0-9A-F]+)',front)
        row['historical_comparison'] = []
        for descriptor in row['descriptors']:
            for table in descriptor['tables']:
                if table['object_offset'] != 0:
                    continue
                for prior in old_by_name[name]:
                    same_bases = [(b['name'],b['pmd'],b['attributes']) for b in prior['bases']] == [(b['name'],b['pmd'],b['attributes']) for b in table['hierarchy']['bases']]
                    slots = {s['offset']:s['rva'] for s in table['slots']}
                    row['historical_comparison'].append(dict(old_vtable=prior['vtable'], new_vtable=table['vtable_rva'], same_base_names_pmd_attributes=same_bases,
                        method_rvas_old_new={offset:dict(old=prior[key],new=slots.get(offset)) for offset,key in [('70','dispatch'),('78','apply'),('C8','flush')]}))
        records.append(row)
    after = args.exe.stat()
    require((before.st_size,before.st_mtime_ns)==(after.st_size,after.st_mtime_ns), 'EXE_METADATA_CHANGED')
    require(sha_bytes(args.exe.read_bytes())==EXPECTED,'EXE_CHANGED_AFTER')
    imports = pe.imports()
    names = ['_root_','_layer_','_tooltip_root_','mainmenu_panel','JominiFrontEndCreditsView','JominiCreditsWindow']
    anchors = instruction_anchors(pe,names)
    layout = layout_evidence(pe)
    require(sha_bytes(args.exe.read_bytes())==EXPECTED,'EXE_CHANGED_AT_FINAL')
    report = dict(kind='CompatibilityPeRtti20261111',created_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        source='direct_PE_metadata_RTTI_and_imports_not_Ghidra_not_runtime',exe_path=str(args.exe),exe_sha256=EXPECTED,
        exe_hash_confirmed_before_after=True,steam_build_id='26377361',script_sha256=sha_bytes(Path(__file__).read_bytes()),
        pe=pe.metadata,historical=old,instruction_anchors=anchors,image_size_delta=pe.image_size-old['image_size'],
        image_size_ratio=pe.image_size/old['image_size'],types=records,
        imports=imports,import_dll_count=len(imports),import_symbol_count=sum(x['symbol_count'] for x in imports),
        gui_name_string_rvas={name:[hexv(x) for x in pe.find(name.encode()+b'\0',('.rdata','.data'))] for name in names},
        root_type_notes=['Historical _root_, _layer_ and _tooltip_root_ use the same CPdxGuiWidget family; a name does not establish a distinct RTTI type.',
                         'Historical mainmenu_panel and both Credits widget windows use CPdxGuiUberWidget<CPdxGuiWidget>; Credits model RTTI is separate.',
                         'Global GUI context registry resolves through instruction dataflow to FB86328; see the separate compat-layout report. RTTI alone did not establish it.'],
        process_reads=0,native_calls=0,game_started=False,game_copy_bytes=0,code_body_export_bytes=0,
        limitations=['Exact type names and unique primary tables are static anchors only, not layout, state, callback ABI or runtime proof.',
                     'No uniform RVA delta is assumed. Slot RVA correspondence does not prove equivalent behavior.',
                     'No old EXE is available to this tool; the historical comparison uses only the cited metadata reports.',
                     'No direct historical PE header/import inventory was present in the selected reports.'])
    args.out.parent.mkdir(parents=True,exist_ok=True)
    args.out.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    layout_path = args.out.with_name('compat-layout-20261111.json')
    layout.update(created_utc=report['created_utc'],script_sha256=report['script_sha256'],exe_hash_confirmed_before_after=True)
    layout_path.write_text(json.dumps(layout,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print('LAYOUT_REPORT='+str(layout_path))
    print('REPORT='+str(args.out))
    print('IMAGE_SIZE='+hexv(pe.image_size)+' IMPORT_DLLS='+str(len(imports)))
    for row in records:
        print(row['role']+': descriptors='+str(row['descriptor_count'])+' primary='+','.join(row['primary_vtable_rvas'])+' unique='+str(row['unique_primary_anchor']))


if __name__ == '__main__':
    main()