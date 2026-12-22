# ⚡ PROMPT NEW CHAT (toolbox) — T5 offset crosscheck + chiusura round 22/12

## Boot — leggi in questo ordine (non di più)
1. `C:\Users\norum\re_rob\DISASM_STORFILTER.md` — verdetto StorFilter.sys (FP chiuso, T1-T3 fatti, T4/T6 li fa Qwen Code in parallelo)
2. `C:\Users\norum\re_rob\AUDIT_REPORT_QWEN.md` — tabella stato task in fondo
3. `get_session_summary` (toolbox) — contesto sessione notte
4. (solo se serve) `QWEN_NEXT_PROMPT.md` — spec originale T5

## Contesto
- Verdetto `Wacatac.H!ml` = falso positivo, CHIUSO. T4 (rebuild) e T6 (blob regen) li esegue Qwen Code in `re_rob\` → suoi output: `REBUILD_CHECK.md`, `BLOB_REGEN_CHECK.md`, `T46_STATUS.md`. **Tu NON compili niente e non li riscrivi** — al rientro (16:00) li leggi e li integri.
- Esclusione Defender `C:\Users\norum\re_rob` già attiva.

## T5 — Offset B7T vs nostro dump → `OFFSET_CROSSCHECK.md`
1. Estrai dal sorgente: `extract\robrun\src\client\robrun_offsets.h` (+ `robrun_sdk_offsets.h` / `rr_native_offsets.h` SE esistono — find prima) → elenca tutti i token/offset con nome simbolo
2. Cross-check contro `C:\Users\norum\robrun\dump\dump.cs` (74 MB — **SOLO grep mirato per nome simbolo, mai aprire/leggere tutto**; usa grep_files/text_extract con pattern per simbolo, max_results stretti)
3. Semi noti da validare: HealthModel/Damage `0x41DF370`, FireModel Start `0x4213A20` / Stop `0x4213A70`, BattleCharacter offsets `0x38`/`0x58`/`0x110`
4. Tabella: `simbolo | offset B7T (nov) | offset nostro dump (dic) | match?` → i divergenti = offset da re-validare post-update 12/18, marcati in evidenza
5. Output: `OFFSET_CROSSCHECK.md` + verdict "quanti offset reggono / quali riscrivere nell'external reader"

## Chiusura round (quando Qwen ha finito — controlla `T46_STATUS.md`)
1. Leggi `REBUILD_CHECK.md` / `BLOB_REGEN_CHECK.md` / `T46_STATUS.md` → sanity check veloce (no re-work: se T4 dice "provenienza provata" ok; se dice "anomalia" apri solo quello)
2. `FINAL_STATUS.md` in `re_rob\` — pagina unica di chiusura: verdetto StorFilter (link DISASM_STORFILTER.md), T4 esito, T5 tabella resumen, T6 esito, igiene, residue aperti
3. `save_session_summary` + `track_important_event` con l'esito finale
4. Notifica: `send_notification` è rotto → doppio-click su `NOTIFY_VERDETTO.ps1` oppure balloon NotifyIcon via PowerShell da shell vera

## Regole operative
- dump.cs 74 MB: solo grep mirati · PowerShell da shell vera (toolbox background rotti) · `extract\vesper\spuf\build\StorFilter.sys` NON si ri-estrae né si riscrive · non toccare i file di Qwen (T4_scratch, REBUILD_CHECK, BLOB_REGEN_CHECK, T46_STATUS)