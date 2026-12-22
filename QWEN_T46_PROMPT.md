# ⚡ PROMPT QWEN CODE — T4 + T6 + igiene (round finale 22/12)

>SESSION: `C:\Users\norum\re_rob\` · Shell: PowerShell vera da Qwen (i background command della toolbox sono rotti) · Esclusione Defender `C:\Users\norum\re_rob` GIÀ aggiunta dall'utente PRIMA del lancio.

## Contesto (CHIUSO — NON RIPETERE)
- Verdetto `Trojan:Win32/Wacatac.H!ml` su StorFilter.sys = **FALSE POSITIVE, già chiuso** a disasm: vedi `DISASM_STORFILTER.md` (T1 evidence, T2 capstone, 6/6 red flag pulite). NON rifare T1/T2/T3, non rileggere la quarantine, non ri-disassemblare StorFilter.sys shipping.
- Audit stato task: `AUDIT_REPORT_QWEN.md` (tabella finale in fondo).
- Shipping di riferimento: `extract\vesper\spuf\build\StorFilter.sys` — 20.480 B, sha256 `4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09`.
- Toolchain verificato: vswhere ✅, WDK `10.0.26100.0` ✅, `spuf\build.bat` usa cl/link diretti (no MSBuild), km headers da `Windows Kits\10\Include\<ver>\km` o fallback `vendor\wdk`.

## Regole operative (rigide)
1. **T4 builda in SCRATCH, mai in `extract\`**: `build.bat` scrive `build\StorFilter.sys` e sovrascriverebbe lo shipping. Copia prima l'albero in scratch.
2. Non cancellare/riscrivere i .md nostri (DISASM_STORFILTER, AUDIT_REPORT_QWEN, REPORT_ANALISI) né i T1*/T2* .txt — i tuoi output vanno in file NUOVI.
3. `vmx86.sys` = resource 102 firmato MS, NON analizzarlo.
4. Niente rete tranne dove scritto esplicitamente (T6-opz submission).

## T4 — Rebuild riproducibile di StorFilter.sys → `REBUILD_CHECK.md`
1. `robocopy extract\vesper\spuf T4_scratch\spuf /E` (copia intera; build.bat gestisce vmx86/resources)
2. Da shell: `T4_scratch\spuf\build.bat` — se il KM link fallisce per versione km headers, ripiega su `vendor\wdk` se presente; documenta quale header/lib ha usato
3. Confronta `T4_scratch\spuf\build\StorFilter.sys` vs shipping `4b58710c…`:
   - size + sha256 (byte-identical è improbabile: MSVC version/ linker differiscono — è OK)
   - **criterio di provenienza**: export set identico (7), IAT/string set identici, EntryPoint stesso pattern (DriverEntry con args struct), .text entro pochi % di grandezza. Se serve, mini-diff capstone solo sui function-start/export
4. Tabella esito + verdict "provenienza provata / diff minimo / anomalia" in `REBUILD_CHECK.md`

## T6 — Rigenera il driver dal blob → `BLOB_REGEN_CHECK.md`
1. `python extract\vesper\spuf\tools\extract_spoofer_driver.py` (guarda prima il suo --help/argomenti; output atteso: `VesperSpoofer.sys` dal vecchio blob vendor `driver_blob.h` 16.7 KB del 04/12)
2. Confronta il driver rigenerato con (a) il vecchio blob vendor e (b) lo StorFilter.sys nuovo 20.480 B: delta di size/struttura/feature spiegabili dai sorgenti?
3. Documenta in `BLOB_REGEN_CHECK.md`: catena `driver_blob.h (vecchio) → VesperSpoofer.sys (vecchio)` vs `disk_filter.c → StorFilter.sys (nuovo)`

## Igiene + chiusura round
1. Cancella SOLO: `test_log.txt` (0 B), `T1B_stdout.txt`, `T1_run_stdout.txt`, `__sandbox_wtest.txt` (T1B_QUARANTINE.txt si tiene)
2. Re-run `defcheck.ps1` → conferma che Defender non ha ri-toccato `extract\vesper\spuf\build\StorFilter.sys` (hash + mtime)
3. (opz, se hai shell admin) Defender UI: restore dell'entry Quarantine di StorFilter.sys per il byte-match ufficiale del payload
4. Output finale: `T46_STATUS.md` — tabella stato T1..T6 aggiornato + cosa resta (T5 lo fa la toolbox chat, non tu)

## Criterio di chiusura
T4 = provenienza provata o diff documentato · T6 = catena blob spiegata · igiene fatta · `T46_STATUS.md` scritto.