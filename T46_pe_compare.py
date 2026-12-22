"""T4/T6 PE comparator: two driver PEs side by side.
Usage: python T46_pe_compare.py <fileA.sys> <fileB.sys>
Stdlib only. Reports size/sha256/headers, sections+entropy, entry,
export set, import set (dll+symbols), string sets, and diffs.
"""
import sys, struct, hashlib, math, re, datetime

def entropy(b):
    if not b:
        return 0.0
    freq = [0] * 256
    for x in b:
        freq[x] += 1
    n = len(b)
    e = 0.0
    for c in freq:
        if c:
            p = c / n
            e -= p * math.log2(p)
    return e

def cstr(d, off):
    end = d.index(b'\x00', off)
    return d[off:end].decode('latin1', 'replace')

def parse(path):
    d = open(path, 'rb').read()
    r = {'path': path, 'size': len(d), 'sha256': hashlib.sha256(d).hexdigest()}
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    assert d[pe:pe+4] == b'PE\0\0', 'not a PE'
    machine, nsec = struct.unpack_from('<HH', d, pe+4)
    ts = struct.unpack_from('<I', d, pe+8)[0]
    optsize = struct.unpack_from('<H', d, pe+20)[0]
    magic = struct.unpack_from('<H', d, pe+24)[0]
    r['machine'] = hex(machine)
    r['nsec'] = nsec
    r['timestamp'] = ts
    r['time_utc'] = (datetime.datetime.fromtimestamp(ts, datetime.timezone.utc)
                     .strftime('%Y-%m-%d %H:%M:%S') + 'Z') if ts else '-'
    r['magic'] = hex(magic)
    opt = pe + 24
    r['entry_rva'] = struct.unpack_from('<I', d, opt+16)[0]
    r['imagebase'] = struct.unpack_from('<Q', d, opt+24)[0]
    r['subsystem'] = struct.unpack_from('<H', d, opt+68)[0]
    dd = opt + (112 if magic == 0x20B else 96)
    r['dirs'] = [struct.unpack_from('<II', d, dd+8*i) for i in range(16)]
    sec_off = opt + optsize
    secs = []
    for i in range(nsec):
        o = sec_off + 40*i
        name = d[o:o+8].rstrip(b'\x00').decode('latin1')
        vs, va, rs, pr = struct.unpack_from('<IIII', d, o+8)
        chars = struct.unpack_from('<I', d, o+36)[0]
        raw = d[pr:pr+rs] if rs else b''
        secs.append({'name': name, 'va': va, 'vs': vs, 'rs': rs,
                     'pr': pr, 'chars': chars, 'ent': entropy(raw)})
    r['secs'] = secs

    def rva2off(rva):
        for s in secs:
            if s['va'] <= rva < s['va'] + max(s['vs'], s['rs']):
                return s['pr'] + (rva - s['va'])
        return None

    # exports
    exp = []
    rva, _ = r['dirs'][0]
    if rva:
        o = rva2off(rva)
        (_c, _t, _mj, _mn, dllname, base, nfun, nnam,
         afun, anam, aord) = struct.unpack_from('<IIHHIIIIIII', d, o)
        r['exp_dllname'] = cstr(d, rva2off(dllname))
        for i in range(nnam):
            nrva = struct.unpack_from('<I', d, rva2off(anam) + 4*i)[0]
            exp.append(cstr(d, rva2off(nrva)))
    r['exports'] = sorted(exp)

    # imports
    imps = {}
    rva, _ = r['dirs'][1]
    if rva:
        o = rva2off(rva)
        while True:
            oft, _tds, _fc, nrva, ft = struct.unpack_from('<IIIII', d, o)
            if nrva == 0 and oft == 0 and ft == 0:
                break
            dll = cstr(d, rva2off(nrva))
            thunk = rva2off(oft or ft)
            syms = []
            if thunk:
                step = 8 if magic == 0x20B else 4
                mask = 0xFFFFFFFFFFFFFFFF if magic == 0x20B else 0xFFFFFFFF
                j = 0
                while j < 4096:
                    v = struct.unpack_from('<Q' if magic == 0x20B else '<I', d, thunk + j*step)[0]
                    if v & mask == 0:
                        break
                    if v & (1 << 63) if magic == 0x20B else v & 0x80000000:
                        syms.append('ord%d' % (v & 0xFFFF))
                    else:
                        syms.append(cstr(d, rva2off(v & 0x7FFFFFFF) + 2))
                    j += 1
            imps[dll] = sorted(syms)
            o += 20
    r['imports'] = imps

    # strings
    r['ascii'] = sorted(set(m.group().decode() for m in re.finditer(rb'[\x20-\x7E]{5,}', d)))
    r['utf16'] = sorted(set(''.join(chr(c) for c in m.group()[i::2])
                            for m in re.finditer(rb'(?:[\x20-\x7E]\x00){4,}', d)
                            for i in [0]))
    return r

