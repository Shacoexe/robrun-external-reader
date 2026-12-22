# 🎯 PROGETTO "ROB RUN" — Contesto Operativo (QWEN.md / CLAUDE.md)

> Contesto di progetto per agent CLI. Aggiornato: 20/12/2026 16:15 (fine sessione 2 — DUMP COMPLETATO).
> Handoff originale completo: `C:\Users\Public\ROBRUN_HANDOFF.md`.

---

## MISSIONE

Sviluppo effettivo di un cheat per **ROB RUN** (Kefir Games, Steam appid 4262460):
reverse engineering IL2CPP, hooking nativi, bypass EAC-EOS. Priorità assoluta: **zero ban**
(HWID ban attivo da Kefir: 200k+ ban confermati).

**Strategia anti-ban:**
- **L0**: account smurf (F2P) + macchina di test dedicata
- **L1**: spoofer validato dai provider già attivi su ROB RUN (da RE-analizzare)
- **L2**: external-first (lettura via driver, no injection); internal manual-map solo se serve aimbot

**Divisione ruoli:**
- **Qwen Code CLI (qui, modello locale qwen4-35b-a3b-uncensored via LM Studio)**: shell, build, grep, codice
- **Chat LM Studio toolbox**: strategia, web/GitHub research, analisi, memoria
- **Utente**: installazioni, test live, feedback

---

## ✅ COMPLETATO (sessione 2, 20/12/2026)

