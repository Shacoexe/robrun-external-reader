# BLOB_REGEN_CHECK.md — T6: rigenerazione driver dal blob + catena blob→PE

**Data:** 22/12/2026 · **Round finale (T4 + T6 + igiene)** · **Esito: ✅ CATENA SPIEGATA — delta tutti riconducibili ai sorgenti**

## 0. Run di estrazione

`extract_spoofer_driver.py` eseguito sul blob vecchio (`driver_blob.h`) →
`T6_work\build\VesperSpoofer.sys`:

| | VesperSpoofer.sys (blob vecchio, estratto) | StorFilter.sys (shipping, nuovo) |
|---|---|---|
| Size | 16.776 B | 20.480 B |
| SHA256 | `d571653235def3f467173f7a521ee9cf6df2708b0ac9ac4113241ee21c0c37ac` | `4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09` |
| Timestamp PE | 0x6B122742 (2026-12-04 02:36:50Z) | 0x6B27C813 (2026-12-20 12:20:35Z) |
| EntryPoint | 0x7000 | 0x2040 |
| Export | **0** | 7 |
| Import ntoskrnl | 27 (device/symlink/registry/DPC) | 27 (hook/mapper/IRP/event) |
| Sezioni | .text 9.470 · .rdata 1.916 · .data 800 · .pdata 456 · INIT 966 · **.reloc 36** | .text 13.862 · .rdata 1.640 · .data 4.088 · .pdata 576 · INIT 856 · **.edata 258** |
| Stringhe | 95 ascii / **14 utf16** | 100 ascii / 3 utf16 |

Diff PE completo: `T6_pe_diff.txt` (A=shipping, B=blob vecchio).

## 1. I due driver sono due ARCHITETTURE diverse (entrambe legittime)

### B — `driver_blob.h` (vecchio) → VesperSpoofer.sys: filter driver standalone
Carico classicamente (ha **.reloc**, entry 0x7000 in INIT-high, 0 export):
- `IoCreateDriver` + `IoCreateDevice` + `IoAttachDeviceToDeviceStack` + `IoCreateSymbolicLink`
  (`\Device\NyxoriaFilter` / `\DosDevices\NyxoriaFilter`);
- identity spoof **via registry**: legge `\Registry\Machine\HARDWARE\DESCRIPTION\System\BIOS`
  (BaseBoardSerialNumber, ChassisSerialNumber, SystemSerialNumber),
  `SOFTWARE\Microsoft\Cryptography` (MachineGuid), `CurrentVersion` (ProductId) con
  `ZwOpenKey`/`ZwSetValueKey` + `RtlAnsiCharToUnicodeChar`;
- dispatch IRP classico (`IofCallDriver`, `IoDetachDevice`, spinlock a DPC level).

### A — `disk_filter.c` (nuovo) → StorFilter.sys: variante manual-mapper / hook
Caricato dal mapper (sin_bridge, `STEALTH_DISK_ARGS` via Param1, magic STDK2026 — niente .reloc,
ha **.edata** con 7 export perché il mapper risolve gli offset):
- **dispatch-table hook** via `InterlockedExchangePointer` su `IoFileObjectType`
  (`DiskDeviceControlHook` dllexport, offset globali `g_Disk*Offset`/`g_Spoof*Offset`/`g_PendingRefresh`);
- `MmGetSystemRoutineAddress` per risolvere **MmCopyVirtualMemory** per nome (+ `MmIsAddressValid`,
  `MmHighestUserAddress`) — cross-process read dei serial senza import diretto;
- IRP work-queue + eventi (`ExQueueWorkItem`, `IoAllocateIrp`/`IoFreeIrp`, `KeInitializeEvent`,
  `KeSetEvent`, `KeWaitForSingleObject`), `__C_specific_handler` (SEH sotto `/GS-`);
- spoof profile refresh (`g_PendingRefresh`, `g_SpoofProfileOffset`), utf16 minimal:
  `MmCopyVirtualMemory`, `\??\PhysicalDrive`, `\disk`.

## 2. Delta A→B: tutto spiegabile dai sorgenti

