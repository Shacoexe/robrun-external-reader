# T2_DISASM.py - capstone deep-check of StorFilter.sys (ASCII only)
# Source bytes: restored-on-disk copy (sha256 4b58710c...3ee09, == quarantine payload)
# Outputs: T2_DISASM_FULL.txt (annotated listing) + stdout summary
import struct, re, collections
from capstone import Cs, CS_ARCH_X86, CS_MODE_64
from capstone.x86 import X86_OP_MEM, X86_OP_IMM, X86_OP_REG, X86_REG_RIP

PATH = r'C:\Users\norum\re_rob\vesper_storfilter_analysis\StorFilter.sys'
OUT_FULL = r'C:\Users\norum\re_rob\T2_DISASM_FULL.txt'
MAGIC = 0x5354444B32303236

data = open(PATH, 'rb').read()

def u8(o):  return data[o]
def u16(o): return struct.unpack_from('<H', data, o)[0]
def u32(o): return struct.unpack_from('<I', data, o)[0]
def u64(o): return struct.unpack_from('<Q', data, o)[0]

# ---------------- PE parse ----------------
e_lfanew = u32(0x3C)
assert data[e_lfanew:e_lfanew+4] == b'PE\0\0', 'no PE signature'
coff = e_lfanew + 4
machine, nsec, ts, psym, nsym, optsize, chars = struct.unpack_from('<HHIIIHH', data, coff)
opt = coff + 20
magic_opt = u16(opt)
entry_rva = u32(opt + 16)
base = u64(opt + 24)
n_dirs = u32(opt + 108)
dd = opt + 112
exp_rva, exp_sz = u32(dd), u32(dd + 4)
imp_rva, imp_sz = u32(dd + 8), u32(dd + 12)

secs = []
so = opt + optsize
for i in range(nsec):
    s = so + 40 * i
    name = data[s:s+8].rstrip(b'\0').decode('ascii', 'replace')
    vsize, vaddr, rawsize, rawoff = struct.unpack_from('<IIII', data, s + 8)
    shchars = struct.unpack_from('<I', data, s + 36)[0]
    secs.append(dict(name=name, vsize=vsize, vaddr=vaddr, rawsize=rawsize,
                     rawoff=rawoff, chars=shchars))

def rva2off(rva):
    for s in secs:
        span = max(s['vsize'], s['rawsize'])
        if s['vaddr'] <= rva < s['vaddr'] + span:
            return s['rawoff'] + (rva - s['vaddr'])
    return None

def sec_of_va(va):
    rva = va - base
    for s in secs:
        if s['vaddr'] <= rva < s['vaddr'] + max(s['vsize'], s['rawsize']):
            return s['name']
    return '?'

def cstr(rva):
    o = rva2off(rva)
    if o is None or o >= len(data):
        return '<unmapped@%X>' % rva
    e = data.find(b'\0', o)
    if e < 0:
        e = min(o + 64, len(data))
    b = data[o:e]
    if b and all(32 <= c < 127 for c in b):
        return b.decode('ascii')
    return '<0x%X:%s>' % (rva, b[:24].hex())

# ---------------- exports ----------------
# observed layout: +12 NameRva, +16 Base, +20 nFuncs, +24 nNames,
#   +28 AddrOfFunctions, +32 AddrOfNamePointers, +36 OrdinalTable(in .edata@0x8060)
exports = []  # (name, rva, ordinal)
if exp_rva:
    eo = rva2off(exp_rva)
    nameRva = u32(eo + 12)
    baseOrd = u32(eo + 16)
    nFuncs = u32(eo + 20)
    nNames = u32(eo + 24)
    funcT, namePtrT, ordT = u32(eo + 28), u32(eo + 32), u32(eo + 36)
    aO, nPtO, oO = rva2off(funcT), rva2off(namePtrT), rva2off(ordT)
    for i in range(nNames):
        nr = u32(nPtO + 4 * i)
        no = u16(oO + 2 * i)
        addr = u32(aO + 4 * no)
        nm = cstr(nr)
        exports.append((nm, addr, no))
    exp_dll = cstr(nameRva) if nameRva else ''

