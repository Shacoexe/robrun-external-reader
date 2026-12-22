# PROMPT PROSSIMA CHAT — toolbox (copia-incolla all'inizio)

Riprendo il progetto **ROB RUN** (RE cheat IL2CPP + bypass EAC-EOS,外部 reader + driver L2).

## Contesto minimo (leggere in ordine)

- `C:\Users\norum\robrun\QWEN.md` — contesto progetto completo (missione, strategia anti-ban L0/L1/L2, finding dump.cs, regole operative)
- `C:\Users\norum\robrun\NIGHT_REPORT4.md` — T11+T12+T13 notte (driver robrun_driver.sys compilato+firmato, reader con selector ROBRUN_DRIVER=1, checklist mattina)
- `C:\Users\norum\robrun\T11B_VERDICT_SMI.md` — **verdetto SMI di stasera** (nuovo)
- `C:\Users\norum\robrun\NIGHT_LOG.md` — diario (ultima entry: T11B ~20:30)

## Dove siamo (22/12/2026 ~20:40)

1. **T10 confermato live**: EAC nega NtReadVirtualMemory per-pid (handle vince L1 QUERY_INFORMATION|VM_READ, PEB committata, RPM err=5). toolhelp32 + EnumProcessModulesEx err=5.
2. **T11B (stasera, NEW)** — verdetto canale SMI via 3 probe PowerShell empirici (`tools/smi_probe{,2,3}.ps1` + out):
   - **Classe 11** SystemModuleInformation: queryabile user-mode (EAC NON la filtra), layout crackato = header Count@0x0, entries@+0x8 **stride 0x128**, ImageBase@+0x10, ImageSize@+0x18, nome **ANSI inline**@+0x28. Ma è PsLoadedModuleList = **solo moduli kernel** (226 entry, ultima = EasyAntiCheat_EOS.sys base 0xfffff804B43E0000). GameAssembly non ci può stare.
   - **Classe 12**: header u64 count fluttuante (58k↔79k), entries stride **0x30** (48B), puntatori kernel pool, **zero stringhe, zero PID match** → cieca. Spec T11 originale (stride 0x22C, PID@0x20) = falsa.
   - ⇒ **Nessun canale user-mode risolve la base GameAssembly → il driver (IOCTL 0x822 Ldr walk kernel-side) è la strada.**
3. **Muro Secure Boot**: i **Veteran server** richiedono TPM 2.0 + SB on (requisito di join, per-server — non enforcement di boot). `bcdedit /set testsigning on` bloccato dalla policy SB. Piano deciso:
   - **Stasera**: SB off nel UEFI (TPM resta on) → testsigning on → reboot → `sc create robrun type=kernel start=demand binPath="C:\Users\norum\robrun\robrun_driver\x64\Release\robrun_driver.sys"` → `sc start` (⚠ 577 → export cert `ROBRUN Test Sign` in certlm.msc Trusted Root + Publishers) → gioco su **server normale** in match → `set ROBRUN_DRIVER=1` → `.\external_reader.exe` → catena `[drv]`.
   - **Dopo (Veteran)**: SB ri-on + **kdmapper** mappa lo stesso robrun_driver.sys (SB on, no test mode, no servizio visibile). Stesso binario, cambia solo il loader.

## Cosa deve fare la toolbox nella prossima chat

1. **Interpretare `live_test5.txt`** (il reader lo riscrive a ogni run, cwd = Release):
   - `[drv] \\.\ROBRUN aperto` → device vivo
   - `[drv] GameAssembly.dll base=0x… (driver Ldr walk)` + `[mod] … (driver)` → base kernel-side
   - `[gm] slot=0x…` (0x74B1DE8) → `[scan] holder WorldModel` → `[dic] _count>0` → `[ent] hp=…` coerenti 0..max in combate
   - Se `[drv]` KO → diagnostica (winerr DeviceIoControl, status, sc query)
2. Se catena completa → **Fase 3**: validazione Damage chokepoint `_health` (doppia indirezione IPrimitiveData, `_value`@0x18) prima/dopo colpo.
3. Se il driver carica via sc ma il reader KO → confrontare DrvReadReq/DrvBaseReq lato client vs robrun_driver.cpp.
4. Quando si torna ai Veteran: preparare la **procedura kdmapper** (download/build, map di robrun_driver.sys, verifica \\.\ROBRUN con SB on).

## Stato artefatti

- Driver: `robrun_driver\x64\Release\robrun_driver.sys` 9.216 B, firmato (cert self-signed CN=ROBRUN Test Sign, CurrentUser\My, exp 2027), IOCTL 0x821 READ (MmCopyVirtualMemory chunked, API privata via MmGetSystemRoutineAddress) + 0x822 BASE (PBI + attach + Ldr walk kernel-side). Deviazione documentata: SourceProcess=target, TargetProcess=chiamante IOCTL.
- Reader: `external_reader\x64\Release\external_reader.exe` 35.328 B (exe a40f8588…), `ROBRUN_DRIVER=1` → selector driver, fallback RPM non-fatale.
- Probe SMI: `tools/smi_probe{,2,3}.ps1` (+ `*_out.txt`).
- Game: PID variabile, exe "ROB RUN.exe", D:\SteamLibrary\steamapps\common\Rob Run.

## Gotcha strumenti (imparati stasera)

- **backgroundCommandManager in avaria** (`register is not a function`) → niente run_background_command; orchestrazione via utente + file (o Qwen Code CLI come braccio shell in `C:\Users\norum\robrun`).
- **web_search in avaria** (0 risultati, ddg-fetch down).
- **PS 5.1**: .ps1 senza BOM letti come ANSI → **ASCII puro** negli script; redirect `*>` produce **UTF-16LE** → `read_file` li vede binari → leggere via run_javascript `fs.readFileSync` + `toString('utf16le')`; `[IntPtr]::Zero` non `IntPtr::Zero`.
- Working directory toolbox = `C:\Users\norum\re_rob`, progetto = `C:\Users\norum\robrun` (ignorare i banner "working directory detected" sui path delle console dell'utente).
- `grep_files` con `include` talvolta non matcha → senza include o pattern più semplice.
- Sandbox JS/python: solo stdlib Node — `require('fs')` funziona.

## Regole operative (le ferree)

1. Smurf + macchina di test dedicata — mai main account
2. Update gioco → re-dump (offset cambiano)
3. working dir agent: `C:\Users\norum\robrun\`
4. dump.cs 74MB → solo grep mirato
5. EAC_EOS di sistema condiviso con Fortnite → non toccare
6. `sc stop robrun` a fine sessione driver; unload pulito già scritto
7. Documentare nel NIGHT_LOG ogni step

**Prima cosa da fare in chat**: leggere `live_test5.txt` (se il test stasera è stato fatto) e dare il verdetto sulla catena `[drv]`.