// ============================================================================
//  ROB RUN — Bootstrap.h  (T6 external reader)
//  Risoluzione catena bootstrap → WorldEntitiesModel._battleCharacters.
//
//  CATENA (vedi STRUCTS.h "CATENA COMPLETA" + T2 capstone):
//   [ROOT T2 ✅]  slot   = *(GameAssembly_base + RVA_GameModels_StaticSlot)
//                 refs   = *(slot + 0xB8)
//                 References         = *refs        (+0x0)
//                 ComputedReferences = *(refs+0x8)
//   [alt Game]    Game+0xE0 → GameModel → +0x10 BattleModel
//                 BattleModel+0x90 IBattleEntitiesModel (holder WorldModel
//                 = nativo, T4 dead-end → holder via References blob/live)
//   WorldModel+0x38 → WorldEntitiesModel
//   WorldEntitiesModel+0x18 → Dictionary<int,BattleCharacterModel> ⭐
//
//  ⚠ T4: il holder di WorldModel è creato/detenido dal C++ nativo (0 xref
//    gestiti) → la via T2 References-blob è quella primordiale; il passo
//    References → WorldModel resta TODO live (richiede verifica runtime:
//    scan del blob o pattern sul klass pointer TID 3349).
// ============================================================================
#pragma once
#include <cstdint>
#include <optional>

#include "STRUCTS.h"
#include "Memory.h"

namespace boot {

// ---------------------------------------------------------------------------
// T2: static slot GameModels → blob References / ComputedReferences
// ---------------------------------------------------------------------------
struct GameModelsRefs {
    uintptr_t obj;              // istanza GameModels (slot .data)
    uintptr_t refsBlob;         // *(obj+0xB8)
    uintptr_t references;       // *refsBlob
    uintptr_t computedRefs;     // *(refsBlob+0x8)
};

inline std::optional<GameModelsRefs> ResolveGameModels(HANDLE h,
                                                       uintptr_t gameAsmBase) {
    GameModelsRefs r{};
    r.obj = 0; r.refsBlob = 0; r.references = 0; r.computedRefs = 0;

    // Flag lazy-init: 0 = mai inizializzato (gioco in menu/lobby)
    const auto flagRefs  = mem::ReadByte(h, gameAsmBase + RVA_GameModels_InitFlag_Refs);
    const auto flagCRefs = mem::ReadByte(h, gameAsmBase + RVA_GameModels_InitFlag_CRefs);

    const auto slot = mem::ReadPtr(h, gameAsmBase + RVA_GameModels_StaticSlot);
    if (!slot || *slot == 0) return std::nullopt;
    r.obj = *slot;

    const auto blob = mem::ReadPtr(h, r.obj + 0xB8);
    if (!blob || *blob == 0) return std::nullopt;
    r.refsBlob = *blob;

    const auto refs = mem::ReadPtr(h, r.refsBlob);
    if (refs) r.references = *refs;
    const auto crefs = mem::ReadPtr(h, r.refsBlob + 0x8);
    if (crefs) r.computedRefs = *crefs;

    // Info flag (debug): 1 = init done
    (void)flagRefs; (void)flagCRefs;
    return r;
}

// ---------------------------------------------------------------------------
// Passo WorldModel → WorldEntitiesModel → dictionary battle characters
// ---------------------------------------------------------------------------
struct EntitiesTarget {
    uintptr_t worldModel;        // TID 3349 (holder: TODO live, T4)
    uintptr_t worldEntities;     // *(worldModel+0x38)
    uintptr_t battleCharsDict;   // *(worldEntities+0x18)
};

inline std::optional<EntitiesTarget> ResolveWorldEntities(
        HANDLE h, uintptr_t worldModel) {
    EntitiesTarget t{};
    t.worldModel = worldModel; t.worldEntities = 0; t.battleCharsDict = 0;

    const auto we = mem::ReadPtr(h, worldModel + 0x38); // WorldModel+0x38
    if (!we || *we == 0) return std::nullopt;
    t.worldEntities = *we;

    const auto dict = mem::ReadPtr(h, t.worldEntities + 0x18); // WE+0x18
    if (!dict || *dict == 0) return std::nullopt;
    t.battleCharsDict = *dict;
    return t;
}

// ---------------------------------------------------------------------------
// HP di un BattleCharacterModel (doppia indirezione T3 ✅):
//   privateModel = *(charat+0x10)
//   health       = *(privateModel+0x1B0)
//   hpData       = *(health+0x10)
//   hp           = *(int*)(hpData + OFF_PrimitiveData_Value)
// ---------------------------------------------------------------------------
inline std::optional<int32_t> ReadHealth(HANDLE h, uintptr_t battleChar) {
    const auto priv = mem::ReadPtr(h, battleChar + 0x10);
    if (!priv || *priv == 0) return std::nullopt;
    const auto health = mem::ReadPtr(h, *priv + 0x1B0);
    if (!health || *health == 0) return std::nullopt;
    const auto hpData = mem::ReadPtr(h, *health + 0x10);
    if (!hpData || *hpData == 0) return std::nullopt;
    return mem::ReadVal<int32_t>(h, *hpData + OFF_PrimitiveData_Value);
}

} // namespace boot