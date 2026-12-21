import io, sys

P = r"C:\Users\norum\robrun\NIGHT_LOG.md"
src = io.open(P, encoding="utf-8").read()

# fix cosmetico T4
old4 = "- Commit: (vedi successivo)"
if old4 in src:
    src = src.replace(old4, "- Commit: 71a23c4 (T4: esito) + 3ef4a88 (T4: log timestamp)")
    print("T4 commit line fixed")
else:
    print("T4 commit line: already fixed or missing")

if "## [~01:48] T5" in src:
    print("T5 entry already present — abort")
    sys.exit(1)

COMMIT = sys.argv[1] if len(sys.argv) > 1 else "(vedi successivo)"

ENTRY = """
## [~01:48] T5 — Consumer MoveInput / VectorInputModel — FATTO (via capstone)

- Azione: xref `VectorInputModel` + consumer `MoveInput` (grep mirato dump.cs + disasm capstone di `MoveDirectionSystem.Tick` 0x3875130)
- Esito: FATTO
- Dettaglio:
  - **VectorInputModel** TID 3422 (ns Models.Models.VectorInput): `_x` 0x10 float, `_y` 0x14 float, `_contains` 0x18 bool; get_X 0x793110, get_Y 0x793120, get_Contains 0x8D1410, Set(float,float) 0x4149F50, Clear() 0x4149F40, ctor 0x708710.
  - **Proof capstone consumer**: `MoveDirectionSystem.Tick` (TID 453, RVA 0x3875130, Slot 7) legge `[rcx+0x10]`/`[rcx+0x14]` **inline** (no getter) → costruisce Vector2 → gate Contains/eps → scrive in IMoveDirectionModel/ITransformModel. Cross-check T2: chiama 0x63cc30 dentro guard lazy-init. Listing: tools\\out_t5_mds_tick.txt.
  - Altri consumer: ClearMoveInputSystem.Tick 0x3869340 (TID 406); CharacterControllerInputSystem.Tick 0x37070F0 + WriteInputToDebug 0x3707530 (TID 381); CharacterControllerInputVelocitySystem.Tick 0x37085C0 (TID 382 — consumer MoveSpeedModel = **target speed hook Fase C**); ApplyInputSystem @13391 (+CheckUseItemOnMove @13419); RotationYawSystem @16385 (+GetDesiredYaw @16401, IsMoveInputBlocked @16404); AdaptMoveInputToSprintSystem TID 329 (@13337).
  - ⚠ Grep collision: "MoveInput" = 71 hit su 6+ tipi scollegati (car, enum, packet) vs "VectorInputModel" = 11 hit — usare solo il secondo.
  - Accessor chain BattleCharacterModel: field `<MoveInput>k__BackingField` @197518 (0xA8) → prop @197711 → `get_MoveInput()` @197884.
  - ⇒ External read: `ReadFloat(charat(base+0xA8)+0x10 / +0x14)`, byte 0x18 = contains.
- File toccati: dump\\STRUCTS.h (block T5: RVA VectorInput+consumer, 6 TID, struct VectorInputModel, linea CATENA), dump\\ANALISI_CLASSI.md (sezione MOVIMENTO + APERTI tickato), tools\\t5_structs_patch.py, tools\\out_t5_*.txt
- Commit: %s
""" % COMMIT

src = src.rstrip("\n") + "\n" + ENTRY
io.open(P, "w", encoding="utf-8", newline="\n").write(src)
print("APPENDED T5 entry to", P)