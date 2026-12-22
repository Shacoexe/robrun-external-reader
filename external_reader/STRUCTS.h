// ============================================================================
//  ROB RUN — STRUCTS.h  (external reader, fase A)
//  Generato: 20/12/2026 — da dump.cs (Il2CppDumper v39 fork, build 18/12/2026)
//  GameAssembly.dll base: 0x180000000 (RVA = VA - 0x180000000)
//
//  CONVENZIONE: tutti gli offset sono offsets dai field pointer Il2Cpp
//  (ovvero da object_ptr, dove klass@0x0, monitor@0x8, fields da 0x10).
//  ⚠ RE-DUMP obbligatorio a ogni update Steam (build EA, offset cambiano).
// ============================================================================
#pragma once
#include <cstdint>

// ---------------------------------------------------------------------------
// Costanti modulo
// ---------------------------------------------------------------------------
constexpr uintptr_t GAMEASSEMBLY_BASE   = 0x180000000;

// RVAs metodi reali (hook target, NON getter fusi)
constexpr uint32_t RVA_HealthModel_Damage     = 0x41DF370;
constexpr uint32_t RVA_HealthModel_Heal       = 0x41DF420;
constexpr uint32_t RVA_HealthModel_SetHealth  = 0x41DF4E0;
constexpr uint32_t RVA_FireModel_Start        = 0x4213A20;
constexpr uint32_t RVA_FireModel_Stop         = 0x4213A70;
constexpr uint32_t RVA_GameModels_get_References = 0x40BDFD0; // per RE: legge static slot → root References
constexpr uint32_t RVA_GameModels_get_ComputedReferences = 0x40BDF90;

// ✅ T2 NOTTE 20/12 — static slot GameModels (capstone su 0x40BDFD0/0x40BDF90, VERIFICATO)
constexpr uint32_t RVA_GameModels_StaticSlot        = 0x74B1DE8; // .data: puntatore all'istanza GameModels
constexpr uint32_t RVA_GameModels_InitFlag_Refs     = 0x78E02B7; // byte flag lazy-init References
constexpr uint32_t RVA_GameModels_InitFlag_CRefs    = 0x78E02B9; // byte flag lazy-init ComputedReferences
constexpr uint32_t RVA_GameModels_LazyInitFn        = 0x63CC30;  // fn init condivisa (chiamata da entrambi i getter)

// ✅ T5 NOTTE 20/12 — VectorInputModel + consumer MoveInput (capstone, VERIFICATO)
constexpr uint32_t RVA_VectorInput_get_X        = 0x793110;
constexpr uint32_t RVA_VectorInput_get_Y        = 0x793120;
constexpr uint32_t RVA_VectorInput_get_Contains = 0x8D1410;
constexpr uint32_t RVA_VectorInput_Set          = 0x4149F50; // Set(float x, float y)
constexpr uint32_t RVA_VectorInput_Clear        = 0x4149F40; // Clear()
constexpr uint32_t RVA_VectorInput_ctor         = 0x708710;
// Consumer (chi legge VectorInputModel):
constexpr uint32_t RVA_MoveDirectionSystem_Tick       = 0x3875130; // Slot 7 Tick(ITick) — proof: legge [rcx+0x10]/[rcx+0x14]
constexpr uint32_t RVA_ClearMoveInputSystem_Tick      = 0x3869340; // Slot 7 Tick(ITick)
constexpr uint32_t RVA_CharacterControllerInput_Tick  = 0x37070F0; // Slot 7 Tick(ITick)
constexpr uint32_t RVA_CtrlInput_WriteInputToDebug    = 0x3707530; // static
constexpr uint32_t RVA_CtrlInputVelocity_Tick         = 0x37085C0; // Slot 7 — consumer MoveSpeedModel (speed hook Fase C)

// TypeDefIndex (per scansione metadati/runtime)
constexpr uint16_t TID_HealthModel            = 3946;
constexpr uint16_t TID_FireModel              = 3967;
constexpr uint16_t TID_BattleCharacterModel   = 4336;
constexpr uint16_t TID_BattleCharacterPrivateModel = 4325;
constexpr uint16_t TID_BattleConnectionModel  = 4313;
constexpr uint16_t TID_WorldModel             = 3349;
constexpr uint16_t TID_WorldEntitiesModel     = 3364;
constexpr uint16_t TID_BattleModel            = 5556;
constexpr uint16_t TID_GameModels             = 3335;  // static class
constexpr uint16_t TID_Game                   = 27672;
constexpr uint16_t TID_GameModel              = 27673; // IDevelopGameModel
// ✅ T5
constexpr uint16_t TID_VectorInputModel       = 3422;  // ns Models.Models.VectorInput
constexpr uint16_t TID_MoveDirectionSystem    = 453;
constexpr uint16_t TID_ClearMoveInputSystem   = 406;
constexpr uint16_t TID_CharacterControllerInputSystem          = 381;
constexpr uint16_t TID_CharacterControllerInputVelocitySystem  = 382;
constexpr uint16_t TID_AdaptMoveInputToSprintSystem            = 329;

