# T1B_QUARANTINE_DIVE.py - deep dive Defender quarantine store (ASCII only)
# Links Entries/Resources/ResourceData, extracts strings, hashes payloads,
# searches for StorFilter references and target sha 4b58710c...
import os, re, hashlib, struct, sys

QDIR = r'C:\ProgramData\Microsoft\Windows Defender\Quarantine'
TARGET = '4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09'
NEEDLE_A = b'StorFilter'
NEEDLE_W = 'StorFilter'.encode('utf-16-le')

out = []
def P(s=''):
    out.append(s)

def sha256_file(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        while True:
            b = f.read(1 << 22)
            if not b:
                break
            h.update(b)
    return h.hexdigest()

def guid_str(b):
    # Windows GUID binary layout: Data1/2/3 little-endian, Data4 big-endian
    d1, d2, d3 = struct.unpack('<HHI', b[0:8])
    return '{%08X-%04X-%04X-%04X-%012X}' % (
        d1, d2, d3,
        int.from_bytes(b[8:10], 'big'),
        int.from_bytes(b[10:16], 'big'))

def strings_ascii(data, minlen=5):
    return [m.group().decode() for m in re.finditer(rb'[\x20-\x7e]{%d,}' % minlen, data)]

def strings_utf16(data, minlen=4):
    return [m.group().decode('utf-16-le')
            for m in re.finditer(rb'(?:[\x20-\x7e]\x00){%d,}' % minlen, data)]

P('=== T1B QUARANTINE DIVE ===')
P('store: ' + QDIR)
P('')

entries, resources, resourcedata = [], [], []
for root, dirs, files in os.walk(QDIR):
    for fn in files:
        p = os.path.join(root, fn)
        rel = os.path.relpath(p, QDIR)
        top = rel.split(os.sep)[0]
        size = os.path.getsize(p)
        if top == 'Entries':
            entries.append((p, rel, size))
        elif top == 'Resources':
            resources.append((p, rel, size))
        elif top == 'ResourceData':
            resourcedata.append((p, rel, size))

P('counts: Entries=%d Resources=%d ResourceData=%d' % (len(entries), len(resources), len(resourcedata)))
P('')

# ---- Resources pointer files (small): GUID + sha256 + extras ----
P('--- Resources pointer files (GUID -> resource sha256) ---')
for p, rel, size in sorted(resources):
    with open(p, 'rb') as f:
        b = f.read()
    g = guid_str(b[0:16])
    rsha = b[16:48].hex()
    rest = b[48:]
    P('%s  size=%d' % (rel, size))
    P('   entry GUID : %s' % g)
    P('   field[16:48]: %s' % rsha)
    P('   rest(%d B)  : %s' % (len(rest), rest.hex()))
P('')

# ---- Entries: strings + hex head ----
P('--- Entries: printable strings (ASCII / UTF-16LE) + head hex ---')
for p, rel, size in sorted(entries):
    with open(p, 'rb') as f:
        b = f.read()
    P('%s  size=%d' % (rel, size))
    P('   head32: %s' % b[:32].hex())
    sa = strings_ascii(b)
    sw = strings_utf16(b)
    if sa:
        P('   ascii  : %s' % ' | '.join(sa))
    if sw:
        P('   utf16  : %s' % ' | '.join(sw))
    if not sa and not sw:
        P('   (no printable strings -> encrypted/obfuscated entry)')
P('')

# ---- ResourceData: MZ check + stream sha256 ----
P('--- ResourceData: first bytes + full stream sha256 ---')
for p, rel, size in sorted(resourcedata):
    with open(p, 'rb') as f:
        head = f.read(4)
    sha = sha256_file(p)
    tag = ''
    if sha == TARGET:
        tag = '   <<< TARGET MATCH 4b58710c...'
    mz = 'MZ' if head[:2] == b'MZ' else head[:2].hex()
    P('%s  size=%d  head=%s  sha256=%s%s' % (rel, size, mz, sha, tag))
P('')

# ---- Needle search across whole store ----
P('--- Search for "StorFilter" (ASCII + UTF-16LE) in all store files ---')
found = 0
for root, dirs, files in os.walk(QDIR):
    for fn in files:
        p = os.path.join(root, fn)
        size = os.path.getsize(p)
        if size > 64 * 1024 * 1024:
            # big files: chunked scan with overlap
            ov = max(len(NEEDLE_A), len(NEEDLE_W))
            prev = b''
            off = 0
            with open(p, 'rb') as f:
                while True:
                    chunk = f.read(1 << 22)
                    if not chunk:
                        break
                    blob = prev + chunk
                    for needle, enc in ((NEEDLE_A, 'ascii'), (NEEDLE_W, 'utf-16')):
                        i = blob.find(needle)
                        while i >= 0:
                            P('   HIT %s @0x%X (%s) in %s' % (enc, off - len(prev) + i, enc, os.path.relpath(p, QDIR)))
                            found += 1
                            i = blob.find(needle, i + 1)
                    prev = blob[-ov:]
                    off += len(chunk)
        else:
            with open(p, 'rb') as f:
                b = f.read()
            for needle, enc in ((NEEDLE_A, 'ascii'), (NEEDLE_W, 'utf-16')):
                i = b.find(needle)
                while i >= 0:
                    P('   HIT %s @0x%X (%s) in %s' % (enc, i, enc, os.path.relpath(p, QDIR)))
                    found += 1
                    i = b.find(needle, i + 1)
if not found:
    P('   (no hits anywhere)')
P('')
P('=== END ===')

text = '\n'.join(out)
with open(r'C:\Users\norum\re_rob\T1B_QUARANTINE.txt', 'w', encoding='ascii', errors='replace') as f:
    f.write(text)
print(text)