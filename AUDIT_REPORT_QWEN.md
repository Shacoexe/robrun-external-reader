# AUDIT — lavoro di Qwen Code (T1-T6) + igiene lab
> 22/12/2026 ~01:50 — audit toolbox, zero esecuzione. Lab: C:\Users\norum\re_rob\
> Base di verità: REPORT_ANALISI.md, QWEN_NEXT_PROMPT.md, AUDIT_PROMPT.md

## A) Stato del disco — cosa è nuovo dopo le 01:00 (mtime UTC, locale = UTC+1)

### File nuovi di Qwen (dopo 01:00 locale)
| File | mtime locale | Verdetto |
|---|---|---|
| test_log.txt (0 B) | 01:18 | spazzatura — test background command (rotto/completo ma vuoto) |
| defender_evidence.txt | 01:28 | output T1 ✅ legittimo |
| T1_run_stdout.txt | 01:28 | stdout wrapper di T1_DEFENDER.ps1 (duplica dell'evidence,无害) |
| T1B_stdout.txt | 01:38 | output T1B deep-dive quarantine |
| T1B_QUARANTINE_DIVE.py | 01:39 | script Qwen (stdlib, read-only, no rete) |
| T1B_QUARANTINE.txt | 01:39 | duplicato identico di T1B_stdout |

### File nostri (pre-audit, non toccati)
- T1_DEFENDER.ps1: ctime==mtime 01:20:53 → **NON riscritto da Qwen**, integro, ASCII puro ✅ (Qwen l'ha eseguito com'è: T1_run_stdout ha solo "DONE ->" prepended)
- ctx1.txt, fetch.ps1, dlerr.html, dlpage_text.txt: 23:39-23:44Z = nostri di ieri notte, innocui
- extract\vesper\spuf\build\StorFilter.sys: ctime 00:55:48 locale, 20.480 B, **sha256 = 4b58710c… MATCH ✅** (verificato in audit con pathlib+hashlib)
  - ⚠️ NOTO: ctime PRECEDE la prima detection (00:59:17) e il primo launch Qwen (01:12) → il file è tornato su disco **prima di Qwen**: restore manuale dell'utente (Defender move/restore preserva i timestamp), oppure Qwen non ha fatto T3. Esclusioni assenti → non è stato lui con Add-MpPreference.
- vesper_storfilter_analysis\StorFilter.sys: ctime 01:02:28, 20.480 B, presente e leggibile (detection 01:03:15 anche su questo)
- defcheck_out.txt (baseline): sparito —.rmtree/rinominato, nota menor

### Qwen CLI traces (lab robrun)
- qwen_launch.log: 2 run stasera — 01:12:25 e 01:23:22
- .qwen\settings.json: allow-list Bash (dotnet, dir, git clone, mkdir, copy, python, findstr) — innocua
- Nessun .md/.sys nuovo nel lab robrun → **T2/T4/T5/T6 non hanno output né lì né in re_rob**

## B) Verifica task

### T1 — Presa Defender: ✅ DONE (validità ~85%)
- `Running as admin: True` ✅, output in defender_evidence.txt ✅ (formato richiesto rispettato)
- Get-MpThreat: `Trojan:Win32/Wacatac.H!ml` threatID 2147814523, **DidThreatExecute = False** ✅
  (Wacatac.B!ml didExecute=True = Vector vecchio 12/20, Salmon_AV.exe — non correlate)
- Get-MpThreatDetection: 2 hit Wacatac.H!ml — 00:59:17 su `spuf\build\StorFilter.sys` e 01:03:15 su `vesper_storfilter_analysis\StorFilter.sys`, **processName = il NOSTRO python.exe** → le detection sono state scatenate dalle nostre letture statiche, non da esecuzione del driver ✅✅ (pezzo forte a favore del FP)
- T1.3 hash quarantine payload: **INCONCLUSIVO** — 11 Entries tutti cifrati (head comune d345c599…), 10 ResourceData con head 0bad, zero MZ, zero match con 4b58710c…, path originale non leggibile
- T1B deep-dive (bonus Qwen, onesto e ben fatto): conferma Entries/ResourceData cifrati, ricerca ago "StorFilter" ASCII+UTF16 su tutto lo store → **zero hit**. Negativo reale, non pigrizia. Nota: ResourceData 16\… = 3,34 GB non hashabile (vecchia entry, irrilevante)
- Gap residuo: il byte-match quarantine↔4b58710c resta non provato (limite del formato cifrato Defender, non di Qwen). Compensato da: path nelle detection resources corretti + hash del file on-disk esatto + catena blob disk_filter.c→bin2h già provata ieri

### T2 — Disasm capstone: ❌ NON AVVIATO
- Nessun DISASM_STORFILTER.md in re_rob, robrun o subdir (find: 0 result)
- È IL PEZZO CRITICO per la chiusura a 100%
- Sblocco facilitato: il file è ORA su disco con hash verified e non lockato → non serve più leggere da quarantine o dal blob RAM; capstone direttamente su `extract\vesper\spuf\build\StorFilter.sys` (20.480 B, .text ~13,8 KB)

### T3 — Ri-estrazione con esclusione: ✅ DONE (per résultat) / ⚠️ attribuzione ambigua
- File presente in spuf\build\, size 20.480, sha256 == 4b58710c… ✅ (riverificato in audit)
- Ma: ctime 00:55:48 < detection 00:59 < primo launch Qwen 01:12; nessuna esclusione in Get-MpPreference → **non fatto da Qwen**: restore manuale pre-audit (o Defender UI). Esito validissimo, merito da ridistribuire
- Defender non lo ha ri-lockato (audit lo ha letto senza errori) — ma occhio: senza esclusione, una nuova lettura realtime POTREbbe ri-triggerare la detection

### T4 — Rebuild riproducibile: ❌ NON AVVIATO (condizionale WDK)
- Nessun REBUILD_CHECK.md. Non blocker per il verdetto FP

### T5 — Offset crosscheck B7T vs dump.cs: ❌ NON AVVIATO
- Nessun OFFSET_CROSSCHECK.md; robrun_offsets.h/robrun_sdk_offsets.h/rr_native_offsets.h intatti ma non processati

### T6 — Rigenera driver dal blob: ❌ NON AVVIATO
- extract_spoofer_driver.py presente in spuf\tools\ ma nessun VesperSpoofer.sys generato

## C) Igiene
- **Esclusioni Defender**: ExclusionPath (snapshot 01:28) = 23 path storici (Stellaris, cheat3, D:\giochi…) → **nessuna esclusione re_rob/extract aggiunta** ✅ pulito (e documentato nel file evidence, sez. 4)
- **Script Qwen**: solo T1B_QUARANTINE_DIVE.py — stdlib (os/re/hashlib/struct), walk+read della quarantine store, scrive 1 txt in re_rob. Zero download, zero cradle, zero execution sospetta ✅. I .ps1 nel lab sono tutti nostri/vendor (defcheck, fetch, T1_DEFENDER = nostri; Build/Start/VesperCleaner = vendor nel sorgente)
- **T1_DEFENDER.ps1** non sovrascritto ✅ (mtime==ctime)
- Spazzatura: test_log.txt (0 B), T1B_QUARANTINE.txt == T1B_stdout.txt (duplicati), T1_run_stdout.txt ridondante. Cancellabili tranne T1B_QUARANTINE.txt (tiene l'unico)
- Lab robrun: nessun file nuovo di Qwen tranne qwen_launch.log (2 righe run log) ✅
- ⚠️ Timing: T1B scritto alle 01:39, cioè DURANTE questo audit → Qwen Code potenzialmente ancora attivo/appena chiuso. Prima di rilanciarlo: verificare che non scrivga sopra i nostri file

## Tabella finale
| Task | Stato | Validità output | Note |
|---|---|---|---|
| T1 Defender evidence | done | alta (~85%) | admin✅, DidThreatExecute=False✅, detection da nostro python✅; hash quarantine inconclusivo (store cifrato) |
| T1B dive (bonus) | done | alta | onesto negativo: store cifrato, 0 hit "StorFilter" |
| T2 Disasm capstone | **non avviato** | — | PEZZO CRITICO; ora easy-mode: file su disco, hash ok |
| T3 Ri-estrazione | done | alta | hash 4b58710c verificato ✅; ma fatto prima di Qwen (restore manuale) |
| T4 Rebuild | non avviato | — | condizionale WDK |
| T5 Offset crosscheck | non avviato | — | header intatti, zero lavoro |
| T6 Rigenera dal blob | non avviato | — | tool presente, output assente |

## VERDETTO — Wacatac.H!ml su StorFilter.sys
**Falso positivo: ~90% chiuso, non ancora "a prova".**
A favore (solido):
1. Ogni byte spiegato dai sorgenti disk_filter.c; export unico; 3 wide-strings; no PE embedded; entropy ok
2. Byte-identico al blob in driver_blob_gen.h → catena source→build→bin2h→VesperSpoofer.exe provata
3. On-disk hash == shipping hash 4b58710c… (riverificato in audit)
4. DidThreatExecute=False + entrambe le detection triggerate dal NOSTRO python.exe (nessuna esecuzione del driver in catena)
5. Quarantine store senza alcun payload "StorFilter" leggibile = nessuna seconda copia misteriosa
Contro/aperti:
1. **T2 disasm non fatto** — l'unica verifica behaviorale (no second dispatch, no trigger hardcoded, no API oltre MmCopyVirtualMemory) manca
2. Hash del payload in quarantine non matchabile (store cifrato) — limite di formato, colmabile solo via Defender UI restore
**Per chiudere a prova**: eseguire T2 ora sul file on-disk (capstone da robrun o venv). Niente più besoin di quarantine-read o blob-RAM parsing.
Bonus operativo: prima di rileggerlo con python, mettere l'esclusione `C:\Users\norum\re_rob\extract` (altrimenti ogni read realtime potentialmente ri-triggera la detection e ri-quarantena).

## Azioni consigliate
1. **T2 subito**: disasm EntryPoint (RVA 0x2040) + DiskDeviceControlHook su extract\vesper\spuf\build\StorFilter.sys → DISASM_STORFILTER.md
2. (opz.) ri-run defcheck/T1_DEFENDER dopo il T2 per confermare che Defender non ha ri-toccato nulla
3. Igiene: cancellare test_log.txt, T1B_stdout.txt, T1_run_stdout.txt
4. (opz.) T5/T6 + submit sample Microsoft (chiusura in 24-72h)