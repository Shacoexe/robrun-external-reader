# T11B — VERDETTO SMI (live 22/12/2026 ~19:45-20:30) — canale SystemModuleInformation

> Follow-up sera di NIGHT_REPORT4 Fase 1. Live test su gioco reale (PID 15420,
> in match) + 3 round di probe PowerShell (tools/smi_probe{,2,3}.ps1, output
> *_out.txt) con P/Invoke NtQuerySystemInformation diretto.

## ESPLOITAZIONE

1. **Reader live (live_test5.txt)**: `[open] L1 VINCE` + PEB OK ma
   `RPM err=5` su pagina MEM_COMMIT → **T10 confermato live** (EAC nega
   VM_READ per-pid all'handle, non è un problema di handle).
   `[smi] header implausibile: Count=75052` → il parse T11 leggeva
   `ULONG Count @ 0x0` della classe 12 — valore impossible → probeEmpirico.

2. **Classe 11 SystemModuleInformation — LAYOUT CRAKKATO**:
   - status=0 in user-mode, Count≈226 → **EAC NON filtra la classe 11**
   - header: `ULONG Count @ 0x0` (+4 pad), **entries @ +0x8, stride 0x128**
   - entry x64: `+0x00 Section | +0x08 MappedBase | +0x10 ImageBase |
     +0x18 ImageSize | +0x1C Flags | +0x20 LoadOrder/InitOrder/LoadCount |
     +0x28 FullPathName[256] ANSI inline`
   - contenuto: **SOLO moduli kernel/driver** (ntoskrnl, hal, kd, cng, CLFS,
     tm, … NDProxy, AgileVpn, rasl2tp). Zero DLL utente: 'ntdll' 0 hit,
     'GameAssembly' 0 hit, 'SteamLibrary' 0 hit.
   - **ultima entry = `EasyAntiCheat_EOS.sys` base=0xfffff804B43E0000
     size=0x02E32000** (caricata per ultima)
   - ⇒ la 11 è PsLoadedModuleList: GameAssembly.dll (immagine utente di un
     processo) **non puòerci mai stare** — semantica, non EAC.

3. **Classe 12 (speculata "SystemModuleInformationEx" in T11) — OPAQUE**:
   - status=0, count **fluttuante tra run** (59974 → 79151 → 58228)
   - `(retLen − 8) / 48 = count` esatto → header u64 count, **entries stride
     0x30** @ +0x8
   - entry: `+0x00 puntatore kernel pool (0xFFFFF804…, sequenziali)`,
     `+0x08 = 1`, resto zero/piccoli; **zero stringhe** (nessun '.dll'/'.sys'
     ASCII né UTF-16 nel buffer), **zero match PID 15420** a NESSUN offset
     u32 allineato (0x08…0x24 testati, 0 hit); ~3900 u64 user-range nel
     buffer ma senza nomi accostabili
   - ⇒ i valori 0x77/0x5e1a@+0x1C dei primi 12 entry (kernel-only, base=0)
     NON sono PID verificabili. La spec T11 (stride 0x22C, PID@0x20,
     name@0x2C) è **falsa** — era speculazione non verificata.

## VERDETTO

| Superficie base GameAssembly.dll | User-mode | Esito |
|---|---|---|
| SystemModuleInformation (11) | ✅ query OK | ❌ kernel-only per semantica |
| Classe 12 | ✅ query OK | ❌ descriptor senza nomi/PID |
| Toolhelp32 SNAPMODULE | ❌ err=5 | EAC |
| EnumProcessModulesEx | ❌ err=5 | EAC |
| PEB→Ldr walk via RPM | ❌ err=5 (PEB committata, VM_READ negato) | EAC |

**⇒ Nessun canale user-mode risolve la base. Il piano diventa il driver:
IOCTL 0x822 Ldr walk kernel-side (attach + PEB Ldr, nomi leggibili in
kernel) — già scritto, compilato, firmato (T12). Fase 2 = strada, non
conferma.**

Bonus RE futuro: classe 11 = mappa driver di sistema con base+size (EAC.sys
a 0xfffff804B43E0000 stasera) — gratis da user-mode.

## FIX CODICE (per Qwen, non bloccante)

- `Memory.h SmiProbeGameAssembly`: il parse classe 12 non trova mai
  GameAssembly → il probe può restare (passa in ~1ms e ricade su toolhelp),
  oppure downgrade a "diagnostica: logga count classe 11+12 e basta".
- La base la darà `DrvBase` (step −1) — già cablato.

## ARTEFATTI

- `tools/smi_probe.ps1` / `smi_probe2.ps1` / `smi_probe3.ps1` (+out.txt,
  UTF-16 per redirect PS 5.1)
- Gotcha PS 5.1: .ps1 senza BOM letti come ANSI → **ASCII puro negli script**;
  `[IntPtr]::Zero` non `IntPtr::Zero`; redirect `*>` = UTF-16LE.
- backgroundCommandManager ancora in avaria (orchestrazione via utente+file).