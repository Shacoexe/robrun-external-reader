# NIGHT LOG — 20/12/2026

## [~20:30] T1 — Install Ghidra (silent) — INIZIO
- Azione: check prerequisiti → java 26 OK, winget v1.30.320 OK, Ghidra assente. winget search "ghidra" → non presente nel cache CDN. Fallback: zip ufficiale GitHub release Ghidra_12.2_build (570MB), download bg in tools\.
- Esito: (in corso)
- File toccati: tools\ghidra_release.json, tools\ghidra_12.2.zip

## [~23:01] T1 — download Ghidra 12.2 completato
- Azione: curl bg → ghidra_12.2.zip 569.712.708 byte (== size release JSON, exit 0). Extract bg avviata in tools\ghidra\ (tar -xf).
- Esito: PARTALE (extract in corso)
- File toccati: tools\ghidra_12.2.zip, tools\ghidra\

## [~23:05] T2 — static slot GameModels (capstone, senza Ghidra) — FATTO
- Azione: disasm 0x40BDFD0 (get_References) + 0x40BDF90 (get_ComputedReferences) con tools\disasm_anchors.py
- Esito: FATTO — entrambi i getter condividono LO STESSO static slot RVA **0x74B1DE8** (.data). Chain runtime: `slot=[base+0x74B1DE8]` → `refs=[slot+0xB8]` → References=refs[0x0], ComputedReferences=refs[0x8]. Lazy-init: flag byte 0x78E02B7/0x78E02B9, fn condivisa RVA 0x63CC30.
- File toccati: dump\STRUCTS.h (costanti + sezione GameModelsStatics + catena bootstrap), tools\out_gm.txt
- Commit: 71a23c4 (T4: esito) + 3ef4a88 (T4: log timestamp)

## [~23:20] T3 — offset _value BasePrimitiveData<T> (capstone, senza Ghidra) — FATTO
- Azione: RVA get_Value/set_Value via node streaming su dump.cs → get_Value 0x709140, set_Value 0x251C3B0 → disasm capstone (tools\disasm_anchors.py, out tools\out_getvalue.txt)
- Esito: FATTO — **_value @ 0x18 CONFIRMED** (get_Value = `mov eax,[rcx+0x18]; ret`; set_Value = `mov [rcx+0x18],edx` + delegate Changed via [rcx+0x20]). Layout finale: klass 0x0, monitor 0x8, _serializer 0x10, _value 0x18, _changed 0x20. Ctor 0x7088B0 coerente (store +0x10 = _serializer, tail-jmp ctor base).
- File toccati: dump\STRUCTS.h (sezione BasePrimitiveData + catena bootstrap), tools\out_getvalue.txt
- Commit: 561c52f

