# AUDIT_B7T_SOURCE.md — Audit sorgente B7T "RobRun" (FASE A)
> Round 22/12/2026 ~18:40 — ripreso dopo freeze chat Qwen (l'audit esisteva solo in chat, mai scritto).
> Materiale: `C:\Users\norum\re_rob\extract\robrun\` — 181 file, 23.6 MB — "robrun for sell.zip" sha `43ffe75d…99d7`.

## 1. Domanda guida: era già stato auditato?
**No (solo T5 offsets).** Prima di questo round gli unici file mai aperti erano gli header offset (T5 crosscheck 203/233 MATCH). Audit completo fatto QUESTO round.

## 2. Inventario
| Componente | Path | Contenuto |
|---|---|---|
| Client external | `src\client\` (~140 file) | ImGui/DX11 + win32, ~60 header `rr_*` feature, `rr_game.c` 226 KB, `rr_draw.c` 52 KB, `rr_cham_model.h` 523 KB, `rr_vehicle_cham_model.h` 453 KB, asset (font OFL, icone PNG, nanosvg) |
| Driver | `src\driver\smx_drv.c` (29 KB) + `smx.h` | Backend kernel: R/W memoria + hide |
| Mapper | `src\mapper\` | `kernel_mapper.cxx` + framework (stessa architettura SinMapper di vesper) + `resource::driver` blob 285 KB (`resource.hxx`) + sk_crypt |
| Build | `RobRun.sln`, `projects\`, `scripts\`, `BUILD.bat` | MSVC v143 + WDK 10.0.26100, out: RobRun.exe / RobRunMapper.exe / RobRunDriver.sys |

## 3. Auth / loader — RISOLTO (risposta del README)
Il README (polacco) dichiara testualmente:
> "In questa copia **sono stati rimossi login, server licenze, dipendenza dal loader condiviso**, modalità diagnostiche e log automatici. Il client si avvia senza parametri."

→ **La copia in circulatione è già de-authata**: l'auth "custom loader" (thread UC 788172 "B7T Dev") stava nel loader/server originale, NON nel sorgente. Conferma statica: grep `wininet|WinHttp|ws2_32|http` su tutto `src\client` = **0 hit reali** (solo commenti imgui/nanosvg/font). Nessuna rete nel client, nessuna persistenza, nessuna run key.

## 4. Malware check statico (red-flag checklist)
| Vettore | Esito |
|---|---|
| Rete (client) | **0** import/consumer — pulito |
| Rete (mapper) | 0 (solo msdl symbol server in lineage SinMapper? no — B7T usa pattern scan, nemmeno PDB download) |
| Persistence | **0** — service SCM solo bootstrap (driver vulnerabile), rimosso dopo map |
| Escalation driver | `smx_drv.c`: **nessun device object, nessun IOCTL** — canale = named section `Global\%08X` derivato da **BootId** ^ salt `0x8F2A9C4B` (hash xor-shift 13/17/5), eventi request/reply. Ops: READ, WRITE, BASE, PEB, REGION, BATCH(64), **HIDE (mask process)**, ALLOC, CONTEXT (snapshot registri thread). Transfer max 0x10000 |
| Mapper | `kernel_mapper.cxx`: load BYOVD → trace cleanup → map `RobRunDriver.sys` da disk (accanto all'exe) → DriverEntry → canale SMX → unload BYOVD. Mode `--status` (read-only), idempotente (`--force`), `--auto` |
| BYOVD embedded | **`\\.\BiosToolCommonDriver`** (Intel BIOS Tool driver, noto BYOVD fisico) in `resource::driver` 285 KB, decrypt via sk_crypt |
| Trace cleanup | PiDDBCacheTable via **pattern scan** ntoskrnl (niente PDB); cleanup CI hook **disabilitato** ("associato a CRITICAL_STRUCTURE_CORRUPTION sul build testato") |
| Stringhe sospette | solo `skCrypt` su stringhe legittime (path, log, device). Path/mutex/pipes anomale: 0 |
| Confronto T2/vesper | `src\driver\smx_drv.c` (canale memoria) ≠ `vesper\spuf\src\driver\disk_filter.c` (filter NVMe Identify) → **codice diverso**, non due copie. Condividono solo il **lineage SinMapper** (stessa firma callback `MapDriver(param1,param2,alloc,size)`, stesso trace cleanup, stesso skCrypt) |

**Verdetto malware: PULITO** (nessun backbeat/red flag — tutte le capability kernel sono le attese del cheat, documentate sotto).

## 5. Funzionalità — reali o marketing?
**REALI, implementate** (file .c/.h con corpo, non stub):
- Aim: `rr_aim.c` (19 KB) + silent aim `rr_silent*.c/.h` + `rr_silent_gate_blob.h`, hitbox/hitgroups, LOS (`rr_los*.c` geom/runtime/capture), targeting
- ESP/visivi: `rr_draw.c` 52 KB, box/cham (`rr_cham_model.h` 523 KB — geometria), skeleton/topology, visibility parts, anchors/coherence, world mesh/geometry
- Free cam: `rr_freecam*.c` (gate blob, targets, getters)
- Loot: `rr_autoloot*`, `rr_instant_loot`, `rr_cargo_*` (bags, catalog 13 KB, filter)
- NoRecoil: `rr_norecoil.c` + gate blob; Armor: `rr_autoarmor.h` + `rr_armor_native.h` 31 KB
- Skins: `rr_skin_*` (runtime 18 KB, revision, viewlocal, catalog 23 KB), weapon local
- Materiali: `rr_materials.c` 41 KB (gate blob/legacy/native)
- Security cam/alarms: `rr_security_camera.h`, `rr_security_alarm.h`; vehicle refresh; spawn 20 KB; watermarks; hiding
- UI: menu 73 KB + bridge + profiles + preview renderer 24 KB
- Memoria: `rr_mem.c` 16 KB client SMX (deve matchare il token di smx.h — commentato nel wire contract)

## 6. Verdetto richiesto
| Campo | Valore |
|---|---|
| Audit fatto? | **fatto questo round** (prima: solo T5 offsets) |
| Malware verdict | **pulito** — 0 red flag (BYOVD BiosToolCommonDriver = componente design, non backdoor) |
| Funzionalità | **plausibile da sorgente** (implementazioni reali, non live-verificate; README: 13.614 check offline menu superati) |
| Auth/payment | **rimosso a monte** — la copia è il source "de-authato" del loader (README); auth originale era nel loader esterno |
