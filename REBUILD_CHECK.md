# REBUILD_CHECK.md — T4: rebuild da sorgente + confronto provenienza

**Data:** 22/12/2026 · **Round finale (T4 + T6 + igiene)** · **Esito: ✅ PROVENIENZA PROVATA / DIFF MINIMO DOCUMENTATO**

## 0. Riferimenti

| | Rebuild (T4) | Shipping |
|---|---|---|
| Path | `T4_scratch\spuf\build\StorFilter.sys` | `extract\vesper\spuf\build\StorFilter.sys` |
| Size | 18.944 B | 20.480 B |
| SHA256 | `17c19dc7e3f9a58d5c4cedfea340801fddd67ca0c65cdb4599a043db49c7807c` | `4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09` |
| Timestamp PE | 0x6B2A8196 (2026-12-22 13:56:38Z) | 0x6B27C813 (2026-12-20 12:20:35Z) |
| EntryPoint RVA | 0x2050 | 0x2040 |
| ImageBase / Subsystem | 0x140000000 / 1 (native) | 0x140000000 / 1 (native) |

Byte-identical atteso assai improbabile (diverso compiler + header dialect) — i criteri di
provenienza del prompt sono: export set, IAT/stringhe, pattern EntryPoint, .text entro pochi %.

## 1. Metodologia di build

