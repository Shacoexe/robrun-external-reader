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
         └─ WorldModel (TID 3349) [holder ✅ T4 CHIUSO — opaco al managed: 0 call-site,
              0 typed refs, 0 LE64/LE32/rip-rel → creato/detuto dal C++ nativo;
              si raggiunge SOLO via la catena Game+0xE0 qui sopra]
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
- ✅ **T3 NOTTE 20/12 — CONFIRMED via capstone**: layout klass 0x0, monitor 0x8, `_serializer` 0x10, **`_value` 0x18**, `_changed` 0x20
  - `get_Value` RVA 0x709140 = `mov eax,[rcx+0x18]; ret` · `set_Value` 0x251C3B0 = `mov [rcx+0x18],edx` + delegate Changed via [rcx+0x20]
  - Ctor BasePrimitiveData<int> RVA 0x7088B0: store +0x10 = _serializer, tail-jmp ctor base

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

## 🌳 ROOT RUNTIME — WorldModel holder + static slot (T2+T4, capstone, 21/12/2026)

### T2 — Radice static slot (FATTO, capstone su 0x40BDFD0/0x40BDF90)
- `get_References` e `get_ComputedReferences` **condividono lo STESSO static slot** in `.data`: **RVA 0x74B1DE8**
- Catena runtime: `slot = [base + 0x74B1DE8]` → `refs = [slot + 0xB8]` → References = `refs[0x0]`, ComputedReferences = `refs[0x8]`
- Lazy-init: flag byte **0x78E02B7** (References) / **0x78E02B9** (ComputedReferences); fn init condivisa RVA **0x63CC30**

### T4 — Holder di WorldModel (investigazione CHIUSA: holder opaco al managed)
`.ctor` WorldModel @ **RVA 0x412FD80** (disasm 600 insn, `tools\out_ctor_world.txt`):
- **Guardia lazy propria** a RVA **0x78E03A9** (`cmp byte ptr [rip+0x37b0617]`) — stessa famiglia dei flag T2; i 4 riferimenti rip-rel al byte sono a RVA 0x412a32c / 0x412a34d / 0x41302c0 / 0x41302d8
- Chiama `RVA_GameModels_LazyInitFn` (0x63CC30) ~30 volte, poi costruisce i sub-object e li salva in `this` a 0x10…0xA0

**Grafo di costruzione (15 thunk, mappati 1:1 sui field dichiarati):**
| Sub-object | RVA ctor | Offset WorldModel |
|------------|----------|-------------------|
| BattleDataCollections | 0x425D230 | 0x30 |
| **WorldEntitiesModel** | 0x41132B0 | **0x38** ⭐ |
| PhysicsBodiesModel | 0x4199F00 | 0x40 |
| SafeZoneWorldModel | 0x411DF50 | 0x58 |
| OwnedVehiclesModel | 0x41956E0 | 0x60 |
| RaycastModel | 0x4158B20 | 0x78 |
| SphereCastModel | 0x4141F30 | 0x80 |
| ChangeSubscribeEntityModel | 0x4227910 | 0x88 |
| BVHTree (ctor + BuildTree Slot 4) | 0x40BC560 / 0x40B9550 | interno |
| KinematicObjectObstacleSystem : IUpdateSystem | 0x856390 | interno |
| BattleModeDescription.get_HitBoxesEnabled | 0x37C1970 | arg ctor RaycastModel (`bool hitBoxesEnabled`) |
| Dictionary/Dictionary/List shared | 0x2BA84E0 / 0x2C620E0 / 0x1B56A80 | Collections interni |

**Cinque dead-end sulla ricerca del holder** (chi istanzia/tiene WorldModel):
1. Scan callers rel32 `E8` su 0x412FD80 → **0 call-site**
2. Typed managed refs a WorldModel (10) / IWorldModel (2) → **solo dichiarazioni**, nessun holder
3. Scan LE64 VA 0x18412FD80 in .rdata/.data → **0**
4. Scan LE32 byte `80 FD 41 04` → **0**
5. Scan rip-relative disp32 su tutti i target (scanner `tools\scan_rip.py`, **validato** da self-test sul guard 0x78E03A9 → 4 hit corretti) → **`total hits: 0`** (`tools\out_rip_ctor.txt`)