// ---------------------------------------------------------------------------
// IPrimitiveData<T> / BasePrimitiveData<T>  (doppia indirezione sul valore)
//
// Il dumper v39 riporta TUTTI i campi a 0x0 (quirk generici fully-shared).
// ✅ T3 NOTTE 20/12 — CONFIRMATO via capstone (BasePrimitiveData<int>):
//   get_Value  RVA 0x709140:   mov eax,[rcx+0x18]; ret
//   set_Value  RVA 0x251C3B0:  mov [rcx+0x18],edx (+ invoke delegate Changed via [rcx+0x20])
//   ctor RVA 0x7088B0: arg stored a [rbx+0x10] = _serializer, tail-jmp ctor base.
//   → _value @ 0x18 CONFIRMED (dword/int32), Changed handler delegate @ 0x20.
// ---------------------------------------------------------------------------
struct BasePrimitiveData /*<T>*/ {
    void* _vtable;       // 0x00 klass
    void* _monitor;      // 0x08
    void* _serializer;   // 0x10  IPrimitiveSerializer<T>*
    // T _value;          // 0x18  <== ✅ T3 CONFIRMED (int qui)
    void* _changed;      // 0x20  PrimitiveDataProviderChangedHandler (delegate)
};
constexpr uint32_t OFF_PrimitiveData_Value = 0x18; // ✅ T3 confermato (capstone, get_Value 0x709140)

// Lettura health (doppia indirezione):
//   healthModel = *(void**)((char*)privateModel + 0x1B0)
//   hpDataPtr   = *(void**)((char*)healthModel + 0x10)
//   hp          = *(int*)((char*)hpDataPtr + OFF_PrimitiveData_Value)

// ---------------------------------------------------------------------------
// HealthModel  (Models.Models.Health, TID 3946)
// ---------------------------------------------------------------------------
struct HealthModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    void* _health;                       // 0x10  IPrimitiveData<int>*
    void* _isDead;                       // 0x18  IPrimitiveModel<bool>*
    int32_t _maxAmount;                  // 0x20
    int32_t _criticalHealth;             // 0x24
};

// ---------------------------------------------------------------------------
// FireModel  (Models.Models.Fire, TID 3967)
// ---------------------------------------------------------------------------
struct FireModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    void* _isFiring;                     // 0x10  IPrimitiveData<bool>*
    void* _shotEndTs;                    // 0x18  IPrimitiveData<long>*
    int32_t _shotTimeOffset;             // 0x20  (CompilerGenerated)
    int32_t _shotSimulatedTimeOffset;    // 0x24  (CompilerGenerated)
};

// ---------------------------------------------------------------------------
// VectorInputModel  (Models.Models.VectorInput, TID 3422) — ✅ T5
// BattleCharacterModel+0xA8 → MoveInput. Consumer: MoveDirectionSystem.Tick
// 0x3875130 legge _x/_y inline (no getter, proof capstone out_t5_mds_tick.txt).
// External read: ReadFloat(charat(base+0xA8)+0x10 / +0x14), byte +0x18.
// ---------------------------------------------------------------------------
struct VectorInputModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    float _x;                            // 0x10
    float _y;                            // 0x14
    bool  _contains;                     // 0x18  true = input presente nel tick
};
constexpr uint32_t OFF_VectorInput_X        = 0x10;
constexpr uint32_t OFF_VectorInput_Y        = 0x14;
constexpr uint32_t OFF_VectorInput_Contains = 0x18;

// ---------------------------------------------------------------------------
// BattleCharacterPrivateModel  (TID 4325) — estratto rilevante
// ---------------------------------------------------------------------------
struct BattleCharacterPrivateModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    // ... 0x10..0x1A8 altri model (Magazine 0x198, QuickSlots 0x1A8) ...
    void* Health;                        // 0x1B0  HealthModel*
    // 0x1B8 ReloadParamsModel, 0x1C0 InterruptModel, 0x1D0 DamageModel
};

