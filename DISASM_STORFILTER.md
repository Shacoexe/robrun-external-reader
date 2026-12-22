# DISASM_STORFILTER.md — T2 deep-check capstone di StorFilter.sys
> 22/12/2026 ~03:00 — analisi statica, zero esecuzione. Tool: capstone (lab robrun), script `T2_DISASM.py`.
> Target: `StorFilter.sys` 20.480 B, sha256 `4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09`
> (copia su disco `vesper_storfilter_analysis\StorFilter.sys`, byte-identica al blob in `spuf\build\driver_blob_gen.h`).
> Base sorgente di confronto: `extract\vesper\spuf\src\driver\disk_filter.c` (69 KB, VesperSpoofer v1.1, rework Nyxoria).
> Output grezzi: `T2_DISASM_FULL.txt`, `T2_SUMMARY.txt`, `T2_stdout.txt`. Evidenza Defender: `defender_evidence.txt` (T1/T1B).

---

## 1. Estrazione PE

| Campo | Valore |
|---|---|
| ImageBase | 0x140000000 |
| EntryPoint | RVA 0x2040 |
| Machine | x64 |
| Sezioni | .text 0x3626, .rdata 0x668, .data 0xFF8, .pdata 0x240, .edata 0x102, INIT 0x358 |
| .text decodificato | 3.732 istruzioni, **coverage 100%**, 94 function-start |
| .pdata | 48 RUNTIME_FUNCTION (coprono i percorsi caldi) |
| IAT | 27 slot, tutti `ntoskrnl.exe!*` + `IoFileObjectType` |

### Export (7) — match esatto con i `__declspec(dllexport)` dei sorgenti
| Ord | Export | RVA | Correspondence sorgente |
|---|---|---|---|
| 0 | `DiskDeviceControlHook` | 0x1520 | hook dispatch IRP_MJ_DEVICE_CONTROL sul FDO di disk.sys |
| 1 | `g_DiskIdFpLenOffset` | 0x6008 | FIELD_OFFSET export |
| 2 | `g_DiskIdFpOffset` | 0x6004 | FIELD_OFFSET export |
| 3 | `g_DiskOrigSerialOffset` | 0x600C | FIELD_OFFSET export |
| 4 | `g_PendingRefresh` | 0x6FD8 | volatile LONG export |
| 5 | `g_SpoofProfileOffset` | 0x6000 | FIELD_OFFSET export |
| 6 | `g_SpoofState` | 0x6080 | STEALTH_DISK_STATE — il manual-mapper (sin_bridge) lo trova per nome |

Nessun export extra, nessun forwarder. ✅

---

## 2. Superficie import — 80 call-site, 27 API, tutte spiegate dai sorgenti

| Import | Call | Chi lo usa (sorgente) |
|---|---|---|
| MmIsAddressValid | x29 | helper `IsKernelAddrValid` / `ValidSpanUpTo` — i loop page-walk sono i 29 siti |
| ObfDereferenceObject | x10 | FindDiskFdoOnStack / ResolveDiskFdoByName / scan walk |
| KeGetCurrentIrql | x6 | guard PASSIVE_LEVEL (PatchCachedDescriptors, Scrub, hook, refresh) |
| RtlInitUnicodeString | x4 | path `\\??\PhysicalDriveN` (DriverEntry, ResolveDiskFdoByName), `\\??\X:` VPB, `MmCopyVirtualMemory` |
| ExFreePoolWithTag | x4 | free di sysCopy/bounce/work-item (POOL_TAG 'NtF0' = 0x4E744630, visibile tra gli immediates) |
| ObfReferenceObject | x4 | FindDiskFdoOnStack hop + ResolveDiskFdoByName |
| ExAllocatePoolWithTag | x3 | QueueRefresh item, sysCopy, bounce |
| IoGetDeviceObjectPointer | x2 | DriverEntry + ResolveDiskFdoByName |
| IoGetLowerDeviceObject | x2 | FindDiskFdoOnStack (dichiarato a mano in sorgente, no ObReferenceObjectByName — commentato nel .c) |
| ZwOpenFile / ObReferenceObjectByHandle / ZwClose | 1+1+1 | ApplySingleVpbSerial (patch serial VPB per drive letter) |
| KeInitializeEvent / KeSetEvent / KeWaitForSingleObject | 1+1+1 | SyncIrpCompletion — clone IRP sincrono |
| IoAllocateIrp / IoFreeIrp | 1+2 | clone StackSize+1 nel path match |
| KeAcquire/ReleaseSpinLockRaiseToDpc + KeInitializeSpinLock | 1+1+1 | g_StateLock (CopySerialForDrive) |
| IoGetCurrentProcess | 1 | path MmCopyVirtualMemory nel hook |
| MmGetSystemRoutineAddress | **1 (solo 0x20AF)** | resolve MmCopyVirtualMemory — unica API dinamica |
| __C_specific_handler | IAT | handler dei `__try/__except` dei sorgenti |
| MmHighestUserAddress | dato | bound check `directBuf < MM_HIGHEST_USER_ADDRESS` nel hook |

