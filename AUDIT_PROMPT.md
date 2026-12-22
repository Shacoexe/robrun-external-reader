# 🔍 PROMPT — AUDIT DEL LAVORO DI QWEN CODE (nuova chat toolbox/LM Studio)

## Contesto (riassunto — il dettaglio è nei file del lab)
Lab: `C:\Users\norum\re_rob\`. Notte 21→22/12/2026 abbiamo fatto analisi statica di due zip UC:
1. `robrun for sell.zip` (sha256 `43ffe75d4e883714e62647eec7a16913e76df0cdb0fe5131a8c2f2ac2f0a99d7`) = SOLO SORGENTI cheat Rob Run external (client ImGui+DX11, driver SMX no-IOCTL section-based, mapper). Estratto in `extract\robrun\`. Verdetto pulito.
2. `VesperSpoofer_v1.1_source.zip` (sha256 `a884a676d8bdff32bca04863d92bd5b375796a1aa6afb17723f3bff6268103b0`) = sorgenti Vesper Spoofer + 5 binari. Estratto in `extract\vesper\`.
- Defender ha flaggato `StorFilter.sys` (20.480 B, sha256 `4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09`) con `Trojan:Win32/Wacatac.H!ml` → quarantine.
- Analisi statica (mia, Python): export unico `DiskDeviceControlHook`, hook IRP seriali disco, 3 wide-strings (PhysicalDrive/disk/MmCopyVirtualMemory), no PE embedded, no blob, byte-identico al blob `driver_blob_gen.h` embeddato in VesperSpoofer.exe → catena disk_filter.c→bin2h. Verdetto provvisorio: FALSE POSITIVE.
- Riferimenti da rileggere PRIMA di tutto: `REPORT_ANALISI.md` e `QWEN_NEXT_PROMPT.md` (task T1-T6 affidati a Qwen Code).
- `vmx86.sys` = VMM bora leakato firmato MS (resource 102), NON toccare.

## Cosa fare (AUDIT di Qwen Code)
Qwen Code (CLI, shell) sta eseguendo i task T1-T6 del QWEN_NEXT_PROMPT.md. Sappiamo solo che T1 era partito con uno script suo corrotto da encoding (UTF-8 senza BOM + caratteri accentati → parse error PS 5.1) e che gli ho fornito `T1_DEFENDER.ps1` riscritto in ASCII puro. Audita tutto quello che ha combinato:

### A) Stato del disco
1. `list_directory C:\Users\norum\re_rob\` → elenca tutti i file nuovi rispetto a: REPORT_ANALISI.md, QWEN_NEXT_PROMPT.md, T1_DEFENDER.ps1 (mia versione ASCII), defcheck.ps1/defcheck_out.txt, thread*.html/txt, dlpage.html, vesper_page.html, extract\, vesper_storfilter_analysis\
2. Per ogni file nuovo: `get_file_metadata` (mtime) → cosa è stato creato/modificato dopo le 01:00
3. Distingui: output dei task (benvenuto) vs modifiche a file esistenti (sospetto — es. ha riscritto T1_DEFENDER.ps1 sopra il mio? ha toccato extract\? ha aggiunto esclusioni Defender?)

### B) Verifica dei task completati
- **T1**: `defender_evidence.txt` esiste? Contiene Get-MpThreat/Detection? Lo SHA del payload quarantine == `4b58710c…`? Path originale del file quarantened = `...\extract\vesper\spuf\build\StorFilter.sys`? `DidThreatExecute`? Se manca/rigenerate → fai girare `T1_DEFENDER.ps1` (mia versione, ASCII-safe)
- **T2**: `DISASM_STORFILTER.md` esiste? Validità critica: ha analizzato entry point (RVA 0x2040) E export `DiskDeviceControlHook`? Le subroutine trovate sono tutte spiegate da `extract\vesper\spuf\src\driver\disk_filter.c`? Ha risolto l'IAT dai nomi? Red flag cercati: second dispatch, trigger hardcoded, API dinamiche oltre MmCopyVirtualMemory, write arbitrarie in memoria utente. Rileggi il doc con occhio critico, non fidarti del suo summary
- **T3**: StorFilter.sys ri-estratto in `extract\vesper\spuf\build\`? Hash == `4b58710c…`? (pathlib read_bytes + hashlib, no execution) — Attenzione: se Defender non ha esclusione potrebbe lockarlo di nuovo
- **T4**: `REBUILD_CHECK.md`? Hash rebuild vs shipping
- **T5**: `OFFSET_CROSSCHECK.md`? Tabella token B7T vs dump.cs (i nomi chiave: HealthModel/Damage 0x41DF370, FireModel 0x4213A20/0x4213A70, BattleCharacter 0x38/0x58/0x110). Verifica al massimo 3-4 offset con rg mirato sul dump.cs (74MB, `C:\Users\norum\robrun\dump\dump.cs`)

### C) Igiene
- `Get-MpPreference` → ha aggiunto esclusioni? (se sì, sono documentate?)
- Qwen ha lasciato file spazzatura in re_rob o nel lab robrun?
- Ha ESEGUITO qualcosa di sospetto (gli script erano nostri ma controlla i .ps1/.bat che ha scritto: niente download/cradle nei suoi script)

## Regole tool (lesson learned)
- `run_python`: sandbox stdlib ma **`os`, `subprocess`, `__import__` BLOCCATI** dal detector → usa `pathlib`, `zipfile`, `struct`, `hashlib`, `re`
- `run_background_command`: era rotto (`register is not a function`) — testalo, se rotto chiedi all'utente di lanciare i .ps1
- `.ps1` per PS 5.1: **ASCII puro** nelle stringhe o UTF-8 **con BOM**; no backtick in stringhe doppi-quote
- dump.cs 74MB: solo rg/grep mirato
- I .md di Qwen sono DA RILEGGERE CRITICAMENTE (summary suo ≠ fatti) — confronta con i sorgenti e i binari

## Output atteso dell'audit
Tabella finale: Task | Stato (done/partial/failed/non avviato) | Validità output | Note. Poi verdict: il falso positivo Wacatac è chiuso? Manca ancora qualcosa (T2 disasm è il pezzo critico)?