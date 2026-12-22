# 🌙 NIGHT TASKS — ROB RUN, notte 21→22/12/2026 (coda per Qwen Code YOLO)

> Lanzato da ROBRUN_NIGHT.bat (`qwen --yolo`).
> **Leggi questo file, esegui i task IN ORDINE, logga tutto in `NIGHT_LOG.md`** (le entry T0…T10 notturna sono già scritte: append in coda, NON riscrivere).
> Alla fine scrivi `NIGHT_REPORT4.md`: per ogni task → FATTO/FALLITO/PARTALE + esito + file toccati.

---

## 🛡️ REGOLE FERREE (violazione = task stoppato)

1. **NIENTE avvio/chiusura del gioco** — `ROB RUN.exe` / Steam / `start_protected_game.exe`: il gioco È GIÀ VIVO (PID 11592 in menu). ✅ Eccezione: **eseguire `external_reader.exe`** (read-only RPM + tick loop, come fatto per T9/T10) è consentito. Il reader si ferma con Ctrl+C/kill del suo processo, MAI del gioco.
2. **NON toccare** `C:\Program Files (x86)\EasyAntiCheat_EOS\` e `D:\SteamLibrary\...\EasyAntiCheat\` — READ ONLY se serve.
3. **dump.cs 74MB**: mai `read` intero → grep mirato (rg / Select-String / Node fs). `grep_files` della toolbox lo salta silenziosamente.
4. **Ogni task completato** → `git add -A && git commit -m "T<n>: <esito>"` + append a NIGHT_LOG.md.
5. Task bloccato > 45 min senza progresso → skip, logga "BLOCKED", passa al successivo.
6. Installazioni: SOLO **WDK** listede in T12, silent/unattended.
7. **NIENTE `bcdedit /set testsigning on` e NIENTE reboot** — la firma test-mode è lavoro UTENTE domani mattina. T12 arriva fino a: driver compilato + cert di test generato + procedure scritte.
8. Il reader in live test scrive `live_test4.txt`/`live_test5.txt` in CWD = repo root (come i prompt T9/T10). Se il reader T10 è ancora vivo (console "ROB RUN - T10 LIVE TEST"), killa IL SUO processo `external_reader.exe`, non la finestra a caso.

---

## CONTESTO (T10 chiuso — NON rileggere i report vecchi)

Live test T10 (`live_test4.txt`, exe sha256 `5d379280…f7139`, 35.328 B):
- `[open]` VINCE **L1 QUERY_INFORMATION|VM_READ** → EAC non nega l'handle
- `[pbi]` NTstatus=0x0, PebBaseAddress viva, pagina PEB **MEM_COMMIT Protect=0x4**
- **`[peb]` RPM size=8 su PebBase+0x10 → err=5 DENIED** ← discriminating test
- toolhelp32 snapshot err=5 · EnumProcessModulesEx err=5 · fallback preferred base
⇒ **VERDETTO: EAC filtra `NtReadVirtualMemory` per-pid. QUERY_INFORMATION passa, VM_READ effettivo no.** User-mode base-discovery morto → piano driver L2 (MmCopyVirtualMemory dal kernel).

Offset catena (da STRUCTS.h, non cambiano): slot GameModels **0x74B1DE8** · chain WorldModel+0x38 → WorldEntitiesModel+0x18 → dict · `_value` @ 0x18 doppia indirezione.

---

## T11 — Probe `NtQuerySystemInformation(SystemModuleInformation)` — base senza ACL EAC

**Perché**: la classe 11 (`SystemModuleInformation`, 0x0B) elenca i moduli di TUTTI i processi dai dati internal kernel (PsLoadedModuleList) — **non richiede né RPM né ACL sul process handle**, solo il query rights di SystemInformation. Se EAC non la copre → base GameAssembly.dll risolta SUBITO in user-mode, prima che il driver esista (e il driver la rifarà kernel-side, ma questo la dà stasera + valida l'ipotesi "EAC copre solo la superficie RPM/module-enumeration").

- `Memory.h` → nuovo `SmiProbeGameAssembly(HANDLE h)` PRIMA di toolhelp32 in `FindGameAssemblyBase` (ordine: **SmiProbe → toolhelp32 → EnumProcessModulesEx → env → preferred**):
  - `NtQuerySystemInformation` via GetProcAddress su ntdll (pattern già `PbiProbe`), classe **11**, buffer 1MB stack/heap (mai 4KB: troncatura → STATUS_INFO_LENGTH_MISMATCH → raddoppia fino a 16MB).
  - Struct: `SYSTEM_MODULE_INFORMATION { ULONG Count; SYSTEM_MODULE Module[ANYSIZE_ARRAY]; }`; `SYSTEM_MODULE.BaseOfImage` @ offset 0x30 (dopo Reserved1/2, ImageAddress... verifica i offset col tuo SDK `ntexapi.h`/wdm: BaseOfImage è il PRIMO campo puntatore dopo 2 ULONG — **non fidarti, verifica**), `ModuleName[256]` wchar in coda.
  - Filtro: `SystemProcessId` (in SYSTEM_MODULE, verifica offset via PID field noto = a 0x38 in SystemModuleInformation x64 — CONTROLLA sul SDK) == pid target + nome modulo base `GameAssembly.dll` case-insensitive → `[smi] GameAssembly.dll base=0x… (PID=…, N moduli totali)`.
  - NTstatus ≠ 0 → `[smi] NtQuerySystemInformation(11) → NTstatus=0x… — EAC copre anche SystemModuleInformation` e ritorna nullopt (fallthrough ai path esistenti, zero warning spam).
  - **Suffisso `(smi)`** al posto di `(ldr-walk)`/`(preferred)`/`(env)`/`(runtime)` in main.cpp.
- Build Release|x64 (toolset v145, MSBuild VS18 BuildTools) → 0 err/0 warning.
- **UNA esecuzione live**: `external_reader.exe 11592` (PID vivo = 11592, o auto-discovery senza argv) → `live_test5.txt` (cambia il nome in LogInit: live_test5.txt).
- Verdetto: base `(smi)` ≠ 0x180000000 → **EAC NON copre SystemModuleInformation** → base risolta (anche se i tick restano BAD-ADDR: i READ sono comunque filtrati,atteso — la catena si riapre col driver). NTstatus≠0 → EAC copre anche il channel → nota per T12 (il driver farà comunque il proprio walk).

## T12 — Driver L2 read: scaffold + build + procedure (NO live test)

**Perché**: T10 ha dimostrato che ogni lettura del target passa da `MmCopyVirtualMemory` kernel-side. Driver read-only minimale: un IOCTL che copia memoria da un processo target.

**(a) Check WDK**: `dir "C:\Program Files\Windows Kits\10\Include"` + `winget search "Windows Driver Kit"`.
- Presente → usa l'ultimo kit. Assente → `winget install -e --id Microsoft.WindowsWDK --accept-package-agreements --accept-source-agreements` (silent; se l'ID winget non esiste, `winget search` e usa quello giusto; se install fallisce/richiede UI → BLOCKED, scrivi comunque scaffold+docs e logga).

**(b) Scaffold driver** `robrun_driver\` (KDUMM-style, build MSBuild con Include/Lib del kit — NO need VS integration WDK):
- `driver.cpp` (DriverEntry, dispatch table, UnloadDriver):
  - **IOCTL_ROBRUN_READ** `{ DWORD pid; uintptr_t addr; uintptr_t outBuf; SIZE_T size; }` → `PsLookupProcessByProcessId` → `MmCopyVirtualMemory(PsGetCurrentProcess(), (void*)addr, target, outBuf, size, KernelMode, &got)` → ritorna `{ NTSTATUS, SIZE_T got }`. Nota commentata: `PsGetCurrentProcess` come SourceProcess per letture user→kernel (pattern standard; se il tuo WDK non esporta, `PsReferenceProcessFilePointer`/`IoGetCurrentProcess` fallback documentato).
  - **IOCTL_ROBRUN_BASE** `{ DWORD pid; }` → kernel-side: `PsGetProcessPeb` (o `PsLookupProcessByProcessId` + PEB offset) → Ldr walk kernel-side su InLoadOrderModuleList (stessi offset x64 del Ldr walk T10: Ldr+0x10, DllBase+0x30, FullDllName+0x48/Buffer+0x50) → ritorna `uintptr_t base` di GameAssembly.dll (0 = non trovato). Bonus: il driver NON dipende dalle ACL EAC.
  - Symbolic link `\\.\ROBRUN`, device object, cleanup IRP. Niente pool a meno che serve.
- `robrun_client.cpp` (o dentro external_reader): `ROBRUN_DRIVER=1` env → `CreateFile("\\\\.\\ROBRUN")` + `DeviceIoControl` al posto di RPM: `mem::ReadMem` diventa selettore driver/RPM (stessa firma, trace identica).
- **Firma test**: cert self-signed (makecert/New-SelfSignedCertificate in CurrentUser\My) + `signtool sign /fd SHA256 /a` (signtool dal kit). `bcdedit testsigning` = DOCUMENTATO, NON eseguito (regola 7).
- Build: driver `.sys` in `robrun_driver\x64\Release\` + external_reader rebuild. Criterio: entrambi compilano 0 err/0 warning.
- **NIENTE load del driver stasera** (firmare + test mode = utente, mattina).

## T13 — NIGHT_REPORT4.md + checklist mattina

Report finale: T11/T12 esiti, catena commit, **checklist mattina utente**:
1. `bcdedit /set testsigning on` + reboot
2. firma/copy del `.sys` firmato dove concordato
3. `sc create robrun type=kernel start=demand binPath=…` (o install manuale)
4. gioco su → `ROBRUN_DRIVER=1 external_reader.exe` → checklist catena completa (base smi/driver, slot 0x74B1DE8, holder WorldModel, entity count, HP 0..maxAmount)

---

## 📝 FORMATO NIGHT_LOG.md (append per evento)

```
## [HH:MM] T<n> — <titolo>
- Azione: ...
- Esito: FATTO|FALLITO|PARTALE|BLOCKED|SKIPPED
- Dettaglio: ...
- File toccati: ...
- Commit: <hash>
```

## 🎯 PRIORITÀ se il tempo/context finisce

**T11 > T12(b) scaffold > T12(a)+(c) build+firma > T13.**
T11 da solo vale la serata (verdetto channel + base risolta). T12 scaffold+docs vale anche senza build.