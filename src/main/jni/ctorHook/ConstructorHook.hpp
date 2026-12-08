#pragma once
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <string>
#include <cstring>
#include <jni.h>
#include <pthread.h>
#include <stdio.h>
#include <android/log.h>
#include <iostream>
#include <fstream>
#include <array>
#include <cstddef>                              // ADDED FROM BLOCK 1
#include <cstdint>                              // ADDED FROM BLOCK 1
#include <unordered_map>
#include <vector>
#include <algorithm>
#include "Hacks/StructGame/StructSDK.h"
#include "../Skin/Fields.h" // Shared structure definitions; adjust only if your Fields.h is elsewhere.

// ADDED FROM BLOCK 1: Dobby header (needed by inline hookConstructor below)
#include "../IL2CppSDKGenerator/Dobby/dobby.h"

// ============================================================
// ADDED FROM BLOCK 1: inline hookConstructor implementation
// (Remove block 2's extern in your .cpp if you use this)
// ============================================================
#define _MAX_CTOR_HOOKS 25
struct _CtorEntry { std::vector<void*>* vec; void* orig; };
static _CtorEntry _ctorEntries[_MAX_CTOR_HOOKS];
static int        _ctorCount = 0;

template<int N> struct _CtorT {
    static void* fn(void* self) {
        _ctorEntries[N].vec->push_back(self);
        if (_ctorEntries[N].orig)
            return reinterpret_cast<void*(*)(void*)>(_ctorEntries[N].orig)(self);
        return self;
    }
};
typedef void*(*_CtorFnPtr)(void*);
static _CtorFnPtr _ctorFns[_MAX_CTOR_HOOKS] = {
    _CtorT<0>::fn,  _CtorT<1>::fn,  _CtorT<2>::fn,  _CtorT<3>::fn,
    _CtorT<4>::fn,  _CtorT<5>::fn,  _CtorT<6>::fn,  _CtorT<7>::fn,
    _CtorT<8>::fn,  _CtorT<9>::fn,  _CtorT<10>::fn, _CtorT<11>::fn,
    _CtorT<12>::fn, _CtorT<13>::fn, _CtorT<14>::fn, _CtorT<15>::fn,
    _CtorT<16>::fn, _CtorT<17>::fn, _CtorT<18>::fn, _CtorT<19>::fn,
    _CtorT<20>::fn, _CtorT<21>::fn, _CtorT<22>::fn, _CtorT<23>::fn,
    _CtorT<24>::fn,
};
inline void hookConstructor(void* addr, std::vector<void*>& vec) {
    if (_ctorCount >= _MAX_CTOR_HOOKS) return;
    int idx = _ctorCount++;
    _ctorEntries[idx] = { &vec, nullptr };
    DobbyHook(addr, (void*)_ctorFns[idx], &_ctorEntries[idx].orig);
}
// END ADDED FROM BLOCK 1
// ============================================================

extern JavaVM* VM;

// ADDED FROM BLOCK 1: Unity GameObject helpers
inline void* (*UnityComponent_GetGameObject)(void* component) = nullptr;
inline void* (*UnityTransform_GetGameObject)(void* transform) = nullptr;
inline void (*UnityGameObject_SetActive)(void* gameObject, bool active) = nullptr;
// END ADDED FROM BLOCK 1

extern uintptr_t Item2InventoryAddress;
extern uintptr_t WeaponConfAddress;
extern uintptr_t WeaponConfExtraAddress;
extern uintptr_t WeaponFireEffectAddress;
extern uintptr_t CharacterModelAddress;
extern uintptr_t BRDeadboxSkinAddress;
extern uintptr_t BRDropPlaneSkinAddress;
extern uintptr_t WeaponAssetGroupAddress;

