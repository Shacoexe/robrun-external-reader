# Append della voce T6 in NIGHT_LOG.md (idempotente).
# Uso: python tools\t6_log_append.py <commit-hash>
import io
import sys

P = r"C:\Users\norum\robrun\NIGHT_LOG.md"
MARKER = "## [~05:18] T6"

commit = sys.argv[1] if len(sys.argv) > 1 else "<hash>"

with io.open(P, "r", encoding="utf-8") as f:
    t = f.read()

if MARKER in t:
    print("già presente:", MARKER)
    sys.exit(1)

entry = """
## [~05:18] T6 — Scaffale C++ external reader (build OK) — FATTO

- Azione: scaffale `external_reader\\` (sln + vcxproj + Memory.h/Bootstrap.h/Dictionary.h/main.cpp) su costanti STRUCTS.h; risoluzione layout Dictionary<TKey,TValue> da dump.cs; build MSBuild Release|x64 in loop (4 iterazioni).
- Esito: **FATTO — Build succeeded. 0 errori / 0 warning** (12/21/2026 5:18:32 AM) → `external_reader\\x64\\Release\\external_reader.exe`. Criterio T6 "compila senza errori" ✅. **NON testato col gioco** (test live = domani, smurf).
- Dettaglio:
  - Toolset: `<PlatformToolset>v145</PlatformToolset>` (MSVC 14.51.36231, BuildTools VS18) — il vcxproj non lo dichiarava → MSB8020 'v100 not found'.
  - **Dictionary<TKey,TValue> = standard mscorlib** (TID 13672, dump.cs 732679–757756): `_entries` 0x18, `_count` 0x20, `_freeList` 0x24, stride Entry **16 byte** (key@0x0, value@0x8); tutti i metodi RVA:-1 → layout canonico + scan hook-free. Nota "⚠ VERIFICARE" STRUCTS.h = ANSWERED.
  - BattleCharacterModel = classe ROOT (TID 4336, nessun base type) → header 0x10 → offset STRUCTS.h assoluti OK.
  - 7 fix build (tools\\t6_fixes_patch{,2,3,4,5}.py): include STRUCTS.h in Memory.h; args GetModuleFileNameExW `(h, mods[i], …)` (arg1=process, arg2=module — C2664); ordine include Bootstrap.h; dead block QueryFullProcessImageNameW collassato; psapi.lib via `#pragma comment`; `<cstdlib>`/`<string>` in main.cpp; C4505 PrintEntities → `[[maybe_unused]]`.
  - Pattern cmd vincente (3× provato): `python patch.py & if %ERRORLEVEL% EQU 0 (MSBuild …) & findstr …` — `&&` short-circuitava lasciando log stale.
  - main.cpp: PID da argv[1] o EnumProcesses su "ROB RUN.exe" (no CreateProcess); OpenProcess QUERY_LIMITED_INFORMATION|VM_READ; base GameAssembly runtime via EnumProcessModulesEx (fallback GAMEASSEMBLY_BASE); loop 1s → ResolveGameModels (static slot T2) + HexDumpChain + PrintEntities (count + prime 5 entry: id @0x38, hp via Private+0x1B0 → Health+0x10 → _value@0x18).
- File toccati: external_reader\\{external_reader.sln, external_reader.vcxproj, main.cpp, Memory.h, Bootstrap.h, Dictionary.h}, .gitignore, tools\\t6_fixes_patch*.py, tools\\t6_dict_methods.py, tools\\out_t6_*.txt
- Commit: {commit}
"""

t = t.rstrip("\n") + "\n" + entry

with io.open(P, "w", encoding="utf-8", newline="\n") as f:
    f.write(t)
print("NIGHT_LOG T6 APPENDATO")