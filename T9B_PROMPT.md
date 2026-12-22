# T10 (ex-T9B) — prompt operativo per Qwen Code (21/12/2026 ~21:40, rev.2)

> Rev.2: rinominato T10 (naming Qwen) + correzioni offset Ldr + gate VM_READ
> esplicito + conversione trace residue su Logf.

> Ruolo: TU = esecutore. ROB RUN vivo, PID 41096 (in menu, va bene).
> Il reader è read-only. Niente re-dump, niente Ghidra.

## CONTESTO (T9 chiuso, non rileggere i report)

T9 (exe SHA256 `45449af…acc9e`, 31.744 B) ha dato:
- Probe VirtualQueryEx su 0x1878E02B7 / B9 / 0x1874B1DE8 → tutti **MEM_FREE**
  (gap libero ~146 GB) → base preferred 0x180000000 sbagliata, confermato.
- `NtQueryInformationProcess(PBI)` → **NTstatus=0x0, PebBaseAddress=0x237D556000**
  → EAC NON copre il PBI.
- VirtualQueryEx su PEB → MEM_COMMIT, Protect=0x4 (PAGE_READONLY) → pagina viva.

Manca UN test per chiudere l'ipotesi (b): **RPM sulla PEB** (pagina committata).
- RPM ok → VM_READ funziona → walk PEB→Ldr → base GameAssembly.dll in user-mode.
- RPM err=5 su pagina committata → EAC nega VM_READ all'handle → driver L2.

## TASK — T10: PEB read + Ldr walk (base discovery)

1. **PEB read probe**: dopo `[pbi]`, `ReadProcessMemory` size=8 su `PebBase+0x10`
   (`ImageBaseAddress` del processo). Log: `Status NT/win32 + valore`.
   Riga verdetto: ok → "VM_READ FUNZIONA (ipotesi b uccisa)"; err=5 →
   "EAC nega VM_READ — L2 driver, STOP qui, niente walk".
2. **Sanity**: se il valore è plausibile (suffisso `000` allineato, range
   user-mode alto tipo 0x7FF6…/0x1400…) loggalo; è la base di ROB RUN.exe
   (main exe, non serve alla catena ma valida il read).
3. **Ldr walk** (solo se il read #1 passa — il read #1 È il test VM_READ:
   VirtualQueryEx NON lo dimostra, richiede solo QUERY_INFORMATION):
   - PEB+0x18 → `Ldr` (PEB_LDR_DATA*)
   - ⚠️ OFFSET Ldr (x64, verificati — il recap T9 aveva i nomi sbagliati):
     Ldr+0x10 = **InLoadOrderModuleList** · Ldr+0x18 = **InMemoryOrderModuleList**
     · Ldr+0x0/+0x08 = Reserved (NON traversarli).
     Usare InLoadOrder (Ldr+0x10), è la lista più completa.
   - per ogni nodo: entry = Flink − 0x10 (x64, LIST_ENTRY dentro
     LDR_DATA_TABLE_ENTRY); DllBase @ entry+0x30; FullDllName UNICODE_STRING
     @ entry+0x48 → Buffer @ +0x50 (LARGE str: Length @ +0x48 è ushort).
     ⚠️ verifica i offset sul tuo STRUCTS.h/SDK, non fidarti di memoria.
   - confronta il nome (case-insensitive, wide) con `GameAssembly.dll`;
     al primo match → `base = DllBase` → log `[mod] GameAssembly.dll
     base=0x… (ldr-walk)` e **suffisso `(ldr-walk)`** al posto di
     `(preferred)`/`(env)`.
   - cap: 64 nodi, se non trovato → log "GameAssembly non nella lista Ldr".
4. Doppi hop: se un RPM sul walk fallisce a metà, logga hop + indirizzo +
   win32 error e **ferma il walk** (non loop).
5. Il resto invariato: tick loop, formato righe, live_test4.txt self-write UTF-8.
6. **Conversione trace residue**: `[open]`, `[mod]`, `[pid]`, `[rpm]` FAIL usano
   ancora std::printf → solo stdout, perse dal file (visti in live_test3.txt).
   Convertirle tutte su `mem::Logf` così live_test4.txt è autoconsistente.

## ESECUZIONE
1. Build Release → hash+size exe.
2. PID 41096 (tasklist check).
3. UNA esecuzione: `external_reader.exe 41096` → `live_test4.txt` (self-write).
4. Crash → cattura e STOP.

## VERDETTO (decision tree T10)
| Esito | Ramo |
|---|---|
| PEB read ok + GameAssembly trovata | base risolta → la catena GameModels/scan/HP si valida SUBITO negli stessi tick (guarda se lo slot 0x1874B1DE8+base_vera si riempie) |
| PEB read ok + modulo non in lista | EAC unlinka dalla Ldr list → SystemExtendedHandleInformation o scan region |
| PEB read err=5 | EAC nega VM_READ all'handle → **L2 driver**, il walk è morto in user-mode |

## OUTPUT ATTESO
1. `live_test4.txt` su disco (UTF-8).
2. Hash+size exe, righe `[peb]`/`[ldr]` pulite, verdetto in chat.
3. Se la base è risolta: report anche sullo stato dello slot GameModels nei tick.
4. Niente commit finché non ti dico io.

## BASELINE
- PEB 0x237D556000 (da T9, MEM_COMMIT PAGE_READONLY) — NON HARDCODICARLA: la PEB base
  può cambiare tra run, usarla SEMPRE dal PBI vivo, non hardcoded.
- Slot GameModels offset `0x74B1DE8` · chain WorldModel+0x38 → WorldEntitiesModel+0x18 → dict
- Exe T9: `45449af9820aad2eef0dad0b2f127d666cfbef7ed1bf9171ecda2509878acc9e`, 31.744 B