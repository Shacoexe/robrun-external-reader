# NIGHT REPORT 2 — T7: external reader live-ready

> Sessione 21/12/2026. Task: `QWEN.md` → "TASK AL RIPRESA" punto 3 (T7).
> Esito complessivo: **T7 FATTO — 4/4 punti, exe live-ready in `external_reader\x64\Release\` (28,160 byte, 12/21/2026 14:52), 0 errori / 0 warning.**

## Commit chain

| Punto | Contenuto | Commit |
|-------|-----------|--------|
| (c)+(d) | Trace diagnostica hop RPM + WARNING fallback preferred base | `d728960` |
| (b) | Discovery holder WorldModel — scan blob References/ComputedReferences | `52e24f7` |
| (a) | Cablare loop `main.cpp` (chain live completa) | `2698a7f` |
| (e) | Rebuild finale Release|x64 + report | questo commit |

## Cosa è stato fatto

### (c) Trace diagnostica per hop — `external_reader\Memory.h`

`ReadMem` è ora il choke point tracciato di tutte le letture. Su `!RPM` (con
`GetLastError()`) **e** su `got < size` (prima passava come successo silenzioso)
scatta `TraceRpmFailure(h, addr, size, err, got)` che probea `VirtualQueryEx`
e classifica il fallimento:

| Kind | Significato |
|------|-------------|
| `BAD-ADDR (MEM_FREE / MEM_RESERVE)` | indirizzo non mappato — hop puntato a vuoto |
| `DENIED (MEM_COMMIT, RPM negato — EAC?)` | pagina viva ma `ReadProcessMemory` negato → piano driver L2 |
| `PARTIAL-COPY (MEM_COMMIT)` | pagina alta, copia parziale — non ban-risk per sé |
| `RPM-FAIL` / `MEM-OTHER` / illeggibile | residui |

Errori mappati: `ERROR_NOACCESS`(5)/`ERROR_INVALID_PARAMETER`(87) → DENIED;
`ERROR_PARTIAL_COPY` → PARTIAL. Un hop che fallisce silenziosamente non brucia
più una sessione smurf senza spiegazione.

### (d) WARNING fallback preferred base — `external_reader\Memory.h`

`FindGameAssemblyBase` ora ha `enumOk` esplicito e 3 WARNING distinti:
"EnumProcessModulesEx fallito (err=N)" / "modulo non fra i moduli enumerati (N)" /
fallback su `GAMEASSEMBLY_BASE` preferred — con nota che sotto ASLR il fallback è
quasi certamente sbagliato (catena morta senza spiegazione).

### (b) Discovery holder WorldModel — `external_reader\Bootstrap.h`

`FindWorldModel(h, r)` prova `ScanBlobForWorldModel` su References, poi
ComputedReferences. Per ogni candidato `c` (max 512 per blob):
`obj=*(c+0x38)` → `dict=*(obj+0x18)` → validazione `dict::Count` ∈ [1,200] +
almeno una entry con `*(value+0x38)` > 0 (prime 8). Hit → `[scan] ✅ holder/dict/count`;
miss → `[scan] ❌ candidati valutati`. Se entrambi i blob falliscono → dump dei
primi 64 puntatori di entrambi per analisi offline.

**`RpmQuiet`**: soppressione fd-level stdout→NUL (`_dup/_dup2/_fileno/_close` da
`<io.h>`) durante lo scan — migliaia di hop falliti attesi non bruciano il budget.
Fix C4996: `dup2` (POSIX deprecato) → `_dup2` ×3 (promoted-to-error a Level4).

### (a) Cablaggio loop — `external_reader\main.cpp`

```
ResolveGameModels → HexDumpChain → FindWorldModel (scan, stdout soppresso)
  → ResolveWorldEntities (WM+0x38 → WE, WE+0x18 → dict)
  → PrintEntities (count/freeList/len + prime 5 entry: id/hp)
```

`[[maybe_unused]]` rimosso da `PrintEntities` (ora referenziata, C4505 legittimo).
Header comment aggiornato (T4 holder nativo → discovery live T7a/b).

### (e) Rebuild finale

MSBuild `external_reader.sln` Release|x64 `/t:Rebuild /v:m` (toolset v145, MSVC
14.51.36231) → log `tools\out_t7e_msbuild.txt`. Findstr `error warning C4 C5 ->`
matcha **solo** la riga `external_reader.vcxproj -> …\x64\Release\external_reader.exe`.
Criterio **0 errori / 0 warning** ✅. Exe: 28,160 byte @ 14:52 (era 19,968 @ 14:39
dopo (b)).

## Guardrail rispettati

- Offset/costanti solo da `dump\STRUCTS.h` (nessun ritocco)
- Nessun launch gioco, nessun CreateProcess
- Nessun delete/rm
- Un commit per punto; append NIGHT_LOG per ogni passo
- Output leggeri: findstr sulle build log, read con offset/limit, `RpmQuiet`

## Proximo passo — test live smurf (utente)

`external_reader.exe [pid]` con ROB RUN + smurf attivo. Checklist:

1. `[mod]` base ≠ preferred (ASLR) — altrimenti WARNING (d) già stampato
2. Slot `0x74B1DE8` valido (nessun `[-] GameModels slot vuoto`)
3. `[scan]` holder WorldModel trovato (✅ su References o ComputedReferences)
4. `[dic] _count` > 0 e `[ent]` prime 5 entry con `id` e `hp` coerenti in combate
5. Se hop falliti: leggere la trace (c) — `DENIED` = piano driver L2;
   `BAD-ADDR` = offset/candidato sbagliato; `PARTIAL-COPY` = pagina alta, ok
6. Se scan fallisce entrambi i blob → dump 64 ptr in output → analisi offline

## Rischi residui

- Holder WorldModel **potrebbe** non stare nei blob References/ComputedReferences
  (T4: holder opaco al managed) → in quel caso il dump 64 ptr dà materiale per
  la discovery (pattern TID 3349 o scan struct).
- EAC-EOS può negare VM_READ → la trace lo dirà; rimedio = driver L2.
- Build EA caldissima → update Steam = re-dump + ri-verifica offset.