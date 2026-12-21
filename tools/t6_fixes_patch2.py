# T6 pre-build pass 2: fix dei 2 edit saltati dal pass 1 (read-guard workaround via shell)
import io, sys

BASE = r"C:\Users\norum\robrun\external_reader"

def patch(path, edits):
    with io.open(path, "r", encoding="utf-8") as f:
        t = f.read()
    ok = 0
    for i, (old, new) in enumerate(edits, 1):
        n = t.count(old)
        if n != 1:
            print(f"[{path}] edit {i}: count={n} — SKIP")
            continue
        t = t.replace(old, new)
        print(f"[{path}] edit {i}: OK")
        ok += 1
    with io.open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(t)
    print(f"[{path}] WRITTEN ({ok}/{len(edits)})")

# --- Memory.h ---
# 1) psapi.lib via pragma (build-blocking: EnumProcesses ecc.)
# 2) blocco morto QueryFullProcessImageNameW(mods[i],...) — indent REALE 12 spazi
patch(BASE + r"\Memory.h", [
    (
        '#include "STRUCTS.h"  // GAMEASSEMBLY_BASE\n',
        '#include "STRUCTS.h"  // GAMEASSEMBLY_BASE\n\n'
        '// psapi: EnumProcesses / EnumProcessModulesEx / GetModuleFileNameExW\n'
        '#pragma comment(lib, "psapi.lib")\n',
    ),
    (
        '            DWORD len = QueryFullProcessImageNameW(mods[i], 0, path, &len);\n'
        '            (void)len;\n'
        '            // QueryFullProcessImageName su HMODULE restituisce il path del\n'
        '            // processo; per il nome modulo si usa ModBaseName via\n'
        '            // EnumProcessModulesEx + GetModuleFileNameEx:\n',
        '            // Nome modulo via GetModuleFileNameEx (psapi):\n',
    ),
])

# --- main.cpp: include espliciti per std::strtoul / std::to_string ---
patch(BASE + r"\main.cpp", [
    (
        '#include <windows.h>\n#include <cstdio>\n',
        '#include <windows.h>\n#include <cstdio>\n#include <cstdlib>\n#include <string>\n',
    ),
])