## [~23:35] T1 — extract + analyzeHeadless verificato — FATTO
- Azione: tar -xf ghidra_12.2.zip in tools\ghidra\ → exit 0 (bg_618587ef). Verifica `support\analyzeHeadless.bat -version` → banner "Headless Analyzer Usage", JVM OK. Housekeeping git: .gitignore (tools/ghidra/, zip, ghidra_proj/) + git rm --cached albero Ghidra (era finito in 561c52f).
- Esito: FATTO — Ghidra 12.2 PUBLIC installato in `tools\ghidra\ghidra_12.2_PUBLIC\`, headless funzionante.
- Import GameAssembly.dll (133MB) lanciato in bg (analyzeHeadless -import, project robrun, -overwrite) → sblocco T4/T5 xref. Esito import: (in corso)
- File toccati: .gitignore, NIGHT_LOG.md
- Commit: 3802ac1

## [~00:43] T4 — WorldModel holder (xref ctor 0x412FD80) — FATTO (via capstone)
- Azione: disasm ctor WorldModel 0x412FD80@600 insn (tools\out_ctor_world.txt) + thunk_class.py sui 15 thunk chiamati (out_thunk_owners.txt) + 5 scan holder: rel32 E8 callers (scan_callers.py), typed managed refs, LE64 VA 0x18412FD80, LE32 `80 FD 41 04`, rip-rel disp32 (tools\scan_rip.py — fix bug numsec letto da lfanew+4 invece di +6, validato self-test guard 0x78E03A9 → 4 hit). Ghidra import ancora in corso (java pid 3256) → T4 chiuso con capstone, xref Ghidra solo conferma differita.
- Esito: FATTO — holder **opaco al managed**: 0 call-site, 0 typed refs, 0 LE64, 0 LE32, 0 rip-rel → WorldModel creato/detenuto dal C++ nativo o raggiunto via catena gestita nota. Grafo costruzione completo: 15 thunk mappati 1:1 sui field 0x10…0xA0 (WorldEntitiesModel ctor 0x41132B0 → offset 0x38 ⭐); guardia lazy propria RVA 0x78E03A9 (4 ref sites 0x412a32c/0x412a34d/0x41302c0/0x41302d8); ~30 call a LazyInitFn 0x63CC30. Scrittura: sezione "ROOT RUNTIME" in dump\ANALISI_CLASSI.md + 3 APERTI spuntati (T2/T3/T4).
- File toccati: dump\ANALISI_CLASSI.md, NIGHT_LOG.md, tools\scan_rip.py (fix), tools\out_rip_ctor.txt, tools\out_rip_selftest.txt, tools\out_thunk_owners.txt, tools\out_ctor_world.txt
- Commit: 71a23c4 (T4: esito) + 3ef4a88 (T4: log timestamp)

## [~01:48] T5 — Consumer MoveInput / VectorInputModel — FATTO (via capstone)

- Azione: xref `VectorInputModel` + consumer `MoveInput` (grep mirato dump.cs + disasm capstone di `MoveDirectionSystem.Tick` 0x3875130)
- Esito: FATTO
- Dettaglio:
  - **VectorInputModel** TID 3422 (ns Models.Models.VectorInput): `_x` 0x10 float, `_y` 0x14 float, `_contains` 0x18 bool; get_X 0x793110, get_Y 0x793120, get_Contains 0x8D1410, Set(float,float) 0x4149F50, Clear() 0x4149F40, ctor 0x708710.
  - **Proof capstone consumer**: `MoveDirectionSystem.Tick` (TID 453, RVA 0x3875130, Slot 7) legge `[rcx+0x10]`/`[rcx+0x14]` **inline** (no getter) → costruisce Vector2 → gate Contains/eps → scrive in IMoveDirectionModel/ITransformModel. Cross-check T2: chiama 0x63cc30 dentro guard lazy-init. Listing: tools\out_t5_mds_tick.txt.
  - Altri consumer: ClearMoveInputSystem.Tick 0x3869340 (TID 406); CharacterControllerInputSystem.Tick 0x37070F0 + WriteInputToDebug 0x3707530 (TID 381); CharacterControllerInputVelocitySystem.Tick 0x37085C0 (TID 382 — consumer MoveSpeedModel = **target speed hook Fase C**); ApplyInputSystem @13391 (+CheckUseItemOnMove @13419); RotationYawSystem @16385 (+GetDesiredYaw @16401, IsMoveInputBlocked @16404); AdaptMoveInputToSprintSystem TID 329 (@13337).
  - ⚠ Grep collision: "MoveInput" = 71 hit su 6+ tipi scollegati (car, enum, packet) vs "VectorInputModel" = 11 hit — usare solo il secondo.
  - Accessor chain BattleCharacterModel: field `<MoveInput>k__BackingField` @197518 (0xA8) → prop @197711 → `get_MoveInput()` @197884.
  - ⇒ External read: `ReadFloat(charat(base+0xA8)+0x10 / +0x14)`, byte 0x18 = contains.
- File toccati: dump\STRUCTS.h (block T5: RVA VectorInput+consumer, 6 TID, struct VectorInputModel, linea CATENA), dump\ANALISI_CLASSI.md (sezione MOVIMENTO + APERTI tickato), tools\t5_structs_patch.py, tools\out_t5_*.txt
- Commit: c66285d

## [~05:18] T6 — Scaffale C++ external reader (build OK) — FATTO

- Azione: scaffale `external_reader\` (sln + vcxproj + Memory.h/Bootstrap.h/Dictionary.h/main.cpp) su costanti STRUCTS.h; risoluzione layout Dictionary<TKey,TValue> da dump.cs; build MSBuild Release|x64 in loop (4 iterazioni).
- Esito: **FATTO — Build succeeded. 0 errori / 0 warning** (12/21/2026 5:18:32 AM) → `external_reader\x64\Release\external_reader.exe`. Criterio T6 "compila senza errori" ✅. **NON testato col gioco** (test live = domani, smurf).
- Dettaglio:
  - Toolset: `<PlatformToolset>v145</PlatformToolset>` (MSVC 14.51.36231, BuildTools VS18) — il vcxproj non lo dichiarava → MSB8020 'v100 not found'.
  - **Dictionary<TKey,TValue> = standard mscorlib** (TID 13672, dump.cs 732679–757756): `_entries` 0x18, `_count` 0x20, `_freeList` 0x24, stride Entry **16 byte** (key@0x0, value@0x8); tutti i metodi RVA:-1 → layout canonico + scan hook-free. Nota "⚠ VERIFICARE" STRUCTS.h = ANSWERED.
  - BattleCharacterModel = classe ROOT (TID 4336, nessun base type) → header 0x10 → offset STRUCTS.h assoluti OK.
  - 7 fix build (tools\t6_fixes_patch{,2,3,4,5}.py): include STRUCTS.h in Memory.h; args GetModuleFileNameExW `(h, mods[i], …)` (arg1=process, arg2=module — C2664); ordine include Bootstrap.h; dead block QueryFullProcessImageNameW collassato; psapi.lib via `#pragma comment`; `<cstdlib>`/`<string>` in main.cpp; C4505 PrintEntities → `[[maybe_unused]]`.
  - Pattern cmd vincente (3× provato): `python patch.py & if %ERRORLEVEL% EQU 0 (MSBuild …) & findstr …` — `&&` short-circuitava lasciando log stale.
  - main.cpp: PID da argv[1] o EnumProcesses su "ROB RUN.exe" (no CreateProcess); OpenProcess QUERY_LIMITED_INFORMATION|VM_READ; base GameAssembly runtime via EnumProcessModulesEx (fallback GAMEASSEMBLY_BASE); loop 1s → ResolveGameModels (static slot T2) + HexDumpChain + PrintEntities (count + prime 5 entry: id @0x38, hp via Private+0x1B0 → Health+0x10 → _value@0x18).