// ---------------------------------------------------------------------------
// BattleCharacterModel  (Models.Models.BattleCharacter, TID 4336) — 105 field
// ---------------------------------------------------------------------------
struct BattleCharacterModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    void* PrivateModel;                  // 0x10  BattleCharacterPrivateModel* (→Health @0x1B0)
    void* Events;                        // 0x18
    void* GroundedEvent;                 // 0x20
    void* SwimmingStartEvent;            // 0x28
    void* EnteredDeepWaterEvent;         // 0x30
    int32_t Id;                          // 0x38  EntityId
    void* Data;                          // 0x40  BattleCharacterData
    void* Config;                        // 0x48
    void* BodyIdModel;                   // 0x50
    void* Transform;                     // 0x58  ITransformModel (ESP position)
    void* ReplicatedTransform;           // 0x60
    void* LastPositionModel;             // 0x68
    void* LookDirection;                 // 0x70
    void* ReplicatedLookDirection;       // 0x78
    void* TurningModel;                  // 0x80
    void* LastLookDirectionModel;        // 0x88
    void* InputsModel;                   // 0x90
    void* Input;                         // 0x98
    void* LastInput;                     // 0xA0
    void* MoveInput;                     // 0xA8  VectorInputModel
    void* LookDirectionInput;            // 0xB0
    void* Velocity;                      // 0xB8  CharacterVelocityModel
    void* FireModel;                     // 0xC0  FireModel*
    void* CharacterControllerState;      // 0xC8
    void* CharacterControllerGroundModel;// 0xD0
    void* GroundConstraintsModel;        // 0xD8
    void* WaterConstraintsModel;         // 0xE0
    void* CharacterControllerWaterModel; // 0xE8
    void* IsDead;                        // 0xF0  IPrimitiveModel<bool>*
    void* ShotArgsModel;                 // 0xF8
    void* ShotResultModel;               // 0x100
    void* ShotInterpolationModel;        // 0x108
    void* DamageImmuneModel;             // 0x110 ⭐
    void* MoveDirectionModel;            // 0x118
    void* HitBoxAccess;                  // 0x120
    void* HitBoxId;                      // 0x128
    void* SkeletonAnimationModel;        // 0x130
    void* SkeletonModel;                 // 0x138
    void* Animator;                      // 0x140
    void* IsSprintingModel;              // 0x148
    void* Weapon;                        // 0x150 IWeaponModel*
    void* WeaponReload;                  // 0x158
    void* CrouchModel;                   // 0x160
    // ... fino a 0x350 (105 field totali, vedi ANALISI_CLASSI.md) ...
    void* Role;                          // 0x210 IPrimitiveModel<PlayerRoleDescription>* (robber/cop)
    void* RestoreHealthModel;            // 0x218
    void* InVehicleModel;                // 0x1D0
    void* KnockoutModel;                 // 0x2A0
    void* RevivalModel;                  // 0x2A8
};

// ---------------------------------------------------------------------------
// BattleConnectionModel  (TID 4313)
// ---------------------------------------------------------------------------
struct BattleConnectionModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    void* _sessionGuid;                  // 0x10
    void* _host;                         // 0x18
    void* _port;                         // 0x20
    void* _token;                        // 0x28
    void* _entityId;                     // 0x30  IPrimitiveData<int>* → EntityId locale
};

// ---------------------------------------------------------------------------
// BattleModel  (TID 5556) — estratto rilevante
// ---------------------------------------------------------------------------
struct BattleModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    void* _battleRoomModel;              // 0x10
    void* _battleConnectionModel;        // 0x18  BattleConnectionModel*
    void* RobberLocationEventModels;     // 0x20
    void* LocationSafeDoorModel;         // 0x28
    void* RealmVersion;                  // 0x30
    void* Time;                          // 0x38
    void* PlayerRotationInput;           // 0x40
    void* PlayerMovementInput;           // 0x48
    void* BattleInputModel;              // 0x50
    // ... input model singoli 0xE8..0x170 (ShotInput 0x110, Jump 0x108, Crouch 0x100) ...
    void* BattleEntitiesModel;           // 0x90  IBattleEntitiesModel*
};

// ---------------------------------------------------------------------------
// WorldModel  (TID 3349) — estratto rilevante
// ---------------------------------------------------------------------------
struct WorldModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    void* Location;                      // 0x10
    void* Grids;                         // 0x18
    void* ContentCache;                  // 0x20
    void* PhysicsScene;                  // 0x28
    void* BattleDataCollections;         // 0x30
    void* WorldEntitiesModel;            // 0x38  WorldEntitiesModel*
    void* PhysicsBodies;                 // 0x40
    void* Vehicles;                      // 0x60
};

// ---------------------------------------------------------------------------
// WorldEntitiesModel  (TID 3364) — dictionary .NET standard
// ---------------------------------------------------------------------------
struct WorldEntitiesModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    void* _notSpawnedBattleCharacters;   // 0x10  Dictionary<int, BattleCharacterModel>
    void* _battleCharacters;             // 0x18  Dictionary<int, BattleCharacterModel> ⭐ ESP target
    // ... 100+ dictionary entity type ...
    void* _bots;                         // 0x318 WorldEntitiesSetModel
};

