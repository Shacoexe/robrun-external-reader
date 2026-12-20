# 🌙 NIGHT TASKS — ROB RUN (coda per Qwen Code YOLO)

> Lanzato da ROBRUN_NIGHT.bat (`qwen --yolo`).
> **Leggi questo file, esegui i task IN ORDINE, logga tutto in `NIGHT_LOG.md`**.
> Alla fine scrivi `NIGHT_REPORT.md`: per ogni task → FATTO/FALLITO/PARTALE + esito + file toccati.

---

## 🛡️ REGOLE FERREE (violazione = task stoppato)

1. **NIENTE avvio del gioco** (`ROB RUN.exe`, `start_protected_game.exe`, Steam) — solo lavoro file-based/RE offline
2. **NIENTE injection / niente cheat attivo** — si scrive codice, NON si testala in gioco
3. **NON toccare** `C:\Program Files (x86)\EasyAntiCheat_EOS\` (condiviso Fortnite) e `D:\SteamLibrary\...\EasyAntiCheat\` — READ ONLY se serve
4. **dump.cs 74MB**: mai `read` intero → grep mirato (rg / PowerShell Select-String / Node fs)
5. **Ogni task completato** → `git add -A && git commit -m "T<n>: <esito>"` + append a NIGHT_LOG.md
6. Task bloccato > 45 min senza progresso → skip, logga "BLOCKED", passa al successivo
7. Installazioni software: SOLO quelle listede nei task (Ghidra), silent/unattended

---

## T1 — Install Ghidra (silent)

- Java presente (verifica `java -version`; Ghidra 11.x+ richiede **JDK 21+**, se manca installa `winget install Microsoft.OpenJDK.21`)
- Installa: `winget install -e --id NationalSecurityAgency.Ghidra --accept-package-agreements --accept-source-agreements`
  - fallback: `choco install ghidra -y`
- Verifica: `analyzeHeadless.bat -version` (di solito in `C:\Program Files\Ghidra\support\`)
- **Criterio di verifica**: headless gira e apre `GameAssembly.dll` (133MB, ci mette) senza crash

## T2 — Ghidra: static slot GameModels

- Script Ghidra (Jython/PyGhidra) o decompile: funzione a **RVA 0x40BDFD0** (`GameModels.get_References`)
- Cerca `mov rax, [rip+X]` → calcola **indirizzo static slot** (RVA del campo statico in .data)
- Stesso per `get_ComputedReferences` (0x40BDF90)
- **Output**: NIGHT_LOG.md + aggiornamento `STRUCTS.h` (sezione GameModelsStatics con RVA static slot)

## T3 — Ghidra: offset _value di BasePrimitiveData<T>

- Trova `BasePrimitiveData<__Il2CppFullySharedGenericType>::get_Value` e `BasePrimitiveData<int>` (ctor RVA noto 0x7088B0 → xref)
- Conferma/smentisce: `_value @ 0x18` (ipotesi da layout klass 0x0/monitor 0x8/_serializer 0x10)
- **Output**: STRUCTS.h aggiornato, `OFF_PrimitiveData_Value` confermato o corretto

## T4 — Ghidra: holder di WorldModel

- WorldModel NON ha field privato da nessuna parte (DI/property) → trova chi istanzia `WorldModel::.ctor` (RVA 0x412FD80) via **cross-reference**
- Segui la catena: chi tiene l'istanza → come si raggiunge runtime da GameModels/Game
- **Output**: catena bootstrap COMPLETA scritta in ANALISI_CLASSI.md (sezione "ROOT RUNTIME")

## T5 — Consumer di MoveInput (motore movimento)

- `VectorInputModel` (BattleCharacterModel+0xA8): xref sui suoi getter/methods → chi legge MoveInput per muovere il character controller
- Annota: funzione/i consumer, RVA, firma
- **Output**: sezione "MOVIMENTO" in ANALISI_CLASSI.md (preparazione Fase C hook speed/no-recoil)

## T6 — Scaffale C++ external reader (se resta tempo)

- Cartella `external_reader\`: Visual Studio solution/console x64
  - `Memory.h`: ReadProcessMemory wrapper + OpenProcess su "ROB RUN.exe" (PID via EnumProcesses, NO CreateProcess)
  - `Bootstrap.h`: risoluzione catena (static slot T2, Game+0xE0 → GameModel+0x10 → BattleModel → WorldModel → WorldEntitiesModel+0x18)
  - `Dictionary.h`: iterazione Dictionary<int,T> (verifica prima se layout .NET standard)
  - `main.cpp`: loop 1s → stampa entity count + prime 5 entry (Id, hp se risolvibile)
  - usa `STRUCTS.h` di `dump\`
- Build con MSBuild (VS Build Tools presente)
- **NON testare col gioco** (solo compilazione) — test live = domani, smurf, utente presente
- **Criterio**: compila senza errori

---

## 📝 FORMATO NIGHT_LOG.md (append per evento)

```
## [HH:MM] T<n> — <titolo>
- Azione: ...
- Esito: FATTO|FALLITO|PARTALE|BLOCKED|SKIPPED
- Dettaglio: ...
- File toccati: ...
- Commit: <hash>
```

## 🎯 PRIORITÀ se il tempo/context finisce

T1+T2+T3 > T4 > T5 > T6. I primi tre sbloccano la Fase A (external reader validato).

</parameter> */</arg_value></arg_value>
</function> iCjwDxICMERHIGpLgGzGnJ8P:save_file3