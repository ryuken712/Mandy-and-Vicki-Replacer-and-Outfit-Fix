"""Move "Mandy / Vicky replaces Lucia" (ZiZc3 1.1) + the wardrobe clothes code out of the game's code padding
into the zero tail of the read-only data segment (made executable by the payload), so the padding stays free for every other patch and for the frame generation payload.

Inputs : VI-Patch's PPSA38500.xml (ZiZc3's entries), the decrypted eboot (to check the game's hook bytes),
         <who>_wardrobe.asm next to this script (the wardrobe code, cave 2 addresses written as C2(0x8F69xxx)).
Outputs: <who>.json - the 3 lines {va, orig, new} (va = RVA), used by gen_lines.py for the payloads.
Usage  : python3 relocate.py <PPSA38500.xml> <eboot.bin> [mandy|vicki ...]
"""
import json, re, subprocess, sys
import capstone
from capstone import x86

import os
HERE = os.path.dirname(os.path.abspath(__file__))
XML, EBOOT = sys.argv[1], sys.argv[2]
TEXT_OFF = 0x485d0                      # the code segment's file offset in the eboot (SELF segment 1)
XML_BASE = 0x400000                     # PS Patch System address = RVA + 0x400000

# 1.0: the zero tail of the game's read-only data segment. .rodata ends at 0x9EC8EC0, its mapping at 0x9ECC000 (the
# data segment starts there): 12.6 KB that nothing in the game refers to (no instruction, no relocation) and that no
# patch uses (it is not executable as shipped). The payload makes it executable (kernel) and writes the code there.
# (0.9 used an "unused" game function, 0x6BB7860: the game does call it, once, while loading, and crashed.)
CODE_VA, CODE_END = 0x9EC8F00, 0x9ECC000

OLD_C1, OLD_C2, OLD_C3 = 0x8F69700, 0x8F69B80, 0x8F6AC00
HOOK1, HOOK2 = 0x113C28C, 0x6C7C29B     # jmp cave 1 / call cave 2
ORIG_HOOK1, ORIG_HOOK2 = bytes.fromhex('e80f210000'), bytes.fromhex('e8b04d38f9')

eboot = open(EBOOT, 'rb').read()
def game(va, n): return eboot[TEXT_OFF + va:TEXT_OFF + va + n]


def entry_lines(name):
    x = open(XML).read()
    m = re.search(r'<Metadata[^>]*Name="' + re.escape(name) + r'"[^>]*>.*?</Metadata>', x, re.S).group(0)
    return {int(a, 16) - XML_BASE: bytes.fromhex(v) for a, v in re.findall(r'Address="(0x[0-9a-fA-F]+)" Value="([0-9a-fA-F]+)"', m)}


def align(v, a=16): return (v + a - 1) // a * a


md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64); md.detail = True


def insns(buf, va):
    out = list(md.disasm(buf, va))
    end = out[-1].address + out[-1].size if out else va
    return out, end


def target(i):
    """the address an instruction refers to relatively (branch or rip-relative), and where its field is"""
    if i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_CALL):
        if i.operands and i.operands[0].type == x86.X86_OP_IMM and i.imm_size:
            return i.operands[0].imm, i.imm_offset, i.imm_size
    for op in i.operands:
        if op.type == x86.X86_OP_MEM and op.mem.base == x86.X86_REG_RIP:
            return i.address + i.size + op.mem.disp, i.disp_offset, i.disp_size
    return None