# ---------------- .pdata (RUNTIME_FUNCTIONs = exact func bounds) ----------------
pdata_funcs = []
pdsec = next((s for s in secs if s['name'] == '.pdata'), None)
if pdsec:
    po = pdsec['rawoff']
    for i in range(pdsec['vsize'] // 12):
        b, e_, uw = struct.unpack_from('<III', data, po + 12 * i)
        if b == 0 and e_ == 0:
            break
        pdata_funcs.append((base + b, base + e_))

# ---------------- imports / IAT ----------------
# ILT walked for names (order), IAT slots keyed by FirstThunk (what code calls)
iat = {}
if imp_rva:
    io = rva2off(imp_rva)
    idx = 0
    while True:
        d = io + 20 * idx
        ilt, tstamp, fwd, nameRva, firstThunk = struct.unpack_from('<IIIII', data, d)
        if ilt == 0 and nameRva == 0 and firstThunk == 0:
            break
        dll = cstr(nameRva)
        trva = ilt if ilt else firstThunk
        to = rva2off(trva)
        iatbase = firstThunk if firstThunk else trva
        slot = 0
        while True:
            v = u64(to + 8 * slot)
            if v == 0:
                break
            if v & (1 << 63):
                nm = 'ord#%d' % (v & 0xFFFF)
            else:
                nm = cstr((v & 0xFFFFFFFF) + 2)  # +2 skips the Hint field
            iat[base + iatbase + 8 * slot] = dll + '!' + nm
            slot += 1
        idx += 1

# ---------------- strings (wide + ascii) ----------------
strmap = {}  # VA -> text
for s in secs:
    if s['name'] in ('.rdata', '.data'):
        blob = data[s['rawoff']:s['rawoff'] + s['rawsize']]
        for m in re.finditer(rb'(?:[\x20-\x7e]\x00){4,}', blob):
            va = base + s['vaddr'] + m.start()
            strmap[va] = m.group().decode('utf-16-le')
        for m in re.finditer(rb'[\x20-\x7e]{6,}', blob):
            va = base + s['vaddr'] + m.start()
            if va not in strmap:
                strmap[va] = m.group().decode('ascii')

# ---------------- disasm .text ----------------
text = next(s for s in secs if s['name'] == '.text')
tva = base + text['vaddr']
tend = tva + text['vsize']
code = data[text['rawoff']:text['rawoff'] + text['vsize']]

md = Cs(CS_ARCH_X86, CS_MODE_64)
md.detail = True

insns = []
for insn in md.disasm(code, tva):
    insns.append(insn)

def rip_target(insn):
    for op in insn.operands:
        if op.type == X86_OP_MEM and op.mem.base == X86_REG_RIP:
            return insn.address + insn.size + op.mem.disp
    return None

# pass 1: collect call/jmp targets
local_targets = set()
for insn in insns:
    if insn.mnemonic in ('call', 'jmp'):
        t = rip_target(insn)
        if t is not None:
            continue  # iat/data indirect
        for op in insn.operands:
            if op.type == X86_OP_IMM:
                local_targets.add(op.imm)

starts = sorted({base + entry_rva} | {base + r for _, r, _ in exports} |
                {t for t in local_targets if tva <= t < tend})

# function slices: [start, next_start)
funcs = []
for i, st in enumerate(starts):
    en = starts[i + 1] if i + 1 < len(starts) else tend
    funcs.append((st, en))

def label_of(va):
    if va == base + entry_rva:
        return 'EntryPoint'
    for n, r, _ in exports:
        if base + r == va:
            return n
    if va in local_targets:
        return 'sub_%X' % (va - base)
    return 'loc_%X' % (va - base)

# pass 2: annotate
import_calls = collections.Counter()
import_sites = collections.defaultdict(list)
indirect_calls = []
rip_ind = []
xchgs = []
lock_xchg = []
big_imms = []
str_xrefs = collections.defaultdict(list)
data_xrefs = collections.defaultdict(list)
callee_count = collections.Counter()
per_func = {}

full = []
full.append('=== T2 FULL DISASM StorFilter.sys ===')
full.append('file: %s' % PATH)
full.append('size: %d bytes | image base: 0x%X | entry RVA: 0x%X | machine: 0x%X' % (len(data), base, entry_rva, machine))
full.append('sections:')
for s in secs:
    full.append('  %-8s va=0x%06X vsize=0x%06X raw=0x%06X chars=0x%08X' %
                (s['name'], s['vaddr'], s['vsize'], s['rawsize'], s['chars']))
full.append('exports (dll=%s, baseOrd=%d):' % (exp_dll, baseOrd))
for n, r, no in exports:
    full.append('  ord %-2d %-28s -> RVA 0x%X (%s)' % (no, n, r, sec_of_va(base + r)))
full.append('.pdata RUNTIME_FUNCTIONs (%d):' % len(pdata_funcs))
for b, e_ in pdata_funcs:
    full.append('  0x%016X..0x%016X  size=0x%X' % (b, e_, e_ - b))
full.append('imports (IAT):')
for va in sorted(iat):
    full.append('  0x%016X  %s  (%s)' % (va, iat[va], sec_of_va(va)))
full.append('strings (.rdata/.data):')
for va in sorted(strmap):
    full.append('  0x%016X  [%s]  %r' % (va, sec_of_va(va), strmap[va]))
full.append('')

cur_fi = -1
for insn in insns:
    va = insn.address
    # which function?
    while cur_fi + 1 < len(funcs) and funcs[cur_fi + 1][0] <= va:
        cur_fi += 1
    if cur_fi >= 0 and va >= funcs[cur_fi][1]:
        cur_fi = -1
    notes = []
    rt = rip_target(insn)
    if insn.mnemonic in ('call', 'jmp'):
        if rt is not None:
            nm = iat.get(rt)
            if nm:
                notes.append('-> IAT %s' % nm)
                if insn.mnemonic == 'call':
                    import_calls[nm] += 1
                    import_sites[nm].append(va - base)
            else:
                notes.append('-> ptr/iat? 0x%X (%s)' % (rt, sec_of_va(rt)))
                if rt in strmap:
                    notes.append('str=%r' % strmap[rt][:40])
                if insn.mnemonic == 'call':
                    rip_ind.append((va - base, rt, sec_of_va(rt)))
        else:
            for op in insn.operands:
                if op.type == X86_OP_IMM:
                    notes.append('-> %s' % label_of(op.imm))
                    if insn.mnemonic == 'call':
                        callee_count[op.imm] += 1
                        if cur_fi >= 0:
                            per_func.setdefault(cur_fi, set()).add(label_of(op.imm))
                    break
    elif rt is not None and insn.mnemonic in ('lea', 'mov', 'cmp', 'test'):
        if rt in strmap:
            notes.append('"%s"' % strmap[rt][:48])
            str_xrefs[rt].append((va - base, insn.mnemonic))
        elif rt in iat:
            notes.append('[%s]' % iat[rt])
        else:
            notes.append('data 0x%X (%s)' % (rt, sec_of_va(rt)))
            data_xrefs[rt].append((va - base, insn.mnemonic))
    # indirect calls
    if insn.mnemonic == 'call' and rt is None:
        has_imm = any(op.type == X86_OP_IMM for op in insn.operands)
        if not has_imm:
            indirect_calls.append((va - base, insn.op_str))
    # lock xchg
    if insn.bytes and insn.bytes[0] == 0xF0:
        lock_xchg.append((va - base, insn.mnemonic + ' ' + insn.op_str))
    # implicit-lock xchg (InterlockedExchangePointer etc.)
    if insn.mnemonic == 'xchg':
        xchgs.append((va - base, insn.op_str))
    # big immediates
    for op in insn.operands:
        if op.type == X86_OP_IMM and abs(op.imm) >= 0x10000:
            big_imms.append((va - base, insn.mnemonic, op.imm))
    if cur_fi >= 0 and cur_fi not in per_func:
        per_func[cur_fi] = set()
    note = ('    ; ' + ' | '.join(notes)) if notes else ''
    full.append('%08X  %-8s %-32s%s' % (va - base, insn.mnemonic, insn.op_str, note))

full.append('')
full.append('=== function map ===')
for fi, (st, en) in enumerate(funcs):
    body = [i for i in insns if st <= i.address < en]
    ncall = sum(1 for i in body if i.mnemonic == 'call')
    cal = per_func.get(fi, set())
    full.append('%s  rva 0x%06X..0x%06X  size=0x%X  insns=%d  calls=%d  callees=%s' %
                (label_of(st), st - base, en - base, en - st, len(body), ncall,
                 ','.join(sorted(cal)) if cal else '-'))

with open(OUT_FULL, 'w', encoding='ascii', errors='replace') as f:
    f.write('\n'.join(full))

# ---------------- summary ----------------
S = []
S.append('=== T2 SUMMARY ===')
S.append('file size      : %d' % len(data))
S.append('image base     : 0x%X' % base)
S.append('entry RVA      : 0x%X' % entry_rva)
S.append('machine        : 0x%X (8664=x64)' % machine)
S.append('timestamp      : %d' % ts)
S.append('sections       : ' + ', '.join('%s(0x%X/0x%X)' % (s['name'], s['vsize'], s['rawsize']) for s in secs))
S.append('exports (dll=%s):' % exp_dll)
for n, r, no in exports:
    S.append('   ord %-2d %-28s -> 0x%X (%s)' % (no, n, r, sec_of_va(base + r)))
S.append('.pdata         : %d RUNTIME_FUNCTIONs' % len(pdata_funcs))
S.append('IAT slots      : %d' % len(iat))
for va in sorted(iat):
    S.append('   0x%016X %s' % (va, iat[va]))
S.append('strings        :')
for va in sorted(strmap):
    S.append('   0x%016X [%s] %r' % (va, sec_of_va(va), strmap[va]))
S.append('.text           : vaddr=0x%X vsize=0x%X  insns decoded=%d  coverage=%.1f%%' %
         (text['vaddr'], text['vsize'], len(insns),
          100.0 * sum(i.size for i in insns) / max(1, text['vsize'])))
S.append('function starts : %d' % len(starts))
S.append('')
S.append('IMPORT CALLS (%d total):' % sum(import_calls.values()))
for nm, c in import_calls.most_common():
    S.append('   %-45s x%-3d sites=%s' % (nm, c, ','.join('%X' % a for a in import_sites[nm][:12])))
S.append('')
S.append('INDIRECT CALLS (%d):' % len(indirect_calls))
for a, ops in indirect_calls:
    S.append('   0x%06X  call %s' % (a, ops))
S.append('')
S.append('RIP-INDIRECT CALLS via data ptr (%d):' % len(rip_ind))
for a, rt, sec in rip_ind:
    S.append('   0x%06X  call [0x%X] (%s)' % (a, rt, sec))
S.append('')
S.append('XCHG insns (%d):' % len(xchgs))
for a, t in xchgs:
    S.append('   0x%06X  xchg %s' % (a, t))
S.append('')
S.append('LOCK-PREFIXED INSNS (%d):' % len(lock_xchg))
for a, t in lock_xchg:
    S.append('   0x%06X  %s' % (a, t))
S.append('')
S.append('MAGIC 0x%X references:' % MAGIC)
mag = [x for x in big_imms if (x[2] & 0xFFFFFFFFFFFFFFFF) == MAGIC]
for a, m, v in mag:
    S.append('   0x%06X  %s  0x%X' % (a, m, v))
if not mag:
    S.append('   (none as immediate - maybe loaded via movabs from .data or computed)')
S.append('')
S.append('BIG IMMEDIATES (>=0x10000, %d):' % len(big_imms))
seen = collections.Counter()
for a, m, v in big_imms:
    seen[(m, v & 0xFFFFFFFFFFFFFFFF)] += 1
for (m, v), c in seen.most_common(40):
    S.append('   %-10s 0x%-18X x%d' % (m, v, c))
S.append('')
S.append('STRING XREFS:')
for va in sorted(str_xrefs):
    S.append('   0x%016X %r  <- %s' % (va, strmap[va][:48],
             ', '.join('%s@0x%X' % (m, a) for a, m in str_xrefs[va])))
S.append('')
S.append('DATA XREFS (rip-rel, non-string, non-IAT):')
for va in sorted(data_xrefs):
    S.append('   0x%016X (%s) <- %s' % (va, sec_of_va(va),
             ', '.join('%s@0x%X' % (m, a) for a, m in data_xrefs[va][:20])))
S.append('')
S.append('TOP FUNCTIONS by size:')
for fi, (st, en) in enumerate(funcs):
    body_n = sum(1 for i in insns if st <= i.address < en)
    if body_n >= 20:
        S.append('   %-24s rva 0x%06X size=0x%-5X insns=%-5d callees=%s' %
                 (label_of(st), st - base, en - st, body_n,
                  ','.join(sorted(per_func.get(fi, set()))) or '-'))

S.append('')
S.append('PDATA CROSS-CHECK:')
tb = [(b, e) for b, e in pdata_funcs if tva <= b < tend]
S.append('  RUNTIME_FUNCTIONs covering .text: %d (of %d total)' % (len(tb), len(pdata_funcs)))
pdstarts = {b for b, _ in tb}
S.append('  my call-target starts w/o pdata : %s' %
         (','.join('%X' % (x - base) for x in starts if x not in pdstarts) or '-'))
S.append('  pdata starts w/o call ref       : %s' %
         (','.join('%X' % (x - base) for x in sorted(pdstarts) if x not in set(starts)) or '-'))

summary = '\n'.join(S)
with open(r'C:\Users\norum\re_rob\T2_SUMMARY.txt', 'w', encoding='ascii', errors='replace') as f:
    f.write(summary)
print(summary)