// ADDED FROM BLOCK 1: weapon-part / attachment addresses
extern uintptr_t WeaponPartAssetAddress;
extern uintptr_t AttachmentConfAddress;
extern uintptr_t AttachmentGroupNewCtorAddress;
extern uintptr_t AttachmentGroupNewItemCtorAddress;
extern uintptr_t AttachmentGroupNewGetColorIdAddress;
extern uintptr_t BRWeaponAttachItemDataCtorAddress;
extern uintptr_t AttachItemCtorAddress;
extern uintptr_t AttachItemSetDataAddress;
extern uintptr_t AttachItemSetMythicSkinIdAddress;
extern uintptr_t AttachItemCopyEquippedAddress;
extern uintptr_t AttachItemGetModelAttachIdAddress;
extern uintptr_t AttachSkinDataCtorAddress;
extern uintptr_t LoadoutAttachItemSetDataAddress;
extern uintptr_t WeaponInitPartAddress;
extern uintptr_t BRBagWeaponAvatarEquipAttachmentAddress;
extern uintptr_t BRBagWeaponAvatarShouldIgnoreAddress;
// END ADDED FROM BLOCK 1

extern uintptr_t MythicArmorConfigAddress;
extern uintptr_t MythicSightConfigAddress;
extern uintptr_t KillEffectItemConfConfigAddress;
extern uintptr_t WeaponSkinAddress;
extern uintptr_t WeaponCamosAddress;
extern uintptr_t ItemResourceAddress;
extern uintptr_t RoleConfAddress;
extern uintptr_t RoleSkinAddress;
extern uintptr_t RolePackConfAddress;
extern uintptr_t WeaponConfName;
extern uintptr_t GetDropPlaneName;
extern uintptr_t GetNameRoleSkin;
extern uintptr_t GetRoleConfName;
extern uintptr_t GetDeadBoxIDAddress;

extern std::vector<void *> itemInventoryInstance;
extern std::vector<void *> weaponExtraInstance;
extern std::vector<void *> weaponFireEffectInstance;
extern std::vector<void *> weaponConfInstance;
extern std::vector<void *> weaponAssetGroupInstance;

// ADDED FROM BLOCK 1: extra instance vectors
extern std::vector<void *> weaponPartAssetInstance;
extern std::vector<void *> attachmentConfInstance;
// END ADDED FROM BLOCK 1

extern std::vector<void *> mythicArmorInstance;
extern std::vector<void *> mythicSightInstance;
extern std::vector<void *> killEffectItemInstance;
extern std::vector<void *> weaponSkinConfigInstance;
extern std::vector<void *> weaponCamosConfigInstance;
extern std::vector<void *> itemResourceConfigInstance;
extern std::vector<void *> CharacterModelConfigInstance;
extern std::vector<void *> RoleConfConfigInstance;
extern std::vector<void *> RoleSkinConfigInstance;
extern std::vector<void *> RolePackConfConfigInstance;
extern std::vector<void *> BRDeadboxSkinConfigInstance;
extern std::vector<void *> BRDropPlaneSkinConfigInstance;

extern std::unordered_map<std::string, bool> sBool;
extern std::unordered_map<int, int> activeKillEffects;
extern std::unordered_map<int, int> activeBulletTrackEffects;
extern std::unordered_map<int, int> activeWeaponFireEffects;
extern std::unordered_map<int, int> activeWeaponBrocast;

extern std::vector<TargetChar> g_targetCharacters;
extern int g_selectedTargetCharIndex;

/*int (*orig_GetCurrentWeaponKillEffect)(Weapon);
int _GetCurrentWeaponKillEffect(Weapon weapon) {
    Pawn* localPawn = GamePlay::get_LocalPawn();
    if (!localPawn) return 0;
    Weapon* currentWeapon = localPawn->get_CurrentWeapon();
    if (!currentWeapon) return 0;
    int currentID = currentWeapon->get_WeaponID();
    auto it = activeKillEffects.find(currentID);
    if (it != activeKillEffects.end()) return it->second;
    return 0;
}

int (*orig_GetCurrentBulletTrackEffect)(Weapon);
int _GetCurrentBulletTrackEffect(Weapon weapon) {
    Pawn* localPawn = GamePlay::get_LocalPawn();
    if (!localPawn) return 0;
    Weapon* currentWeapon = localPawn->get_CurrentWeapon();
    if (!currentWeapon) return 0;
    int currentID = currentWeapon->get_WeaponID();
    auto it = activeBulletTrackEffects.find(currentID);
    if (it != activeBulletTrackEffects.end()) return it->second;
    return 0;
}

int (*orig_GetCurrentWeaponFireEffect)(Weapon);
int _GetCurrentWeaponFireEffect(Weapon weapon) {
    Pawn* localPawn = GamePlay::get_LocalPawn();
    if (!localPawn) return 0;
    Weapon* currentWeapon = localPawn->get_CurrentWeapon();
    if (!currentWeapon) return 0;
    int currentID = currentWeapon->get_WeaponID();
    auto it = activeWeaponFireEffects.find(currentID);
    if (it != activeWeaponFireEffects.end()) return it->second;
    return 0;
}

int (*orig_GetCurrentWeaponBrocast)(Weapon);
int _GetCurrentWeaponBrocast(Weapon weapon) {
    Pawn* localPawn = GamePlay::get_LocalPawn();
    if (!localPawn) return 0;
    Weapon* currentWeapon = localPawn->get_CurrentWeapon();
    if (!currentWeapon) return 0;
    int currentID = currentWeapon->get_WeaponID();
    auto it = activeWeaponBrocast.find(currentID);
    if (it != activeWeaponBrocast.end()) return it->second;
    return 0;
}*/