- File toccati: external_reader\{external_reader.sln, external_reader.vcxproj, main.cpp, Memory.h, Bootstrap.h, Dictionary.h}, .gitignore, tools\t6_fixes_patch*.py, tools\t6_dict_methods.py, tools\out_t6_*.txt
- Commit: {commit}

## [~06:20] T1 — follow-up OOM import headless + heap fix + re-import — FATTO

- Azione: notifica background tardiva da `bg_d038f38c` → l'import headless di GameAssembly.dll era **FAILED exit 1** con `java.lang.OutOfMemoryError: Java heap space`, non "ancora in esecuzione" come scritto nel report. Diagnosi stack: OOM in `StackVariableAnalyzer.analyzeLocation` → `NewFunctionStackAnalysisCmd.createStackPointerVariables` → `SymbolicPropogator.flowConstants` → `DbCache.getCachedInstance`; e in `StringsAnalyzer.added` → `NGramUtils.startNewSession` → `ModelLogProbabilities.<init>` (NGramUtils.java:546) → `Abort due to Headless analyzer error` (HeadlessAnalyzer.analyzeProgram:1065).
- Causa: heap JVM di default (~2GB) contro GameAssembly.dll 133MB → OOM durante l'analysis.
- Fix: append `VMARGS=-Xms2G` + `VMARGS=-Xmx12G` a `tools\ghidra\ghidra_12.2_PUBLIC\support\launch.properties` (righe 207/208; RAM totale 31.14 GB; `-Xmx` assente nel file originale).
- Re-import: `analyzeHeadless.bat ... -import GameAssembly.dll -overwrite` in background (`bg_b3a7b07b`, pid 11376). Non-blocking: l'analysis serve solo ai cross-check opzionali (T4 xref `0x412FD80`, T5 VectorInputModel), entrambi gia chiusi via capstone.
- Esito: T1 resta ✅ **lato install** (Ghidra + headless funzionanti); bullet T1 del report corretto; COMMIT CHAIN riallineato.
- File toccati: `NIGHT_REPORT.md`, `NIGHT_LOG.md`, `tools\ghidra\ghidra_12.2_PUBLIC\support\launch.properties`, `tools\t1_fix_report.py`, `tools\t1_fix_chain.py`, `tools\t1_log_append.py`
- Commit: 090a58b