def relocate(caves, newpos):
    """caves: {old_va: bytes}; newpos: {old_va: new_va}. Every relative field pointing outside its own cave is
    re-aimed (at the moved cave when it points into one)."""
    def mapped(t):
        for o, b in caves.items():
            if o <= t < o + len(b):
                return newpos[o] + (t - o)
        return t
    out = {}
    for o, b in caves.items():
        nb = bytearray(b)
        ins, end = insns(b, o)
        # the caves are code to their end except a zero tail (padding the patch line); check nothing undecoded
        assert all(c == 0 for c in b[end - o:]), (hex(o), hex(end))
        for i in ins:
            t = target(i)
            if not t: continue
            tgt, off, size = t
            if o <= tgt < o + len(b):          # inside the same cave: moves with it
                continue
            nt = mapped(tgt)
            p = i.address - o + off
            nip = newpos[o] + (i.address - o) + i.size
            disp = nt - nip
            assert size == 4, f'{hex(i.address)} {i.mnemonic} {i.op_str}: a {size}-byte field leaves its cave'
            assert -2**31 <= disp < 2**31
            nb[p:p + 4] = disp.to_bytes(4, 'little', signed=True)
        out[o] = bytes(nb)
    return out


def check_same(old, oldva, new, newva, mapped):
    """every instruction decodes the same, and every relative target is the old one, moved"""
    a, _ = insns(old, oldva); b, _ = insns(new, newva)
    assert len(a) == len(b), (len(a), len(b))
    for i, j in zip(a, b):
        assert i.mnemonic == j.mnemonic and i.size == j.size, (hex(i.address), i.mnemonic, j.mnemonic)
        ti, tj = target(i), target(j)
        if ti:
            assert tj and mapped(ti[0]) == tj[0], (hex(i.address), i.mnemonic, i.op_str, j.op_str)
        else:
            assert i.op_str == j.op_str, (hex(i.address), i.op_str, j.op_str)


def nasm(src, defines, listing=None):
    cmd = ['nasm', '-f', 'bin', src, '-o', '/tmp/w.bin'] + [f'-d{k}={v}' for k, v in defines.items()]
    if listing: cmd += ['-l', listing]
    subprocess.run(cmd, check=True)
    return open('/tmp/w.bin', 'rb').read()


def asm1(org, text):
    open('/tmp/h.asm', 'w').write(f'bits 64\norg {hex(org)}\n{text}\n')
    subprocess.run(['nasm', '-f', 'bin', '/tmp/h.asm', '-o', '/tmp/h.bin'], check=True)
    return open('/tmp/h.bin', 'rb').read()


def labels(lst, base):
    L = open(lst).read().splitlines(); lab = {}
    for k, l in enumerate(L):
        m = re.match(r'\s*\d+\s+(?:[0-9A-F]{8}\s+\S*\s*)?([a-z_]+):', l)
        if m:
            for j in range(k, min(k + 4, len(L))):
                mm = re.match(r'\s*\d+\s+([0-9A-F]{8})\s+[0-9A-F]', L[j])
                if mm: lab[m.group(1)] = base + int(mm.group(1), 16); break
    return lab


