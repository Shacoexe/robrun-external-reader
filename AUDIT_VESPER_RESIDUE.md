# AUDIT_VESPER_RESIDUE.md — Residue Vesper: vmx86.sys + tools (FASE B)
> Round 22/12/2026 ~18:45 — StorFilter.sys già chiuso T1–T6 (FP Wacatac, rebuild, blob). Qui: cosa resta del pacchetto.
> Materiale: `C:\Users\norum\re_rob\extract\vesper\spuf\` — 43 file, 927 KB.

## 1. `vmx86.sys` — IDENTIFICATO ✅
| Campo | Valore |
|---|---|
| SHA256 | `4bfb88a5ebcc36a1d7c45f5b4d51bdc44bbb42179acd023b35ee8ba87ecd9543` |
| Size / PE | 100.920 B, x64 native, subsystem 1 |
| Timestamp | 2024-06-18T12:57:22Z |
| Identità | **VMware vmx86.sys (VMI driver)** — prove dai byte: stringa `"VMX86.SYS: begin %s"`, `Vmx86_ProcessBootstrap`, `"vmmon claims %#x, must match vmx version"`, PDB `D:\build\ob\bora-24037534\bora\build\...\vmx86\phystrack.c`, `VMX_FailValid/Invalid` |
| Ruolo | **BYOVD "physmem provider"** per SinMapper: physical memory R/W via syscall |
| Come entra | `resources\resources.rc` → `102 RCDATA "../vmx86.sys"` → compilato in `build\resources.res` → caricato da `VesperSpoofer.exe` via `vdm::load_drv()` (vendor SinMapper `vdm_ctx`). **Il sorgente non lo nomina mai per filename** — per questo i grep su src sono negativi |
| Pre-flight | check HVCI/Memory Integrity (NtQuerySystemInformation class 103 + registry DeviceGuard) → errori espliciti su 0xC0000603/0xC0000428 (blocklist) e 0xC0000428 firma |
| EAC blocklist thread3? | **No** — grep `vmx86\|vmx\|vulnerable\|blocklist` su `thread3_text.txt` = **0 hit** |
| Verdetto | driver VMware legittimo usato come BYOVD — il binario "veramente pericoloso" del pacchetto è QUESTO, non StorFilter.sys (già provato FP da T1-T6) |

## 2. Catena d'uso (da `sin_mapper.cpp` 84 KB + `sin_mapper.h`)
`Mapper::Initialize()` → `vdm::load_drv()` (vmx86) → syscall page. Poi via kernel R/W:
1. **`MapDriver`** — map manuale generica (alloc indipendent pages / pool, relocate, imports, FixCookie security-cookie randomizzato, PTE rights via MiGetPteAddress con W^X, TLB flush)
2. **`MapOrUpdateStealthDisk`** — mappa/aggiorna **StorFilter.sys (disk_filter.c)** come "stealth disk": finding istanza live percorrendo la device stack `PhysicalDrive0..7` (`FindLiveDiskHookBase`, via IoGetDeviceObjectPointer + lower stack — workaround bugcheck 0x3B su 22621+), hot-update profilo spoof via export `g_SpoofState`/`g_DiskIdFpOffset`/`g_PendingRefresh`
3. **`SpoofSmbios`** — riscrittura tabella SMBIOS **fisica** (MmMapIoSpaceEx sul phys di `gEfiSystemTablePhysicalAddress`-类, rebuild completa con RNG seedato dall'UUID identity, swap puntatore+lunga in ntoskrnl con rollback)
4. **`SpoofNdisMacs`** — riscrittura MAC perm/current nei `_NDIS_IF_BLOCK` (2 pass, verifica che i byte siano davvero l'HW MAC noto prima di scrivere, fallback scan miniport list da ndis.sys su disco)
5. **`CleanMapperTraces`** — PiDDBCacheTable + `ci.dll!g_KernelHashBucketList`: **solo zero del nome**, niente unlink/free (commenti: bugcheck 0x139 arg1 0x1d su RTL_BALANCED_NODE e 0x50 in PsQueryStatisticsProcess causati dalle versioni vecchie; restart key 0x1000 per overflow AVL element)

## 3. `tools\` — cosa fa
| Tool | Funzione |
|---|---|
| `bin2h.cpp` | StorFilter.sys → `build\driver_blob_gen.h` (driver embeddato nell'exe) |
| `extract_spoofer_driver.py` | utility estrazione driver |
| `verify_identity.cpp` | compila in `VerifyIdentity.exe` (console) — coherence audit identità spoof cross-path (già noto da thread2) |
| `VesperCleaner.ps1` | cleaner residue (già noto da thread2) |

## 4. App compila dai sorgenti?
**Sì** — `build.bat` completo: toolchain detection VS2022 BuildTools/Community + SDK, rc.exe resources, cl/link `StorFilter.sys` da disk_filter.c (DRIVER/NATIVE/DriverEntry), bin2h, SinMapper objects (vendor\SinMapper: drv_image, vdm_ctx), app (main, pdb_resolver, sin_bridge, spoofer 86 KB, vendor\fav usermode: driver_client/identity/journal/mac/sentry/surfaces/tpm/traces/volume/winid/wmi, imgui DX11, sweeper registry/wmic) → **VesperSpoofer.exe** (SUBSYSTEM WINDOWS). Più VerifyIdentity.exe.
`how to use .txt` = "READ UC Menu" (riferimento al thread2).

## 5. Rete
Link: `winhttp.lib ws2_32.lib`. Consumer reali: **solo `pdb_resolver.cpp`** (WinHttpOpen/Connect HTTPS a symbol server per PDB ntoskrnl → offset KernelOffsets). Retry su errori transiente, timeout 10-30s. → **Pulito** (resolver offset, non C2). ws2_32 = dipendenza di winhttp.

## 6. Verdetto richiesto
| Campo | Valore |
|---|---|
| Audit fatto? | **fatto questo round** (T1-T6 coprivano solo StorFilter.sys) |
| Malware verdict | **pulito** — vmx86.sys = VMware legittimo come BYOVD (da identificare, fatto); tools = build/utility; rete = symbol server. Red flag "by design": physical R/W kernel + SMBIOS/MAC rewrite + trace wiping |
| Funzionalita | **plausibile da sorgente** (build self-contained, coerenza export↔disk_filter.c ok) |
| Auth/payment | **assente** — nessun gate nell'app (source completo, nessuna licenza/HWID lock lato client) |