## [~13:55] T7 — external reader live-ready: trace (c) + warning fallback (d) — FATTO

- Azione: `Memory.h` — (c) `ReadMem` diventa choke point tracciato: nuovo `TraceRpmFailure(h, addr, size, err, got)` con probe `VirtualQueryEx` → classifica [BAD-ADDR MEM_FREE/MEM_RESERVE] vs [DENIED MEM_COMMIT, RPM negato — EAC?] vs [PARTIAL-COPY] (anche RPM==TRUE con `got < size` ora tracciato, prima passava come successo silenzioso solo se… no: ora `got < size` → false + trace). (d) `FindGameAssemblyBase`: `enumOk` esplicito; WARNING distinto per "EnumProcessModulesEx fallito (err=N)" vs "modulo non fra i moduli enumerati (N)" + WARNING fallback preferred base (ASLR → quasi certamente sbagliata).
- Esito: FATTO (compile check nel batch (e) finale)
- Dettaglio: err codes mappati: ERROR_NOACCESS(5)/INVALID_PARAMETER(87) → DENIED; ERROR_PARTIAL_COPY → PARTIAL; VirtualQueryEx fallito con qerr≠PARTIAL_COPY → indirizzo illeggibile. `mbi.State` MEM_FREE/MEM_RESERVE → BAD-ADDR, MEM_COMMIT → DENIED/RPM-FAIL, MEM_OTHER.
- File toccati: `external_reader\Memory.h`
- Commit: d728960

## [~14:45] T7(b) — discovery holder WorldModel: scan blob References/ComputedReferences — FATTO

- Azione: `Bootstrap.h` — `FindWorldModel(h, r)`: prova `ScanBlobForWorldModel` su References poi ComputedReferences. Per ogni candidato `c`: `obj=*(c+0x38)` → `dict=*(obj+0x18)` → validazione `dict::Count` ∈ [1,200] + almeno una entry con `*(value+0x38)` > 0 (prime 8). Max 512 candidati per blob; esito ✅ stampa holder/dict/count(eval), ❌ candidati valutati. Se entrambi i blob falliscono → dump primi 64 puntatori di entrambi per analisi offline.
- Esito: FATTO
- Dettaglio: `RpmQuiet` soppressione fd-level stdout→NUL durante lo scan (migliaia di hop falliti attesi brucerebbero il budget live); `_dup/_dup2/_fileno/_close` da `<io.h>`. Fix C4996: `dup2` (POSIX deprecato) → `_dup2` ×3 — promoted-to-error a WarningLevel Level4. Rebuild Release|x64 `/t:Rebuild`: 0 errori / 0 warning, exe 19,968 byte @ 14:39.
- File toccati: `external_reader\Bootstrap.h`
- Commit: 52e24f7

## [~15:00] T7(a) — cablare il loop main.cpp (chain live completa) — FATTO