// NOTE: Block 1 used std::array<uint16_t, 4> ItemRes — Block 2 (target) uses void*.
//       Keep Block 2 layout.

extern std::vector<itemInfo> itemData;

// NOTE: Block 1 had extra field "int roleId;" and used uint16_t charRes2 —
//       Block 2 (target) drops roleId and uses void* charRes2.

extern std::vector<charInfo> charData;

// Only in Block 2

extern std::vector<deadbox> deadboxF;

// Only in Block 2

extern std::vector<planeID> dropplane;

extern char searchQuery[256];
extern uintptr_t getRealOffset(uintptr_t offset);

// NOTE: Block 1 had extra fields HideInBag, IsDisassemble, ReservedSkinId.
//       Block 2 (target) has CamoID instead and no HideInBag.

extern RoleSkinFields* roleskinFields;

// NOTE: Block 1 had uint8_t BindEffect1PType + uint8_t pad_12[2], and used
//       "ReservedOffset" instead of block 2's "VehicleOffset".

extern CharacterModelFields* characterfields;

extern RolePackFields* packfields;

// NOTE: Block 1 had "BlockAppearance", "ColorSubID", "DefaultSkill_1" — Block 2 (target)
//       replaces with "BlockBack" and drops some. Keep block 2 layout.

extern RoleConfFields* roleFields;

// NOTE: Block 1 used uint16_t sprite-name fields — Block 2 (target) uses void*.

extern ItemResourceFields* itemFields;

// NOTE: Block 1 had extra field "int IsDouble;" after ID — Block 2 (target) doesn't.

extern WeaponConfFields* weaponconfFields;

// Only in Block 2

extern WeaponCamosFields* weaponcamosFields;

extern WeaponSkinFields* weaponskinFields;

extern Item2InventoryFields* item2Fields;

extern WeaponAssetGroupFields* weaponAssetFields;

extern WeaponFireEffectFields* weaponfireFields;

extern WeaponConfExtraFields* weaponextraFields;

extern MythicArmorFields* mythicarmorFields;

extern MythicSightFields* mythicsightFields;

extern KillEffectItemFields* killeffectFields;

// Only in Block 2

extern BRDeadboxSkinFields* deadboxFields;

// Only in Block 2

extern BRDropPlaneSkinFields* dropplaneFields;

// ============================================================
// ADDED FROM BLOCK 1: static_asserts
// WARNING: Block 2's struct layouts differ (extra fields reordered/added),
//          so these asserts would FAIL — commented out until you verify offsets.
// ============================================================
// static_assert(offsetof(RolePackFields, RolePackID) == 0x80, "Role pack ID offset changed");
// static_assert(offsetof(ItemResourceFields, FxAssetID) == 0x8, "Item resource asset offset changed");
// static_assert(offsetof(ItemResourceFields, AvatarModelID) == 0x18, "Item resource model offset changed");
// static_assert(offsetof(WeaponConfFields, LOCID_Desc) == 0x40, "Weapon config description offset changed");
// static_assert(offsetof(WeaponConfFields, LOCID_Name) == 0x48, "Weapon config name offset changed");
// static_assert(offsetof(WeaponSkinFields, ID) == 0x14, "Weapon skin ID offset changed");
// static_assert(offsetof(WeaponSkinFields, LOCID_Name) == 0x30, "Weapon skin name offset changed");
// END ADDED FROM BLOCK 1