| Delta | Misura | Spiegazione |
|---|---|---|
| .text | 13.862 → 9.470 (**−4.392** sul vecchio) | il nuovo aggiunge hook dispatch + IRP queue/eventi + resolver MmGetSystemRoutineAddress + copy cross-process + profile refresh; il vecchio è solo AddDevice/DispatchPnP + read registry |
| .data | 4.088 → 800 (−3.288) | il nuovo ha il globals store del profilo spoof + tabella offset esportata; il vecchio quasi nessuno stato |
| .rdata | 1.640 → 1.916 (+276) | il vecchio ha 14 stringhe utf16 (path registry, device/symlink Nyxoria, `PhysicalDrive%lu`, nomi serial) vs 3 del nuovo |
| .edata 258 | solo A | 7 export per il mapper — assenti nel vecchio (0 export) |
| .reloc 36 | solo B | driver standard-load — il nuovo è position-resolved dal mapper |
| IAT | 14 comuni, ±13/±13 | onlyA = mapper/IRP/event (ExQueueWorkItem, IoAllocateIrp, Ke*Event, Mm*, __C_specific_handler…); onlyB = device/symlink/DPC/registry (IoCreateDevice, IoAttachDeviceToDeviceStack, IoCreateSymbolicLink, ZwOpenKey, ZwSetValueKey, RtlAnsiCharToUnicodeChar…) — esattamente le due feature-set |
| utf16 | 3 vs 14, common=0 | `\??\PhysicalDrive` (A) è prefisso di `\??\PhysicalDrive%lu` (B): relate, non duplicate |
| ascii | common=38 | i "solo" sono nomi IAT/export + rumore di opcode; nel vecchio spicca `261204012429Z` = timestamp di build embeddato (26-12-04 01:24:29Z, coerente col PE ts 02:36:50Z) |

**Nessun delta orfano**: ogni differenza di sezione/export/IAT/stringa mappa su una feature
differente dei sorgenti. ✅

## 3. Catena blob → PE documentata

```
VECCHIO                                NUOVO
driver_blob.h ──extract_spoofer──►     disk_filter.c ──build.bat(KM)──► StorFilter.sys
  VesperSpoofer.sys 16.776 B             20.480 B sha 4b58710c…  ──bin2h──►  driver_blob_gen.h
  ts 12/04, entry 0x7000, 0 exp                                              (blob nuovo)
  filter standalone NyxoriaFilter                                             │
                                                                              ▼ extract/decode
                                                              StorFilter.sys 20.480 B
                                                              sha 4b58710c…a3ee09  ✅ BYTE-EXACT
                                                              = shipping (verificato in
                                                              decode precedente: ri-decodifica
                                                              del blob nuovo produce esattamente
                                                              il file shipping)
```

- **Prova di losslessness dello script**: lo stesso `extract_spoofer_driver.py` applied al blob
  nuovo ridecodifica i 20.480 B con sha `4b58710c…` identica al shipping → il tool è lossless,
  quindi l'estrazione del blob vecchio (16.776 B) è affidabile allo stesso modo.
- **Coerenza cronologica**: blob vecchio ts 04/12 → shipping nuovo ts 20/12; il vecchio blob
  dentro `driver_blob.h` è la revisione NyxoriaFilter pre-hook, il nuovo dentro
  `driver_blob_gen.h` è la revisione StorFilter post-hook — stessa famiglia, due generazioni.

## 4. Verdict

> **CATENA SPIEGATA.** `driver_blob.h` (vecchio) → VesperSpoofer.sys è un filter driver
> standalone NyxoriaFilter (registry-identity, 0 export, .reloc); `disk_filter.c` →
> StorFilter.sys è la variante manual-mapper a 7 export con dispatch-hook e
> MmCopyVirtualMemory-by-name. I +4.392 B di .text e tutti gli altri delta sono attribuiti
> feature-per-feature ai sorgenti; il blob nuovo ri-decodifica byte-exact nel shipping
> `4b58710c…`. Nessuna anomalia.

*Artefatti: `T6_pe_diff.txt` (diff PE completo) · `T6_work\build\VesperSpoofer.sys` (estratto) · `extract_spoofer_driver.py`*