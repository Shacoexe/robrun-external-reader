# OFFSET_CROSSCHECK.md — T5: offset B7T (nov) vs nostro dump (dic 18/12)
> 22/12/2026 ~13:50 — toolbox, zero esecuzione gioco. Lab: `C:\Users\norum\re_rob\`
> Scope: validare gli offset del sorgente cheat B7T (bettel78o2, thread UC "[Source] ROB RUN EXTARNL", post 18/12) contro il **nostro** dump Il2CppDumper del build post-update 12/18.

## 0. Base di confronto (prove di provenienza)
| Artefatto | Valore |
|---|---|
| dump.cs sorgente dichiarato header B7T | build **26866884** · sha256 `fd0a0763db66ff3094161e9d24227e310715a4c9b9d4e00426a701fbf565669e` (nov) |
| GameAssembly dichiarato header B7T | sha256 `2dc3326915eb1e62e86dee32d9fd64f8020623f6220de747272cd7ade767b5cf` |
| **nostro dump.cs** (`C:\Users\norum\robrun\dump\dump.cs`) | 74.377.281 B, 1.889.190 righe · sha256 `5ea001adbbce604be8968420f743aaaab856530ab9811eb19dcb1b5db4ed0523` → **DIVERSO = re-dump post-update 12/18** ✅ il cross-check ha senso |
| Header analizzati | `robrun_offsets.h` (45 field + 7 SF) · `robrun_sdk_offsets.h` (177 field) · `rr_native_offsets.h` (4 native) = **233 simboli** |
| Method TID check | TID WorldModel 3349 / WorldEntitiesModel 3364 / HealthModel 3946 / BattleCharacterModel 4336 — **identici** B7T vs nostro dump |

Metodo: parsing dei 3 header → indice completo field-offset di dump.cs per classe (sandbox JS, fs) → match per `Classa.Field`. grep/findstr su dump.cs inutile (file 74 MB sopra il cap del grep-tool, 0 hit silenziosi) → sandbox Node con fs. Raw: `t5_crosscheck_raw.txt`.

## 1. Semi noti — validati ✅ (tutti 5+3 reggono)
| Simbolo / seme | B7T (nov) | Nostro dump (dic) | Esito |
|---|---|---|---|
| HealthModel.Damage (RVA metodo) | 0x41DF370 | 0x41DF370 (dump.cs L178367, VA 0x1841DF370) | ✅ |
| HealthModel.Heal | 0x41DF420 | 0x41DF420 (L178370) | ✅ |
| HealthModel.SetHealth | 0x41DF4E0 | 0x41DF4E0 (L178364) | ✅ |
| FireModel.Start | 0x4213A20 | 0x4213A20 (L179119) | ✅ |
| FireModel.Stop | 0x4213A70 | 0x4213A70 (L179122) | ✅ |
| BattleCharacterModel.Id | 0x38 | 0x38 | ✅ |
| BattleCharacterModel.Transform | 0x58 | 0x58 | ✅ |
| BattleCharacterModel.DamageImmuneModel | 0x110 | 0x110 (L197544) ⭐ | ✅ |

## 2. Verdetto numerico
| Esito | Count | % |
|---|---|---|
| ✅ MATCH | 203 | 87% |
| ⚠️ DIFF (offset spostato) | 13 | |
| ❌ RIMOSSO (campo/classe gone) | 4 | |
| 🔤 RENAMED (trovato sotto nuovo nome) | 2 | |
| ➖ n/a (SF diagnostic + native bin-RVA) | 11 | |

**203/216 field-symbol verificabili reggono (94%).** I 13 DIFF + 4 field rimossi/rinominati = lista di re-validazione post-update 12/18.

## 3. I DIVERGENTI — da re-validare nell'external reader ⚠️
### 3a. Cluster BattleCharacterModel — shift +8 da 0x1C8 in poi (un campo nuovo inserito tra 0xC0 e 0x1C8 nel build dic)
| Simbolo | B7T (nov) | Dump (dic) | Δ |
|---|---|---|---|
| CHAR_INVEH (InVehicleModel) | 0x1C8 | **0x1D0** | +8 |
| CHAR_STATE (StateModel) | 0x1E0 | **0x1E8** | +8 |
| CHAR_STANCE (BattleStanceModel) | 0x1F0 | **0x1F8** | +8 |
| CHAR_PBM (PlayerBattleModel) | 0x258 | **0x260** | +8 |
| CHAR_KNOCKOUT (KnockoutModel) | 0x298 | **0x2A0** | +8 |
| AL_PROLONGED (ProlongedInteractionModel) | 0x340 | **0x348** | +8 |
> Tutto ciò sopra 0x1C0 (Id 0x38, Data 0x40, Config 0x48, Transform 0x58, Private 0x10, IsDead 0xF0, Weapon 0x150, Crouch 0x160…) è **intatto** ✅. Coerenza: STRUCTS.h nostro (build dic) già riporta InVehicle 0x1D0 / Knockout 0x2A0 / Role 0x210 → **il nostro reader è già sui valori giusti**; i valori B7T vanno riscritti solo se si portano header/offset dal sorgente B7T.

### 3b. Bootstrap / altri — i più critici
| Simbolo | B7T (nov) | Dump (dic) | Δ | Nota |
|---|---|---|---|---|
| **GAME_MODEL** (Game.\<GameModel\>) | 0xD8 | **0xE0** | +8 | ⭐ catena bootstrap Game→GameModel→BattleModel. STRUCTS.h nostro già 0xE0 ✅ |
| FC_VCAM_STATE (VCam.m_State) | 0x108 | **0x130** | +0x28 | Cinemachine riscritto |
| FC_BRAIN_FRAME (Brain.m_LastFrameUpdated) | 0x78 | **0x70** | −8 | |
| FC_GAME_MIX_STATE (TPSO MixingCamera._state) | 0xC0 | **0xB8** | −8 | |
| AL_REFERENCES_ITEMS (References.InventoryItemDescriptions) | 0x658 | **0x670** | +0x18 | |
| SLOT_USER_ID (SlotData.EOSProductUserId) | 0x40 | **0x38** | −8 | Nickname rimosso → shift |
| PARTY_PLAYER_MEMBER (PartyModel.PlayerPartyModel) | 0x68 | **0x80** | +0x18 | |

### 3c. Rimossi / rinominati (Cinemachine + voice + slot)
| Simbolo | B7T | Dump dic | Esito |
|---|---|---|---|
| FC_BRAIN_ACTIVE (mActiveCameraPreviousFrame 0xA0) | 0xA0 | assente | ❌ rimosso |
| CAMERA_BRAIN_STATE (CurrentCameraState 0xB0) | 0xB0 | m_CameraState **0x90** | 🔤 rinominato |
| FC_MIX_STATE (MixingCamera.m_State 0xC8) | 0xC8 | m_CameraState **0x228** | 🔤 rinominato |
| FC_BLEND_STATE (BlendListCamera.m_State 0xE0) | 0xE0 | classe assente | ❌ rimosso |
| VOICE_HIDE_ID (VCBattleParticipant.HideObjectEntityId 0x64) | 0x64 | assente | ❌ rimosso |
| SLOT_NICKNAME (SlotData.Nickname 0x30) | 0x30 | assente (0x30 = ClanTag ora) | ❌ rimosso |

## 4. Fuori scope field-map (11)
7 × `RR_SF_*` (diagnostic method-ref RVA, marcati "do not identify active instances" nello stesso header B7T) + 4 × `RR_NATIVE_*` (RVA binario GameAssembly) → non confrontabili via field-map; riverificare via script.json/ghidra se servono. Nota: `RR_SF_WORLDMODEL == RR_SF_BATTLECHARACTERMODEL == 0x8206828` (stesso valore, sospetto già nel sorgente B7T — "1/20" e "1/106" method refs).

## 5. VERDETTO T5
**Quanti reggono: 203/233 totali (203/216 field-simboli = 94%).**
- Catena ESP completa del external reader (GameModels slot → References → … → WorldModel+0x38 → WorldEntitiesModel+0x18 dict → BattleCharacter Id 0x38 / Transform 0x58 / Private 0x10→Health → DamageImmune 0x110) **interamente MATCH** → l'external reader nostro non va riscritto; i semis Damage/Heal/SetHealth/FireModel Start/Stop sono RVA invariati nel re-dump.
- **Da riscrivere se si importano offset dal sorgente B7T**: i 13 DIFF (in primicia il cluster BattleCharacterModel +8 e GAME_MODEL 0xD8→0xE0) + i 6 rimossi/rinominati (funzionalità colpite: freecam Cinemachine blend-list, voice hide-object, nickname in slot list).
- I divergenti sono tutti coerenti con un unico re-dump 12/18 (hash dump.cs diverso, TID identici, zero collisioni di classe) — nessuna anomalia di provenienza.

## 6. Tabella completa (233 simboli)
| simbolo | B7T (nov) | nostro dump (dic) | match | path |
|---|---|---|---|---|
| `RR_OFF_WORLD_ENTITIES` | `0x38` | `0x38` | ✅ | `WorldModel.<WorldEntitiesModel>k__BackingField` · L150644 |
| `RR_OFF_WEM_BATTLE_CHARS` | `0x18` | `0x18` | ✅ | `WorldEntitiesModel._battleCharacters` · L151244 |
| `RR_OFF_WEM_VEHICLES` | `0x58` | `0x58` | ✅ | `WorldEntitiesModel._vehicles` · L151252 |
| `RR_OFF_CHAR_ID` | `0x38` | `0x38` | ✅ | `BattleCharacterModel.<Id>k__BackingField` · L197490 |
| `RR_OFF_CHAR_DATA` | `0x40` | `0x40` | ✅ | `BattleCharacterModel.<Data>k__BackingField` · L197492 |
| `RR_OFF_CHAR_CONFIG` | `0x48` | `0x48` | ✅ | `BattleCharacterModel.<Config>k__BackingField` · L197494 |
| `RR_OFF_CHAR_TRANSFORM` | `0x58` | `0x58` | ✅ | `BattleCharacterModel.<Transform>k__BackingField` · L197498 |
| `RR_OFF_CHAR_REPL_TRANSFORM` | `0x60` | `0x60` | ✅ | `BattleCharacterModel.<ReplicatedTransform>k__BackingField` · L197500 |
| `RR_OFF_CHAR_ISDEAD` | `0xF0` | `0xF0` | ✅ | `BattleCharacterModel.<IsDead>k__BackingField` · L197536 |
| `RR_OFF_CHAR_PRIVATE` | `0x10` | `0x10` | ✅ | `BattleCharacterModel.<PrivateModel>k__BackingField` · L197480 |
| `RR_OFF_CTM_X` | `0x10` | `0x10` | ✅ | `CharacterTransformModel.<X>k__BackingField` · L157302 |
| `RR_OFF_CTM_Y` | `0x14` | `0x14` | ✅ | `CharacterTransformModel.<Y>k__BackingField` · L157304 |
| `RR_OFF_CTM_Z` | `0x18` | `0x18` | ✅ | `CharacterTransformModel.<Z>k__BackingField` · L157306 |
| `RR_OFF_CTM_PITCH` | `0x1C` | `0x1C` | ✅ | `CharacterTransformModel.<Pitch>k__BackingField` · L157308 |
| `RR_OFF_CTM_YAW` | `0x20` | `0x20` | ✅ | `CharacterTransformModel.<Yaw>k__BackingField` · L157310 |
| `RR_OFF_CTM_ROLL` | `0x24` | `0x24` | ✅ | `CharacterTransformModel.<Roll>k__BackingField` · L157312 |
| `RR_OFF_TRANSFORM_X` | `0x10` | `0x10` | ✅ | `TransformModel._x` · L157417 |
| `RR_OFF_TRANSFORM_Y` | `0x18` | `0x18` | ✅ | `TransformModel._y` · L157418 |
| `RR_OFF_TRANSFORM_Z` | `0x20` | `0x20` | ✅ | `TransformModel._z` · L157419 |
| `RR_OFF_TRANSFORM_RX` | `0x28` | `0x28` | ✅ | `TransformModel._rx` · L157420 |
| `RR_OFF_TRANSFORM_RY` | `0x30` | `0x30` | ✅ | `TransformModel._ry` · L157421 |
| `RR_OFF_TRANSFORM_RZ` | `0x38` | `0x38` | ✅ | `TransformModel._rz` · L157422 |
| `RR_OFF_RTRANSFORM_POS` | `0x10` | `0x10` | ✅ | `CharacterReplicatedTransformModel._position` · L185131 |
| `RR_OFF_RTRANSFORM_RX` | `0x18` | `0x18` | ✅ | `CharacterReplicatedTransformModel._rx` · L185132 |
| `RR_OFF_RTRANSFORM_RY` | `0x20` | `0x20` | ✅ | `CharacterReplicatedTransformModel._ry` · L185133 |
| `RR_OFF_RTRANSFORM_RZ` | `0x28` | `0x28` | ✅ | `CharacterReplicatedTransformModel._rz` · L185134 |
| `RR_OFF_DATA_COMMON` | `0x20` | `0x20` | ✅ | `BattleCharacterData.<CommonData>k__BackingField` · L214054 |
| `RR_OFF_DATA_PRIVATE` | `0x28` | `0x28` | ✅ | `BattleCharacterData.<PrivateData>k__BackingField` · L214056 |
| `RR_OFF_DATA_PUBLIC` | `0x30` | `0x30` | ✅ | `BattleCharacterData.<PublicData>k__BackingField` · L214058 |
| `RR_OFF_COMMON_ROLE` | `0x20` | `0x20` | ✅ | `BattleCharacterCommonData.<Role>k__BackingField` · L213586 |
| `RR_OFF_PRIVATE_HEALTH` | `0x38` | `0x38` | ✅ | `BattleCharacterPrivateData.<Health>k__BackingField` · L214128 |
| `RR_OFF_PUBLIC_ARMOR` | `0x38` | `0x38` | ✅ | `BattleCharacterPublicData.<HasArmor>k__BackingField` · L214540 |
| `RR_OFF_CHAR_WEAPON` | `0x150` | `0x150` | ✅ | `BattleCharacterModel.<Weapon>k__BackingField` · L197560 |
| `RR_OFF_CHAR_CROUCH` | `0x160` | `0x160` | ✅ | `BattleCharacterModel.<CrouchModel>k__BackingField` · L197564 |
| `RR_OFF_CHAR_STANCE` | `0x1F0` | `0x1F8` | ⚠️ **DIVERGE** | `BattleCharacterModel.<BattleStanceModel>k__BackingField` · L197602 |
| `RR_OFF_CHAR_PBM` | `0x258` | `0x260` | ⚠️ **DIVERGE** | `BattleCharacterModel.<PlayerBattleModel>k__BackingField` · L197628 |
| `RR_OFF_WEAPON_ITEM` | `0x10` | `0x10` | ✅ | `WeaponModel._itemInHands` · L153367 |
| `RR_OFF_CROUCH_BOOL` | `0x10` | `0x10` | ✅ | `CrouchModel._isCrouching` · L182036 |
| `RR_OFF_STANCE_REF` | `0x18` | `0x18` | ✅ | `BattleStanceModel._battleStance` · L195309 |
| `RR_OFF_PBM_DATA` | `0x10` | `0x10` | ✅ | `PlayerBattleModel.<Data>k__BackingField` · L168254 |
| `RR_OFF_CAM_POS` | `0x10` | `0x10` | ✅ | `BattleCameraModel.<Position>k__BackingField` · L338443 |
| `RR_OFF_CAM_ROT` | `0x1C` | `0x1C` | ✅ | `BattleCameraModel.<Orientation>k__BackingField` · L338445 |
| `RR_OFF_CAM_FWD` | `0x3C` | `0x3C` | ✅ | `BattleCameraModel.<Forward>k__BackingField` · L338449 |
| `RR_OFF_CAM_RIGHT` | `0x48` | `0x48` | ✅ | `BattleCameraModel.<Right>k__BackingField` · L338451 |
| `RR_OFF_CAM_UP` | `0x54` | `0x54` | ✅ | `BattleCameraModel.<Up>k__BackingField` · L338453 |
| `RR_OFF_CAM_DIST` | `0x60` | `0x60` | ✅ | `BattleCameraModel.<DistanceToFollowTarget>k__BackingField` · L338455 |
| `RR_OFF_HEALTH_VALUE` | `0x10` | `0x10` | ✅ | `HealthModel._health` · L178325 |
| `RR_OFF_HEALTH_DEAD` | `0x18` | `0x18` | ✅ | `HealthModel._isDead` · L178326 |
| `RR_OFF_HEALTH_MAX` | `0x20` | `0x20` | ✅ | `HealthModel._maxAmount` · L178327 |
| `RR_SF_USEENTITYCOMMANDDESCRIPTION` | `0x81E76E8` | `n/a` | ➖ n/a | `null.null` |
| `RR_SF_INVENTORYSLOT` | `0x8277570` | `n/a` | ➖ n/a | `null.null` |
| `RR_SF_GAMEMODELS` | `0x81B8870` | `n/a` | ➖ n/a | `null.null` |
| `RR_SF_WORLDMODEL` | `0x8206828` | `n/a` | ➖ n/a | `null.null` |
| `RR_SF_BATTLECAMERAMODEL` | `0x823C210` | `n/a` | ➖ n/a | `null.null` |
| `RR_SF_WORLDENTITIESMODEL` | `0x82486C0` | `n/a` | ➖ n/a | `null.null` |
| `RR_SF_BATTLECHARACTERMODEL` | `0x8206828` | `n/a` | ➖ n/a | `null.null` |
| `RR_OFF_FC_OWNER_MODEL` | `0xE0` | `0xE0` | ✅ | `BattleUpdater._battleModel` · L246287 |
| `RR_OFF_FC_OWNER_INPUT` | `0x38` | `0x38` | ✅ | `BattleUpdater._battleInputDataModel` · L246266 |
| `RR_OFF_FC_OWNER_AIM` | `0x1C0` | `0x1C0` | ✅ | `BattleUpdater._battleAimTargetUpdater` · L246315 |
| `RR_OFF_FC_TARGET_UPDATER` | `0x70` | `0x70` | ✅ | `BattleUpdater._targetUpdater` · L246273 |
| `RR_OFF_FC_VEH_TARGET_UPDATER` | `0x78` | `0x78` | ✅ | `BattleUpdater._inVehicleTargetUpdater` · L246274 |
| `RR_OFF_FC_TARGET_FILTERS` | `0x10` | `0x10` | ✅ | `TargetUpdater._filters` · L236297 |
| `RR_OFF_FC_TARGET_MODEL` | `0x18` | `0x18` | ✅ | `TargetUpdater._targetModel` · L236298 |
| `RR_OFF_FC_BATTLE_TARGET` | `0x1A0` | `0x1A0` | ✅ | `BattleModel.<TargetModel>k__BackingField` · L240976 |
| `RR_OFF_FC_BATTLE_VEH_TARGET` | `0x1A8` | `0x1A8` | ✅ | `BattleModel.<InVehicleTargetModel>k__BackingField` · L240978 |
| `RR_OFF_FC_FILTER_SUBSYSTEMS` | `0x28` | `0x28` | ✅ | `TargetSubsystemFilters._subsystems` · L294030 |
| `RR_OFF_FC_GAME_MIX_STATE` | `0xC0` | `0xB8` | ⚠️ **DIVERGE** | `MixingCamera._state` · L1852187 |
| `RR_OFF_FC_BRAIN_ACTIVE` | `0xA0` | `—` | ❌ rimosso | `CinemachineBrain.mActiveCameraPreviousFrame` |
| `RR_OFF_FC_BRAIN_FRAME` | `0x78` | `0x70` | ⚠️ **DIVERGE** | `CinemachineBrain.m_LastFrameUpdated` · L1400509 |
| `RR_OFF_CAMERA_BRAIN_STATE` | `0xB0` | `0x90` | 🔤 rinominato | `CinemachineBrain.<CurrentCameraState>k__BackingField` |
| `RR_OFF_AIM_GAME_GLOBAL` | `0x30` | `0x30` | ✅ | `GameModel.<GlobalModel>k__BackingField` · L1566216 |
| `RR_OFF_AIM_GLOBAL_SENSITIVITY` | `0x58` | `0x58` | ✅ | `GlobalModel.<SensitivityModel>k__BackingField` · L418498 |
| `RR_OFF_AIM_WEAPON_SENSITIVITY` | `0x18` | `0x18` | ✅ | `SensitivityModel.<WeaponValue>k__BackingField` · L416909 |
| `RR_OFF_BATTLE_NETWORK` | `0x218` | `0x218` | ✅ | `BattleModel.<NetworkConnectionStatusModel>k__BackingField` · L241006 |
| `RR_OFF_NETWORK_PACKET` | `0x10` | `0x10` | ✅ | `NetworkConnectionStatusModel.<LostPacket>k__BackingField` · L251389 |
| `RR_OFF_NETWORK_INPUT` | `0x14` | `0x14` | ✅ | `NetworkConnectionStatusModel.<LostInput>k__BackingField` · L251391 |
| `RR_OFF_NETWORK_PING` | `0x18` | `0x18` | ✅ | `NetworkConnectionStatusModel.<Ping>k__BackingField` · L251393 |
| `RR_OFF_NETWORK_CONNECTED` | `0x20` | `0x20` | ✅ | `NetworkConnectionStatusModel.<HasConnection>k__BackingField` · L251395 |
| `RR_OFF_FC_VCAM_STATE` | `0x108` | `0x130` | ⚠️ **DIVERGE** | `CinemachineVirtualCamera.m_State` · L1411038 |
| `RR_OFF_FC_MIX_STATE` | `0xC8` | `0x228` | 🔤 rinominato | `CinemachineMixingCamera.m_State` |
| `RR_OFF_FC_BLEND_STATE` | `0xE0` | `—` | ❌ rimosso | `CinemachineBlendListCamera.m_State` |
| `RR_OFF_AL_PROLONGED` | `0x340` | `0x348` | ⚠️ **DIVERGE** | `BattleCharacterModel.<ProlongedInteractionModel>k__BackingField` · L197686 |
| `RR_OFF_AL_PROCESS` | `0x20` | `0x20` | ✅ | `ProlongedInteractionModel._mutuallyExclusiveProcess` · L165099 |
| `RR_OFF_AL_PROCESS_ID` | `0x10` | `0x10` | ✅ | `ProlongedInteractionModel._entityId` · L165097 |
| `RR_OFF_AL_PRIVATE_DATA` | `0x28` | `0x28` | ✅ | `BattleCharacterData.<PrivateData>k__BackingField` · L214056 |
| `RR_OFF_AL_INV_ITEMS` | `0x20` | `0x20` | ✅ | `BattleCharacterPrivateData.<InventoryItems>k__BackingField` · L214122 |
| `RR_OFF_AL_INVENTORY` | `0x20` | `0x20` | ✅ | `InventoryItemsData.<Inventory>k__BackingField` · L217071 |
| `RR_OFF_AL_INV_DESC` | `0x28` | `0x28` | ✅ | `InventoryData.<Description>k__BackingField` · L217017 |
| `RR_OFF_AL_INV_WIDTH` | `0x20` | `0x20` | ✅ | `InventoryCellsSizeDescription.<LineLength>k__BackingField` · L93079 |
| `RR_OFF_AL_INV_HEIGHT` | `0x24` | `0x24` | ✅ | `InventoryCellsSizeDescription.<LinesCount>k__BackingField` · L93081 |
| `RR_OFF_AL_ITEM_SIZE` | `0x24` | `0x24` | ✅ | `InventoryItemDescription.<CellsSize>k__BackingField` · L93340 |
| `RR_OFF_AL_ITEM_STACK` | `0x2C` | `0x2C` | ✅ | `InventoryItemDescription.<StackSize>k__BackingField` · L93342 |
| `RR_OFF_AL_ITEM_STACKABLE` | `0x34` | `0x34` | ✅ | `InventoryItemDescription.<IsStackable>k__BackingField` · L93346 |
| `RR_OFF_AL_ITEM_RARITY` | `0x30` | `0x30` | ✅ | `InventoryItemDescription.<Rarity>k__BackingField` · L93344 |
| `RR_OFF_AL_REFERENCES_ITEMS` | `0x658` | `0x670` | ⚠️ **DIVERGE** | `References.<InventoryItemDescriptions>k__BackingField` · L146351 |
| `RR_OFF_AL_STATIC_LOOT` | `0x98` | `0x98` | ✅ | `WorldEntitiesModel._staticLootObjects` · L151260 |
| `RR_OFF_AL_RANDOM_LOOT` | `0xA0` | `0xA0` | ✅ | `WorldEntitiesModel._randomLootObjects` · L151261 |
| `RR_OFF_AL_NODES` | `0xB0` | `0xB0` | ✅ | `WorldEntitiesModel._lootNodes` · L151263 |
| `RR_OFF_AL_TAKEN` | `0x10` | `0x10` | ✅ | `LootObjectModel._isTaken` · L172938 |
| `RR_OFF_AL_STATIC_DESC` | `0x18` | `0x18` | ✅ | `StaticLootObjectModel.<Description>k__BackingField` · L172967 |
| `RR_OFF_AL_RANDOM_DESC` | `0x20` | `0x20` | ✅ | `RandomLootObjectModel.<Description>k__BackingField` · L172992 |
| `RR_OFF_AL_RANDOM_ITEM` | `0x18` | `0x18` | ✅ | `RandomLootObjectModel._item` · L172990 |
| `RR_OFF_AL_STATIC_ITEM` | `0x28` | `0x28` | ✅ | `StaticLootObjectDescription.<LootObjectItemDescriptionFunc>k__BackingField` · L87653 |
| `RR_OFF_AL_STATIC_POS` | `0x30` | `0x30` | ✅ | `StaticLootObjectDescription.<Position>k__BackingField` · L87655 |
| `RR_OFF_AL_STATIC_POINT` | `0x4C` | `0x4C` | ✅ | `StaticLootObjectDescription.<InteractPoint>k__BackingField` · L87659 |
| `RR_OFF_AL_RANDOM_POS` | `0x24` | `0x24` | ✅ | `RandomLootObjectDescription.<Position>k__BackingField` · L87549 |
| `RR_OFF_AL_RANDOM_POINT` | `0x40` | `0x40` | ✅ | `RandomLootObjectDescription.<InteractPoint>k__BackingField` · L87553 |
| `RR_OFF_AL_LOOT_ITEM` | `0x20` | `0x20` | ✅ | `LootObjectItemDescription.<ItemDescriptionFunc>k__BackingField` · L87437 |
| `RR_OFF_AL_LOOT_COUNT` | `0x28` | `0x28` | ✅ | `LootObjectItemDescription.<Count>k__BackingField` · L87439 |
| `RR_OFF_AL_LOOT_TIME` | `0x30` | `0x30` | ✅ | `LootObjectItemDescription.<TakeTime>k__BackingField` · L87443 |
| `RR_OFF_AL_LOOT_COST` | `0x40` | `0x40` | ✅ | `LootObjectItemDescription.<CostItemDescriptionFunc>k__BackingField` · L87447 |
| `RR_OFF_WEM_SECURITY_PANELS` | `0xB8` | `0xB8` | ✅ | `WorldEntitiesModel._securityPanels` · L151264 |
| `RR_OFF_ALARM_PANEL_DESC` | `0x18` | `0x18` | ✅ | `SecurityPanelModel.<Description>k__BackingField` · L160710 |
| `RR_OFF_ALARM_PANEL_HACKED` | `0x10` | `0x10` | ✅ | `SecurityPanelModel._isHacked` · L160708 |
| `RR_OFF_ALARM_DESC_ID` | `0x20` | `0x20` | ✅ | `LocationPanelDescription.<EntityId>k__BackingField` · L78232 |
| `RR_OFF_ALARM_DESC_POS` | `0x30` | `0x30` | ✅ | `LocationPanelDescription.<Position>k__BackingField` · L78236 |
| `RR_OFF_WEM_BUILDINGS` | `0x190` | `0x190` | ✅ | `WorldEntitiesModel._buildings` · L151291 |
| `RR_OFF_BUILDING_ID` | `0x38` | `0x38` | ✅ | `BuildingModel.<Id>k__BackingField` · L190487 |
| `RR_OFF_BUILDING_CAMERAS` | `0x70` | `0x70` | ✅ | `BuildingModel.<CamerasModel>k__BackingField` · L190501 |
| `RR_OFF_SECURITY_CAMERA_LIST` | `0x18` | `0x18` | ✅ | `CamerasModel._models` · L190124 |
| `RR_OFF_SECURITY_CAMERA_DESC` | `0x28` | `0x28` | ✅ | `CameraModel.<Description>k__BackingField` · L190164 |
| `RR_OFF_SECURITY_CAMERA_BROKEN` | `0x10` | `0x10` | ✅ | `CameraModel._isBroken` · L190160 |
| `RR_OFF_CAMERA_DESC_ID` | `0x20` | `0x20` | ✅ | `LocationCameraDescription.<EntityId>k__BackingField` · L123312 |
| `RR_OFF_CAMERA_DESC_POS` | `0x30` | `0x30` | ✅ | `LocationCameraDescription.<Position>k__BackingField` · L123316 |
| `RR_OFF_CAMERA_DESC_ROT` | `0x3C` | `0x3C` | ✅ | `LocationCameraDescription.<Orientation>k__BackingField` · L123318 |
| `RR_OFF_CAMERA_DESC_ZONES` | `0x50` | `0x50` | ✅ | `LocationCameraDescription.<ZoneObbs>k__BackingField` · L123320 |
| `RR_OFF_WEM_CONTAINERS` | `0x20` | `0x20` | ✅ | `WorldEntitiesModel._containers` · L151245 |
| `RR_OFF_WEM_DROPPED_LOOT` | `0x38` | `0x38` | ✅ | `WorldEntitiesModel._loots` · L151248 |
| `RR_OFF_WEM_VEHICLE_LOOT` | `0x40` | `0x40` | ✅ | `WorldEntitiesModel._vehicleLoots` · L151249 |
| `RR_OFF_WEM_DOORS` | `0x48` | `0x48` | ✅ | `WorldEntitiesModel._doors` · L151250 |
| `RR_OFF_WEM_CARS` | `0x60` | `0x60` | ✅ | `WorldEntitiesModel._cars` · L151253 |
| `RR_OFF_WEM_HELICOPTERS` | `0x68` | `0x68` | ✅ | `WorldEntitiesModel._helicopters` · L151254 |
| `RR_OFF_WEM_HIDE_OBJECTS` | `0x1B0` | `0x1B0` | ✅ | `WorldEntitiesModel._hideObjects` · L151295 |
| `RR_OFF_CONTAINER_POS` | `0x28` | `0x28` | ✅ | `ContainerModel.<PositionModel>k__BackingField` · L182717 |
| `RR_OFF_DOOR_STATE` | `0x30` | `0x30` | ✅ | `DoorModel.<State>k__BackingField` · L180335 |
| `RR_OFF_DOOR_POS` | `0x38` | `0x38` | ✅ | `DoorModel.<Position>k__BackingField` · L180337 |
| `RR_OFF_DOOR_STATE_DATA` | `0x10` | `0x10` | ✅ | `DoorStateModel._state` · L180085 |
| `RR_OFF_DROPPED_LOOT_POS` | `0x28` | `0x28` | ✅ | `LootModel.<InteractPositionModel>k__BackingField` · L173212 |
| `RR_OFF_VEHICLE_LOOT_POS` | `0x28` | `0x28` | ✅ | `VehicleLootModel.<InteractPositionModel>k__BackingField` · L155001 |
| `RR_OFF_POS_X` | `0x10` | `0x10` | ✅ | `PositionModel.<X>k__BackingField` · L165427 |
| `RR_OFF_POS_Y` | `0x14` | `0x14` | ✅ | `PositionModel.<Y>k__BackingField` · L165429 |
| `RR_OFF_POS_Z` | `0x18` | `0x18` | ✅ | `PositionModel.<Z>k__BackingField` · L165431 |
| `RR_OFF_INTERACT_POS_X` | `0x10` | `0x10` | ✅ | `InteractPositionModel.<X>k__BackingField` · L176340 |
| `RR_OFF_INTERACT_POS_Y` | `0x14` | `0x14` | ✅ | `InteractPositionModel.<Y>k__BackingField` · L176342 |
| `RR_OFF_INTERACT_POS_Z` | `0x18` | `0x18` | ✅ | `InteractPositionModel.<Z>k__BackingField` · L176344 |
| `RR_OFF_LOOK_MODEL` | `0x70` | `0x70` | ✅ | `BattleCharacterModel.<LookDirection>k__BackingField` · L197504 |
| `RR_OFF_CHAR_SKELETON` | `0x138` | `0x138` | ✅ | `BattleCharacterModel.<SkeletonModel>k__BackingField` · L197554 |
| `RR_OFF_CHAR_INVEH` | `0x1C8` | `0x1D0` | ⚠️ **DIVERGE** | `BattleCharacterModel.<InVehicleModel>k__BackingField` · L197592 |
| `RR_OFF_CHAR_STATE` | `0x1E0` | `0x1E8` | ⚠️ **DIVERGE** | `BattleCharacterModel.<StateModel>k__BackingField` · L197598 |
| `RR_OFF_CHAR_KNOCKOUT` | `0x298` | `0x2A0` | ⚠️ **DIVERGE** | `BattleCharacterModel.<KnockoutModel>k__BackingField` · L197644 |
| `RR_OFF_COMMON_ITEM_IN_HANDS` | `0xB8` | `0xB8` | ✅ | `BattleCharacterCommonData.<ItemInHands>k__BackingField` · L213624 |
| `RR_OFF_INVEH_ID` | `0x10` | `0x10` | ✅ | `InVehicleModel._entityId` · L177051 |
| `RR_OFF_INVEH_TYPE` | `0x20` | `0x20` | ✅ | `InVehicleModel._vehicleType` · L177053 |
| `RR_OFF_STATE_HIDDEN` | `0x20` | `0x20` | ✅ | `BattleCharacterStateModel._characterHiddenStateModel` · L196156 |
| `RR_OFF_HIDDEN_ID_DATA` | `0x10` | `0x10` | ✅ | `CharacterHideObjectStateModel._hideObjectEntityIdData` · L185497 |
| `RR_OFF_HIDE_DESC` | `0x18` | `0x18` | ✅ | `HideObjectModel.<Description>k__BackingField` · L177420 |
| `RR_OFF_HIDE_DESC_ID` | `0x20` | `0x20` | ✅ | `LocationHideObjectDescription.<EntityId>k__BackingField` · L96319 |
| `RR_OFF_HIDE_DESC_POS` | `0x30` | `0x30` | ✅ | `LocationHideObjectDescription.<Position>k__BackingField` · L96323 |
| `RR_OFF_HIDE_DESC_TYPE` | `0x28` | `0x28` | ✅ | `LocationHideObjectDescription.<HideObjectDescriptionFunc>k__BackingField` · L96321 |
| `RR_OFF_HIDE_OCCUPANT` | `0x10` | `0x10` | ✅ | `HideObjectModel._entityId` · L177418 |
| `RR_OFF_HIDE_DESC_ROT` | `0x3C` | `0x3C` | ✅ | `LocationHideObjectDescription.<Orientation>k__BackingField` · L96325 |
| `RR_OFF_HIDE_DESC_INTERACT` | `0x4C` | `0x4C` | ✅ | `LocationHideObjectDescription.<InteractPoint>k__BackingField` · L96327 |
| `RR_OFF_BATTLE_VOICE_ROOM` | `0x630` | `0x630` | ✅ | `BattleModel.<VoiceChatBattleRoomModel>k__BackingField` · L241268 |
| `RR_OFF_BATTLE_PLAYER_SLOTS` | `0x4D0` | `0x4D0` | ✅ | `BattleModel.<BattleCharacterSlotsModel>k__BackingField` · L241180 |
| `RR_OFF_VOICE_ROOM_PARTICIPANTS` | `0x38` | `0x38` | ✅ | `VoiceChatRoomModel.ParticipantsModel` · L424868 |
| `RR_OFF_VOICE_STRING_MAP` | `0x18` | `0x18` | ✅ | `VoiceChatParticipantsModel._participantStringIdToModels` · L424705 |
| `RR_OFF_VOICE_SLOT` | `0x38` | `0x38` | ✅ | `VoiceChatBattleParticipantModel.<SlotDescription>k__BackingField` · L258167 |
| `RR_OFF_VOICE_HIDE_ID` | `0x64` | `—` | ❌ rimosso | `VoiceChatBattleParticipantModel.<HideObjectEntityId>k__BackingField` |
| `RR_OFF_VOICE_USER_ID` | `0x18` | `0x18` | ✅ | `VoiceChatRoomParticipantModel.<ProductUserIdString>k__BackingField` · L424926 |
| `RR_OFF_VOICE_SPEAKING` | `0x21` | `0x21` | ✅ | `VoiceChatRoomParticipantModel.<IsSpeaking>k__BackingField` · L424930 |
| `RR_OFF_SLOTS_DICTIONARY` | `0x10` | `0x10` | ✅ | `BattleCharacterSlotsModel._slots` · L196332 |
| `RR_OFF_SLOT_DATA` | `0x10` | `0x10` | ✅ | `BattleCharacterSlotModel._data` · L196258 |
| `RR_OFF_SLOT_DESC` | `0x18` | `0x18` | ✅ | `BattleCharacterSlotModel.<Description>k__BackingField` · L196260 |
| `RR_OFF_SLOT_ENTITY_ID` | `0x20` | `0x20` | ✅ | `BattleCharacterSlotData.<EntityId>k__BackingField` · L214589 |
| `RR_OFF_SLOT_NICKNAME` | `0x30` | `—` | ❌ rimosso | `BattleCharacterSlotData.<Nickname>k__BackingField` |
| `RR_OFF_SLOT_USER_ID` | `0x40` | `0x38` | ⚠️ **DIVERGE** | `BattleCharacterSlotData.<EOSProductUserId>k__BackingField` · L214595 |
| `RR_OFF_SEATS_DATA` | `0x10` | `0x10` | ✅ | `VehicleSeatsModel._data` · L154808 |
| `RR_OFF_SEAT_OCCUPIED` | `0x20` | `0x20` | ✅ | `VehicleSeatData.<Occupied>k__BackingField` · L221634 |
| `RR_OFF_SEAT_ENTITY_ID` | `0x28` | `0x28` | ✅ | `VehicleSeatData.<EntityId>k__BackingField` · L221636 |
| `RR_OFF_CAR_ID` | `0x10` | `0x10` | ✅ | `CarModel.<Id>k__BackingField` · L189140 |
| `RR_OFF_CAR_OWNER_ROLE` | `0x48` | `0x48` | ✅ | `CarModel.<OwnerRole>k__BackingField` · L189154 |
| `RR_OFF_CAR_DESC` | `0x78` | `0x78` | ✅ | `CarModel.<Description>k__BackingField` · L189166 |
| `RR_OFF_CAR_TRANSFORM` | `0xC0` | `0xC0` | ✅ | `CarModel.<Transform>k__BackingField` · L189184 |
| `RR_OFF_CAR_SEATS` | `0xE0` | `0xE0` | ✅ | `CarModel.<Seats>k__BackingField` · L189192 |
| `RR_OFF_HELI_ID` | `0x10` | `0x10` | ✅ | `HelicopterModel.<Id>k__BackingField` · L177666 |
| `RR_OFF_HELI_OWNER_ROLE` | `0xE8` | `0xE8` | ✅ | `HelicopterModel.<OwnerRole>k__BackingField` · L177721 |
| `RR_OFF_HELI_DESC` | `0x48` | `0x48` | ✅ | `HelicopterModel.<Description>k__BackingField` · L177680 |
| `RR_OFF_HELI_TRANSFORM` | `0x70` | `0x70` | ✅ | `HelicopterModel.<Transform>k__BackingField` · L177690 |
| `RR_OFF_HELI_SEATS` | `0x90` | `0x90` | ✅ | `HelicopterModel.<Seats>k__BackingField` · L177698 |
| `RR_OFF_ENTRY_GAME` | `0x28` | `0x28` | ✅ | `UnityEntry._game` · L1564978 |
| `RR_OFF_GAME_MODEL` | `0xD8` | `0xE0` | ⚠️ **DIVERGE** | `Game.<GameModel>k__BackingField` · L1566134 |
| `RR_OFF_GAME_BATTLE` | `0x10` | `0x10` | ✅ | `GameModel._battleModel` · L1566209 |
| `RR_OFF_BATTLE_ENTITIES` | `0x90` | `0x90` | ✅ | `BattleModel.<BattleEntitiesModel>k__BackingField` · L240908 |
| `RR_OFF_BATTLE_CAMERA` | `0x358` | `0x358` | ✅ | `BattleModel.<BattleCameraModel>k__BackingField` · L241086 |
| `RR_OFF_BATTLE_AIM` | `0x198` | `0x198` | ✅ | `BattleModel.<AimTargetModel>k__BackingField` · L240974 |
| `RR_OFF_BATTLE_WORLD` | `0x60` | `0x60` | ✅ | `BattleEntitiesModel._worldEntitiesModel` · L240211 |
| `RR_OFF_BATTLE_MODELS` | `0x50` | `0x50` | ✅ | `BattleEntitiesModel._models` · L240209 |
| `RR_OFF_BATTLE_SLOTS` | `0x80` | `0x80` | ✅ | `BattleEntitiesModel._characterSlotModel` · L240218 |
| `RR_OFF_VIEWS_BATTLE` | `0x18` | `0x18` | ✅ | `BattleEntitiesUpdater._battleEntitiesModel` · L240604 |
| `RR_OFF_OWNER_VIEWS` | `0x90` | `0x90` | ✅ | `BattleUpdater._battleEntitiesUpdater` · L246277 |
| `RR_OFF_VIEWS_MODEL` | `0x70` | `0x70` | ✅ | `BattleEntitiesUpdater._battleModel` · L240615 |
| `RR_OFF_VIEWS_CHARACTERS` | `0x110` | `0x110` | ✅ | `BattleEntitiesUpdater._characterEntityViews` · L240635 |
| `RR_OFF_VIEWS_CARS` | `0x118` | `0x118` | ✅ | `BattleEntitiesUpdater._carEntityViews` · L240636 |
| `RR_OFF_VIEWS_HELICOPTERS` | `0x120` | `0x120` | ✅ | `BattleEntitiesUpdater._helicopterEntityViews` · L240637 |
| `RR_OFF_AIM_BATTLE` | `0x30` | `0x30` | ✅ | `BattleAimTargetUpdater._battleEntitiesModel` · L333883 |
| `RR_OFF_AIM_BRAIN` | `0x48` | `0x48` | ✅ | `BattleAimTargetUpdater._cinemachineBrain` · L333886 |
| `RR_OFF_GAME_START_PROCESSOR` | `0x98` | `0x98` | ✅ | `Game._startGameProcessor` · L1566123 |
| `RR_OFF_LOCATION_CARGO_VIEWS` | `0x280` | `0x280` | ✅ | `LocationScreenViewModel._locationCargoViews` · L238017 |
| `RR_OFF_LOCATION_LOOT_VIEWS` | `0x200` | `0x200` | ✅ | `LocationScreenViewModel._lootObjectViews` · L238001 |
| `RR_OFF_LOCATION_NODE_VIEWS` | `0x270` | `0x270` | ✅ | `LocationScreenViewModel._locationLootNodeViews` · L238015 |
| `RR_OFF_COMMON_IS_DEAD` | `0xE0` | `0xE0` | ✅ | `BattleCharacterCommonData.<IsDead>k__BackingField` · L213634 |
| `RR_OFF_COMMON_KNOCKOUT_PHASE` | `0x160` | `0x160` | ✅ | `BattleCharacterCommonData.<KnockoutPhase>k__BackingField` · L213666 |
| `RR_OFF_KNOCKOUT_PHASE_DATA` | `0x18` | `0x18` | ✅ | `KnockoutModel._knockoutPhase` · L174445 |
| `RR_OFF_SLOT_PUBLIC_ID` | `0x28` | `0x28` | ✅ | `BattleCharacterSlotData.<PublicId>k__BackingField` · L214591 |
| `RR_OFF_BATTLE_PARTY_ACCESS` | `0x448` | `0x448` | ✅ | `BattleModel.<PartyMemberAccessModel>k__BackingField` · L241146 |
| `RR_OFF_CLIENT_PARTY_MODEL` | `0x18` | `0x18` | ✅ | `ClientPartyMemberAccessModel._partyModel` · L279749 |
| `RR_OFF_PARTY_ACTUAL_MEMBERS` | `0x38` | `0x38` | ✅ | `PartyModel._actualPartyMemberModels` · L452817 |
| `RR_OFF_PARTY_HAS_PARTY` | `0x60` | `0x60` | ✅ | `PartyModel.<HasParty>k__BackingField` · L452823 |
| `RR_OFF_PARTY_PLAYER_MEMBER` | `0x68` | `0x80` | ⚠️ **DIVERGE** | `PartyModel.<PlayerPartyModel>k__BackingField` · L452835 |
| `RR_OFF_PARTY_MEMBER_DATA` | `0x10` | `0x10` | ✅ | `PartyMemberModel._partyMemberData` · L452695 |
| `RR_OFF_PARTY_MEMBER_PUBLIC_ID` | `0x20` | `0x20` | ✅ | `PartyMemberData.<PublicId>k__BackingField` · L226883 |
| `RR_OFF_BATTLE_TEAM_CACHE` | `0x400` | `0x400` | ✅ | `BattleModel.<ClanBattleTeamsCacheModel>k__BackingField` · L241128 |
| `RR_OFF_TEAM_ATTACKERS` | `0x10` | `0x10` | ✅ | `ClanBattleTeamsCacheModel.Attackers` · L246970 |
| `RR_OFF_TEAM_DEFENDERS` | `0x18` | `0x18` | ✅ | `ClanBattleTeamsCacheModel.Defenders` · L246971 |
| `RR_OFF_TEAM_MEMBERS_BY_SLOT` | `0x20` | `0x20` | ✅ | `ClanBattleTeamMembersModel.ModelByCharacterSlot` · L246955 |
| `RR_OFF_TEAM_MEMBER_DATA` | `0x10` | `0x10` | ✅ | `ClanBattleMemberModel._data` · L183940 |
| `RR_OFF_TEAM_MEMBER_SLOT` | `0x30` | `0x30` | ✅ | `ClanBattleMemberData.<BattleCharacterSlot>k__BackingField` · L215741 |
| `RR_OFF_KNOCKED_STATIC` | `0x8` | `0x8` | ✅ | `KnockoutPhaseDescription.<KnockedOut>k__BackingField` · L91687 |
| `RR_OFF_REVIVED_STATIC` | `0x10` | `0x10` | ✅ | `KnockoutPhaseDescription.<DelayAfterRevive>k__BackingField` · L91689 |
| `RR_NATIVE_MOVE_CLASS_REF` | `0xA3094E` | `n/a` | ➖ n/a | `null.null` |
| `RR_NATIVE_REPLICATION_CLASS` | `0x81E8330` | `n/a` | ➖ n/a | `null.null` |
| `RR_NATIVE_INVENTORY_SLOT_GET` | `0x43E99A0` | `n/a` | ➖ n/a | `null.null` |
| `RR_NATIVE_NULL_COST` | `0x7E3AB0` | `n/a` | ➖ n/a | `null.null` |