- Azione: `main.cpp` — dopo `HexDumpChain`: `boot::FindWorldModel(h, *gm)` → se nullopt `[scan] holder WorldModel non trovato (dump 64 ptr sopra)`; altrimenti `[scan] holder=0x…` → `boot::ResolveWorldEntities` → se ok `[we] worldEntities/dict` → `PrintEntities(h, dict)`. Rimosso `[[maybe_unused]]` da `PrintEntities` (C4505 non serve più). Aggiornato header comment (T4 holder nativo → discovery live T7a/b).
- Esito: FATTO (compile check nel batch (e) finale)
- Dettaglio: chain: ResolveGameModels → HexDumpChain → FindWorldModel (scan blob, stdout soppresso) → ResolveWorldEntities (+0x38 → +0x18) → PrintEntities (count/freeList/len + prime 5 entry id/hp). PrintEntities ora referenziata → C4505 rimosso legittimamente.
- File toccati: `external_reader\main.cpp`
- Commit: 2698a7f

## [~14:52] T7(e) — rebuild finale Release|x64: 0 errori / 0 warning — FATTO

- Azione: MSBuild `/t:Rebuild /v:m` su `external_reader.sln` Release|x64 (toolset v145) → log `tools\out_t7e_msbuild.txt`; findstr `error warning C4 C5 ->` sul log.
- Esito: **FATTO — 0 errori / 0 warning** (findstr matcha solo la riga `external_reader.vcxproj -> …\x64\Release\external_reader.exe`). Exe aggiornato: **28,160 byte, 12/21/2026 14:52**. Criterio T7(e) ✅.
- Dettaglio: T7 completo — (c)+(d) `d728960`, (b) `52e24f7`, (a) `2698a7f`, (e) `a19f220`. Exe live-ready: proximo passo = test live smurf (utente): `external_reader.exe [pid]` → verificare base ≠ preferred, slot 0x74B1DE8 valido, holder WorldModel trovato, entity count > 0, HP coerenti.
- File toccati: `NIGHT_REPORT2.md`, `NIGHT_LOG.md`
- Commit: a19f220

## [~17:26] T0 — settings.json self-tuning (checkpointing + telemetry) — FATTO

- Azione: merge in `C:\Users\norum\.qwen\settings.json` (v0.30.9, fuori repo): aggiunti `"general": { "checkpointing": { "enabled": true } }` e `"telemetry": { "enabled": false }`; preservati `ui`, `env`, `modelProviders` (ctx 65536, wireApi chat-completions), `security`, `model`, `$version: 4`. Validato: JSON parse OK + chiavi lette indietro OK.
- Esito: **FATTO** (riavvio CLI per /about clean = passo utente)
- Dettaglio — verifica chiavi (docs locali + codice pacchetto installato): (1) `general.checkpointing` = path canonico per `V1_TO_V2_MIGRATION_MAP` in `chunk-HIBNCTOC.js` (unica occorrenza package-wide) ma **assente da settings.md** e **mai letto literalmente** dal codice v0.30.9: il runtime usa `fileCheckpointingEnabled ?? (!sdkMode && interactive)` → **già true di default in CLI interattiva**; disabilitato se `tools.executionSandbox` (enableFileCheckpointing() throw), ACP host-read-only, SSH workspace, execution workers. Key aggiunto = innocuo + future-proof. (2) `telemetry.enabled` documentato in settings.md (~L790), override env `QWEN_TELEMETRY_ENABLED` assente → effettivo. (3) `context.fileFiltering.respectGitIgnore` default **già true** (settings.md L394) → nessuna modifica necessaria; repo .gitignore copre tools/ghidra + ghidra_proj.
- Scostamenti: checkpointing non documentato ma canonico + on-by-default (vedi sopra); `tools.exclude` deprecato → `permissions.deny` (settings.md L442); sezione tools/coreTools/exclude **assente** in settings.json → nessuna esclusione applicata, proposta solo advisory (dettagli in NIGHT_REPORT3 — decisione utente).
- File toccati: `C:\Users\norum\.qwen\settings.json`, `NIGHT_LOG.md`
- Commit: (sotto)

## [~17:55] T-LMS — LM Studio tuning (ctx 65536, KV q8_0, FA on, 1 slot) — FATTO

