# T6 pre-build: 4 fix latenti nei sorgenti external_reader (read-guard workaround)
import sys, io

BASE = r"C:\Users\norum\robrun\external_reader"

def patch(path, edits):
    with io.open(path, "r", encoding="utf-8") as f:
        t = f.read()
    ok = 0
    for i, (old, new) in enumerate(edits, 1):
        n = t.count(old)
        if n != 1:
            print(f"[{path}] edit {i}: count={n} — SKIP (gia applicato?)")
            continue
        t = t.replace(old, new)
        print(f"[{path}] edit {i}: OK")
        ok += 1
    with io.open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(t)
    print(f"[{path}] WRITTEN ({ok}/{len(edits)})")

# --- 1+2+3: Memory.h: include STRUCTS.h, dead call, args swap ---
patch(BASE + r"\Memory.h", [
    (
        '#include <vector>\n',
        '#include <vector>\n\n#include "STRUCTS.h"  // GAMEASSEMBLY_BASE\n',
    ),
    (
        '        DWORD len = QueryFullProcessImageNameW(mods[i], 0, path, &len);\n        (void)len;\n',
        '',
    ),
    (
        'GetModuleFileNameExW(h, mods[i], path, MAX_PATH)',
        'GetModuleFileNameExW(mods[i], h, path, MAX_PATH)',
    ),
])

# --- Bootstrap.h: reorder include (Memory.h include ora STRUCTS.h via Memory.h, ma esplicito non fa male) ---
patch(BASE + r"\Bootstrap.h", [
    (
        '#include "Memory.h"\n#include "STRUCTS.h"\n',
        '#include "STRUCTS.h"\n#include "Memory.h"\n',
    ),
])

# --- 4: vcxproj psapi.lib in entrambi gli ItemDefinitionGroup ---
patch(BASE + r"\external_reader.vcxproj", [
    (
        '<SubSystem>Console</SubSystem>\n',
        '<SubSystem>Console</SubSystem>\n      <AdditionalDependencies>psapi.lib;%(AdditionalDependencies)</AdditionalDependencies>\n',
    ),
])