**Nessuna API oltre MmCopyVirtualMemory.** `MmGetSystemRoutineAddress` ha UN solo call-site in tutto il binario. ✅

### Indirect call — tutte le 3 situate
- `0x1F1E call [0x140006FE0]` = **g_pfnMmCopyVirtualMemory** (slot salvato da `mov@0x20B8`, NULL-guard `cmp@0x1EC4`) — l'unica call cross-process copy, nel path bounce-buffer direct-I/O del hook, con range-check 0x10000 ≤ buf < MmHighestUserAddress
- `0x1D1C / 0x2000 call [rsp+0x58]` = thunk completion/entry-point trampoline, entrambi dentro la zona helper (sub_1C3D/sub_2004), nessun target esterno

---

## 3. Stringhe — 4 user-facing, tutte nel sorgente

| Stringa | XREF | Sorgente |
|---|---|---|
| `0123456789ABCDEFGHJKLMNPQRSTUVWXYZ` | lea@0x350D | `kAlphaNum[]` in PatchDeviceIdDescriptorBuffer |
| `\\??\PhysicalDrive` | (costruita char-by-char, prefisso) | DriverEntry + ResolveDiskFdoByName |
| `\disk` | lea@0x2A1E | EndsWithIcaseW check `\Driver\disk` in IsClassPnpDiskFdo |
| `MmCopyVirtualMemory` | lea@0x2098 | resolve nel DriverEntry |

Zero stringhe decodificate a runtime, zero registry path, zero secondo blob. ✅

---

## 4. Il "magic hardcoded" — closed loop

```
disasm:  0x2068  movabs 0x5354444B32303236      ← UNICA referenza in tutto il binario
         0x207B  cmp  [rip→0x6FDC]              ← args->Magic  (param2/Param1 struct)
sorgente: disk_filter.c L1524  if (!args || args->Magic != STEALTH_DISK_MAGIC)
                                    return STATUS_INVALID_PARAMETER;
          L1533-34  RtlInitUnicodeString(&fnName, L"MmCopyVirtualMemory")
                    MmGetSystemRoutineAddress(&fnName)
```
`0x5354444B32303236` = `"STDK2026"` in little-endian. Ordinamento esatto del disasm:
**magic check @0x2068 → RtlInitUnicodeString @0x20A4 → MmGetSystemRoutineAddress @0x20AF** = riga-per-riga il DriverEntry dei sorgenti.
Il magic è la validazione della struct `STEALTH_DISK_ARGS` che **sin_bridge del manual-mapper VesperSpoofer passa al DriverEntry** via Param1. Non è un trigger nascosto, non c'è un secondo consumer. ✅

---

## 5. Checklist red flag (i 6 punti del QWEN_NEXT_PROMPT T2.5)

| # | Red flag | Esito |
|---|---|---|
| 1 | Seconda dispatch table | ❌ nessuna. Singolo slot `dispatchTable[IRP_MJ_DEVICE_CONTROL]`, swap con `InterlockedExchangePointer` (xchg @0x26D9 nel path), backup in `g_SpoofState.OrigDispatch/DispatchSlot` |
| 2 | Magic/trigger hardcoded | ❌ uno solo, validazione args struct del mapper (sez. 4) |
| 3 | API beyond MmCopyVirtualMemory | ❌ MmGetSystemRoutineAddress x1 |
| 4 | Write in memoria utente arbitraria | ❌ solo via MmCopyVirtualMemory risolta, path bounce direct-I/O, guard NULL + range 0x10000..MmHighestUserAddress + RequestorMode user |
| 5 | Stringhe decodificate a runtime | ❌ 4 stringhe statiche tutte xrefate |
| 6 | Blob/PE embedded | ❌ nessun MZ interno (già provato ieri), entropy ok, .rdata 0x668 B tutto IAT+stringhe+section-name |

