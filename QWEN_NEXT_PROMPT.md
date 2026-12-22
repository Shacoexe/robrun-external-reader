# ⚡ PROMPT QWEN CODE — post-analisi StorFilter.sys / Vesper

## Contesto (già fatto, NON ripetere)
Analisi statica completata il 22/12/2026 su due zip UC scaricati (lab `C:\Users\norum\re_rob\`):
- `robrun for sell.zip` (sha256 `43ffe75d4e883714e62647eec7a16913e76df0cdb0fe5131a8c2f2ac2f0a99d7`) = SOLO SORGENTI cheat ROB RUN external (bettel78o2): client ImGui+DX11, driver `smx_drv.c` (protocollo SMX: section+event nominati da boot-id, NO device/IOCTL), mapper. Estratto in `re_rob\extract\robrun\`. Verdetto: pulito, build script puliti, zero exe.
- `VesperSpoofer_v1.1_source.zip` (sha256 `a884a676d8bdff32bca04863d92bd5b375796a1aa6afb17723f3bff6268103b0`) = sorgenti Vesper Spoofer (rework Nyxoria) + 5 binari in `spuf\build\` + `spuf\vmx86.sys`. Estratto in `re_rob\extract\vesper\`.
- Windows Defender ha rilevato `Trojan:Win32/Wacatac.H!ml` su `extract\vesper\spuf\build\StorFilter.sys` (20.480 B, sha256 `4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09`) → quarantine.
- Analisi statica via Python: export unico `DiskDeviceControlHook`, import solo ntoskrnl+IoFileObjectType+MmGetSystemRoutineAddress, uniche wide-strings `\??\PhysicalDrive` / `\disk` / `MmCopyVirtualMemory`, no PE embedded, no blob, entropy ok. Byte-identico a `build\driver_blob_gen.h` (il blob embeddato in VesperSpoofer.exe) → catena disk_filter.c → build → bin2h → blob. Verdetto provvisorio: FALSE POSITIVE Wacatac.H!ml.
- Report completo: `re_rob\REPORT_ANALISI.md`.

## Regole operative
- StorFilter.sys NON si ri-estrae e NON si salva su disco prima del task T1 (Defender lo re-locka al write)
- `vmx86.sys` = VMM bora leakato firmato MS, resource 102 di VesperSpoofer.exe: NON analizzarlo, solo non toccarlo
- dump.cs 74MB in `C:\Users\norum\robrun\dump\` → solo grep mirato (rg), mai aprire
- PowerShell da shell vera (qui i background command della toolbox sono rotti)

## ⚡ TASK (in ordine)

### T1 — Presa Defender (shell admin)
1. `Get-MpThreat | Select ThreatName,SeverityID,DidThreatExecute | fl`
2. `Get-MpThreatDetection | sort InitialDetectionTime -desc | select -First 5 | fl InitialDetectionTime,ThreatID,ActionSuccess,Resources`
3. Hash del file in quarantine: cerca sotto `C:\ProgramData\Microsoft\Windows Defender\Quarantine\` (i file . Quarantine hanno header testuale con il path originale) → conferma che il file quarantened ha sha256 `4b58710c…`
4. Salva output in `re_rob\defender_evidence.txt`

### T2 — Deep-check disasm capstone di StorFilter.sys
Loop del lab T1-T6 (capstone già in `C:\Users\norum\robrun\`, o pip install capstone in un venv):
1. Leggi i byte dal file in quarantine (T1.3) oppure in RAM dal blob `spuf\build\driver_blob_gen.h` (parse `0x..` array) — NON scriverlo su disco
2. Risolvi PE header → export `DiskDeviceControlHook` e EntryPoint (RVA 0x2040)
3. Disasm lineare di ENTRAMBE (EntryPoint → fine .text; export → fine funzione)
4. Verifica: quante called-subroutine, quali import chiamati (con l'IAT risolta dai nomi in .rdata), c'è qualcos'una NON spiegata dai sorgenti `spuf\src\driver\disk_filter.c`? Confronta i behavior: hook dispatch, riscrittura seriali, MmCopyVirtualMemory call
5. Red flag da cercare: second dispatch table, confronto con magic/trigger hardcoded, resolve di API beyond MmCopyVirtualMemory, write in memoria utente arbitraria, path/registry strings decodificate a runtime
6. Output: `re_rob\DISASM_STORFILTER.md` con summary + verdict finale

### T3 — Estrazione pulita con esclusione Defender
1. `Add-MpPreference -ExclusionPath 'C:\Users\norum\re_rob\extract'`
2. Re-estrarre SOLO `spuf/build/StorFilter.sys` dal zip in `re_rob\extract\vesper\spuf\build\`
3. Verifica sha256 == `4b58710c…` e che Defender non lo tocchi più
4. (Opzionale) `Remove-MpPreference` dopo

### T4 — Rebuild riproducibile (se WDK presente, già verificato per RobRunDriver)
1. Compila `spuf\src\driver\disk_filter.c` con il WDK più recente (stessa logica di Build.ps1 in extract\robrun\scripts)
2. Confronta hash/size col shipping `4b58710c…` — match o diff minimo = provenienza provata; salva esito in `re_rob\REBUILD_CHECK.md`

### T5 — Offset B7T vs nostro dump (valore per il nostro external reader)
1. Grep mirato di `re_rob\extract\robrun\src\client\robrun_offsets.h` e `robrun_sdk_offsets.h`: elenca tutti i token/offset con nome simbolo
2. Cross-check contro `C:\Users\norum\robrun\dump\dump.cs` (rg mirato sui nomi: HealthModel/Damage 0x41DF370, FireModel Start 0x4213A20/Stop 0x4213A70, BattleCharacter offsets 0x38/0x58/0x110…)
3. Tabella: simbolo | offset B7T (nov) | offset nostro dump (dic) | match? → i divergenti sono offset da re-validare post-update 12/18
4. Output: `re_rob\OFFSET_CROSSCHECK.md`

### T6 — (bonus) Rigenera il driver dal blob
`python re_rob\extract\vesper\spuf\tools\extract_spoofer_driver.py` → confronta `VesperSpoofer.sys` generato con `driver_blob.h` vendor (versione vecchia 16.7KB del 04/12) e documenta la differenza con StorFilter.sys nuovo.

## Criterio di chiusura
T1+T2 = verdict Wacatac definitivo (falso positivo confermato a disasm). T3 = file ri-disponibile. T5 = offset pronti per external reader.