def show(r, tag):
    print('=' * 72)
    print('%s: %s' % (tag, r['path']))
    print('  size=%d  sha256=%s' % (r['size'], r['sha256']))
    print('  machine=%s magic=%s nsec=%d timestamp=%s (%s)' %
          (r['machine'], r['magic'], r['nsec'], hex(r['timestamp']), r['time_utc']))
    print('  entry_rva=0x%X imagebase=0x%X subsystem=%d' %
          (r['entry_rva'], r['imagebase'], r['subsystem']))
    print('  sections:')
    for s in r['secs']:
        print('    %-8s va=0x%06X vs=%6d rs=%6d ent=%.2f chars=0x%08X' %
              (s['name'], s['va'], s['vs'], s['rs'], s['ent'], s['chars']))
    print('  exports (%d): %s' % (len(r['exports']), ', '.join(r['exports'])))
    for dll, syms in sorted(r['imports'].items()):
        print('  import %s (%d): %s' % (dll, len(syms), ', '.join(syms)))
    print('  strings: ascii=%d utf16=%d' % (len(r['ascii']), len(r['utf16'])))

def diff(a, b, na, nb):
    print('=' * 72)
    print('DIFF %s -> %s' % (na, nb))
    sa = {s['name']: s for s in a['secs']}
    sb = {s['name']: s for s in b['secs']}
    print('  sections only in %s: %s' % (na, sorted(set(sa) - set(sb))))
    print('  sections only in %s: %s' % (nb, sorted(set(sb) - set(sa))))
    for n in sorted(set(sa) & set(sb)):
        x, y = sa[n], sb[n]
        print('    %-8s vs %6d -> %6d   rs %6d -> %6d   ent %.2f -> %.2f' %
              (n, x['vs'], y['vs'], x['rs'], y['rs'], x['ent'], y['ent']))
    ea, eb = set(a['exports']), set(b['exports'])
    print('  exports: %d -> %d  onlyA=%s onlyB=%s' %
          (len(ea), len(eb), sorted(ea - eb), sorted(eb - ea)))
    ia, ib = set(a['imports']), set(b['imports'])
    print('  import dlls: only%s=%s only%s=%s' %
          (na[0], sorted(ia - ib), nb[0], sorted(ib - ia)))
    for dll in sorted(ia & ib):
        x, y = set(a['imports'][dll]), set(b['imports'][dll])
        if x != y:
            print('    %s: only%s=%s only%s=%s' %
                  (dll, na[0], sorted(x - y), nb[0], sorted(y - x)))
    for kind in ('ascii', 'utf16'):
        x, y = set(a[kind]), set(b[kind])
        print('  %s strings: %d -> %d  common=%d  only%s=%d only%s=%d' %
              (kind, len(x), len(y), len(x & y), na[0], len(x - y), nb[0], len(y - x)))
        for s in sorted(y - x)[:25]:
            print('      + [%s] %s' % (nb[0], s[:70]))
        for s in sorted(x - y)[:25]:
            print('      - [%s] %s' % (na[0], s[:70]))

def main():
    a = parse(sys.argv[1])
    b = parse(sys.argv[2])
    show(a, 'A')
    show(b, 'B')
    diff(a, b, 'A', 'B')

if __name__ == '__main__':
    main()