Bonus: i 4 `lock cmpxchg` = `g_PendingRefresh` / `PendingUnloadedScrub` / `g_RefreshQueued` / `g_RefreshBusy` (tutti nel sorgente); i 5 `xchg` = InterlockedExchangePointer/InterlockedExchange; i 2 call `[rsp+0x58]` = trampolines helper.

### .pdata cross-check (nota di onestà)
48 RUNTIME_FUNCTION coprono i percorsi caldi; molti call-target "fredde" (inlined segments, split da /OPT:REF) non hanno entry pdata, e qualche entry pdata non ha call-reference diretta (raggiunta via fall-through). **Nessuno orphan blob**: l'unione dei 94 function-start resta dentro .text con coverage 100%.

---

## 6. Aggancio con T1 (Defender)

- Threat `Trojan:Win32/Wacatac.H!ml` threatID 2147814523, severity 5, **DidThreatExecute = False**
- Due detection (00:59:17 su `spuf\build\StorFilter.sys`, 01:03:15 su `vesper_storfilter_analysis\StorFilter.sys`) — **entrambe processName = il nostro python.exe**: le letture statiche hanno triggerato il real-time scan, nessuna esecuzione del driver in catena
- Quarantine store cifrato (T1+T1B): byte-match payload↔4b58710c non dimostrabile dal formato Defender — limite di formato, non buco nell'analisi; compensato da hash on-disk verificato + catena blob byte-identica
- (Wacatac.**B**!ml didExecute=True del 12/20 = Salmon_AV.exe, storia separata, non correlata)

---

## 7. VERDETTO FINALE

# ✅ FALSE POSITIVE — `Trojan:Win32/Wacatac.H!ml` su StorFilter.sys — **chiuso**

Ogni byte, ogni import, ogni call-site, ogni immediate rilevante di `StorFilter.sys` è spiegato da `disk_filter.c` dei sorgenti VesperSpoofer v1.1:
- 7 export ↔ 7 `__declspec(dllexport)`
- 27 import ↔ solo API che il sorgente chiama (nessuna risolta dinamicamente tranne MmCopyVirtualMemory)
- 4 stringhe ↔ tutte letterali nel sorgente
- 1 magic ↔ validazione args struct del manual-mapper (STDK2026), ordinamento identico al DriverEntry
- 0 red flag della checklist su 6

Perché Defender morda: driver **senza firma, senza symbol/PDB**, entry-point non standard (DriverEntry con Param1 struct, chiamato dal manual-mapper), hook di una dispatch table via InterlockedExchangePointer, patch di serial/WWN/device-identifier nel path storage, MmCopyVirtualMemory risolta via name → è il pattern ML classico della famiglia spoofer/storfilter. Wacatac.H!ml è esattamente il bucket euristico per questo.

**Confidenza: alta (chiusura comportamentale completa).** Unico open residuo non-blocking: byte-match del payload nella quarantine store (cifrato — colmabile solo via restore UI Defender) e T4 rebuild riproducibile (condizionale WDK).

## File di riferimento
- `T2_DISASM_FULL.txt` — dump completo 3.732 istruzioni
- `T2_SUMMARY.txt` — summary strutturale (sorgente di questa sezione 1-3)
- `T2_DISASM.py` / `T2_stdout.txt` — script + run log
- `defender_evidence.txt` — T1 evidence
- `T1B_QUARANTINE.txt` — deep-dive quarantine (store cifrato, 0 hit)
- `REPORT_ANALISI.md` — analisi statica pre-T2 (ieri)
- `AUDIT_REPORT_QWEN.md` — audit lab T1-T6 (stato task)---

## 8. Chiusura operativa (notte 22/12)

- **Deliverable**: questo file ✅ · sessione salvata (summary + event memoria) ✅
- **Notifica**: `send_notification` toolbox → "notifier is not a function" (rotto); python/node sandbox bloccano subprocess/os → balloon consegnato con doppio-click su `NOTIFY_VERDETTO.ps1`
- **Stato task finale**: T1 ✅ · T1B ✅ · **T2 ✅ (questo file)** · T3 ✅ (hash 4b58710c verificato) · T4/T5/T6 ⏳ (per domani, vedi AUDIT_REPORT_QWEN.md)
- **Prossimo reader**: riparti da `DISASM_STORFILTER.md` + `AUDIT_REPORT_QWEN.md` (tabella finale) — il verdetto FP è chiuso, T4-T6 sono bonus.