# ⚡ PROMPTS RIENTRO 22/12 16:42 — toolbox + Qwen Code

Due prompt: **A)** per la nuova chat toolbox (me) · **B)** per Qwen Code se rilanci T4/T6.
Stato al rientro: T5 ✅ chiuso (`OFFSET_CROSSCHECK.md`, 203/233 MATCH) · verdetto FP StorFilter ✅ chiuso (`DISASM_STORFILTER.md`) · `FINAL_STATUS.md` scritto · run Qwen T4/T6 delle 12:38 **morta dopo 3 s al boot** (log solo warning, nessun processo node, zero output).

---

## A) PROMPT NEW CHAT (toolbox)

━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# ⚡ PROMPT NEW CHAT (toolbox) — rientro: integrazione T4/T6 + chiusura definitiva

## Boot — leggi in questo ordine (non di più)
1. `C:\Users\norum\re_rob\FINAL_STATUS.md` — pagina unica di chiusura (verdetto FP, T5 resumen, residue, tabella T1-T6)
2. Check presenza output Qwen in `re_rob\`: `T46_STATUS.md`, `REBUILD_CHECK.md`, `BLOB_REGEN_CHECK.md` (find_files)
3. `get_session_summary` (toolbox)

## Bivio — dai dallo stato dei file Qwen
### Ramo A — i 3 file CI SONO (Qwen ha finito)
1. Leggi `REBUILD_CHECK.md` / `BLOB_REGEN_CHECK.md` / `T46_STATUS.md` → **sanity check veloce, no re-work**: se T4 dice "provenienza provata" ok; se dice "anomalia" apri SOLO quello; idem T6 (catena blob spiegata?)
2. Integra l'esito in `FINAL_STATUS.md`: §2 T4, §4 T6, §6 residue (togli i chiusi), §7 tabella finale
3. Igiene finale: re-run `defcheck.ps1` da shell vera → hash `4b58710c…` + mtime shipping `extract\vesper\spuf\build\StorFilter.sys` invariati → append esito in FINAL_STATUS §5
4. `save_session_summary` + `track_important_event` con l'esito finale
5. Notifica: `send_notification` toolbox è ROTTO ("notifier is not a function") → doppio-click su `NOTIFY_VERDETTO.ps1` da shell vera

### Ramo B — file ANCORA ASSENTI (Qwen non rilanciato o morto di nuovo)
1. Diagnosi rapida: mtime/size di `T46_qwen_run.log` (è UTF-16 → leggilo solo con sandbox JS fs), `process_list` filter node/qwen, `T4_scratch\` presente?
2. Dammi il **prompt B qui sotto** da dare a Qwen Code in shell vera → poi torna qui e riparti dal Ramo A
3. (opz) se vuoi watching: ripollare la presenza dei 3 file ogni tot con find_files

## Contesto
- Verdetto `Wacatac.H!ml` su StorFilter.sys = **FALSE POSITIVE, CHIUSO** (T2 capstone: 7 export, 27 import, magic STDK2026 = args struct mapper, red flag 6/6 pulite, DidThreatExecute=False). T4 (rebuild) e T6 (blob regen) = bonus di chiusura, NON prerequisiti del verdetto.
- T5 ✅: 203/233 MATCH (94% field), semi 8/8 validati (Damage 0x41DF370, FireModel Start 0x4213A20/Stop 0x4213A70, char 0x38/0x58/0x110), divergenti = cluster BattleCharacterModel +8 da 0x1C8 + Game.<GameModel> 0xD8→0xE0 + Cinemachine riscritto. External reader NON va riscritto (STRUCTS.h già sui valori dic). Dettaglio: `OFFSET_CROSSCHECK.md`.
- Esclusione Defender `C:\Users\norum\re_rob` già attiva.

## Regole operative
- **dump.cs 74 MB** (`C:\Users\norum\robrun\dump\`) e **T46_qwen_run.log UTF-16**: grep_files/findstr li skippano con 0 hit SILENZIOSI → leggili solo con sandbox Node `fs` (require('fs'), IIFE, matchAll invece di .exec — i guard bloccano return top-level e .exec()
- Background command toolbox rotti ("register is not a function") → PowerShell da shell vera
- **Non compilo niente e non riscrivo i file di Qwen**: T4_scratch, REBUILD_CHECK.md, BLOB_REGEN_CHECK.md, T46_STATUS.md si leggono e si integrano, non si rigenerano
- `extract\vesper\spuf\build\StorFilter.sys` (20.480 B, sha `4b58710c…`) non si ri-estrae né si riscrive; T4 builda in `T4_scratch\`

━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

## B) PROMPT QWEN CODE — T4+T6 re-run

━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# ⚡ PROMPT QWEN — T4 + T6 (re-run: la run delle 12:38 è morta dopo 3 s)

## Contesto
Round 22/12 in `C:\Users\norum\re_rob\`. T1-T3 + T5 già chiusi (non toccare: DISASM_STORFILTER.md, AUDIT_REPORT_QWEN.md, OFFSET_CROSSCHECK.md, FINAL_STATUS.md, i T1*/T2* .txt). La run precedente (12:38) è morta al boot: `T46_qwen_run.log` = 1.532 B UTF-16, solo warning di launch (wrapper node.exe + notice YOLO), nessun output prodotto.

## Launch (fix della morte 12:38)
- Lancia Qwen da **PowerShell vera interattiva** (console aperta e visibile), non da wrapper con redirect — se vuoi il log: `… 2>&1 | Tee-Object T46_qwen_run.log` dentro la sessione, non redirect PowerShell che trasforma stderr in NativeCommandError
- CWD = `C:\Users\norum\re_rob\`, approval yolo, sandbox come al solito

## Task
**Esegui `QWEN_T46_PROMPT.md` (è la spec completa, seguíla alla lettera).** Resumo:
- **T4**: `robocopy extract\vesper\spuf T4_scratch\spuf /E` → build in scratch (MAI in extract\, build.bat sovrascriverebbe lo shipping) → confronta `T4_scratch\spuf\build\StorFilter.sys` vs shipping 20.480 B sha `4b58710c…`: export set 7, IAT/strings,EntryPoint pattern, .text entro pochi % → esito "provenienza provata / diff minimo / anomalia" in `REBUILD_CHECK.md` (km headers: Kits 10.0.26100.0 o fallback `vendor\wdk`, documenta quale)
- **T6**: `python extract\vesper\spuf\tools\extract_spoofer_driver.py` → driver dal vecchio blob vendor 16.7 KB → confronto vs StorFilter nuovo → `BLOB_REGEN_CHECK.md`
- **Igiene**: cancella SOLO `test_log.txt`, `T1B_stdout.txt`, `T1_run_stdout.txt`, `__sandbox_wtest.txt` (già fatti dalla toolbox — verifica e skip se assenti) + re-run `defcheck.ps1` → `T46_STATUS.md` con tabella T1..T6 aggiornata

## Regole rigide
1. T4 builda SOLO in `T4_scratch\` · 2. non cancellare/riscrivere i .md nostri né i T1*/T2* .txt · 3. `vmx86.sys` non si analizza · 4. niente rete · 5. `T46_STATUS.md` + `REBUILD_CHECK.md` + `BLOB_REGEN_CHECK.md` in `re_rob\` = i 3 deliverable che la toolbox chat va a leggere

━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━