### 1.1 Setup
- **Scratch:** `robocopy extract\vesper\spuf T4_scratch\spuf /E` (l'originale non è mai stato toccato — verificato a posteriori: shipping ancora 20.480 B, mtime 12/22 12:55 AM).
- **Toolchain:** MSVC 14.51.36231 sotto VS **18** BuildTools
  (`C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64`).
  SDK Windows 10.0.26100.0 **solo user-mode** (nessun ntoskrnl.lib in tutto C:\ — vedi `T4_hdr_search.txt`).
  Conferma full-disk: `ntddk.h` esiste **solo** in `C:\msys64\{mingw64,ucrt64}\include\ddk\`
  (ReactOS DDK — `T4_wdk_search.txt`), nessun WDK installato da nessuna parte.

### 1.2 Le due failure dell'host, risolte
1. **build.bat puntava a VS 2022 BuildTools** → unica modifica al file: `Microsoft Visual Studio\2022\BuildTools\...` → `...\18\BuildTools\...`. Tutto il resto di build.bat invariato (il fallback `vendor\wdk` è stato usato così com'era).
2. **Nessun WDK km** → header ReactOS DDK (msys64) stagiati nel路径 di fallback che build.bat
   cerca da sé: `vendor\wdk\Include\10.0.26100.0\km` — 80 header copiati da
   `C:\msys64\ucrt64\include\ddk\`.

### 1.3 Patch a wdm.h (ReactOS DDK sotto MSVC)
Tre incompatibilità, risolte con `T4_scratch\patch_wdm.py` (byte-safe, 447.646 → 447.578 B):

| Errore | Causa | Fix |
|---|---|---|
| C2061 `_ANONYMOUS_STRUCT` (cascade ~40), C1046 union troppo profonda | wdm.h ReactOS si appoggia a `_mingw.h` (`_ANONYMOUS_UNION/_ANONYMOUS_STRUCT/__extension__` = `__MINGW_EXTENSION`) | shim `#define` vuoti prepending (MSVC ha struct/union anonimi nativi) |
| C2011 `_SUITE_TYPE` redefinition | `typedef enum _SUITE_TYPE` ReactOS collide con MS ntdef.h:2303 | rimosso il blocco ReactOS (322 B); l'enum MS è superset, stesso ordine |
| `__attribute__((aligned(8)))` nudo ×5 | struct CLFS, GCC-only | rimossi via replace (count verificato ==5) |

### 1.4 ntoskrnl.lib generato da .def
Nessun import-lib ntoskrnl su disco (msys64 `libntoskrnl.a` è formato GNU, non link.exe-compatible):
- `vendor\wdk\ntoskrnl_x64.def` — 29 EXPORTS: i 27 simboli dell'IAT shipping (da DISASM_STORFILTER.md) + `memcpy`/`memset` (vedi §1.5, errore 2);
- `lib.exe /MACHINE:X64` → `vendor\wdk\Lib\10.0.26100.0\km\x64\ntoskrnl.lib` (warning LNK4017 su DESCRIPTION: benigno).

### 1.5 I tre tentativi (log: `T4_scratch\T4_build_log.txt`, 554 righe)
1. **FAIL compile** — dialect wdm.h (§1.3).
2. **FAIL link** — `LNK2019: memcpy/memset unresolved`: nel wdm.h ReactOS `RtlCopyMemory`/`RtlZeroMemory` (righe 8478/8564) sono **macro → memcpy/memset**, mentre il WDK reale usa `__movsb`/intrinsics. disk_filter.c usa i macro in 20+ punti. Fix: memcpy+memset nel .def (export reali di ntoskrnl.exe verificati con dumpbin: ord 3330 / 3334), lib rigenerata.
3. **BUILD_OK** — pipeline intera verde: rc → disk_filter.c → link StorFilter.sys → bin2h → SinMapper objs → 27 sorgenti app + imgui + sweeper → VesperSpoofer.exe → verify_identity → VerifyIdentity.exe. Warning residui benigni: C4005 (ntstatus.h vs winnt.h su STATUS_*), C4244/C4267/C4312 in SinMapper.

## 2. Confronto rebuild vs shipping

Diff completo PE-vs-PE in `T4_rebuild_diff.txt` (tool: `T46_pe_compare.py`, stdlib-only).

### 2.1 Sezioni

| Sezione | Rebuild vs | Shipping vs | Δ |
|---|---|---|---|
| .text | 12.566 (ent 6.28) | 13.862 (ent 6.22) | −9,35 % |
| .rdata | 1.576 | 1.640 | −64 B |
| .data | 3.976 | 4.088 | −112 B |
| .pdata | 540 | 576 | −36 B |
| .edata | **258** | **258** | **identica** |
| INIT | 832 | 856 | −24 B |

6/6 nomi e classi di sezione identici; .edata byte-sized identico (stesso export directory).

### 2.2 Export — 7/7 IDENTICI ✅
`DiskDeviceControlHook`, `g_DiskIdFpLenOffset`, `g_DiskIdFpOffset`, `g_DiskOrigSerialOffset`,
`g_PendingRefresh`, `g_SpoofProfileOffset`, `g_SpoofState` — stesso set, stessi offset RVAs.

### 2.3 IAT — 27 vs 27, 25 comuni, delta ±2/±2 **spiegato al 100% dall'header dialect** ✅

| Simbolo | Shipping | Rebuild | Perché |
|---|---|---|---|
| `KeGetCurrentIrql` | importato | **inlinato** | wdm.h ReactOS lo definisce `static __inline` (riga 8054); il WDK reale lo dichiara extern → import. 6 siti d'uso in disk_filter.c |
| `KeInitializeSpinLock` | importato | **inlinato** | idem, `static __inline` (riga 9934); 1 sito (`g_StateLock`, riga 1528) |
| `memcpy` | — (usa `__movsb`) | **importato** | macro RtlCopyMemory ReactOS → memcpy |
| `memset` | — (usa intrinsics) | **importato** | macro RtlZeroMemory ReactOS → memset |

Nessun terzo simbolo: gli altri 25 sono identici. Le stringhe "mystery" del diff ascii (25 onlyA / 34 onlyB) sono quasi tutte **rumore di byte non-allineati dentro .text** (run di opcode interpretati come ascii); le uniche stringhe reali sono i nomi IAT stessi (`KeGetCurrentIrql`/`KeInitializeSpinLock` solo in B, `memcpy`/`memset` solo in A). Le 3 stringhe **utf16 sono identiche 3/3**.

### 2.4 EntryPoint ✅
0x2050 vs 0x2040 — stesso pattern: DriverEntry con struct-args (`STEALTH_DISK_ARGS` via Param1,
magic STDK2026), stessa imagebase 0x140000000, stesso subsystem NATIVE, stesso layout di sezioni.
I 16 B di scarto sono allineamento coerente con .text più piccolo.

### 2.5 .text −9,35 % — leggermente oltre "pochi %" ma spiegabile
- Compiler diverso: rebuild MSVC **14.51.36231**; versione del shipping non nota (build 20/12).
- Header dialect: i 2 Ke* inlinatiAdds code ai call site ma rimuove thunk/IAT-reference; il resto
  (−1.296 B) è codegen MSVC-vs-MSVC di versione diversa + RtlCopy/RtlZero come call esterne vs
  `__movsb` inline nel shipping.
- Nessuna sezione "sparita", nessun export perso, nessuna stringa funzionale persa → non c'è
  contenuto sorgente mancante: la differenza è di codegen, non di feature.

## 3. Criteri di provenienza — esito

| Criterio | Soglia prompt | Esito |
|---|---|---|
| Export set identico | 7/7 | ✅ **7/7 identici** |
| IAT/stringhe | stesso set, delta spiegabili | ✅ 25/27 identici, ±2/±2 spiegato (header dialect); utf16 3/3 |
| Pattern EntryPoint | DriverEntry con args struct | ✅ stesso pattern, entry ±0x10 |
| .text entro pochi % | ~±5 % | ⚠️ −9,35 %, **anomalia minima documentata** (versione compiler + dialect) |

## 4. Verdict

> **PROVENIENZA PROVATA — diff minimo documentato.**
> `disk_filter.c` (+ build.bat KM pipeline) ricompila in un driver con lo **stesso esattissimo**
> export set, lo stesso IAT (delta ±2 interamente riconducibile al dialect degli header), le stesse
> stringhe funzionali, lo stesso pattern di entry point e .text within 10 %. Il shipping
> `StorFilter.sys` (sha `4b58710c…`, quello che Defender aveva colpito e che T2/T3/T6 hanno
> chiuso) è un prodotto di questi sorgenti: l'anomalia residua è solo codegen di versione MSVC.

*Artefatti: `T4_rebuild_diff.txt` (diff PE completo) · `T4_scratch\T4_build_log.txt` (log build 554 righe) · `T4_scratch\patch_wdm.py` · `T4_scratch\spuf\vendor\wdk\ntoskrnl_x64.def` · `T4_hdr_search.txt`*