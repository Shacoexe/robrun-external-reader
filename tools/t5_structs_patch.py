import io, sys

P = r"C:\Users\norum\robrun\dump\STRUCTS.h"
src = io.open(P, encoding="utf-8").read()

EDITS = []

EDITS.append((
"""constexpr uint32_t RVA_GameModels_LazyInitFn        = 0x63CC30;  // fn init condivisa (chiamata da entrambi i getter)""",
"""constexpr uint32_t RVA_GameModels_LazyInitFn        = 0x63CC30;  // fn init condivisa (chiamata da entrambi i getter)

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
constexpr uint32_t RVA_CtrlInputVelocity_Tick         = 0x37085C0; // Slot 7 — consumer MoveSpeedModel (speed hook Fase C)"""
))

EDITS.append((
"""constexpr uint16_t TID_GameModel              = 27673; // IDevelopGameModel""",
"""constexpr uint16_t TID_GameModel              = 27673; // IDevelopGameModel
// ✅ T5
constexpr uint16_t TID_VectorInputModel       = 3422;  // ns Models.Models.VectorInput
constexpr uint16_t TID_MoveDirectionSystem    = 453;
constexpr uint16_t TID_ClearMoveInputSystem   = 406;
constexpr uint16_t TID_CharacterControllerInputSystem          = 381;
constexpr uint16_t TID_CharacterControllerInputVelocitySystem  = 382;
constexpr uint16_t TID_AdaptMoveInputToSprintSystem            = 329;"""
))

EDITS.append((
"""    int32_t _shotTimeOffset;             // 0x20  (CompilerGenerated)
    int32_t _shotSimulatedTimeOffset;    // 0x24  (CompilerGenerated)
};""",
"""    int32_t _shotTimeOffset;             // 0x20  (CompilerGenerated)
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
constexpr uint32_t OFF_VectorInput_Contains = 0x18;"""
))

EDITS.append((
"""// BattleCharacterModel+0x58 → Transform (ESP)""",
"""// BattleCharacterModel+0x58 → Transform (ESP)
// BattleCharacterModel+0xA8 → VectorInputModel (+0x10 _x, +0x14 _y, +0x18 _contains) — ✅ T5"""
))

ok = True
for i, (old, new) in enumerate(EDITS, 1):
    n = src.count(old)
    if n != 1:
        print(f"[edit {i}] FAIL: {n} matches")
        ok = False
    else:
        src = src.replace(old, new)
        print(f"[edit {i}] OK")

if not ok:
    sys.exit(1)

io.open(P, "w", encoding="utf-8", newline="\n").write(src)
print("WRITTEN", P)