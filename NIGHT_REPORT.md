# NIGHT REPORT — Notte 20→21/12/2026

> Report fine-notte agente operativo. Coda task NIGHT_TASKS.md (T1→T6).
> Esito complessivo: **6/6 FATTO** (T1/T2/T3 via Ghidra+capstone, T4/T5 via capstone, T6 build pulito MSBuild).
> GameAssembly.dll letto SOLO on-disk (133.274.112 byte, RVA = VA − 0x180000000) — **mai lanciato il gioco** (Regola 1 respected).

---

## T1 — Install Ghidra (silent) — ✅ FATTO (via zip, winget fallito)

- winget → "No package found matching input criteria" (exit -1978335212) → fallback: zip GitHub release.
- Ghidra **12.2 PUBLIC** portable in `tools\ghidra\ghidra_12.2_PUBLIC\` (zip 569.712.708 byte, exit 0).
- `analyzeHeadless.bat -version` verificato (esce 1 col banner usage — atteso, non failure).
- Import GameAssembly.dll headless (`bg_d038f38c`): **FAILED exit 1** — `java.lang.OutOfMemoryError: Java heap space`. Catene stack: `StackVariableAnalyzer.analyzeLocation` -> `NewFunctionStackAnalysisCmd.createStackPointerVariables` -> `SymbolicPropogator.flowConstants` -> `DbCache.getCachedInstance`; e `StringsAnalyzer.added` -> `NGramUtils.startNewSession` -> `ModelLogProbabilities.<init>` (NGramUtils.java:546) -> `ERROR Abort due to Headless analyzer error: Java heap space` (HeadlessAnalyzer.analyzeProgram:1065).
- **Causa + fix heap**: heap JVM di default ~2GB contro 133MB di GameAssembly => OOM in analysis. Fix: `VMARGS=-Xms2G` + `VMARGS=-Xmx12G` in append a `tools\ghidra\ghidra_12.2_PUBLIC\support\launch.properties` (righe 207/208; RAM totale 31.1GB, `-Xmx` assente nel file originale). Re-import `-overwrite` rilanciato in background (`bg_b3a7b07b`, pid 11376).
- => T1 resta ✅ **lato install** (Ghidra + headless funzionanti); l'analysis del database serve solo ai cross-check opzionali (T4 xref `0x412FD80`, T5 VectorInputModel), entrambi gia chiusi via capstone.
- 570MB albero Ghidra entrato in git (commit 561c52f) → `.gitignore` + `git rm --cached` → 3802ac1.
- File toccati: `tools\ghidra\`, `.gitignore`, `ghidra_proj\import.log`.
- Commit: **3802ac1** (+ pulizia 561c52f).

## T2 — Static slot GameModels (RVA 0x40BDFD0) — ✅ FATTO (capstone, senza Ghidra)

- **Slot statico: RVA 0x74B1DE8** (`.data`) → puntatore all'oggetto `GameModels`.
- Lazy-init: flags **0x78E02B7** (Refs) / **0x78E02B9** (CRefs); init fn **RVA 0x63CC30** (chiamata `call 0x18063cc30`, cross-confermata da T5).
- Catena: `refs = *(slot+0xB8)`; `References = *refs` (+0x0); `ComputedReferences = *(refs+0x8)`.
- Costanti in `dump\STRUCTS.h`: `RVA_GameModels_StaticSlot`, `_InitFlag_Refs`, `_InitFlag_CRefs`, `_LazyInitFn`.
- File toccati: `dump\STRUCTS.h`, `dump\ANALISI_CLASSI.md` (sezione ROOT RUNTIME), tool capstone `tools\disasm_anchors.py`, `tools\scan_callers.py`.
- Commit: **71a23c4 + 3ef4a88**.

## T3 — Offset _value BasePrimitiveData&lt;T&gt; — ✅ FATTO — **0x18 CONFIRMED**

- `get_Value` RVA **0x709140** → `mov eax,[rcx+0x18]`; `set_Value` 0x251C3B0; ctor 0x7088B0.
- Campi confermati: `_serializer` @0x10, **`_value` @0x18**, `_changed` @0x20.
- Il quirk v39 (field a 0x0 tranne backing) è reale: `OFF_PrimitiveData_Value = 0x18` in STRUCTS.h.
- File toccati: `dump\STRUCTS.h`, `tools\out_getvalue.txt`.
- Commit: **561c52f**.

## T4 — Holder WorldModel (xref ctor 0x412FD80) — ✅ FATTO (via capstone)

- Ctor WorldModel RVA 0x412FD80 (dump.cs riga 150695, **12 parametri**).
- **15 thunk 1:1** trovati; guardia lazy-init a 0x78E03A9.
- Dead-end quintuplo verificato su chi referenzia il VA 0x18412FD80: rel32 E8 callers = 0; typed managed refs declaration-only; LE64/LE32 rip-search = 0; rip-rel disp32 scan = 0 hit (autotest 4 hit su 0x78E03A9 ⇒ scanner validato).
- **Verdetto**: holder WorldModel è creato/detuto dal C++ nativo → la risoluzione in Fase A passa dalla **catena static slot T2** (GameModels.References).
- File toccati: `dump\ANALISI_CLASSI.md`, `tools\scan_rip.py`, `tools\thunk_class.py`, `tools\out_rip_*.txt`, `out_thunk*.txt`.
- Commit: **71a23c4 + 3ef4a88**.

## T5 — Consumer MoveInput / VectorInputModel — ✅ FATTO (capstone)

- **VectorInputModel** (TID 3422, ns `Models.Models.VectorInput`): `_x` 0x10, `_y` 0x14, `_contains` 0x18; get_X 0x793110, get_Y 0x793120, Set 0x4149F50, Clear 0x4149F40.
- **MoveDirectionSystem** (TID 453): `Tick` **RVA 0x3875130** — prova capstone 80 insn: lazy-init → `call 0x18063cc30` (cross-check T2 ✅), `movss xmm2,[rcx+0x14]` / `movss xmm1,[rcx+0x10]`, ctor Vector2 0x176BC80, tuple array `[r14+0x28]`.
- **Consumer mappati**: ClearMoveInputSystem Tick 0x3869340; CharacterControllerInputSystem Tick 0x37070F0 + WriteInputToDebug 0x3707530; **CharacterControllerInputVelocitySystem Tick 0x37085C0 = target speed-hook Fase C**; ApplyInputSystem, RotationYawSystem, AdaptMoveInputToSprintSystem.
- Trappola collisione: grep "MoveInput" 71 hit vs `VectorInputModel` 11 hit.
- Output: sezione **MOVIMENTO** in ANALISI_CLASSI.md; 4 edit STRUCTS.h (RVA + struct).
- File toccati: `dump\ANALISI_CLASSI.md`, `dump\STRUCTS.h`, `tools\t5_*.py`, `tools\out_t5_*.txt`, `NIGHT_LOG.md`.
- Commit: **c66285d + 007656f**.

## T6 — Scaffale C++ external reader — ✅ FATTO (criterio "compila senza errori" MET)

- Scaffale `external_reader\`: sln + vcxproj (x64, C++17, include `$(ProjectDir)..\dump`) + `Memory.h` (RPM wrapper, PID via EnumProcesses — NO CreateProcess), `Bootstrap.h` (catena static slot T2 + ReadHealth), `Dictionary.h` (scan hook-free), `main.cpp` (loop 1s, entity count + prime 5 entry, id + hp).
- **Dictionary<TKey,TValue> = standard mscorlib** (TID 13672, dump.cs 732679–757756): `_entries` 0x18, `_count` 0x20, `_freeList` 0x24, stride Entry 16 byte. Tutti i metodi `RVA: -1` ⇒ layout canonico + scan. Nota "⚠ VERIFICARE" STRUCTS.h = ANSWERED.
- BattleCharacterModel = classe ROOT (TID 4336) → header 0x10 ⇒ offset STRUCTS.h assoluti OK.
- Toolchain: MSBuild **18.10.1** (BuildTools VS18), PlatformToolset **v145** (MSVC 14.51.36231 — il vcxproj non lo dichiarava → MSB8020).
- Build loop 4 iterazioni: MSB8020 → C2664 (GetModuleFileNameExW args) → C4505 ([[maybe_unused]]) → **clean**.
- **Esito: `Build succeeded.` 0 errori / 0 warning — 12/21/2026 5:18:32 AM** → `external_reader\x64\Release\external_reader.exe`. **NON testato col gioco** (test live = domani, smurf, utente presente).
- 7 fix build: `tools\t6_fixes_patch{,2,3,4,5}.py`.
- File toccati: `external_reader\{external_reader.sln, external_reader.vcxproj, main.cpp, Memory.h, Bootstrap.h, Dictionary.h}`, `.gitignore`, `tools\t6_*.py`, `tools\out_t6_*.txt`, `NIGHT_LOG.md`.
- Commit: **8813f94** (esito) + **ba53e5d** (log).

---

## 📌 PROSSIMO (giorno, utente presente)

1. **Test live external_reader su smurf**: `external_reader.exe <PID>` → verificare catena bootstrap + entity count + hp coerenti. Attenzione: EAC-EOS può negare VM_READ da user mode (trace errori).
2. Ghidra import: se terminato → headless xref 0x412FD80 (T4) + VectorInputModel (cross-check T5).
3. Bookkeeping opzionale: tickare voce APERTI `Dictionary<int,T>` in ANALISI_CLASSI.md; sostituire blocco "⚠ VERIFICARE" in STRUCTS.h col layout confermato.
4. RE EAC-EOS + provider spoofer (L1).

## COMMIT CHAIN

```
256dfe0 snapshot pre-notte
561c52f T2/T3 (+ Ghidra tree, poi ripulito)
3802ac1 T1: ghidra tree untracked
c484d1f T2: ...
71a23c4 T4: esito
3ef4a88 T4: log
c66285d T5: esito
007656f T5: log
8813f94 T6: esito
ba53e5d T6: log
840728d report notte: T1-T6 tutti FATTO
090a58b T1: fix esito headless (OOM) + heap 12G   ← HEAD
```