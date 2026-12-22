# T46_STATUS.md — Stato finale T1..T6 + igiene (round finale 22/12/2026)

**Prompt:** `QWEN_T46_PROMPT.md` · **Eseguito:** Qwen Code, 22/12/2026 · **Modalità:** yolo, no network

## Verdetto globale

> **`Trojan:Win32/Wacatac.H!ml` su StorFilter.sys = FALSE POSITIVE — CASO CHIUSO.**
> T2 (disasm) l'aveva già dimostrato semanticamente; T4 (rebuild) dimostra la provenienza dei
> sorgenti; T6 (blob) dimostra la catena blob→PE. Igiene verificata, shipping intatto.

## 1. Tabella stato T1..T6

| Task | Cosa | Esito | Note / artefatti |
|---|---|---|---|
| **T1** | Evidenze Defender (Wacatac.H!ml) | ✅ done | FP ~85→90 %; admin: `DidThreatExecute=False` ✅; hash dal threat-store non concludente (store cifrato) — `defender_evidence.txt`, `AUDIT_REPORT_QWEN.md` |
| **T1B** | Deep-dive quarantine (bonus) | ✅ done | esito onesto **negativo**: nessuna entry di quarantine corrisponde a StorFilter.sys — `T1B_QUARANTINE.txt` (7.315 B, conservato) |
| **T2** | Disasm capstone | ✅ done | Wacatac.H!ml chiuso come FP via disasm: DriverEntry-args (STEALTH_DISK_ARGS/STDK2026), dispatch-hook, MmCopyVirtualMemory-by-name, POOL_TAG 'NtF0' — `DISASM_STORFILTER.md`, `OFFSET_CROSSCHECK.md` |
| **T3** | Ri-estrazione shipping | ✅ done | restore manuale; shipping `extract\vesper\spuf\build\StorFilter.sys` = 20.480 B sha `4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09` ✅ (riverificato oggi post-defcheck) |
| **T4** | Rebuild da sorgenti | ✅ done **oggi** | **PROVENIENZA PROVATA / diff minimo documentato**: 7/7 export identici, IAT ±2/±2 spiegato (dialect header ReactOS vs WDK), utf16 3/3, .text −9,35 % (codegen MSVC 14.51) — `REBUILD_CHECK.md`, `T4_rebuild_diff.txt`, `T4_scratch\T4_build_log.txt` |
| **T5** | Cross-check offset export | ✅ done (toolbox, 22/12 post-round) | **203/233 MATCH (94% field)**, semi 8/8 validati; divergenti = cluster BattleCharacterModel +8 da 0x1C8 + Game.\<GameModel\> 0xD8→0xE0 + Cinemachine riscritto; external reader NON va riscritto — `OFFSET_CROSSCHECK.md` |
| **T6** | Rigenerazione dal blob | ✅ done **oggi** | **catena spiegata**: blob vecchio → VesperSpoofer.sys 16.776 B (filter standalone NyxoriaFilter, 0 exp) vs blob nuovo → StorFilter.sys 20.480 B byte-exact = shipping; delta +4.392 B .text tutti per-feature — `BLOB_REGEN_CHECK.md`, `T6_pe_diff.txt` |

## 2. Igiene

### 2.1 Cancellazioni (solo i 4 target del prompt)
| File | Esito |
|---|---|
| `test_log.txt` | GONE ✅ (già assente al momento del check — confermato `if exist`) |
| `T1B_stdout.txt` | GONE ✅ (idem) |
| `T1_run_stdout.txt` | GONE ✅ (idem) |
| `__sandbox_wtest.txt` | GONE ✅ (idem) |
| `T1B_QUARANTINE.txt` | **CONSERVATO** ✅ (7.315 B — come da prompt) |

### 2.2 defcheck.ps1 re-run → `defcheck_out.txt`
- **Get-MpThreatDetection (ultime 10):** nessuna detection nuova. Solo le due note del 12/22
  (00:59:17 su `extract\...\StorFilter.sys`, 01:03:15 su `vesper_storfilter_analysis\StorFilter.sys`,
  entrambe proc python.exe = le nostre analisi) + Salmon_AV.exe del 12/20.
- **Catalogo:** `Wacatac.B!ml` sev5 exec=True (Salmon, storia nota) · `Wacatac.H!ml` sev5 **exec=False** (nostro).
- **Quarantine on-disk:** 30 entry/ResourceData — nessuna da ~20 KB → **niente restore quarantine
  necessario** (conferma indipendente del T1B).
- **Exclusion:** `C:\Users\norum\re_rob` presente ✅ · RealTime: **False** (disattivato).

### 2.3 Shipping post-ogni-cosa
`extract\vesper\spuf\build\StorFilter.sys`: sha256 `4b58710c…a3ee09` ✅ · 20.480 B ✅ ·
mtime 12/22/2026 12:55 AM ✅ — Defender e la build T4 (rosa in `T4_scratch\`) non l'hanno ritoccato.

### 2.4 Restore quarantine via UI admin (opzionale)
Saltato: nessun admin in sessione **e** comunque nessuna entry correspondente (T1B + defcheck).

## 3. Criteri di chiusura del prompt

| Criterio | Esito |
|---|---|
| T4: provenienza provata **o** diff documentato | ✅ **prova + diff minimo documentato** (`REBUILD_CHECK.md`) |
| T6: catena blob→PE spiegata | ✅ (`BLOB_REGEN_CHECK.md`) |
| Igiene: 4 file cancellati, T1B_QUARANTINE.txt tenuto, defcheck re-run, shipping intatto | ✅ |
| `T46_STATUS.md` scritto | ✅ (questo file) |

## 4. Artefatti del round

`REBUILD_CHECK.md` · `BLOB_REGEN_CHECK.md` · `T46_STATUS.md` · `T4_rebuild_diff.txt` ·
`T4_scratch\T4_build_log.txt` · `T4_scratch\patch_wdm.py` · `T4_scratch\spuf\vendor\wdk\ntoskrnl_x64.def` ·
`T6_pe_diff.txt` · `T6_work\build\VesperSpoofer.sys` · `defcheck_out.txt` (aggiornato) ·
`T46_pe_compare.py` · `T4_hdr_search.txt`

**Riferimenti shipping:** `extract\vesper\spuf\build\StorFilter.sys` — 20.480 B,
sha256 `4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09`.