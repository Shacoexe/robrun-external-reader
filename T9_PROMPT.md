# T9 — prompt operativo per Qwen Code (21/12/2026 ~20:25)

> Ruolo: TU = esecutore. ROB RUN è VIVO, PID 41096 (non riavviarlo, non chiuderlo).
> Il reader è read-only. Niente re-dump, niente Ghidra, niente config LMS.

## CONTESTO (già verificato, non rileggere i report)

Live test 2 (binario SHA256 `fc180e17…2538b`, 29.184 B):
- `[open]` VINCE L1 `QUERY_INFORMATION|VM_READ` — prima volta, funziona.
- `CreateToolhelp32Snapshot` err=5 E `EnumProcessModulesEx` err=5 → fallback
  preferred base `0x180000000` → 323 BAD-ADDR sotto base sbagliata.
- Terza conferma esterna: `Get-Process -Id 41096 .Modules` → **count = 0**
  (enumerazione moduli negata user-mode-wide, via .NET/EnumProcessModulesEx).
- Ipotesi aperte sul perché i probe rpm danno err=5:
  - (a) base sbagliata → indirizzi MEM_FREE;
  - (b) EAC nega il VM_READ *effettivo* dell'handle L1 (rpm su pagina free
        tipicamente dà 998/299, non 5 → il 5 è sospetto).

## TASK — modifiche a external_reader (T9)

1. **VirtualQueryEx probe** (serve solo QUERY_INFORMATION, già vinto):
   subito dopo `[open]`, PRIMA della catena `[mod]`, probe su
   `0x1878E02B7`, `0x1878E02B9`, `0x1874B1DE8` con l'handle L1.
   Log per ciascuno: `State`, `Protect`, `AllocationBase`, `RegionSize`.
   Riga interpretativa:
   - MEM_FREE → "base sbagliata (ipotesi a) — base-discovery è il problema"
   - MEM_COMMIT/MEM_PRIVATE + rpm err=5 → "EAC blocca VM_READ a livello handle (ipotesi b)"
2. **NtQueryInformationProcess(ProcessBasicInformation)** via GetProcAddress
   su ntdll: loggare status NT + `PebBaseAddress`. Poi VirtualQueryEx sulla
   base PEB stessa (stesso criterio).
3. **Env var `ROBRUN_BASE`** (hex, es. `0x7FF6...`): se presente, usarla al
   posto del fallback preferred; suffisso log `(env)`.
4. **Log UTF-8 esplicito**: scrittura file diretta dal codice (no redirect /
   Tee PowerShell). Il capture LT2 era UTF-16 LE e rompeva i grep. Tenere
   comunque stdout invariato.
5. Nient'altro cambia: stesso loop tick, stesso formato righe, stesso OpenTarget.

## ESECUZIONE

1. Build Release → log SHA256 + size del nuovo exe.
2. PID: 41096 (verificare con tasklist che sia ancora ROB RUN.exe).
3. Una sola esecuzione, SENZA `ROBRUN_BASE`:
   ```powershell
   .\external_reader\x64\Release\external_reader.exe 41096 2>&1 | Tee-Object -FilePath live_test3.txt
   ```
   Se il reader scrive il file da solo (punto 4) → anche meglio, stesso nome.
4. Se esce/crash → cattura output e STOP, niente retry loop.

## VERDETTO (decision tree)

| Esito | Ramo |
|---|---|
| Probe MEM_FREE + PBI ok | base-discovery è TUTTO il problema → next: PEB→Ldr walk (se VM_READ regge) o driver L2 |
| Probe MEM_COMMIT (non free) ma rpm err=5 | EAC nega VM_READ all'handle → base secondaria, la guerra è l'handle |
| PBI fallito (NT status) | EAC copre anche ProcessBasicInformation → L2 driver o SystemExtendedHandleInformation |
| PBI ok ma PEB MEM_FREE | PEB pointer spoofo/stale → nota, riprovare ramo base |

## OUTPUT ATTESO
1. `live_test3.txt` sul disco (UTF-8).
2. Hash+size nuovo exe, tabella verdetto, righe `[vq]`/`[pbi]` pulite in chat.
3. Niente commit finché non ti dico io.

## BASELINE (per confronto, non rileggere)
- Slot GameModels `0x74B1DE8` · chain WorldModel+0x38 → WorldEntitiesModel+0x18 → dict
- Exe T8 atteso: 29.184 B, SHA256 `fc180e17817ba8f1e43010e954ed02ab920d40c05cbdb85428a4cf0b2262538b`
- LT2: `[open]` L1 ✓ · enumeration err=5 ×3 percorsi · base preferred 0x180000000