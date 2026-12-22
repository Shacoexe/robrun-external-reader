# Scanner di call-site: trova tutti i `call rel32` (E8) verso un RVA target
# nelle section code (.text + il2cpp) di GameAssembly.dll.
# Uso: python tools\scan_callers.py <RVA_target_esadecimale>
import struct
import sys

PATH = r"D:\SteamLibrary\steamapps\common\Rob Run\GameAssembly.dll"

def load_sections():
    with open(PATH, "rb") as f:
        data = f.read()
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    numsec = struct.unpack_from("<H", data, e_lfanew + 6)[0]
    optsize = struct.unpack_from("<H", data, e_lfanew + 20)[0]
    opt = e_lfanew + 24
    image_base = struct.unpack_from("<Q", data, opt + 24)[0]
    sec_off = opt + optsize
    sections = []
    for i in range(numsec):
        o = sec_off + i * 40
        name = data[o:o + 8].rstrip(b"\0").decode()
        vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, o + 8)
        sections.append((name, vaddr, vsize, rawptr, rawsize))
    return data, image_base, sections

def main():
    target = int(sys.argv[1], 16)
    data, image_base, sections = load_sections()
    code_secs = [s for s in sections if s[0] in (".text", "il2cpp")]

    try:
        import numpy as np
        use_np = True
    except ImportError:
        use_np = False

    hits = []
    for name, vaddr, vsize, rawptr, rawsize in code_secs:
        blob = data[rawptr:rawptr + rawsize]
        if use_np:
            arr = np.frombuffer(blob, dtype=np.uint8)
            idx = np.flatnonzero(arr == 0xE8)
            # target = VA_dopo_call + rel32 ; VA_dopo_call = image_base + vaddr + i + 5
            for i in idx:
                i = int(i)
                if i + 5 > len(blob):
                    continue
                rel = struct.unpack_from("<i", blob, i + 1)[0]
                call_va = image_base + vaddr + i + 5
                if call_va + rel == image_base + target:
                    hits.append(image_base + vaddr + i)  # VA del E8
        else:
            pos = 0
            while True:
                i = blob.find(b"\xe8", pos)
                if i < 0 or i + 5 > len(blob):
                    break
                pos = i + 1
                rel = struct.unpack_from("<i", blob, i + 1)[0]
                call_va = image_base + vaddr + i + 5
                if call_va + rel == image_base + target:
                    hits.append(call_va - 5)

    print(f"Target RVA {target:#x} -> {len(hits)} call-site")
    for va in hits:
        rva = va - image_base
        sec = next((s[0] for s in code_secs if s[1] <= rva < s[1] + s[2]), "?")
        print(f"  call @ RVA {rva:#010x} (VA {va:#x}) [{sec}]")

if __name__ == "__main__":
    main()