// ---------------------------------------------------------------------------
// GameModels  (static class, TID 3335) — ROOT bootstrap
// ✅ T2 NOTTE 20/12 (capstone, verificato su GameAssembly.dll):
//   entrambi i getter condividono LO STESSO static slot in .data:
//     GameModels obj = *(void**)(GAMEASSEMBLY_BASE + 0x74B1DE8)
//   get_References (0x40BDFD0):
//     lazy-init (flag byte RVA 0x78E02B7, fn 0x63CC30)
//     → obj → [+0xB8] → [+0x0]  = References
//   get_ComputedReferences (0x40BDF90):
//     flag 0x78E02B9 → obj → [+0xB8] → [+0x8] = ComputedReferences
//   (= blob references: References @ +0x0, ComputedReferences @ +0x8)
//
//  CATENA RUNTIME EXTERNAL READER (T2):
//    slot = *(uintptr_t*)(GameAssembly_base + 0x74B1DE8)   // modulo caricato: base reale
//    refs = *(void**)((char*)slot + 0xB8)
//    References          = *(void**)refs          // +0x0
//    ComputedReferences  = *(void**)((char*)refs + 0x8)
// ---------------------------------------------------------------------------
struct GameModelsStatics {
    void* References;                    // static slot 0x0
    void* ComputedReferences;            // static slot 0x8
};

// ---------------------------------------------------------------------------
// Game  (TID 27672) / GameModel  (TID 27673, IDevelopGameModel)
// ---------------------------------------------------------------------------
struct Game {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    // ...
    void* GameModel;                     // 0xE0  GameModel*
};
struct GameModel {
    void* _vtable;                       // 0x00
    void* _monitor;                      // 0x08
    void* BattleModel;                   // 0x10  BattleModel*
    void* RealmModel;                    // 0x18
};

// ---------------------------------------------------------------------------
// CATENA COMPLETA (bootstrap → ESP)
// ---------------------------------------------------------------------------
//
// [ROOT ✅ T2 capstone]  static slot RVA 0x74B1DE8 → GameModels obj → +0xB8 → blob refs
// [holder WorldModel ✅ T4 CLOSED] holder OPACO al managed: ctor 0x412FD80 (12 param),
//   0 call-site rel32, 0 typed refs, 0 LE64/LE32/rip-rel → creato/detuto dal C++ nativo.
//   → Risoluzione in Fase A = catena gestita nota: Game+0xE0 → GameModel+0x10 → BattleModel
//     → WorldModel+0x38 (NON cercare il holder). Dettaglio: ANALISI_CLASSI.md §ROOT RUNTIME.
//
// GameModel+0x10  → BattleModel
// BattleModel+0x18 → BattleConnectionModel  (+0x30 _entityId = EntityId locale)
// BattleModel+0x90 → IBattleEntitiesModel   (via BattleDataCollections WorldModel+0x30?)
// WorldModel+0x38 → WorldEntitiesModel
// WorldEntitiesModel+0x18 → Dictionary<int, BattleCharacterModel>  (_battleCharacters)
//
// BattleCharacterModel+0x10 → PrivateModel → +0x1B0 Health (HealthModel)
// HealthModel+0x10 → IPrimitiveData<int> → +0x18 _value (✅ T3 confermato) = HP
// BattleCharacterModel+0xC0 → FireModel (+0x10 _isFiring)
// BattleCharacterModel+0xF0 → IsDead (IPrimitiveModel<bool>)
// BattleCharacterModel+0x110 → DamageImmuneModel ⭐
// BattleCharacterModel+0x58 → Transform (ESP)
// BattleCharacterModel+0xA8 → VectorInputModel (+0x10 _x, +0x14 _y, +0x18 _contains) — ✅ T5

// ---------------------------------------------------------------------------
// Dictionary<int, T> — ✅ T6 NOTTE 20/12 (dump.cs 732679–757756, TID 13672)
// RISOLTO: è il Dictionary<TKey,TValue> STANDARD di mscorlib/System.Private.CoreLib
// (tutti i metodi RVA: -1 = shared generics, nessun corpo custom) → layout canonico.
// ---------------------------------------------------------------------------
struct DictionaryEntries { void* _vtable; void* _monitor; };  // Entry[] (array)
// Layout Dictionary<TKey,TValue> (dai field pointer):
//   0x18  _entries   Entry[]* — array di Entry { TKey key @0x0 (int); TValue value @0x8 (ptr) }
//   0x20  _count     int32    numero entry vive
//   0x24  _freeList  int32    head free list (-1 se vuota)
// Stride Entry = 16 byte (4 key + 4 padding + 8 value ptr).
// External read: iterate i = 0.._count-1 sulla entry array, scarta i su free list.
// external_reader\Dictionary.h = scan hook-free già implementato (T6).
