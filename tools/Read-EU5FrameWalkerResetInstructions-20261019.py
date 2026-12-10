"""Exact-EXE, bounded instruction metadata for FrameWalker3168680:19A.

Preparation only until reviewed. Never opens a process or invokes EU5.
No bytes, instruction listing or decompiled body are written or printed.
The existing Ghidra contract is checked against a conservative, bounded CFG
of normal RET paths; callees and exceptional unwinding are not analyzed.
"""
import argparse
import datetime
import hashlib
import json
import pathlib
import struct
import sys
import uuid

PROJECT = pathlib.Path(__file__).resolve().parent.parent
EXE = pathlib.Path(r"C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe")
EXPECTED = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF"
START, END, TAIL, ALIAS = 0x3168680, 0x316881A, 0x31687A9, 0x316868A
CAPSTONE = (PROJECT / "build/tools/capstone-local").resolve()
REPORTS = (PROJECT / "build/reports").resolve()
VOLATILE = {"rax", "rcx", "rdx", "r8", "r9", "r10", "r11"}


class Refusal(Exception):
    pass


def require(condition, reason):
    if not condition:
        raise Refusal(reason)


def digest(path):
    value = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            value.update(chunk)
    return value.hexdigest().upper()


def exact_read(stream, offset, size, length):
    require(0 <= offset <= length and 0 <= size <= length - offset, "BOUNDED_READ_OUTSIDE_FILE")
    stream.seek(offset)
    value = stream.read(size)
    require(len(value) == size, "BOUNDED_READ_SHORT")
    return value


def function_bytes():
    """Only DOS/PE/section headers and this exact410-byte function are kept."""
    length = EXE.stat().st_size
    with EXE.open("rb") as stream:
        dos = exact_read(stream, 0, 64, length)
        require(dos[:2] == b"MZ", "DOS_HEADER")
        pe_at = struct.unpack_from("<I", dos, 0x3C)[0]
        require(64 <= pe_at <= 1024 * 1024, "PE_HEADER_BOUND")
        coff = exact_read(stream, pe_at, 24, length)
        require(coff[:4] == b"PE\0\0" and struct.unpack_from("<H", coff, 4)[0] == 0x8664, "PE_X64_HEADER")
        count, optional_size = struct.unpack_from("<H", coff, 6)[0], struct.unpack_from("<H", coff, 20)[0]
        require(1 <= count <= 96 and 64 <= optional_size <= 4096, "PE_SECTION_BOUND")
        optional = exact_read(stream, pe_at + 24, optional_size, length)
        require(struct.unpack_from("<H", optional)[0] == 0x20B, "PE32_PLUS_REQUIRED")
        image_size = struct.unpack_from("<I", optional, 56)[0]
        require(START < TAIL < END <= image_size and END - START == 0x19A, "FUNCTION_BOUND")
        table = exact_read(stream, pe_at + 24 + optional_size, count * 40, length)
        matches = []
        for index in range(count):
            at = index * 40
            rva, raw_size, raw_at = struct.unpack_from("<III", table, at + 12)
            flags = struct.unpack_from("<I", table, at + 36)[0]
            if rva <= START and END <= rva + raw_size:
                require(flags & 0x20000000, "FUNCTION_NOT_EXECUTABLE")
                matches.append(raw_at + START - rva)
        require(len(matches) == 1, "FUNCTION_SECTION_AMBIGUOUS")
        return exact_read(stream, matches[0], END - START, length)


def canonical(name):
    for whole, aliases in (
        ("rax", ("rax", "eax", "ax", "al", "ah")), ("rbx", ("rbx", "ebx", "bx", "bl", "bh")),
        ("rcx", ("rcx", "ecx", "cx", "cl", "ch")), ("rdx", ("rdx", "edx", "dx", "dl", "dh")),
        ("rsi", ("rsi", "esi", "si", "sil")), ("rdi", ("rdi", "edi", "di", "dil")),
        ("rbp", ("rbp", "ebp", "bp", "bpl")), ("rsp", ("rsp", "esp", "sp", "spl")),
    ):
        if name in aliases:
            return whole
    for index in range(8, 16):
        whole = f"r{index}"
        if name in (whole, whole + "d", whole + "w", whole + "b"):
            return whole
    return name