**Verdetto T4**: WorldModel non ha holder/creator raggiungibile dal managed con call diretta o puntatore codificato in image — **è creato e detenuto dal C++ nativo** (o raggiunto solo via la catena static slot T2 e/o via Game+0xE0 → GameModel+0x10 → BattleModel → WorldModel+0x38). Per l'external reader la via pratica resta la **catena gestita nota** (BattleModel → WorldModel+0x38), non serve il holder.

## 🏃 MOVIMENTO — VectorInputModel + consumer MoveInput (T5, capstone, 21/12/2026)

**Modello**: `VectorInputModel` — ns `Models.Models.VectorInput`, **TID 3422** (dump.cs 155703–155734):

| Campo | Offset | Tipo |
|-------|--------|------|
| `_x` | **0x10** | float |
| `_y` | **0x14** | float |
| `_contains` | 0x18 | bool |

Metodi reali (RVA): `get_X` 0x793110 · `get_Y` 0x793120 · `get_Contains` 0x8D1410 · **`Set(x,y)` 0x4149F50** · **`Clear()` 0x4149F40** · `.ctor` 0x708710.
Lettura external = `ReadFloat(charat(base+0xA8)+0x10)`, `+0x14`, byte `+0x18`.

**⚠ Trappola grep**: "MoveInput" = 71 hit su ≥6 tipi scollegati (CarMoveInputDescription EnumItem TID 2669, CarController* systems, `CharacterInterruptionDependencyDescription.MoveInput` @0xA8/@0x190, `<MoveInput>k__BackingField` vari, `IPrimitiveData<bool> _isMoveInput`). "VectorInputModel" = solo 11 hit: 13391, 13419, 14487, 14990, 15845, 16385, 16401, 155703, 197518, 197711, 197884.

**Accessor**: `BattleCharacterModel` (TID 4336) `+0xA8 <MoveInput>k__BackingField` (line 197518) → prop `MoveInput` 197711 → getter `get_MoveInput()` **197884**.

### Consumer (chi legge VectorInputModel)

| Sistema | TID | Tuple generica | Tick RVA | Firma chiave |
|---------|-----|----------------|----------|--------------|
| **MoveDirectionSystem** | 453 | `<BattleCharacterConfig, VectorInputModel, IMoveDirectionModel, ITransformModel>` | **0x3875130** (Slot 7) | `protected override void Tick(ITick)`; campo unico `const float _eps = 0.01` (const → no offset) |
| **ClearMoveInputSystem** | 406 | `<VectorInputModel>` | **0x3869340** (Slot 7) | `Tick(ITick)` — azzera input a fine tick |
| **CharacterControllerInputSystem** | 381 | `<int, CharacterControllerModel, VectorInputModel, LookDirectionModel, IPrimitiveModel<bool>>` | **0x37070F0** (Slot 7) | + `static WriteInputToDebug(PhysicsDebugBattleCharacterTickData, in Vector2, in Vector3)` **0x3707530**; campi `_physicsDebugEnabledModel` 0x38 / `_physicsDebugModel` 0x40; ctor 0x3707560 |
| CharacterControllerInputVelocitySystem | 382 | `<int, CharacterControllerModel, MoveSpeedModel, IPrimitiveModel<bool>, IEventModel, BattleCharacterDamageZoneModel>` | 0x37085C0 (Slot 7) | consumer **MoveSpeedModel** (speed hook Fase C); `_tickDeltaTime` 0x38 |
| ApplyInputSystem | — | `<int, InputModel, HealthModel, VectorInputModel, LookDirectionInputModel, IEventModel, FireModel, …>` | @13391 | + `CheckUseItemOnMove(UsableItemDescription, VectorInputModel, CharacterControllerModel)` @13419 |
| RotationYawSystem | — | `<CharacterControllerModel, CharacterVelocityModel, IPrimitiveModel<bool>, ITransformModel, CharacterReplicated…>` | @16385 | `GetDesiredYaw(BattleStanceModel, CharacterControllerStateDescription, Vector2 characterMoveInput, LookDirectionModel…)` @16401; `IsMoveInputBlocked(KnockoutModel, …)` @16404 |
| AdaptMoveInputToSprintSystem | 329 | `<CharacterControllerModel, SprintModel, ITransformModel, LookDirectionModel>` | @13337 | `static RotateYawVectorTowardsMoveInput(Vector2, Vector2, PhysicsCharacterConfig)` @13345 |