- Azione: ispezione `.lmstudio\` + `lms` CLI + bundle worker. Config load per-modello individuata in `.internal\user-concrete-model-default-config\AtomicChat\Qwen4-35B-A3B-Uncensored-GGUF\Qwen4-35B-A3B-Uncensored-AD-IQ4_XS-00001-of-00002.gguf.json` → edit **`llm.load.contextLength` 131072 → 65536** (unica modifica; altri 12 campi preservati verbatim). Documentazione in `LMS_TUNING.md`.
- Esito: **FATTO** — config edit + riload + smoke test completati (vedi entry esiti ~18:00)
- Dettaglio: già configurati e verificati ✓ — KV K+V **q8_0**, flash attention **on** (forma bool+stringa), mmap loadMode, `numParallelSessions: 1` (2 slot = 2×36 GB > 31.1 GiB RAM → slot unico by design), `offloadRatio: 1` + `numCpuExpertLayersRatio: 0.8537` (MoE experts ~85% su CPU, split empírico a 85% VRAM di 12227 MiB), `cpuThreadPoolSize: 8` = core fisici 7800X3D single-CCD, `keepModelInMemory:false`/`tryDirectIO:false` coerenti con mmap su modello > RAM. `evalBatchSize`: key `llm.load.llama.evalBatchSize` nel bundle, default **512** int≥1 machineDependent, assente da config → default runtime llama.cpp, non esposta da `lms load`. Deviazioni brief: modello **36.33 GB** (non ~20), ctx caricato **131072** (non 241152), `--gpu` accetta ratio non layer count, `--estimate-only` inaffidabile con expert offload (stima 36.92 GiB full-GPU ignorando lo split). Runtime: llama.cpp cuda13-avx2 **2.89.0**. ⚠ GUI LM Studio running (6 proc) → verificare edit sopravviva al restart.
- File toccati: `.internal\user-concrete-model-default-config\...\Qwen4-35B-A3B-Uncensored-AD-IQ4_XS-00001-of-00002.gguf.json` (fuori repo), `LMS_TUNING.md`, `NIGHT_LOG.md`
- Commit: (sotto)

## [~18:00] T-LMS (esiti) — riload JIT + smoke test post-tuning — FATTO

- Azione: riload **senza** `lms server restart` → `lms unload qwen4-35b-a3b-uncensored` + micro completion POST `/v1/chat/completions` come trigger JIT (`unloadPreviousJITModelOnLoad: true`) → il backend dell'agente si ripende da solo. Baseline prima: `lms ps` ctx 131072, nvidia-smi 10.663 MiB. Poi verifica post-reload.
- Esito: **FATTO** — ctx caricato **65536** ✅ (edit JSON **sopravvissuto** al reload, la GUI non lo ha riscritto); VRAM **9.365 MiB / 12227 MiB (76,6%)** = **−1,3 GiB** rispetto ai 10.663 pre-tuning; TTL 1h attivo; micro completion **HTTP 200 in 47,2 s** totali (load mmap 36,33 GB + 28 tok prompt + 8 tok completion).
- Dettaglio: gli 8 token della micro completion sono finiti tutti in `reasoning_content` (finish_reason=length) → modello ragiona prima di rispondere; test futuri con max_tokens ≥ 32 se serve vedere `content`. ESITI completi in `LMS_TUNING.md` (tabella before/after + passi 3-5 spuntati).
- File toccati: `LMS_TUNING.md`, `NIGHT_LOG.md`
- Commit: f24ed36

## [~18:15] T8(a) — OpenTarget: catena 3 livelli con level vincente stampato — FATTO

- Azione: `Memory.h` → `mem::OpenTarget(DWORD pid)` riscritta con array `Level levels[]` a **3 tentativi sequenziali**: `L1 QUERY_INFORMATION|VM_READ` → `L2 QUERY_LIMITED_INFORMATION|VM_READ` → `L3 QUERY_LIMITED_INFORMATION` (senza VM_READ). Per ogni tentativo KO: `[open] PID=%lu → <level> KO (err=%lu)`; al primo handle valido: `[open] PID=%lu → VINCE <level>`.
- Esito: **FATTO** (compile check nel batch T8c)
- Dettaglio: motivazione dal live test 21/12 16:38 (`C:\Users\Public\live_test1.txt`): `EnumProcessModulesEx err=5` (ACCESS_DENIED) → se EAC nega `QUERY_INFORMATION` la L1 muore subito e il livello che vince va comunque in stdout (diagnosi: L2 = RPM probabile OK, L3 = RPM fallirà singolarmente). Fix intra-sessione: la prima stesura aveva la catena a 2 livelli (partenza da L2) con stampa `OK (err hint=…)` + calcolo `ERROR_ACCESS_DENIED` → riallineata al brief (3 livelli + `VINCE <name>`), comment block e codice ora coerenti.
- File toccati: `external_reader\Memory.h`, `NIGHT_LOG.md`
- Commit: `20c3556` (con T8b — stesso file)

## [~18:25] T8(b) — FindGameAssemblyBase: toolhelp32 come path primario — FATTO

- Azione: `Memory.h` → `#include <tlhelp32.h>`; dentro `FindGameAssemblyBase` aggiunto **path primario toolhelp32** prima di `EnumProcessModulesEx`: `CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid)` (pid via `GetProcessId(h)`) + `Module32FirstW`/`Module32NextW` loop → match su `szModule`/`szExePath` == `GameAssembly.dll` (case-insensitive) → `return (uintptr_t)me.modBaseAddr` con stampa `[mod] toolhelp32: GameAssembly.dll base=0x%llX (%lu moduli)`.
- Esito: **FATTO** (compile check nel batch T8c)
- Dettaglio: ordine finale **toolhelp32 → EnumProcessModulesEx → fallback preferred base**; i WARNING pre-esistenti (T7d) sono intatti, più 3 warning nuovi non-silenzi (snapshot INVALID_HANDLE_VALUE + err, `Module32FirstW` fallito + err, `GetProcessId`=0 → skip). Perché serve: toolhelp32 legge la PEB via kernel e **non** dipende dalle ACL del process handle → sopravvive dove `EnumProcessModulesEx` muore con err=5, che è esattamente la failure mode del live test 21/12.
- File toccati: `external_reader\Memory.h`, `NIGHT_LOG.md`
- Commit: `20c3556` (T8a+T8b insieme — stesso file, edit sorgente senza build intermedia)

