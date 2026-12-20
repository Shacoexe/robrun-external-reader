# 🎯 PROGETTO "ROB RUN" — Contesto Operativo (QWEN.md / CLAUDE.md)

> Contesto di progetto per agent CLI. Aggiornato: 20/12/2026 16:15 (fine sessione 2 — DUMP COMPLETATO).
> Handoff originale completo: `C:\Users\Public\ROBRUN_HANDOFF.md`.

---

## MISSIONE

Sviluppo effettivo di un cheat per **ROB RUN** (Kefir Games, Steam appid 4262460):
reverse engineering IL2CPP, hooking nativi, bypass EAC-EOS. Priorità assoluta: **zero ban**
(HWID ban attivo da Kefir: 200k+ ban confermati).

**Strategia anti-ban:**
- **L0**: account smurf (F2P) + macchina di test dedicata
- **L1**: spoofer validato dai provider già attivi su ROB RUN (da RE-analizzare)
- **L2**: external-first (lettura via driver, no injection); internal manual-map solo se serve aimbot

**Divisione ruoli:**
- **Qwen Code CLI (qui, modello locale qwen4-35b-a3b-uncensored via LM Studio)**: shell, build, grep, codice
- **Chat LM Studio toolbox**: strategia, web/GitHub research, analisi, memoria
- **Utente**: installazioni, test live, feedback

---

## ✅ COMPLETATO (sessione 2, 20/12/2026)

