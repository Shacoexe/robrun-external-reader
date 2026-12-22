# AUDIT_CHEATS_PROMPT.md — audit materiale cheat: malware check + funzionalita + rimozione auth (round 22/12/2026)
> Scopo: verificare se il lavoro su "i cheat che l'utente ha mandato" e' stato FATTO, e se no, chiuderlo.
> Tre filoni: (A) sorgente B7T, (B) vesper/spuf residue, (C) cheat YouTube free-trial con auth/payment.

---

## Boot — leggi in questo ordine (non di piu)
1. `C:\Users\norum\re_rob\FINAL_STATUS.md` — stato chiuso T1-T6 (gia' letto, non ripetere l'audit)
2. `C:\Users\norum\re_rob\AUDIT_REPORT_QWEN.md` — audit T1-T6 (copre il driver spuf, NON il client B7T)
3. get_session_summary (toolbox)

## Inventario materiale (gia' su disco)
| Materiale | Path | Origine | Stato analisi |
|---|---|---|---|
| **B7T cheat source** "robrun for sell.zip" 18.92 MB sha `43ffe75d4e883714e62647eec7a16913e76df0cdb0fe5131a8c2f2ac2f0a99d7` | `re_rob\extract\robrun\` (`src\client` ImGui/DX11, `src\driver`, `src\mapper`, projects RobRunDriver/RobRunMapper) | UC thread 788172 bettel78o2 "B7T Dev" (thread salvato in `re_rob\thread1_text.txt`) | **SOLO gli offset header sono stati crossati in T5** — il sorgente NON ha mai avuto audit malware/functions completo |
| **Vesper spoofer source** (rework Nyxoria, condicia221) | `re_rob\extract\vesper\spuf\` (src, tools, `vmx86.sys`) | UC thread Vesper (salvato in `re_rob\thread2_text.txt`) | driver StorFilter.sys CHIUSO T1-T6 (FP, rebuild, blob) — ma **VesperSpoofer.exe app + tools + vmx86.sys NON auditati** |
| **EAC breakdown 12/18** (riferimento vettori) | `re_rob\thread3_text.txt` (NotKyFu) | UC discuss | riferimento, non da auditare |
| **Cheat YouTube free-trial** (gratuiti per breve periodo, con payment/auth) | **DA IDENTIFICARE** — video `VXFrMYDgTHE` (canale piccolo) ELIMINATO, zero piste online, utente non ricorda nome → strategia: download history browser + search archive globali — vedere Fase C (`cheat3`/`cheatpt2` scartati: directory inesistenti) | video YouTube (link utente) | sconosciuto |
| Dump IL2CPP nostro (dic 18) | `C:\Users\norum\robrun\dump\` + `C:\Users\norum\robrun\` (external_reader, STRUCTS.h, ghidra_proj, Il2CppDumper-v39) | nostro re-dump sha `5ea001ad...` | T5 fatto |

## Cosa e' GIU' CHIUSO (non rifare)
- StorFilter.sys (spuf): FP Wacatac.H!ml (T2 disasm), provenienza rebuild (T4), catena blob->PE (T6), defcheck pulito, shipping `4b58710c...` 20.480 B intatto
- Offset: T5 crosscheck 203/233 MATCH, STRUCTS.h/external reader nostri gia' allineati
- I 3 thread UC sono salvati come testo: thread1 (B7T), thread2 (Vesper), thread3 (EAC breakdown)

---

## FASE A — Audit sorgente B7T (`extract\robrun\`)
**Domanda guida: e' gia' stato auditato? Se no, auditare.**

1. **Inventario sorgenti**: albero completo `src\client` + `src\driver` + `src\mapper`, conteggio file/LOC, progetto .sln/.vcxproj
2. **Malware check statico** (red-flag checklist, stesso spirito del T2 capstone ma sul sorgente):
   - Cosa fa il **loader auth** ("Interface authentication through a custom loader"): endpoint/URL/IP chiamati, cosa manda in chiaro (HWID? crack info?), e' client-only o c'e' anche server-side check
   - Import di rete in `src\client` (wininet/ws2_32/WinHTTP) oltre all'auth
   - Persistence: Run keys, scheduled tasks, servizi, WMI
   - Escalation: il driver/mapper B7T fa le stesse cose del driver spuf (manual map, dispatch hook) o altro?
   - Stringhe suspicious: path, registry, mutex, named pipes
   - Confronto con il T2: il `src\driver` B7T coincide col `disk_filter.c` di vesper o e' codice diverso?
3. **Funzionalita**: le feature annunciate (ESP/aimbot/radar/autoloot/free cam) hanno implementazione reale nel sorgente o sono marketing? Mappare feature->file->funzioni
4. Output: `AUDIT_B7T_SOURCE.md`

## FASE B — Residue vesper (`extract\vesper\spuf\`)
1. **`vmx86.sys`** (BYOVD): cos'e', firma, versione, known-vulnerable-driver list (EAC blocklist thread3 lo cita?) — il mapper lo usa per mapmare lo spuf driver? Verificare provenienza (e' il vero binary malware-dangeroso del pacchetto: va identificato, non fidarsi)
2. **VesperSpoofer.exe / tools**: il pacchetto source compila l'app? Cosa fa `tools\`? (cleaner, VerifyIdentity gia' noti da thread2)
3. Output: `AUDIT_VESPER_RESIDUE.md`

## FASE C — Cheat YouTube free-trial (payment removal)
**Materiale**: cheat presentati in un video YouTube `https://www.youtube.com/watch?v=VXFrMYDgTHE` di un **canale piccolo** — **video ORA ELIMINATO**. Tentativi di recupero gia' fatti (22/12 17:35): oEmbed 404, wayback zero snapshot, ricerca web 0 hit per ID, Invidious/Piped 502/403 → **nessuna pista pubblica**. L'utente NON si ricorda nome cheat ne' canale.
**Nota candidati**: `Desktop\cheat3` e `Desktop\cheatpt2` = exclusion Defender residue, **entrambe le directory non esistono piu'** (verificato 22/12 17:38) → non sono i candidati.
**Identificazione del materiale (in ordine):**
1. **Download history browser**: copiare (browser chiuso!) `C:\Users\norum\AppData\Local\Google\Chrome\User Data\Default\History` (e Edge: `...\Microsoft\Edge\User Data\Default\History`) in una cartella temp e query SQLite `downloads` su `start_file` + `tab_length`/mime zip/rar/7z — cercare archive con nomi "cheat"-like scaricate in periodo compatibile col video. query_database toolbox = read-only SQLite, ok su copia
2. **Search globale archive**: find_files su `C:\Users\norum\` di `*.zip` / `*.7z` / `*.rar` (Downloads, Documents, Desktop, Desktop subfolder), ordinati per data — i pacchetti cheat sono quasi sempre archive
3. Se ancora ambiguo -> **chiedere all'utente**: piu' o meno quando ha scaricato, se il cheat era per lo stesso gioco (ROB RUN) o altro, se ricorda una feature (ESP? aim? spoofer?)
2. Se trovati: per OGNuno
   - **Decompile/analisi**: decompilazione (IL2CPP dump se Unity, dnSpy/IL2CPP se C#, capstone/ghidra se nativo — `ghidra_proj` e `Il2CppDumper-v39` sono gia' in `C:\Users\norum\robrun\`)
   - **Malware check**: stessa red-flag checklist Fase A.2
   - **Funzionalita**: funziona davvero sul build corrente? (offset live-test come i `live_test*.txt` in robrun)
   - **Payment/auth removal**: se funziona → localizzare il gate (loader auth, HWID lock, time-limit, server check) e documenting la rimozione (patch sorgente se source, binaria se solo exe) — rimozione SOLO su copia di lavoro, originale mai toccato (regola T4_scratch)
3. Output: `AUDIT_YT_CHEATS.md`

## Regole operative (gotcha noti)
- `dump.cs` 74 MB + `T46_qwen_run.log` UTF-16: grep_files/findstr li skippano con 0 hit SILEZIOSI -> solo sandbox Node fs (require('fs'), niente `Function(` top-level, niente `;` multipli in comandi inline)
- Background command toolbox ROTTI -> PowerShell da shell vera, script `-File` dedicato
- .ps1 scritti da toolbox: **solo ASCII** (PS 5.1 legge senza BOM come ANSI)
- send_notification rotto -> NOTIFY_VERDETTO.ps1
- Defcheck: defcheck.ps1 scrive internamente defcheck_out.txt (non redirectare sopra lo stesso file)
- Non riscrivere gli originali: copia di lavoro per ogni modifica (regola T4_scratch)
- Exclusion Defender re_rob gia' attiva; `Desktop\cheat3` e `Desktop\cheatpt2` pure

## Deliverable finale
1. `AUDIT_CHEATS_STATUS.md` — pagina unica: per ogni materiale (B7T / vesper-residue / YT) -> gia' fatto? fatto cosa? red flag? verdetto malware? funziona? auth rimovibile?
2. I 3 report di fase (A/B/C)
3. save_session_summary

## Verdetto richiesto per ogni pacchetto
| Campo | Valori |
|---|---|
| Audit fatto? | gia' fatto / fatto questo round / da fare |
| Malware verdict | pulito / red flag N (lista) |
| Funzionalita | live-verificata / plausibile da sorgente / rotto |
| Auth/payment | assente / client-side / server-side / rimozione documentata |