### Proof capstone — MoveDirectionSystem.Tick @ 0x3875130 (`tools\out_t5_mds_tick.txt`)

```
0x18387513d: cmp byte ptr [rip + 0x4069e98], 0   ; lazy-init flag RVA 0x78defdc
0x183875150: call 0x18063cc30                    ; = T2 RVA_GameModels_LazyInitFn (conferma incrociata T2!)
0x183875178: cmp dword ptr [r14 + 0x34], eax     ; guard count tuple
0x1838751e0: mov rax, qword ptr [r14 + 0x28]     ; array tuple
0x1838751ed: cmp esi, [rax + 0x18]               ; length array
0x183875205: mov r15, [rdi+rax+0x38]
0x183875213: movss xmm2, dword ptr [rcx + 0x14]  ; *** VectorInputModel._y ***
0x18387521b: movss xmm1, dword ptr [rcx + 0x10]  ; *** VectorInputModel._x ***
0x183875228: call 0x18176bc80                    ; ctor Vector2(x,y)
0x18387524e: call 0x184c01b20 ; test al,al; jne  ; gate Contains/eps
0x183875262: call 0x184c02f40                    ; poi scrive in IMoveDirectionModel/ITransformModel
```

⇒ **contratto di lettura confermato a machine code**: Tick legge `_x`/`_y` inline (no getter call), costruisce Vector2, gate su Contains, applica al move/transform.

**Nota hook Fase C**: il consumer principale sovrascrive `Tick(ITick)` (Slot 7), non `Update` (i siblings IUpdateSystem usano Slot 4). Per speed/no-recoil: hook `CharacterControllerInputVelocitySystem.Tick` (0x37085C0) o `MoveDirectionSystem.Tick` (0x3875130); per god-mode il chokepoint resta `HealthModel.Damage`.

## ⏭ APERTI (passano da Ghidra/live)
- [x] Holder di WorldModel → **T4: opaco al managed (5 dead-end verificati, scanner validato)** — vedi ROOT RUNTIME
- [x] Root runtime: static slot GameModels → **T2: 0x74B1DE8 → +0xB8 refs** — vedi ROOT RUNTIME
- [x] Offset `_value` = 0x18 in BasePrimitiveData<T> → **T3: CONFIRMED** (get_Value 0x709140 = `mov eax,[rcx+0x18]`)
- [x] Dictionary<int,T> di ROB RUN → **T6 ANSWERED**: Dictionary standard mscorlib (TID 13672, dump.cs 732679–757756): `_entries` 0x18, `_count` 0x20, `_freeList` 0x24, stride Entry 16 byte (key@0x0, value@0x8); tutti i metodi RVA:-1 (shared generics) → layout canonico + scan hook-free (in `external_reader\Dictionary.h`)
- [x] Consumer di MoveInput (motore movimento) — ✅ T5 fatto via capstone (sezione MOVIMENTO; cross-check Ghidra opzionale)
- [ ] RE EAC-EOS + provider cheat (spoofer)
- [ ] Conferma incrociata T4/T5 con xref Ghidra — ⚠ stato 21/12: **full analysis OOM 2× anche con -Xmx12G** (X86Analyzer 07:00 + NGramUtils 03:40); l'import **-noanalysis è andato a buon fine** (`import_noanalysis3.log`, `REPORT: Import succeeded`, DB salvato in `ghidra_proj\robrun.rep` ~391MB). Opzione: script headless che disassembla i function noti per indirizzo (0x412FD80, 0x3875130) senza full analysis; oppure analysis selettiva per-analyzer. Priorità BASSA: T2-T5 già provati a machine code via capstone.

## 🗂 ARTIFACTS
| File | Contenuto |
|------|-----------|
| `dump\STRUCTS.h` | struct C++ con tutti gli offset verificati |
| `dump\dump.cs` | dump completo 74MB |
| `dump\_extract1..7.txt` | estratti grezzi classi (temp, cancellabili) |
| `Il2CppDumper-v39\build\` | il2cpp.h, script.json, stringliteral.json, DummyDll\ |