1. Handoff + setup toolbox ripristinati
2. Il2CppDumper v6.7.46 → crash `not a supported version[39]` → **diagnosi**: metadata v39 (Unity 6.x), header magic `0xFA6C0FAF` @0x00, version @0x04, NON cifrata
3. Trovata **PR #934** (fork `Kyouzo/Il2CppDumper`) con supporto v39 → clonata in `C:\Users\norum\robrun\Il2CppDumper-v39`
4. Build con .NET 11 SDK (csproj multi-target net6/net8 → serve `-f net8.0` al publish; Qwen Code l'ha auto-risolto)
5. Config dumper: `RequireAnyKey: false` per modalità non-interattiva
6. 🎉 **DUMP GENERATO**: `dump.cs` = **74.377.281 byte, 34.717 classi** (+ il2cpp.h, script.json, stringliteral.json, DummyDll\) in `Il2CppDumper-v39\build\`, copia in `C:\Users\norum\robrun\dump\dump.cs`
7. Analisi classi da Qwen Code → `dump\ANALISI_CLASSI.md` (+ verifica incrociata toolbox)
8. Setup Qwen Code: provider custom OpenAI-compat `http://localhost:1234/v1`, model `qwen4-35b-a3b-uncensored`, context 65536, wireApi chat-completions

## 🔑 FINDINGS CHIAVE (verificati su dump.cs)

**HealthModel** (`Models.Models.Health`, TypeDef 3946):
- Campi: `_health IPrimitiveData<int>` @0x10, `_isDead` @0x18, `_maxAmount` @0x20, `_criticalHealth` @0x24
- `Damage(int)` RVA **0x41DF370**, `Heal` 0x41DF420, `SetHealth` 0x41DF4E0 (tutti metodi REALI, hookabili)

**FireModel** (`Models.Models.Fire`, TypeDef 3967):
- `_isFiring` @0x10, `_shotEndTs` @0x18
- `Start` **0x4213A20**, `Stop` **0x4213A70** (reali), get_IsInProcess 0x4213AC0

**BattleCharacterModel** (`Models.Models.BattleCharacter`, TypeDef 4336) — layout:
```
0x38 Id(EntityId)   0x58 Transform        0x60 ReplicatedTransform
0xA8 MoveInput      0xB8 Velocity         0xC0 FireModel
0xF0 IsDead         0xF8 ShotArgsModel    0x100 ShotResultModel
0x108 ShotInterp    0x110 DamageImmune⭐  0x120 HitBoxAccess  0x128 HitBoxId
0x148 IsSprinting   0x150 Weapon(IWeapon) 0x158 WeaponReload  0x180 CharacterSpeedModel
```

**Bootstrap chain**: BattleConnectionModel+0x30 EntityId → WorldModel+0x38 → WorldEntitiesModel+0x18 → match Id

**⚠️ Attenzione hook**: molti getter [CompilerGenerated] **condividono RVA** (bodies fusi) → hook target solo i metodi "reali" (Damage, Start/Stop, Advance...).

**v39 (per RE futuro)**: GOM traversal runtime cambiata (issue #924); indici ushort; reverse P/Invoke table rimossa.

## 🎯 PIANO D'ATTACCO (fasi)

- **Fase A — External reader (zero ban risk, read-only)**: bootstrap chain → entity list → ESP (Transform), health (doppia indirezione IPrimitiveData), IsDead, _isFiring, DamageImmune. Verifica live su smurf.
- **Fase B — Validazione Damage chokepoint**: cella `_health` prima/dopo colpo in combate reale.
- **Fase C — Internal (solo se serve)**: hook `HealthModel.Damage` (god-mode) + `FireModel.Start/Stop` (no-recoil) via manual-map loader + MinHook, overlay D3D12.

## ⏳ TASK AL RIPRESA (in ordine)

1. ~~ANALISI_CLASSI.md~~ ✅ rigenerato sessione 3 (toolbox)
2. ~~Follow-up dump (a/b/c)~~ ✅ sessione 3 → `dump\STRUCTS.h` + `dump\ANALISI_CLASSI.md`:
   - HealthModel sta in **BattleCharacterPrivateModel+0x1B0** (TID 4325), NON in BattleCharacterModel
   - BasePrimitiveData<T>: quirk v39 field a 0x0 → _value atteso **0x18** (⚠ confermare Ghidra)
   - Root: GameModels static (getter RVA 0x40BDFD0) / Game+0xE0 → GameModel+0x10 → BattleModel+0x18/+0x90
   - ⚠ Holder WorldModel = DI, TODO Ghidra
3. **Ghidra headless** su GameAssembly.dll: (a) disasm GameModels.get_References → static slot; (b) BasePrimitiveData<int>.get_Value → _value offset; (c) holder WorldModel; (d) consumer MoveInput
4. RE EAC-EOS (.sys/.exe + start_protected_game.exe) e RE provider cheat (spoofer)
5. Scaffale C++ external reader (catena STRUCTS.h) → test live smurf

> ⚠ Toolbox: `grep_files` SALTA dump.cs 74MB silenziosamente → usare sandbox JS fs o rg da shell.

## 📋 REGOLE OPERATIVE

1. Mai lanciare il gioco col cheat attivo prima di L0 (smurf pronto) — dump è file-based (sicuro), injection no
2. Update gioco su Steam → **re-dump** (build EA caldissima, offset cambiano)
3. Working dir agent: `C:\Users\norum\robrun\` — tooling qui
4. dump.cs 74MB → **solo grep/rg mirato**, mai aprire per intero
5. PowerShell: `.\exe` per exe locali; `curl.exe` non `curl`
6. EasyAntiCheat_EOS di sistema (`C:\Program Files (x86)\`) = condiviso con Fortnite → **non toccare**
7. Approval Qwen Code: allowlist per-comando scope "in this project"

## 🗺️ INFRASTRUTTURA LOCALE

| Componente | Dettaglio |
|------------|-----------|
| Launcher | `C:\Users\norum\robrun\ROBRUN.bat` (avvia server LMS se spento + Qwen Code) |
| LM Studio server | `http://localhost:1234/v1`, JIT load, ctx 241152, slot unico (toolbox+CLI si accodano) |
| Modello | `qwen4-35b-a3b-uncensored` (Qwen4-35B-A3B MoE, IQ4_XS, AtomicChat GGUF) ~470 t/s prompt, ~39 t/s gen |
| Qwen Code | v0.30.8, settings in `C:\Users\norum\.qwen\settings.json`, default approval mode |
| Dumper v39 | `C:\Users\norum\robrun\Il2CppDumper-v39\build\Il2CppDumper.exe` |
| Dump | `C:\Users\norum\robrun\dump\dump.cs` (+ build\ ha il2cpp.h, script.json, stringliteral.json, DummyDll\) |
| Dumper vecchio | `C:\Users\norum\Downloads\IL2CPP\` (v6.7.46, max v31) |

## 📌 RISORSE
- Handoff completo: `C:\Users\Public\ROBRUN_HANDOFF.md`
- Scan HWID: `C:\Users\Public\robrun_hwcheck.ps1`, `hw_out_utf8.txt`
- PR v39: https://github.com/Perfare/Il2CppDumper/pull/934 (diff: `.../934.diff`)
- Issue GOM v39: https://github.com/Perfare/Il2CppDumper/issues/924
- Game: `D:\SteamLibrary\steamapps\common\Rob Run\`