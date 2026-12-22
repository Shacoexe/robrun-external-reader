# Scan rip-relative: chi referencia il TARGET RVA via lea/mov rip-rel (disp = target - next_insn).
# Uso: python tools\scan_rip.py <TARGET_RVA_hex>
import struct
import sys
import numpy as np

PATH = r"D:\SteamLibrary\steamapps\common\Rob Run\GameAssembly.dll"

def load():
    with open(PATH, "rb") as f:
        data = f.read()
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    machine, numsec = struct.unpack_from("<HH", data, e_lfanew + 4)
    optsize = struct.unpack_from("<H", data, e_lfanew + 20)[0]
    opt = e_lfanew + 24
    sec_off = opt + optsize
    sections = []
    for i in range(numsec):
        o = sec_off + i * 40
        name = data[o:o + 8].rstrip(b"\0").decode()
        vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, o + 8)
        sections.append((name, vaddr, rawsize, rawptr))
    return data, sections

target = int(sys.argv[1], 16)
data, sections = load()
hits = 0
for name, vaddr, rawsize, rawptr in sections:
    if name not in (".text", "il2cpp", ".rdata", ".data"):
        continue
    blob = np.frombuffer(data, dtype=np.uint8, count=rawsize, offset=rawptr)
    if len(blob) < 5:
        continue
    d = (blob[:-3].astype(np.int64) | (blob[1:-2].astype(np.int64) << 8) |
         (blob[2:-1].astype(np.int64) << 16) | (blob[3:].astype(np.int64) << 24))
    d = ((d << 32) >> 32)  # sign-extend int32
    pos = np.arange(4, len(blob), dtype=np.int64)  # indice del byte DOPO i 4 byte disp
    want = target - (vaddr + pos)
    idx = np.flatnonzero(d[:len(want)] == want)
    for i in idx:
        disp = int(d[i])
        ref_at = vaddr + i
        next_rva = vaddr + i + 4
        tgt = next_rva + disp
        print(f"{name}: rip-rel @ file RVA {ref_at:#x} disp={disp:#x} -> target RVA {tgt:#x}")
        hits += 1
print(f"total hits: {hits}")