1. Handoff + setup toolbox ripristinati
2. Il2CppDumper v6.7.46 → crash `not a supported version[39]` → **diagnosi**: metadata v39 (Unity 6.x), header magic `0xFA6C0FAF` @0x00, version @0x04, NON cifrata
3. Trovata **PR #934** (fork `Kyouzo/Il2CppDumper`) con supporto v39 → clonata in `C:\Users\norum\robrun\Il2CppDumper-v39`
4. Build con .NET 11 SDK (csproj multi-target net6/net8 → serve `-f net8.0` al publish; Qwen Code l'ha auto-risolto)
5. Config dumper: `RequireAnyKey: false` per modalità non-interattiva
6. 🎉 **DUMP GENERATO**: `dump.cs` = **74.377.281 byte, 34.717 classi** (+ il2cpp.h, script.json, stringliteral.json, DummyDll\) in `Il2CppDumper-v39\build\`, copia in `C:\Users\norum\robrun\dump\dump.cs`
7. Analisi classi da Qwen Code → `docs\ANALISI_CLASSI.md` (+ verifica incrociata toolbox)
8. Setup Qwen Code: provider custom OpenAI-compat `http://localhost:1234/v1`, model `qwen4-35b-a3b-uncensored`, context 65536, wireApi chat-completions

## 🔑 FINDINGS CHIAVE (verificati su dump.cs)

**HealthModel** (`Models.Models.Health`, TypeDef 3946):
- Campi: `_health IPrimitiveData<int>` @0x10, `_isDead` @0x18, `_maxAmount` @0x20, `_criticalHealth` @0x24
- `Damage(int)` RVA **0x41DF370**, `Heal` 0x41DF420, `SetHealth` 0x41DF4E0 (tutti metodi REALI, hookabili)

**FireModel** (`Models.Models.Fire`, TypeDef 3967):
- `_isFiring` @0x10, `_shotEndTs` @0x18
- `Start` **0x4213A20**, `Stop` **0x4213A70** (reali), get_IsInProcess 0x4213AC0

**BattleCharacterModel** (`Models.Models.BattleCharacter`, TypeDef 4336) — layout:
```
0x38 Id(EntityId)   0x58 Transform        0x60 ReplicatedTransform
0xA8 MoveInput      0xB8 Velocity         0xC0 FireModel
0xF0 IsDead         0xF8 ShotArgsModel    0x100 ShotResultModel
0x108 ShotInterp    0x110 DamageImmune⭐  0x120 HitBoxAccess  0x128 HitBoxId
0x148 IsSprinting   0x150 Weapon(IWeapon) 0x158 WeaponReload  0x180 CharacterSpeedModel
```

**Bootstrap chain**: BattleConnectionModel+0x30 EntityId → WorldModel+0x38 → WorldEntitiesModel+0x18 → match Id

**⚠️ Attenzione hook**: molti getter [CompilerGenerated] **condividono RVA** (bodies fusi) → hook target solo i metodi "reali" (Damage, Start/Stop, Advance...).

**v39 (per RE futuro)**: GOM traversal runtime cambiata (issue #924); indici ushort; reverse P/Invoke table rimossa.

## 🎯 PIANO D'ATTACCO (fasi)

- **Fase A — External reader (zero ban risk, read-only)**: bootstrap chain → entity list → ESP (Transform), health (doppia indirezione IPrimitiveData), IsDead, _isFiring, DamageImmune. Verifica live su smurf.
- **Fase B — Validazione Damage chokepoint**: cella `_health` prima/dopo colpo in combate reale.
- **Fase C — Internal (solo se serve)**: hook `HealthModel.Damage` (god-mode) + `FireModel.Start/Stop` (no-recoil) via manual-map loader + MinHook, overlay D3D12.

## 🌙 DEBRIEF NOTTE 20→21/12 (toolbox chat, 21/12)

- T1–T6 tutti FATTO e **verificati su disco**: exe in `external_reader\x64\Release\`, STRUCTS.h + ANALISI_CLASSI.md aggiornati (T2 slot 0x74B1DE8, T3 _value 0x18, T4 holder opaco, T5 VectorInput, T6 Dictionary confermato 0x18/0x20/0x24 stride 16)
- Ghidra: DB ~391MB in `ghidra_proj\` — **import -noanalysis OK** (`import_noanalysis3.log` "Import succeeded"); full analysis **OOM 2× anche con -Xmx12G** (X86Analyzer/ScalarOperandAnalyzer) → cross-check Ghidra T4/T5 = **priorità BASSA** (capstone = proof a machine code, T4 ha 5 dead-end)
- HEAD git: **b196568** (reflog = chain NIGHT_REPORT + 1 commit "T1: log")

## ⏳ TASK AL RIPRESA (in ordine)

1. ~~Ghidra headless T2-T5~~ ✅ notte via capstone (Ghidra cross-check de-prioritized)
2. ~~Scaffale C++ external reader~~ ✅ T6 build pulita — ma **non cablato del tutto** (review toolbox 21/12 → T7)
3. **T7 — external reader live-ready** (Qwen Code: modifica C++ + rebuild MSBuild Release|x64, toolset v145):
   - **(a) CABLARE il loop**: in `main.cpp` `PrintEntities` è `[[maybe_unused]]` e mai chiamato; dopo `ResolveGameModels` manca tutto il passo WorldModel→entities. Loop target: ResolveGameModels → discovery WorldModel → `boot::ResolveWorldEntities` → `PrintEntities`
   - **(b) Discovery WorldModel** da blob References/ComputedReferences: scan puntatori; per ogni candidato `c`: leggi `*(c+0x38)` → obj; `*(obj+0x18)` → dict; valida dict con `_count` plausibile (1..200) e una entry con `*(value+0x38)` = int sensato → è WorldModel. Testare anche il blob a `*(refsBlob+0x8)` (ComputedReferences). Se entrambi i blob falliti: stampare i primi 64 puntatori di entrambi per analisi offline
   - **(c) Trace diagnostica per hop**: dopo ogni ReadPtr/ReadVal fallito stampare `GetLastError()` + probe `VirtualQueryEx` sull'indirizzo (distinguere bad-address [MEM_FREE] vs protetto [MEM_COMMIT ma RPM negato] vs partial copy). Un hop che fallisce silenziosamente brucia una sessione smurf
   - **(d) FindGameAssemblyBase**: se `EnumProcessModulesEx` fallisce e si usa il fallback preferred-base → stampare WARNING esplicito (con ASLR il fallback è quasi certamente sbagliato → catena morta senza spiegazione)
   - **(e)** Rebuild + criterio: 0 errori/0 warning, exe aggiornato in `x64\Release\`
4. **Test live smurf** (utente, non Qwen): `external_reader.exe [pid]` → verificare: base modulo ≠ preferred, slot 0x74B1DE8 valido, entity count > 0, HP primi 5 in 0..maxAmount e coerenti in combate. EAC-EOS può negare VM_READ → interpretare la trace T7c (partial copy = pagina alta, non necessarily ban-risk; negato totale = piano driver L2)
5. RE EAC-EOS (.sys/.exe + start_protected_game.exe) e RE provider cheat (spoofer)

> ⚠ Toolbox: `grep_files` SALTA dump.cs 74MB silenziosamente → usare sandbox JS fs o rg da shell.

## 📋 REGOLE OPERATIVE

1. Mai lanciare il gioco col cheat attivo prima di L0 (smurf pronto) — dump è file-based (sicuro), injection no
2. Update gioco su Steam → **re-dump** (build EA caldissima, offset cambiano)
3. Working dir agent: `C:\Users\norum\robrun\` — tooling qui
4. dump.cs 74MB → **solo grep/rg mirato**, mai aprire per intero
5. PowerShell: `.\exe` per exe locali; `curl.exe` non `curl`
6. EasyAntiCheat_EOS di sistema (`C:\Program Files (x86)\`) = condiviso con Fortnite → **non toccare**
7. Approval Qwen Code: allowlist per-comando scope "in this project"

## 🗺️ INFRASTRUTTURA LOCALE

| Componente | Dettaglio |
|------------|-----------|
| Launcher | `C:\Users\norum\robrun\scripts\ROBRUN.bat` (avvia server LMS se spento + Qwen Code) |
| LM Studio server | `http://localhost:1234/v1`, JIT load, ctx 241152, slot unico (toolbox+CLI si accodano) |
| Modello | `qwen4-35b-a3b-uncensored` (Qwen4-35B-A3B MoE, IQ4_XS, AtomicChat GGUF) ~470 t/s prompt, ~39 t/s gen |
| Qwen Code | v0.30.8, settings in `C:\Users\norum\.qwen\settings.json`, default approval mode |
| Dumper v39 | `C:\Users\norum\robrun\Il2CppDumper-v39\build\Il2CppDumper.exe` |
| Dump | `C:\Users\norum\robrun\dump\dump.cs` (+ build\ ha il2cpp.h, script.json, stringliteral.json, DummyDll\) |
| Dumper vecchio | `C:\Users\norum\Downloads\IL2CPP\` (v6.7.46, max v31) |

## 📌 RISORSE
- Handoff completo: `C:\Users\Public\ROBRUN_HANDOFF.md`
- Scan HWID: `C:\Users\Public\robrun_hwcheck.ps1`, `hw_out_utf8.txt`
- PR v39: https://github.com/Perfare/Il2CppDumper/pull/934 (diff: `.../934.diff`)
- Issue GOM v39: https://github.com/Perfare/Il2CppDumper/issues/924
- Game: `D:\SteamLibrary\steamapps\common\Rob Run\`## 🌙 NOTTE 21→22/12/2026 (sessione in corso)

- **NIGHT_TASKS.md = missione della notte** (T11 probe SystemModuleInformation → T12 driver L2 scaffold+build → T13 report). Regole ferree dentro, vale il file (ora in `docs\reports\NIGHT_TASKS.md`).
- T10 chiuso: **EAC filtra NtReadVirtualMemory per-pid** (L1 handle vince, PBI OK, PEB committata, RPM → err=5). Verdetto in `docs\reports\NIGHT_LOG.md` entry ~23:20 + `docs\reports\live_test4.txt`.
- Stato repo: exe T10 `x64\Release\external_reader.exe` (5d379280…, 35.328 B), diario aggiornato, T10_BUILD.bat/T10_RUN.bat in `scripts\`.
- Tool attention: `backgroundCommandManager` e notifier della toolbox in avaria stasera → la toolbox orchestra via .bat + polling file; Qwen è il braccio shell.

## 📦 RIORGANIZZAZIONE REPO + GITHUB (22/12/2026)

- Repo pubblicata su **https://github.com/Shacoexe/robrun-external-reader** (private, remote `origin` configurato, branch di lavoro = `main`).
- **Layout nuovo**: `external_reader/` (codice + `STRUCTS.h`), `driver/` (ex `robrun_driver/`, bat con path fixati), `dump/dump.cs`, `docs/` (`ANALISI_CLASSI.md` + `reports/` = night report/log/prompt/live test), `scripts/` (tutti i bat), `tools/` (solo script RE; ghidra/out_* ignorati).
- **Branch remote**: `main` = storia pulita 3 commit; `archive/devlog` = storia T1→T12 filtrata via git-filter-repo (Ghidra rimossa, 1.03 GiB → 11 MiB; push originale rifiutato da GitHub per `ghidra_12.2.zip` 543 MB > limite 100 MB); `archive/old-workspace` = vecchio snapshot RE workspace (spuf/audit/vendor).
- **Branch locale**: `master` = devlog originale **intatto con hash originari** (quelli citati nei report restano validi lì); `main` tracked su origin.
- README in inglese + LICENSE MIT + description/topics su GitHub. `.gitignore` esteso (x64/, ghidra, Il2CppDumper-v39/, out_*.txt, agent noise).