def build(who):
    name = {'mandy': 'Mandy replaces Lucia', 'vicki': 'Vicky replaces Lucia'}[who]
    L = entry_lines(name)
    assert sorted(L) == sorted([OLD_C1, OLD_C2, OLD_C3, HOOK1, HOOK2])
    caves = {o: L[o] for o in (OLD_C1, OLD_C2, OLD_C3)}
    # trim each cave's zero tail (it is only the rest of the patch line)
    trimmed = {}
    for o, b in caves.items():
        _, end = insns(b, o); trimmed[o] = b[:end - o]
    # layout in the dead function: a safe stub first (anything that ever called the old function gets 0 back),
    # then cave 1, cave 2, cave 3, the wardrobe code
    pos = CODE_VA
    newpos = {}
    for o in (OLD_C1, OLD_C2, OLD_C3):
        newpos[o] = pos; pos = align(pos + len(trimmed[o]))
    W = pos
    moved = relocate(trimmed, newpos)
    def mapped(t):
        for o, b in trimmed.items():
            if o <= t < o + len(b): return newpos[o] + (t - o)
        return t
    for o in trimmed: check_same(trimmed[o], o, moved[o], newpos[o], mapped)

    # the wardrobe code, at its new place, aimed at the moved cave 2
    src = os.path.join(HERE, f'{who}_wardrobe.asm')
    code = nasm(src, {'WBASE': hex(W), 'C2BASE': hex(newpos[OLD_C2])}, '/tmp/w.lst')
    lab = labels('/tmp/w.lst', W)
    end = W + len(code)
    assert end <= CODE_END, hex(end)

    # the 5 wardrobe hooks in the moved caves (same offsets as before, original bytes checked)
    c2 = bytearray(moved[OLD_C2]); c3 = bytearray(moved[OLD_C3])
    C2, C3 = newpos[OLD_C2], newpos[OLD_C3]
    def put(buf, off, exp, new):
        assert bytes(buf[off:off + len(exp)]) == exp, (hex(off), buf[off:off + len(exp)].hex())
        assert len(new) == len(exp); buf[off:off + len(new)] = new
    put(c3, 0x100, bytes.fromhex('85c0741544'), asm1(C3 + 0x100, f'jmp {hex(lab["kc_classify"])}'))
    put(c2, 0x132, bytes.fromhex('0f84b4010000'), asm1(C2 + 0x132, f'jz near {hex(lab["kc_exit_m"])}'))
    put(c2, 0x14B, bytes.fromhex('0f849b010000'), asm1(C2 + 0x14B, f'jz near {hex(lab["kc_exit_n"])}'))
    put(c2, 0x26A, bytes.fromhex('84c074704531ed'), asm1(C2 + 0x26A, f'jmp {hex(lab["kc_add"])}\nnop\nnop'))
    put(c2, 0x2CD, bytes.fromhex('84c0740d89ef'), asm1(C2 + 0x2CD, f'jmp {hex(lab["kc_post"])}\nnop'))

    # the whole block: caves, wardrobe code; gaps are int3
    blk = bytearray(b'\xcc' * (end - CODE_VA))
    for o, b in ((OLD_C1, moved[OLD_C1]), (OLD_C2, bytes(c2)), (OLD_C3, bytes(c3))):
        blk[newpos[o] - CODE_VA:newpos[o] - CODE_VA + len(b)] = b
    blk[W - CODE_VA:W - CODE_VA + len(code)] = code

    # the two game hooks, aimed at the moved caves (the originals were jmp cave 1 / call cave 2)
    assert L[HOOK1][0] == 0xE9 and L[HOOK2][0] == 0xE8
    assert HOOK1 + 5 + int.from_bytes(L[HOOK1][1:5], 'little', signed=True) == OLD_C1
    assert HOOK2 + 5 + int.from_bytes(L[HOOK2][1:5], 'little', signed=True) == OLD_C2
    h1 = asm1(HOOK1, f'jmp {hex(newpos[OLD_C1])}'); h2 = asm1(HOOK2, f'call {hex(newpos[OLD_C2])}')
    assert len(h1) == len(h2) == 5
    assert game(HOOK1, 5) == ORIG_HOOK1 and game(HOOK2, 5) == ORIG_HOOK2

    lines = [  # code first, the hooks into it last (the payload writes them in this order)
        {'va': CODE_VA, 'orig': bytes(len(blk)).hex(), 'new': bytes(blk).hex()},   # the tail is zero as shipped
        {'va': HOOK1, 'orig': ORIG_HOOK1.hex(), 'new': h1.hex()},
        {'va': HOOK2, 'orig': ORIG_HOOK2.hex(), 'new': h2.hex()},
    ]
    info = {'who': who, 'cave1': newpos[OLD_C1], 'cave2': C2, 'cave3': C3, 'wardrobe': W, 'end': end,
            'labels': lab, 'lines': lines}
    json.dump(info, open(f'{who}.json', 'w'), indent=1)
    print(who, 'cave1', hex(newpos[OLD_C1]), 'cave2', hex(C2), 'cave3', hex(C3), 'wardrobe', hex(W),
          'end', hex(end), f'({end - CODE_VA} of {CODE_END - CODE_VA} bytes)')


for w in sys.argv[3:] or ['mandy', 'vicki']:
    build(w)
