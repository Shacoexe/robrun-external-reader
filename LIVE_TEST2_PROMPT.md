# LIVE TEST 2 — prompt operativo per Qwen Code (21/12/2026 ~19:20)

> Ruolo: TU = esecutore. L'utente ha avviato ROB RUN (può restare in match, smurf).
> Il reader è read-only. Niente rebuild, niente re-dump, niente restart LMS.

## TASK

Esegui il live test 2 del reader esterno e produci il report di analisi.

### 1. Contesto minimo (leggere SOLO questo, niente altro)
- Leggi `NIGHT_REPORT3.md` **solo la sezione CHECKLIST** (8 punti).
- Vietati: aprire `dump.cs` (74MB), leggere NIGHT_LOG/NIGHT_REPORT2 per intero,
  toccare `QWEN.md`, ricompilare, ri-dumpare, modificare sorgenti o config LMS.

### 2. Discovery PID
- `tasklist` → cerca il processo di gioco (candidati: `RobRun`, `ROB_RUN`, `robrun`).
- Se ambiguo o non trovato → chiedi il PID all'utente e FERMATI finché non arriva.
  (Il gioco può essere già in match: va bene, non riavviarlo.)

### 3. Esecuzione
- `external_reader.exe [pid]` con output catturato:
  ```powershell
  .\external_reader\x64\Release\external_reader.exe <PID> 2>&1 | Tee-Object -FilePath live_test2.txt
  ```
- Una sola esecuzione. Se esce/crash → cattura l'output e STOP, niente retry loop.
- Gotcha: `live_test2.txt` può avere mojibake (UTF-8 vs CP437) → atteso, non è
  un errore del reader. In chat riporta i valori puliti che leggi dallo stdout.

### 4. Analisi — report strutturato (tabella 8 punti)

| # | Check | Criterio | Esito |
|---|---|---|---|
| 1 | `[open]` | quale OpenTarget level vince (L1/L2/L3); se L2/L3 = EAC nega QUERY_INFORMATION | |
| 2 | `[mod] toolhelp32` | base ≠ 0x180000000, zero WARNING fallback | |
| 3 | `[mod] …(runtime)` | suffisso `(runtime)`, non `(preferred)` | |
| 4 | Slot `0x74B1DE8` | chain non vuota (altrimenti gioco in menu → nota, non fallimento) | |
| 5 | `[scan]` holder | WorldModel trovato via blob References/ComputedReferences | |
| 6 | count | entity count > 0 | |
| 7 | HP primi 5 | in 0..maxAmount, coerenti in combate (doppia indirezione IPrimitiveData, `_value`@0x18) | |
| 8 | trace hop | se un hop fallisce: PARTIAL-COPY = pagina alta OK · DENIED = driver L2 · BAD-ADDR = base/offset | |

### 5. Verdetto finale (una riga per ramo)
- Tutto verde → "LIVE TEST 2 PASS, offset validati, next = bypass EAC planning".
- `DENIED` su hop vivi → "piano driver L2 da attivare" + quale hop esatto.
- `BAD-ADDR` → "base/offset da rifilar Ghidra" + quale hop + indirizzo visto.
- Slot vuoto → "gioco in menu, rilanciare in match" (non è un bug).

## OUTPUT ATTESO
1. `live_test2.txt` sul disco (raw, Tee).
2. Tabella 8 punti + verdetto in chat.
3. Niente commit finché non ti dico io (io ci pensò dopo la review).

## BASELINE (per confronto, non rileggere i report)
- Slot GameModels `0x74B1DE8` · `_value@0x18` doppia indirezione · HealthModel
  TypeDef 3946 (Damage `0x41DF370`) · FireModel Start `0x4213A20` ·
  BattleCharacterModel: `0x38` Id / `0xA8` MoveInput / `0xF0` IsDead / `0x150` Weapon ·
  chain: WorldModel+0x38 → WorldEntitiesModel+0x18 → dict.
- Exe atteso: 29.184 B, SHA256 `fc180e17817ba8f1e43010e954ed02ab920d40c05cbdb85428a4cf0b2262538b`.
- Live test 1 (pre-T8): OpenProcess ok, EnumProcessModulesEx err=5 → base
  preferred 0x180000000 → BAD-ADDR. Il fix T8 è esattamente quello da verificare.