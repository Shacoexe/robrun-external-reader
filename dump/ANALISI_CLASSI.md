# 📊 ANALISI CLASSI — ROB RUN (da dump.cs, sessione 3 toolbox)

> Rigenerato 20/12/2026 (l'originale di Qwen Code non era in `dump\`).
> Sorgente: `dump.cs` 74.377.281 byte, 34.717 classi — Il2CppDumper fork v39 (PR #934).
> Struct C++ generate: `dump\STRUCTS.h`.

---

## 🔗 CATENA BOOTSTRAP COMPLETA (verificata campo per campo)

```
GameModels (STATIC class, TID 3335)
 ├─ static References           slot 0x0   (getter RVA 0x40BDFD0)
 └─ static ComputedReferences   slot 0x8
        ↓ (ROOT — come si raggiunge l'istanza Game: TODO Ghidra/live;
 │          GameModels è DI/config, GameModel live è tenuto da classe Game)
 Game (TID 27672)
 └─ Game+0xE0 → GameModel (TID 27673, IDevelopGameModel)
     └─ GameModel+0x10 → BattleModel (TID 5556)
         ├─ BattleModel+0x18 → BattleConnectionModel (TID 4313)
         │    └─ +0x30 _entityId (IPrimitiveData<int>) = EntityId locale
         ├─ BattleModel+0x90 → IBattleEntitiesModel
         └─ WorldModel (TID 3349) [holder TODO — non è field privato da nessuna parte,
              iniezione DI/property → da trovare in Ghidra]
             └─ WorldModel+0x38 → WorldEntitiesModel (TID 3364)
                 └─ +0x18 Dictionary<int, BattleCharacterModel> _battleCharacters ⭐
```

## 🎯 LAYOUT CHAR ATOMICI (verificati)

### HealthModel (TID 3946) — DOVE: `BattleCharacterPrivateModel+0x1B0` (TID 4325, via BattleCharacterModel+0x10)
| Offset | Campo | Tipo |
|--------|-------|------|
| 0x10 | `_health` | IPrimitiveData<int>* |
| 0x18 | `_isDead` | IPrimitiveModel<bool>* |
| 0x20 | `_maxAmount` | int |
| 0x24 | `_criticalHealth` | int |

Metodi REALI (hookabili): `Damage` **0x41DF370** · `Heal` 0x41DF420 · `SetHealth` 0x41DF4E0
Getter: get_Amount 0x41DF540, get_IsCriticalHealth 0x41DF590, get_IsDead 0x41DF5E0, get_Ratio 0x41DF680, get_MaxAmount 0x747C20 (⚠ fuso col backing ShotTimeOffset)

### FireModel (TID 3967) — BattleCharacterModel+0xC0
| Offset | Campo |
|--------|-------|
| 0x10 | `_isFiring` IPrimitiveData<bool>* |
| 0x18 | `_shotEndTs` IPrimitiveData<long>* |
| 0x20/0x24 | backing ShotTimeOffset/SimulatedTimeOffset |

Metodi REALI: `Start` **0x4213A20** · `Stop` **0x4213A70** · get_IsInProcess 0x4213AC0

### IPrimitiveData<T> → BasePrimitiveData<T> (TID 32132/32133/32134)
- Interfaccia: solo `Value {get;set;}` (slot 0/1)
- **⚠ Quirk dumper v39**: tutti i field di BasePrimitiveData riportati a 0x0 (generici fully-shared)
- Layout atteso: klass 0x0, monitor 0x8, `_serializer` 0x10, **`_value` 0x18**, `_changed` 0x20
- → **da confermare** in Ghidra su `BasePrimitiveData<int>` get_Value o live-scan
- Ctor BasePrimitiveData<int> RVA: 0x7088B0 (ista nel blocco GenericInstMethod)

### BattleCharacterModel (TID 4336) — 105 field, 0x10..0x350
Highlights: Id 0x38 · Transform 0x58 · MoveInput 0xA8 · Velocity 0xB8 · **FireModel 0xC0** · IsDead 0xF0 · **DamageImmune 0x110⭐** · HitBoxAccess 0x120 · IsSprinting 0x148 · Weapon 0x150 · WeaponReload 0x158 · InVehicle 0x1D0 · **Role 0x210** (robber/cop) · CharacterSpeed 0x180 · Knockout 0x2A0 · Revival 0x2A8

### BattleConnectionModel (TID 4313)
_sessionGuid 0x10 · _host 0x18 · _port 0x20 · _token 0x28 · **_entityId 0x30**

### BattleModel (TID 5556)
_battleRoomModel 0x10 · **_battleConnectionModel 0x18** · Time 0x38 · PlayerMovementInput 0x48 · BattleEntitiesModel 0x90 · input singoli: Jump 0x108, Shot 0x110, Crouch 0x100, Sprint 0xE8

### WorldEntitiesModel (TID 3364) — 130+ dictionary
_notSpawnedBattleCharacters 0x10 · **_battleCharacters 0x18** · _containers 0x20 · _vehicles 0x58 · _cars 0x60 · _helicopters 0x68 · _doors 0x48 · _grenades 0x1A0 · _bots 0x318

### WorldModel (TID 3349)
PhysicsScene 0x28 · BattleDataCollections 0x30 · **WorldEntitiesModel 0x38** · PhysicsBodies 0x40 · Teleport 0x48 · Vehicles 0x60 · RaycastModel 0x78

## ⚠ GOTCHA
1. **Getter [CompilerGenerated] fusi**: RVAs condivisi (es. get_MaxAmount 0x747C20 = anche FireModel.get_ShotTimeOffset) → hookare SOLO metodi reali
2. **dump.cs 74MB**: grep_files del toolbox lo SALTA silenziosamente (>size cap) → usare sandbox JS fs o rg da shell
3. **script.json = 230MB flat**: chiavi ScriptMethod/ScriptString/ScriptMetadata/ScriptMetadataMethod/Addresses; Address = 0x180000000+RVA (decimale)
4. **Re-dump** a ogni update Steam (build EA caldissima, GameAssembly mod. 18/12)

## ⏭ APERTI (passano da Ghidra/live)
- [ ] Holder di WorldModel (chi lo istanzia/tiene? non è field privato → DI container o property chain)
- [ ] Root runtime: come risolvere GameModels static slot (Ghidra su get_References 0x40BDFD0 → `mov rax,[rip+X]`) oppure via il2cpp API/scan
- [ ] Confermare offset `_value` = 0x18 in BasePrimitiveData<T>
- [ ] Dictionary<int,T> di ROB RUN: layout .NET standard o custom? (verificare namespace in dump.cs)
- [ ] Consumer di MoveInput (motore movimento) — Ghidra su GameAssembly.dll
- [ ] RE EAC-EOS + provider cheat (spoofer)

## 🗂 ARTIFACTS
| File | Contenuto |
|------|-----------|
| `dump\STRUCTS.h` | struct C++ con tutti gli offset verificati |
| `dump\dump.cs` | dump completo 74MB |
| `dump\_extract1..7.txt` | estratti grezzi classi (temp, cancellabili) |
| `Il2CppDumper-v39\build\` | il2cpp.h, script.json, stringliteral.json, DummyDll\ |
