# Disassembler mirato su GameAssembly.dll (ROB RUN) via capstone.
# Mappa RVA -> file offset dalle section header PE, poi dsasm x86-64.
# Uso: python tools\disasm_anchors.py [RVA ...]  (default: anchor noti)
import re
import struct
import sys
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

PATH = r"D:\SteamLibrary\steamapps\common\Rob Run\GameAssembly.dll"

def load():
    with open(PATH, "rb") as f:
        data = f.read()
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[e_lfanew:e_lfanew + 4] == b"PE\0\0", "PE signature"
    machine, numsec = struct.unpack_from("<HH", data, e_lfanew + 4)
    optsize = struct.unpack_from("<H", data, e_lfanew + 20)[0]
    opt = e_lfanew + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    image_base = struct.unpack_from("<Q", data, opt + 24)[0]  # PE32+ ImageBase
    sec_off = opt + optsize
    sections = []
    for i in range(numsec):
        o = sec_off + i * 40
        name = data[o:o + 8].rstrip(b"\0").decode()
        vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, o + 8)
        sections.append((name, vaddr, max(vsize, rawsize), rawptr, rawsize))
    return data, image_base, sections

def rva2off(rva, sections):
    for _, vaddr, span, rawptr, _ in sections:
        if vaddr <= rva < vaddr + span:
            return rawptr + (rva - vaddr)
    return None

def main():
    data, image_base, sections = load()
    print(f"ImageBase: {image_base:#x}  Sections:")
    for name, vaddr, span, rawptr, rawsize in sections:
        print(f"  {name:8s} vaddr={vaddr:#010x} span={span:#09x} raw={rawptr:#09x} rawsize={rawsize:#09x}")

    # Formato arg: <RVA_hex>[@<max_insn>]  (default: stop al primo ret, max 16)
    rvas, limits = [], {}
    for a in (sys.argv[1:] or ["40BDFD0", "709140", "251C3B0"]):
        r, _, n = a.partition("@")
        rvas.append(int(r, 16))
        if n:
            limits[rvas[-1]] = int(n)

    md = Cs(CS_ARCH_X86, CS_MODE_64)
    rip_re = re.compile(r"\[rip ([+-]) (0x[0-9a-fA-F]+)\]")

    for rva in rvas:
        off = rva2off(rva, sections)
        print(f"\n=== RVA {rva:#x} (VA {image_base + rva:#x}) -> file off {off:#x} ===")
        if off is None:
            print("  !! RVA non mappata in nessuna section")
            continue
        max_insn = limits.get(rva, 16)
        code = data[off:off + max_insn * 16]
        count = 0
        for insn in md.disasm(code, image_base + rva):
            extra = ""
            m = rip_re.search(insn.op_str)
            if m:
                disp = int(m.group(2), 16) * (1 if m.group(1) == "+" else -1)
                resolved = insn.address + insn.size + disp
                extra = f"    ; rip-rel -> VA {resolved:#x} (RVA {resolved - image_base:#x})"
            print(f"  {insn.address:#x}: {insn.mnemonic:8s} {insn.op_str}{extra}")
            count += 1
            if insn.mnemonic == "ret" or count >= max_insn:
                break

if __name__ == "__main__":
    main()