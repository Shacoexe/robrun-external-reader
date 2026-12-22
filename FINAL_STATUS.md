# FINAL_STATUS.md — chiusura round 22/12/2026 (toolbox)
> 22/12/2026 ~13:50 — pagina unica di chiusura. Lab: `C:\Users\norum\re_rob\`
> Reader successivo: questo file → poi i link ai deliverable.

---

## 1. Verdetto StorFilter.sys — `Trojan:Win32/Wacatac.H!ml` = FALSE POSITIVE ✅ CHIUSO
📄 Dettaglio: **`DISASM_STORFILTER.md`** (T2 capstone) + `AUDIT_REPORT_QWEN.md` (audit T1-T6)

- PE 20.480 B, sha256 `4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09`, on-disk == shipping == blob `driver_blob_gen.h` (catena source→build→bin2h provata)
- 3.732 istruzioni, coverage 100% .text, 94 function-start · 7 export ↔ 7 `__declspec(dllexport)` · 27 import tutti ntoskrnl+IoFileObjectType · 4 stringhe tutte nel sorgente · magic `STDK2026` = validazione args struct del manual-mapper (1 solo sito, ordinamento identico al DriverEntry di `disk_filter.c`)
- Checklist red flag **6/6 pulita** (no second dispatch, no trigger nascosto, unica API dinamica MmCopyVirtualMemory, no user-write arbitrario, no stringhe runtime-decoded, no blob embedded)
- Defender: `DidThreatExecute=False`, entrambe le detection triggerate dal **nostro** python.exe (zero esecuzione del driver in catena)
- Residuo non-blocking: byte-match payload quarantine store (cifrato — colmabile solo via Defender UI restore)

## 2. T4 — Rebuild riproducibile ✅ DONE (Qwen, run 22/12 ~15:19)
📄 Dettaglio: **`REBUILD_CHECK.md`** (+ `T4_rebuild_diff.txt`, `T4_scratch\T4_build_log.txt`)
- Verdetto: **PROVENIENZA PROVATA / diff minimo documentato** — `disk_filter.c` ricompila (scratch `T4_scratch\spuf\`, MSVC 14.51.36231, nessun WDK km sull'host → header ReactOS DDK msys64 stagiati nel fallback `vendor\wdk` + `ntoskrnl.lib` generato da `ntoskrnl_x64.def` 29 EXPORTS via lib.exe)
- Rebuild 18.944 B sha `17c19dc7e3f9a58d…` vs shipping 20.480 B sha `4b58710c…`:
  - **Export 7/7 identici** (stesso set, stessi RVA) · `.edata` 258 B identica
  - **IAT 25/27 comuni + delta ±2/±2 spiegato al 100%** (dialect header: `KeGetCurrentIrql`/`KeInitializeSpinLock` inlinati da wdm.h ReactOS `static __inline`; `memcpy`/`memset` importati perché RtlCopy/RtlZeroMemory ReactOS sono macro) · utf16 3/3
  - EntryPoint stesso pattern (DriverEntry args struct STEALTH_DISK_ARGS/STDK2026, ±0x10) · `.text −9,35%` documentato come codegen MSVC-vs-versione (nessuna sezione/export/feature persa)
- Shipping mai toccato: build isolata in `T4_scratch\` (robocopy), verificato a posteriori 20.480 B + mtime intatti
- Artefatti: `T4_rebuild_diff.txt` · `T4_scratch\T4_build_log.txt` (554 righe) · `T4_scratch\patch_wdm.py` · `T4_scratch\spuf\vendor\wdk\ntoskrnl_x64.def` · `T4_hdr_search.txt`

## 3. T5 — Offset crosscheck B7T vs dump ✅ FATTO (questo round)
📄 Dettaglio: **`OFFSET_CROSSCHECK.md`** (+ raw `t5_crosscheck_raw.txt`)

| Esito | Count |
|---|---|
| ✅ MATCH | **203** / 233 (203/216 field-simboli = **94%**) |
| ⚠️ DIFF | 13 |
| ❌ RIMOSSI | 4 (Cinemachine brain-active, blend-list camera, voice hide-id, slot nickname) |
| 🔤 RENAMED | 2 (Cinemachine CurrentCameraState→m_CameraState 0x90, MixingCamera m_State→0x228) |
| ➖ n/a | 11 (7 RR_SF_* diagnostic + 4 RR_NATIVE_* bin-RVA, fuori field-map) |

- **Semi 8/8 validati**: Damage `0x41DF370` · Heal `0x41DF420` · SetHealth `0x41DF4E0` · FireModel Start `0x4213A20` / Stop `0x4213A70` (RVA metodo, invariati nel re-dump) · BattleCharacter Id `0x38` / Transform `0x58` / DamageImmune `0x110`
- **Provenienza provata**: dump.cs sorgente header B7T sha `fd0a0763…` (nov, build 26866884) ≠ nostro `5ea001ad…` (re-dump 12/18, 1.889.190 righe) → i divergenti = effetti del update 12/18, TID identici, zero collisioni
- **Divergenti chiave** (riscrivere SOLO se si importano offset dal sorgente B7T — il nostro STRUCTS.h/external reader è già sui valori dic):
  - Cluster BattleCharacterModel **+8 da 0x1C8 in poi**: InVehicle `0x1D0`, State `0x1E8`, Stance `0x1F8`, PBM `0x260`, Knockout `0x2A0`, Prolonged `0x348`
  - **Game.\<GameModel\> `0xD8`→`0xE0`** (catena bootstrap — STRUCTS.h nostro già 0xE0 ✅)
  - Cinemachine: VCam state `0x130`, brain frame `0x70`, TPSO mix `0xB8` · Party player member `0x68`→`0x80` · References items `0x670` · Slot EOS id `0x38`
- Catena ESP completa (GameModels slot → WorldModel+0x38 → dict+0x18 → char offsets) **interamente MATCH** → external reader non va riscritto

## 4. T6 — Rigenera driver dal blob ✅ DONE (stessa run Qwen)
📄 Dettaglio: **`BLOB_REGEN_CHECK.md`** (+ `T6_pe_diff.txt`, `T6_work\build\VesperSpoofer.sys`)
- Verdetto: **CATENA SPEGNATA** — blob vecchio `driver_blob.h` → `extract_spoofer_driver.py` → VesperSpoofer.sys 16.776 B sha `d571653235de…` = filter driver **standalone NyxoriaFilter** (0 export, .reloc, spoof via registry, ts 04/12); blob nuovo `driver_blob_gen.h` → StorFilter.sys 20.480 B **byte-exact** = shipping `4b58710c…` (variante manual-mapper/hook, 7 export, ts 20/12)
- Delta vecchio→nuovo tutti riconducibili ai sorgenti **feature-per-feature** (.text +4.392 B hook dispatch/IRP queue/MmCopyVirtualMemory-by-name/profile refresh; IAT ±13 = due feature-set; utf16 3 vs 14) — **nessun delta orfano**
- Prova di losslessness: stesso script aplicado al blob nuovo ridecodifica nei 20.480 B sha `4b58710c…` identici al shipping → estrazione affidabile
- Due generazioni della stessa famiglia: pre-hook NyxoriaFilter (04/12) → post-hook StorFilter (20/12)

## 5. Igiene (fatta questo round)
- Cancellati (spazzatura, per audit + QWEN_T46_PROMPT): `test_log.txt` (0 B) · `T1B_stdout.txt` (dup) · `T1_run_stdout.txt` (ridondante) · `__sandbox_wtest.txt` — **`T1B_QUARANTINE.txt` tenuto** (unico)
- Nuovi: `OFFSET_CROSSCHECK.md` + `t5_crosscheck_raw.txt` (evidence raw T5) · `FINAL_STATUS.md` (questo file)
- File Qwen intatti (nessuno toccato): `QWEN_T46_PROMPT.md`, `T46_qwen_run.log`
- Esclusione Defender `C:\Users\norum\re_rob` attiva (utente) → letture python senza re-quarantena
- Residuo noto: `T46_qwen_run.log` UTF-16 (PowerShell redirect) — illeggibile da read_file/grep, ok da JS fs

### 5.1 Chiusura 22/12 17:10 (rientro toolbox, shell vera)
- Re-run `defcheck.ps1` via `T46_defcheck_final.ps1` → `defcheck_out.txt` (utf8) aggiornato: **nessuna detection nuova** (solo le 2 note 12/22 00:59/01:03 proc python.exe + Salmon_AV 12/20) · catalogo: `Wacatac.H!ml` sev5 exec=**False** · quarantine 11 entry/ResourceData nessuna ~20 KB · exclusion `C:\Users\norum\re_rob` attiva · RealTime False
- Shipping post-ogni-cosa: SHA256 `4B58710C…A3EE09` ✅ · 20.480 B ✅ · mtime `2026-12-22 00:55:48` **invariato** (identico pre-run Qwen 12:38, defcheck Qwen 15:02 e ora 17:10)
- Gotcha nuovo: redirect wrapper `*> defcheck_out.txt` + Out-File interno di defcheck.ps1 (riga 27) → file lock `OpenError` + file sovrascritto con l'error message → rimosso il redirect da `T46_defcheck_final.ps1` (defcheck.ps1 scrive già da solo)

## 6. Residue aperti
| # | Item | Bloccante? |
|---|---|---|
| 1 | (opz) Submit sample Microsoft per verdict ufficiale Wacatac.H!ml | no |
| 2 | T5 follow-opzionale: riverificare 11 RR_SF_*/RR_NATIVE_* via script.json/ghidra se servono | no |

**Chiusi in questo round** (era residue del round 13:50):
- ~~Rilanciare Qwen T4+T6~~ → Qwen ha completato tutto entro 15:19 (la "morte 12:38" era solo il wrapper del log, non la sessione) → `REBUILD_CHECK.md` / `BLOB_REGEN_CHECK.md` / `T46_STATUS.md` su disco
- ~~Re-run defcheck.ps1 post-igiene~~ → fatto 17:10 da shell vera, zero detection nuove, shipping intatto (§5.1)
- ~~Byte-match quarantine via Defender UI restore~~ → chiuso dai due dive indipendenti: T1B (0 hit) + defcheck Qwen §2.2 (30 entry ResourceData, nessuna ~20 KB → restore non necessario)

## 7. Tabella finale T1-T6
| Task | Stato | Output |
|---|---|---|
| T1 Defender evidence | ✅ done (~85%) | `defender_evidence.txt`, `T1B_QUARANTINE.txt`, `T1C_EVENTS.*` |
| T1B quarantine dive | ✅ done | (dentro T1B_QUARANTINE.txt — store cifrato, 0 hit, negativo reale) |
| T2 disasm capstone | ✅ done | `DISASM_STORFILTER.md` + `T2_*` |
| T3 ri-estrazione + hash | ✅ done | shipping 20.480 B hash `4b58710c…` verificato |
| **T4 rebuild** | ✅ **done (Qwen 22/12 15:19)** | `REBUILD_CHECK.md` — provenienza provata, diff minimo documentato |
| **T5 offset crosscheck** | ✅ **done (round toolbox 22/12)** | `OFFSET_CROSSCHECK.md` — 203/233 reggono, 94% field |
| **T6 blob regen** | ✅ **done (Qwen 22/12 15:19)** | `BLOB_REGEN_CHECK.md` — catena spiegata, delta per-feature |

**Round 22/12 finale: T1-T6 tutti CHIUSI — verdetto FP · T5 · T4 (provenienza) · T6 (catena blob→PE). Rientro toolbox 17:00: sanity check + integrazione, niente re-work.**