## [~18:50] T8(c) — rebuild MSBuild Release|x64 (toolset v145) — FATTO

- Azione: Rebuild `external_reader.sln` via MSBuild VS18 BuildTools (`C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\MSBuild\Current\Bin\MSBuild.exe`, risolto con vswhere), log `tools\out_t8c_msbuild.txt`.
- Esito: **FATTO — 0 errori / 0 warning**, exe aggiornato `external_reader\x64\Release\external_reader.exe` 29.184 B @ 18:46.
- Dettaglio: primo rebuild → **1 errore C2440** in `Memory.h(219)`: `static_cast<uintptr_t>(me.modBaseAddr)` (BYTE*→intero) rifiutato da MSVC → fix `reinterpret_cast<uintptr_t>`. Secondo rebuild pulito (findstr "error warning C4 C5 ->" → sola riga di link `->`).
- File toccati: `external_reader\Memory.h` (1 riga), `NIGHT_LOG.md`, `tools\out_t8c_msbuild.txt`
- Commit: `46ffdf8`

## [~19:05] Report finale — NIGHT_REPORT3.md — FATTO

- Azione: stesura `NIGHT_REPORT3.md` — esiti T0 / T-LMS / T8(a,b,c), catena commit `0e840ad` → `e9cc16c` → `f24ed36` → `20c3556` → `46ffdf8`, advisory esclusioni tools (target `permissions.deny`, decisione utente), checklist retest live in 8 punti.
- Esito: **FATTO** — sessione T0 + LMS + T8 chiusa. Prossimo passo lato utente: retest live `external_reader.exe [pid]` su smurf (hot-swap).
- File toccati: `NIGHT_REPORT3.md`, `NIGHT_LOG.md`
- Commit: (sotto)
