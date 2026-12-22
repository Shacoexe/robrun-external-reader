# ROB RUN — External Reader

External memory reader for **ROB RUN** (Kefir Games · Steam app `4262460` · Unity 6 / IL2CPP metadata **v39**), built as part of an **anti-ban-first** reverse-engineering project: everything runs outside the game process, and reads degrade gracefully from user-mode handles down to a kernel driver.

```
                     ┌────────────────────────────────────────────┐
                     │              external_reader.exe           │
                     │  base discovery → WorldModel → entities    │
                     └───────────────┬────────────────────────────┘
                                     │ ReadVirtualMemory
              ┌──────────────────────┼──────────────────────┐
              │                      │                      │
     L1: game handle          L1.5: ReadProcessMemory   L2: \\.\ROBRUN
     (ObRegisterCallbacks      (standard RPM — EAC      kernel driver,
      protected open)           filters it per-pid)     MmCopyVirtualMemory
                                                        (IOCTL 0x821/0x822)
```

## What it does

- **GameAssembly base discovery** — `CreateToolhelp32Snapshot` module walk first, preferred-base only as a loud-warning fallback (ASLR makes the fallback almost certainly wrong).
- **World model discovery** — scans the IL2CPP `References` / `ComputedReferences` pointer blobs, validates candidate objects by walking `WorldModel → WorldEntitiesModel → Dictionary` and sanity-checking the entity count and entry fields.
- **Entity enumeration** — iterates the IL2CPP dictionary (layout confirmed: buckets @`0x18`, entries @`0x20`, count @`0x24`, 16-byte stride) to list live `BattleCharacter` entities.
- **Gameplay state reads** — per entity: `Transform` position, `HealthModel` (double-indirected `IPrimitiveData<int>`, `_value` @`0x18`), `IsDead`, `FireModel._isFiring`, `DamageImmune`.
- **Per-hop read diagnostics** — every failed `ReadPtr`/`ReadVal` prints `GetLastError()` plus a `VirtualQueryEx` probe of the target address, distinguishing *bad address* (`MEM_FREE`) from *protected page* (committed, read denied) from *partial copy* — so a silently failing hop never burns a debug session without an explanation.

## Anti-ban architecture

| Layer | Idea | Status |
|-------|------|--------|
| **L0** | Dedicated smurf (F2P) account + test machine | operational |
| **L1** | Reads through a handle EAC already trusts | working |
| **L2** | Kernel driver (`MmCopyVirtualMemory`) when EAC filters `NtReadVirtualMemory` per-PID | built, test-signed |

Live-test verdict (T10): EAC-EOS intercepts `NtReadVirtualMemory` **per-PID** — the handle path works, raw RPM against the game process returns `ERROR_ACCESS_DENIED`. Hence the driver fallback, selected at runtime with `ROBRUN_DRIVER=1`.

## Usage

```bat
:: build (VS BuildTools)
MSBuild external_reader\external_reader.sln /p:Configuration=Release /p:Platform=x64

:: run — user-mode
external_reader.exe <game-pid>

:: run — driver mode (service ROBRUN loaded, test-signed)
set ROBRUN_DRIVER=1
external_reader.exe <game-pid>

:: optional overrides
set ROBRUN_BASE=0x140000000
```

Driver build: `driver\T12_DRIVER_BUILD.bat` (WDK `cl /kernel` + `link /DRIVER`), then test-sign with `driver\T12_SIGN.bat`.

## Repository layout

```
external_reader/   C++17 reader — main.cpp, Memory.h (RPM + driver client),
                   Bootstrap.h (base/world discovery), Dictionary.h, STRUCTS.h (offsets)
driver/            robrun_driver.cpp — kernel read server (MmCopyVirtualMemory),
                   build + test-sign bats
dump/              dump.cs — full Il2CppDumper output (74 MB, 34,717 classes)
docs/              ANALISI_CLASSI.md (class/offset analysis) + reports/ (RE diary,
                   night reports, live-test transcripts)
tools/             RE helpers — capstone scripts, SMI probes, dictionary thunks
scripts/           build/run/launcher bats
```

## Reverse-engineering notes

- **Bootstrap chain**: `BattleConnectionModel +0x30` (EntityId) → `WorldModel +0x38` → `WorldEntitiesModel +0x18` → match dictionary.
- **Hook-worthy methods only**: many `[CompilerGenerated]` getters share RVAs (fused bodies in metadata v39) — hook `HealthModel.Damage` (`0x41DF370`), `FireModel.Start/Stop`, etc., never the generated getters.
- **Metadata v39** (Unity 6.x): magic `0xFA6C0FAF` @`0x00`, version @`0x04`, unencrypted. Stock Il2CppDumper ≤6.7.46 rejects it; this repo's dump was produced with the v39-supporting fork ([Perfare/Il2CppDumper#934](https://github.com/Perfare/Il2CppDumper/pull/934)). Re-dump after every game update — EA builds shift offsets constantly.
- Full offset tables and per-class findings: [`docs/ANALISI_CLASSI.md`](docs/ANALISI_CLASSI.md) (Italian) and [`external_reader/STRUCTS.h`](external_reader/STRUCTS.h).

## Status

Research project, developed against ROB RUN EA (December 2026). Reader resolves the world model and enumerates entities live; driver path validated for cross-process reads. Ongoing: live entity/health verification in combat, EAC-EOS driver RE, spoofer analysis.

## Disclaimer

Reverse-engineering / research project. No launcher, no injection, no game modification — read-only by design.

## License

MIT — see [LICENSE](LICENSE).