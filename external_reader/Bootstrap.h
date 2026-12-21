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
#include <cstdio>
#include <optional>
#include <utility>

#include <io.h> // _dup2 / _dup / _fileno / _close (RpmQuiet T7b)

#include "STRUCTS.h"
#include "Memory.h"
#include "Dictionary.h"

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
// T7(b): soppressione temporanea dei printf su stdout durante lo scan dei
// blob (migliaia di hop falliti attesi → stdout esploso = budget bruciato).
// Trucco fd-level: fd 1 rimappato su NUL, ripristino via _dup2 del fd salvato.
// ---------------------------------------------------------------------------
inline FILE* DevNull() {
    static FILE* s_dn = nullptr;
    if (!s_dn) fopen_s(&s_dn, "NUL", "w");
    return s_dn;
}

inline void RpmQuiet(bool on) {
    static int s_savedStdout = -1;
    static int s_savedStdin  = -1;
    if (on) {
        if (s_savedStdout >= 0) return; // già soppresso
        s_savedStdout = _dup(_fileno(stdout));
        s_savedStdin  = _dup(_fileno(stdin));
        _dup2(_fileno(DevNull()), _fileno(stdout));
    } else {
        if (s_savedStdout < 0) return;
        _dup2(s_savedStdout, _fileno(stdout));
        _dup2(s_savedStdin, _fileno(stdin));
        _close(s_savedStdout);
        _close(s_savedStdin);
        s_savedStdout = -1;
        s_savedStdin  = -1;
    }
}

// ---------------------------------------------------------------------------
// T7(b): discovery holder WorldModel scansionando i blob References /
// ComputedReferences come array di puntatori (step 8).
//   per candidato c: obj = *(c+0x38); dict = *(obj+0x18);
//   valida: dict::Count ∈ [1,200] + almeno una entry con *(value+0x38) sensato.
//   Traccia RPM soppressa durante lo scan (migliaia di hit attesi: un tick
//   di stdout pieno brucia il budget di analisi live).
// Se entrambi i blob falliscono → dump primi 64 puntatori per analisi offline.
// ---------------------------------------------------------------------------

struct ScanResult {
    uintptr_t worldModel = 0;
    int       scanned    = 0;      // candidati valutati per blob
};

inline ScanResult ScanBlobForWorldModel(HANDLE h, uintptr_t blob,
                                        const char* tag) {
    ScanResult out{};
    if (!blob) {
        std::printf("[scan] %s blob nullo — skip\n", tag);
        return out;
    }
    int evaluated = 0;
    for (uint32_t i = 0; i < 512; ++i) {
        const auto slot = mem::ReadPtr(h, blob + i * 8);
        if (!slot) break; // fine blob o pagina non mappata
        const uintptr_t c = *slot;
        if (c == 0) continue;
        const auto obj = mem::ReadPtr(h, c + 0x38);
        if (!obj || *obj == 0) continue;
        const auto dict = mem::ReadPtr(h, *obj + 0x18);
        if (!dict || *dict == 0) continue;
        ++evaluated;

        // Validazione: _count plausibile 1..200 + una entry con id sensato.
        const auto cnt = dict::Count(h, *dict);
        if (!cnt || *cnt < 1 || *cnt > 200) continue;
        bool saneId = false;
        for (uint32_t j = 0; j < 8 && !saneId; ++j) {
            const auto e = dict::GetEntry(h, *dict, j);
            if (!e || e->value == 0) continue;
            const auto id = mem::ReadVal<int32_t>(h, e->value + 0x38);
            if (id && *id > 0) saneId = true;
        }
        if (!saneId) continue;

        out.worldModel = c;
        out.scanned = evaluated;
        std::printf("[scan] ✅ %s[%u]: holder=0x%llX dict=0x%llX count=%d (eval=%d)\n",
                    tag, i, (unsigned long long)c,
                    (unsigned long long)*dict, *cnt, evaluated);
        return out;
    }
    out.scanned = evaluated;
    std::printf("[scan] ❌ %s: nessun holder valido (%d candidati valutati)\n",
                tag, evaluated);
    return out;
}

// T7(b) wrapper: prova References poi ComputedReferences; se entrambi falliscono
// stampa i primi 64 puntatori di entrambi per analisi offline.
inline std::optional<uintptr_t> FindWorldModel(HANDLE h,
                                               const GameModelsRefs& r) {
    std::printf("[scan] discovery holder WorldModel: refs=0x%llX crefs=0x%llX\n",
                (unsigned long long)r.references,
                (unsigned long long)r.computedRefs);
    RpmQuiet(true);
    const ScanResult a = ScanBlobForWorldModel(h, r.references, "References");
    if (a.worldModel) { RpmQuiet(false); return a.worldModel; }
    const ScanResult b = ScanBlobForWorldModel(h, r.computedRefs, "ComputedReferences");
    RpmQuiet(false);
    if (b.worldModel) return b.worldModel;

    // Fallback: dump primi 64 puntatori di entrambi i blob (analisi offline).
    for (const auto& [tag, blob] : { std::pair{"References", r.references},
                                     std::pair{"ComputedReferences", r.computedRefs} }) {
        std::printf("[scan] ---- dump 64 ptr %s (blob=0x%llX) ----\n", tag,
                    (unsigned long long)blob);
        if (!blob) { std::printf("[scan]   blob nullo\n"); continue; }
        for (uint32_t i = 0; i < 64; ++i) {
            const auto slot = mem::ReadPtr(h, blob + i * 8);
            if (!slot) { std::printf("[scan]   [%u] <read fail>\n", i); break; }
            std::printf("[scan]   [%u] 0x%llX\n", i, (unsigned long long)*slot);
        }
    }
    return std::nullopt;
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