def analyze(report):
    sys.path.insert(0, str(CAPSTONE))
    import capstone
    from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_REG, CS_OP_MEM, CS_OP_IMM, CS_GRP_CALL, CS_GRP_JUMP, CS_GRP_RET, CS_AC_WRITE
    require(pathlib.Path(capstone.__file__).resolve().is_relative_to(CAPSTONE), "CAPSTONE_ORIGIN")
    report["capstone_version"] = capstone.__version__
    decoder = Cs(CS_ARCH_X86, CS_MODE_64)
    decoder.detail = True
    instructions = list(decoder.disasm(function_bytes(), START))
    require(0 < len(instructions) <= 410, "INSTRUCTION_COUNT")
    expected = START
    for instruction in instructions:
        require(instruction.address == expected, "DECODE_GAP")
        expected += instruction.size
    require(expected == END, "DECODE_INCOMPLETE")
    positions = {instruction.address: index for index, instruction in enumerate(instructions)}
    require(TAIL in positions and ALIAS in positions, "KNOWN_BOUNDARY_NOT_INSTRUCTION")
    alias_index = positions[ALIAS]
    alias = instructions[alias_index]
    require(alias.mnemonic == "mov" and len(alias.operands) == 2 and
            all(op.type == CS_OP_REG and op.size == 8 for op in alias.operands) and
            alias.reg_name(alias.operands[0].reg) == "rbx" and alias.reg_name(alias.operands[1].reg) == "rcx", "ARGUMENT_ALIAS_MISMATCH")

    edges = [set() for _ in instructions]
    normal_returns, exceptional = set(), set()
    for index, instruction in enumerate(instructions):
        if instruction.group(CS_GRP_RET):
            normal_returns.add(index)
        elif instruction.mnemonic in ("int3", "ud2"):
            exceptional.add(index)
        elif instruction.group(CS_GRP_JUMP):
            require(len(instruction.operands) == 1 and instruction.operands[0].type == CS_OP_IMM, "INDIRECT_CFG_JUMP")
            target = instruction.operands[0].imm
            require(target in positions, "CFG_BRANCH_OUTSIDE_FUNCTION")
            edges[index].add(positions[target])
            if instruction.mnemonic != "jmp":
                require(index + 1 < len(instructions), "CONDITIONAL_CFG_FALLTHROUGH")
                edges[index].add(index + 1)
        else:
            require(index + 1 < len(instructions), "CFG_FALLTHROUGH_OUTSIDE_FUNCTION")
            edges[index].add(index + 1)
    reached, work = set(), [0]
    while work:
        node = work.pop()
        if node not in reached:
            reached.add(node)
            work.extend(edges[node])
    returns = normal_returns & reached
    require(returns, "NO_NORMAL_RETURN")
    predecessors = [set() for _ in instructions]
    for node in reached:
        for successor in edges[node]:
            predecessors[successor].add(node)
    dominators = {node: ({0} if node == 0 else set(reached)) for node in reached}
    for _ in range(len(reached) * len(reached) + 1):
        changed = False
        for node in sorted(reached - {0}):
            common = set.intersection(*(dominators[parent] for parent in predecessors[node]))
            fresh = common | {node}
            if fresh != dominators[node]:
                dominators[node], changed = fresh, True
        if not changed:
            break
    else:
        raise Refusal("CFG_DOMINATORS_NOT_CONVERGED")

    def writes(instruction, register):
        return register in {canonical(instruction.reg_name(value)) for value in instruction.regs_access()[1]}

    require(all(not writes(item, "rcx") and not item.group(CS_GRP_CALL)
                for item in instructions[:alias_index]), "ARGUMENT_CLOBBERED_BEFORE_ALIAS")

    def clear_zero(instruction, index):
        source = instruction.operands[1]
        if source.type == CS_OP_IMM:
            return ("immediate", None, None) if source.imm == 0 else None
        if source.type != CS_OP_REG:
            return None
        register = canonical(instruction.reg_name(source.reg))
        definitions = []
        for before in range(index):
            item = instructions[before]
            if before not in dominators[index] or len(item.operands) != 2:
                continue
            left, right = item.operands
            if left.type != CS_OP_REG or left.size not in (4, 8) or canonical(item.reg_name(left.reg)) != register:
                continue
            zero = (item.mnemonic == "mov" and right.type == CS_OP_IMM and right.imm == 0) or (
                item.mnemonic in ("xor", "sub") and right.type == CS_OP_REG and left.reg == right.reg)
            if zero and all(not writes(later, register) and not (register in VOLATILE and later.group(CS_GRP_CALL))
                            for later in instructions[before + 1:index]):
                definitions.append(item.address)
        return ("dominating_zero_register", definitions[0], register) if len(definitions) == 1 else None

    candidates = []
    for index in reached:
        instruction = instructions[index]
        if instruction.mnemonic != "mov" or len(instruction.operands) != 2:
            continue
        destination = instruction.operands[0]
        if (destination.type != CS_OP_MEM or destination.size != 8 or destination.mem.index or destination.mem.segment or
                instruction.reg_name(destination.mem.base) != "rbx" or destination.mem.disp != 0x18):
            continue
        zero = clear_zero(instruction, index)
        if zero:
            candidates.append((index, zero))
    require(len(candidates) == 1, "QWORD_CLEAR_NOT_UNIQUE")
    store_index, zero = candidates[0]
    store = instructions[store_index]
    require(alias_index in dominators[store_index] and alias_index < store_index, "ALIAS_DOES_NOT_DOMINATE_STORE")
    require(all(not writes(item, "rbx") for item in instructions[alias_index + 1:store_index]), "ARGUMENT_ALIAS_CLOBBERED")
    require(all(store_index in dominators[node] for node in returns), "CLEAR_DOES_NOT_DOMINATE_NORMAL_RETURNS")
    suffix, work = set(), list(edges[store_index])
    while work:
        node = work.pop()
        if node not in suffix:
            suffix.add(node)
            work.extend(edges[node])
    require(store_index not in suffix, "CLEAR_SUFFIX_REENTERS_BODY")
    for node in suffix:
        instruction = instructions[node]
        require(not instruction.group(CS_GRP_CALL), "CALL_AFTER_CLEAR")
        for operand in instruction.operands:
            if operand.type == CS_OP_MEM and operand.access & CS_AC_WRITE:
                require(not operand.mem.segment and canonical(instruction.reg_name(operand.mem.base)) == "rsp", "NONSTACK_WRITE_AFTER_CLEAR")
    report.update({
        "decoded_instruction_count": len(instructions), "reachable_normal_return_count": len(returns),
        "exceptional_terminal_count": len(exceptional & reached),
        "argument_alias": {"argument": "RCX", "register": "RBX", "move_rva": f"{ALIAS:X}",
                           "dominates_store": True, "unmodified_before_store": True,
                           "calls_preserve_rbx_by_windows_x64_abi": True},
        "qword_clear": {"rva": f"{store.address:X}", "width": 8, "base_register": "RBX", "displacement": 24,
                        "cursor_offset": 24, "end_offset": 28, "unique": True, "inside_final_tail": TAIL <= store.address < END,
                        "zero_kind": zero[0], "zero_register": zero[2],
                        "zero_definition_rva": f"{zero[1]:X}" if zero[1] is not None else None},
        "bounded_cfg_checked": True, "clear_dominates_reachable_normal_returns": True,
        "no_call_or_nonstack_write_after_clear": True, "linear_disassembly_only": False,
        "callee_bodies_analyzed": False, "exceptional_unwind_paths_claimed": False,
        "consistent_with_existing_ghidra_normal_return_contract": True,
    })


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=pathlib.Path)
    args = parser.parse_args()
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%d-%H%M%S-%f")
    output = (args.out or REPORTS / f"frame-walker-reset-instructions-20261019-{stamp}-{uuid.uuid4().hex[:8]}.json").resolve()
    require(output.parent == REPORTS and output.suffix.lower() == ".json", "REPORT_PATH_OUTSIDE_OWN_REPORTS")
    report = {"kind": "FrameWalkerResetInstructions20261019", "expected_exe_sha256": EXPECTED,
              "function_start_rva": f"{START:X}", "function_end_rva": f"{END:X}", "bounded_bytes": END - START,
              "tail_start_rva": f"{TAIL:X}", "tail_bytes": END - TAIL, "existing_ghidra_span": "3168680:19A",
              "source_sha256": digest(pathlib.Path(__file__).resolve()), "ready": False,
              "game_process_opened": False, "native_calls": 0, "input": 0, "target_writes": 0,
              "executable_bytes_exported": False, "instruction_listing_exported": False, "runtime_proof": False}
    try:
        report["exe_sha256_before"] = digest(EXE)
        require(report["exe_sha256_before"] == EXPECTED, "EXE_HASH_MISMATCH")
        analyze(report)
        report["exe_sha256_after"] = digest(EXE)
        require(report["exe_sha256_after"] == EXPECTED, "EXE_CHANGED_DURING_READ")
        report["ready"] = True
    except Refusal as failure:
        report["refusal"] = str(failure)
    except Exception as failure:
        report["refusal"], report["error_class"] = "METADATA_ERROR", type(failure).__name__
    with output.open("x", encoding="utf-8", newline="\n") as stream:
        json.dump(report, stream, ensure_ascii=True, indent=2)
        stream.write("\n")
    print(f"FRAME_WALKER_METADATA ready={int(report['ready'])} report={output}")
    return 0 if report["ready"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
