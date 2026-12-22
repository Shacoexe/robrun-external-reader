# AUDIT_YT_CHEATS.md — Cheat YouTube "Orelia" (FASE C)
> Round 22/12/2026 ~18:50 — identificazione via history Firefox + audit sorgente estratto.
> Materiale: `T_cheat_audit\orelia_work\injector\` — 261 file, 4.63 MB + blob decifrato `byovd_decrypted.sys` (15.008 B).

## 1. Identificazione (catena forense, chat Qwen + verifica disco)
- Video `youtube.com/watch?v=VXFrMYDgTHE` — canale piccolo, **video eliminato** (oEmbed 404, wayback 0, ricerca web 0 hit "Orelia")
- Chrome non installato; Edge history: 6 download, zero cheat, zero YouTube → browser principale **Firefox** (2 profili)
- **Video ID trovato nei `places.sqlite`** (profilo `ff_8cyapji6`); visite solo del 22/12 (00:42 + 17:33-17:37 = recovery session) → download precedente
- Materiale estratto in `orelia_work` → nome: **ORELIA** (solution `orelia.sln`, 4 progetti)

## 2. Architettura — catena completa (4 progetti + loader paste.dll)
```
orelia-mapper.exe
  ├─ decrypt blob embedded bytes.hxx (89 KB, XOR 34i+123) ──► inpoutx64.sys v1.2 x64
  ├─ SeLoadDriverPrivilege + service SCM con NOME RANDOM
  ├─ \\.\inpoutx64 → phys R/W (ioctl 0x9C40201C, syscall 15 MapViewOfSection / 42 NtClose)
  ├─ kernel->install_hook()  [hook via phys]
  ├─ zero blob + uninstall service (BYOVD rimosso da memoria/SCM)
  └─ manual map PAYLOAD argv[1] (= orelia-ioctl driver):
       relocate + imports + delay imports + sections + PTE fix
       → esecuzione entry point su CORE MENO ATTIVO via DPC, handshake status 1337→0
       → protect_sections, remove hook
orelia-injector.exe
  ├─ setup: open \\.\Steam64 (DeviceIoControl DIRETTI, dispatch custom, non buffered)
  ├─ attach target: PID → EPROCESS → base → DTB
  └─ inject orelia-internal.dll (standard o --reflective; shellcode via asmjit)
orelia-internal.dll (loader)
  └─ DllMain(attach) → thread → LoadDLL("C:\paste.dll")  ◄── manual map usermode
       (PE loader custom inline; pipe IPC version commentata)
paste.dll = IL CHEAT VERI (corpo feature) — non nel sorgente
```

## 3. BYOVD identificato ✅
`byovd_decrypted.sys` — 15.008 B, x64, **zero export**, sezioni .text 3072/.rdata 512/.data 512/.pdata/INIT/.rsrc:
- Version info: **inpoutx64.sys "Kernel level port access driver" v1.2 x64**, `CompanyName: Highresolution Enterprises [www.highrez.co.uk]`, `Copyright (c) 2008 Highresolution Enterprises. Portions Copyright (c) Logix4u`
- PDB: `e:\WinDDK\3790.1830\src\hwInterfaceDrv\objfre_wnet_AMD64\amd64\inpoutx64.pdb`, build "WinDDK" 2008
- Firma: timestamp VeriSign TSA 2008 + Authenticode **Red Fox UK Limited** (London — la société di highrez) via VeriSign Class 3 Code Signing 2004 CA + Microsoft Code Verification Root
- UTF16: `\Device\inpoutx64`, `\DosDevices\inpoutx64`, `\Device\PhysicalMemory`
- **≠ vmx86.sys di vesper** (sha diverse: `f8965fdc…` vs `4bfb88a5…`, 15 KB vs 101 KB) — due BYOVD diversi nei due pacchetti
- XOR verificato aritmeticamente: byte 0..4 `0x36,0xC7,0x2F,0xE1,0x00` ⊕ (34i+123) = `4D 5A 90 00 03` = `MZ\x90\x00\x03` ✅

## 4. Driver `Steam64` (orelia-ioctl)
- Device: `\\Device\\Steam64` + `\\GLOBAL??\\Steam64` — **camuffato Steam**; IRP.mj creati custom (0x00/0x02/0x0E/0x1B), buffered IO, secure open
- Dispatch: 13 comandi — read/write memory, open/attach/detach process, get eprocess/peb/base, translate linear, protect/allocate/free virtual, get dtb, map process pte
- **`core\eac\module.hxx`**: base `EasyAntiCheat_EOS.sys` da PsLoadedModuleList → pattern scan funzioni interne EAC EOS: `protect_memory`, `allocate_memory`, `zero_memory`, `free_memory`, `attach_process`, `detach_process` → **le chiama sulle primitive di EAC stesso** contro il processo protetto (handle-strip/EAC-assisted R/W). Mask `xxxx?xxxxxx?xxx…` = offset randomizzati per build

## 5. Auth / payment — RISOLTO
- Grep `hwid|license|auth|token|activat|trial|expire|fingerprint|machine_guid` su tutto `orelia_work` = **0 hit funzionali** (solo MIT license skcrypt + offset struct NT)
- **Zero rete**: nessun wininet/ws2_32/WinHttp (hit = namespace XML vcxproj, commenti asmjit/skcrypt, symbol server msdl in pdb.hxx)
- → **Il sorgente Orelia non ha auth**. Il free-trial con payment/auth del video girava sul **loader/binario vendor** (o server-side) — il pacchetto scaricato è il **source base/leaked** del cheat, senza gate. **Auth removal: N/A — già assente nel sorgente**

## 6. Funzionalità — framework o complete?
**Framework/scheletro** — nel sorgente:
- Drawing framework 8 KB + renderer 6.4 KB + hook `draw_transation.hxx`
- Unreal SDK: engine/functions 18.6 KB/structs 18.1 KB/enums 11.9 KB, init
- `features\`: **features.h 25 B, players.hxx 21 B, environment.hxx 21 B, targeting.hxx 0 B, exploits.hxx 0 B = STUB**
- ipc.hxx 5.7 KB (pipe, usato solo dal path commentato)
→ Le feature gameplay vivevano in **paste.dll** (non inclusa) o nel build vendor. Il pacchetto YT = **base source + chain kernel completa**, non il cheat funzionante end-to-end.

## 7. Red-flag checklist
| Vettore | Esito |
|---|---|
| Rete | 0 |
| Persistence | service random temporaneo (mapper), rimosso post-map |
| Escalation | inpoutx64 phys R/W → kernel hook → map su core isolato via DPC — tutto documentato/atteso |
| Stringhe | skcrypt su stringhe proprie; `C:\paste.dll` hardcoded (funzionale, non malevolo) |
| Backdoor-style | nessuna: nessuna write cieca, nessuna rete, IPC commentato |

## 8. Verdetto richiesto
| Campo | Valore |
|---|---|
| Audit fatto? | **fatto questo round** (identificazione + audit completi) |
| Malware verdict | **pulito** — red flag solo capability di design (BYOVD inpoutx64 2008-signed, manual map core isolato, EAC EOS primitive abuse, device "Steam64") |
| Funzionalita | **plausibile da sorgente** — chain kernel solida, ma feature gameplay in paste.dll mancante → non live-verificabile end-to-end |
| Auth/payment | **assente nel sorgente** (era nel loader vendor del video) — rimozione non necessaria |
