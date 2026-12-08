#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <string>
#include "../System/UI/SkinTab.h"

extern std::recursive_mutex skinStateMutex;
extern std::atomic<bool> weaponCatalogUrgent;
extern std::unordered_map<std::string, bool> g_LastWeaponApplyState;

class itemInfo;



namespace Blueprint {

static bool CanUseBlueprint()
{
    return Config.ExtraMenu.UnlockBlueprint;
}

static std::atomic<uint32_t> pendingBlueprint{0};
static std::atomic<int> pendingBlueprintIndex{-1};
static std::atomic<int> pendingBlueprintDiy{-1};
static std::mutex equippedMutex;

struct EquipData { 
    uint32_t blueprint; 
    int diy; 
};

static std::unordered_map<uint32_t, EquipData> equippedBlueprints;

static bool LocalEquip(const void *info)
{
    if (info == nullptr || !Config.ExtraMenu.UnlockBlueprint) return false;
    const auto *data = static_cast<const unsigned char *>(info);
    uint32_t base = 0, blueprint = 0;
    memcpy(&base, data + 0x20, sizeof(base));
    memcpy(&blueprint, data + 0x24, sizeof(blueprint));
    std::lock_guard<std::mutex> lock(equippedMutex);
    const auto found = equippedBlueprints.find(base);
    return found != equippedBlueprints.end() && blueprint == found->second.blueprint;
}

static auto FindBlueprint(uint32_t id)
{
    return std::find_if(itemData.begin(), itemData.end(), [id](const itemInfo &item) {
        return item.WeaponConf[2] == static_cast<int>(id) && item.WeaponConf[0] > 0;
    });
}

inline void ApplyPending()
{
    const uint32_t blueprintId = pendingBlueprint.load(std::memory_order_acquire);
    if (blueprintId != 0 && CanUseBlueprint()) {
        std::lock_guard<std::recursive_mutex> lock(skinStateMutex);
        if (loadskinhack && !itemData.empty()) {
            auto found = FindBlueprint(blueprintId);
            if (found != itemData.end()) {
                const int cardIndex = pendingBlueprintIndex.exchange(-1, std::memory_order_acq_rel);
                const int diyIndex = pendingBlueprintDiy.exchange(-1, std::memory_order_acq_rel);
                pendingBlueprint.store(0, std::memory_order_release);
                for (const auto &item : itemData) {
                    if (item.WeaponConf[0] != found->WeaponConf[0]) continue;
                    const bool selected = item.WeaponConf[2] == found->WeaponConf[2];
                    sBool[item.itemName] = selected;
                    g_LastWeaponApplyState[item.itemName] = selected;
                }
                SkinUI::ApplyWeaponSkin(*found);
                {
                    std::lock_guard<std::mutex> equippedLock(equippedMutex);
                    equippedBlueprints[static_cast<uint32_t>(found->WeaponConf[0])] = {blueprintId, diyIndex};
                }
            }
        }
    }
}

using SkinResFn = void (*)(void *, void *, void *);
SkinResFn orig_SkinRes = nullptr;

using BlueprintEquipFn = void (*)(void *, uint32_t, void *);
BlueprintEquipFn orig_BlueprintEquip = nullptr;

using GunsmithEquipFn = void (*)(void *, void *);
GunsmithEquipFn orig_GunsmithEquip = nullptr;

using EquipStepFn = void (*)(void *, int, void *);
EquipStepFn orig_EquipStep = nullptr;

GunsmithEquipFn orig_SafeHouseEquip = nullptr;

bool QueueBlueprint(uint32_t blueprintId);

using ItemClickFn = bool (*)(void *, void *, void *, int, int, void *);
ItemClickFn orig_ItemClick = nullptr;

using IsEquippedFn = bool (*)(void *, void *, void *);
IsEquippedFn orig_IsEquipped = nullptr;

std::atomic<void *> clickedCtrl{nullptr};
std::atomic<int> clickedIndex{-1};

bool IsBlueprintEquipped(void *view, void *info, void *method)
{
    if (info != nullptr && Config.ExtraMenu.UnlockBlueprint) {
        const auto *data = static_cast<const unsigned char *>(info);
        uint32_t base = 0, blueprint = 0;
        memcpy(&base, data + 0x20, sizeof(base));
        memcpy(&blueprint, data + 0x24, sizeof(blueprint));
        std::lock_guard<std::mutex> lock(equippedMutex);
        const auto equipped = equippedBlueprints.find(base);
        if (equipped != equippedBlueprints.end())
            return blueprint == equipped->second.blueprint;
    }
    return orig_IsEquipped != nullptr ? orig_IsEquipped(view, info, method) : false;
}

using WeaponIdFn = uint32_t (*)(void *, bool, void *, void *);
static WeaponIdFn orig_WeaponId = nullptr;

uint32_t CardWeaponId(void *view, bool equipped, void *info, void *method)
{
    if (orig_WeaponId == nullptr) return 0;
    return orig_WeaponId(view, equipped && !LocalEquip(info), info, method);
}

using WeaponNameFn = void *(*)(void *, bool, void *, void *);
static WeaponNameFn orig_WeaponName = nullptr;

void *CardWeaponName(void *view, bool equipped, void *info, void *method)
{
    if (orig_WeaponName == nullptr) return nullptr;
    return orig_WeaponName(view, equipped && !LocalEquip(info), info, method);
}

using EquipCheckFn = bool (*)(void *, uint32_t, uint32_t, int, void *);
static EquipCheckFn orig_EquipCheck = nullptr;

bool IsWeaponEquipped(void *view, uint32_t base, uint32_t blueprint, int diy, void *method)
{
    if (Config.ExtraMenu.UnlockBlueprint) {
        std::lock_guard<std::mutex> lock(equippedMutex);
        auto found = equippedBlueprints.find(base);
        if (found == equippedBlueprints.end()) {
            found = std::find_if(equippedBlueprints.begin(), equippedBlueprints.end(),
                [base](const auto &entry) { return entry.second.blueprint == base; });
        }
        if (found != equippedBlueprints.end()) {
            const bool equipped = blueprint == found->second.blueprint &&
                (found->second.diy < 0 || diy == found->second.diy);
            return equipped;
        }
    }
    return orig_EquipCheck != nullptr ? orig_EquipCheck(view, base, blueprint, diy, method) : false;
}

uint32_t SelectedBlueprint(void *instance, uint32_t expectedBase, int &cardIndex, int &diyIndex);

bool TraceItemClick(void *instance, void *list, void *item, int index, int context, void *method)
{
    void *weaponList = nullptr;
    if (instance != nullptr)
        memcpy(&weaponList, static_cast<const unsigned char *>(instance) + 0x1C8, sizeof(weaponList));
    const bool weaponCard = list == weaponList && index >= 0;
    if (weaponCard) {
        clickedCtrl.store(instance, std::memory_order_release);
        clickedIndex.store(index, std::memory_order_release);
    }
    return orig_ItemClick != nullptr ? orig_ItemClick(instance, list, item, index, context, method) : false;
}

uint32_t SelectedBlueprint(void *instance, uint32_t expectedBase, int &cardIndex, int &diyIndex)
{
    cardIndex = -1;
    diyIndex = -1;
    if (instance == nullptr) return 0;
    const auto ctrl = static_cast<const unsigned char *>(instance);
    void *list = nullptr, *easyList = nullptr;
    memcpy(&list, ctrl + 0x1D0, sizeof(list));
    memcpy(&easyList, ctrl + 0x1C8, sizeof(easyList));
    if (list == nullptr || easyList == nullptr) return 0;

    const auto listBytes = static_cast<const unsigned char *>(list);
    const auto easyBytes = static_cast<const unsigned char *>(easyList);
    void *items = nullptr;
    int count = 0, index = -1;
    memcpy(&items, listBytes + 0x10, sizeof(items));
    memcpy(&count, listBytes + 0x18, sizeof(count));
    memcpy(&index, easyBytes + 0x108, sizeof(index));
    if (clickedCtrl.load(std::memory_order_acquire) == instance)
        index = clickedIndex.load(std::memory_order_acquire);
    if (items == nullptr || count <= 0 || count > 4096 || index < 0 || index >= count)
        return 0;

    const auto array = static_cast<const unsigned char *>(items);
    size_t capacity = 0;
    memcpy(&capacity, array + 0x18, sizeof(capacity));
    if (static_cast<size_t>(index) >= capacity || capacity > 4096) return 0;
    void *entry = nullptr;
    memcpy(&entry, array + 0x20 + static_cast<size_t>(index) * sizeof(entry), sizeof(entry));
    if (entry == nullptr) return 0;
    const auto data = static_cast<const unsigned char *>(entry);
    uint32_t base = 0, blueprint = 0;
    memcpy(&base, data + 0x20, sizeof(base));
    memcpy(&blueprint, data + 0x24, sizeof(blueprint));
    memcpy(&diyIndex, data + 0x28, sizeof(diyIndex));
    if (blueprint == base) return 0;
    if (base != expectedBase) {
        std::lock_guard<std::mutex> lock(equippedMutex);
        const auto equipped = equippedBlueprints.find(base);
        if (equipped == equippedBlueprints.end() || equipped->second.blueprint != expectedBase) {
            return 0;
        }
    }
    cardIndex = index;
    return blueprint;
}

void TraceEquipStep(void *instance, int equipType, void *method)
{
    uint32_t selected = 0, switched = 0;
    if (instance != nullptr) {
        const auto bytes = static_cast<const unsigned char *>(instance);
        memcpy(&selected, bytes + 0x204, sizeof(selected));
        memcpy(&switched, bytes + 0x1E8, sizeof(switched));
    }
    int cardIndex = -1, diyIndex = -1;
    const uint32_t blueprint = SelectedBlueprint(instance, selected, cardIndex, diyIndex);
    if (blueprint != 0) {
        pendingBlueprintIndex.store(cardIndex, std::memory_order_release);
        pendingBlueprintDiy.store(diyIndex, std::memory_order_release);
        if (QueueBlueprint(blueprint)) {
            return;
        }
        pendingBlueprintIndex.store(-1, std::memory_order_release);
        pendingBlueprintDiy.store(-1, std::memory_order_release);
    }
    if (orig_EquipStep != nullptr)
        orig_EquipStep(instance, equipType, method);
}

void TraceSafeHouseEquip(void *instance, void *method)
{
    if (orig_SafeHouseEquip != nullptr)
        orig_SafeHouseEquip(instance, method);
}

bool QueueBlueprint(uint32_t blueprintId)
{
    if (blueprintId == 0 || !CanUseBlueprint()) return false;
    weaponCatalogUrgent.store(true, std::memory_order_release);
    pendingBlueprint.store(blueprintId, std::memory_order_release);
    return true;
}

void HookGunsmithEquip(void *instance, void *method)
{
    uint32_t selected = 0, switched = 0;
    if (instance != nullptr) {
        const auto bytes = static_cast<const unsigned char *>(instance);
        memcpy(&selected, bytes + 0x204, sizeof(selected));
        memcpy(&switched, bytes + 0x1E8, sizeof(switched));
    }
    if (QueueBlueprint(selected) || (switched != selected && QueueBlueprint(switched)))
        return;
    if (orig_GunsmithEquip != nullptr)
        orig_GunsmithEquip(instance, method);
}

void HookBlueprintEquip(void *instance, uint32_t blueprintId, void *method)
{
    if (instance != nullptr && QueueBlueprint(blueprintId)) {
        return;
    }
    if (orig_BlueprintEquip != nullptr)
        orig_BlueprintEquip(instance, blueprintId, method);
}

void TraceSkinRes(void *instance, void *res, void *method)
{
    if (res != nullptr)
    {
        const auto bytes = static_cast<const unsigned char *>(res);
        int result = 0;
        void *req = nullptr;
        memcpy(&result, bytes + 0x18, sizeof(result));
        memcpy(&req, bytes + 0x20, sizeof(req));
        if (req != nullptr)
        {
            const auto fields = static_cast<const unsigned char *>(req);
            uint32_t weapon = 0, skin = 0, brWeapon = 0, gameType = 0;
            memcpy(&weapon, fields + 0x1C, sizeof(weapon));
            memcpy(&skin, fields + 0x20, sizeof(skin));
            memcpy(&brWeapon, fields + 0x28, sizeof(brWeapon));
            memcpy(&gameType, fields + 0x2C, sizeof(gameType));
        }
    }
    if (orig_SkinRes != nullptr)
        orig_SkinRes(instance, res, method);
}

inline void Install()
{
    const DWORD skinResAddr = getAbsoluteAddress("libunity.so", 0x6CD85A4);
    const int skinResHook = skinResAddr != 0
        ? DobbyHook((void *)skinResAddr, (void *)TraceSkinRes, (void **)&orig_SkinRes)
        : -1;

    const DWORD blueprintEquipAddr = getAbsoluteAddress("libunity.so", 0xA033D50);
    const int blueprintEquipHook = blueprintEquipAddr != 0
        ? DobbyHook((void *)blueprintEquipAddr, (void *)HookBlueprintEquip, (void **)&orig_BlueprintEquip)
        : -1;

    const DWORD gunsmithEquipAddr = getAbsoluteAddress("libunity.so", 0x654BC98);
    const int gunsmithEquipHook = gunsmithEquipAddr != 0
        ? DobbyHook((void *)gunsmithEquipAddr, (void *)HookGunsmithEquip, (void **)&orig_GunsmithEquip)
        : -1;

    const DWORD equipStepAddr = getAbsoluteAddress("libunity.so", 0x654BDC4);
    const int equipStepHook = equipStepAddr != 0
        ? DobbyHook((void *)equipStepAddr, (void *)TraceEquipStep, (void **)&orig_EquipStep)
        : -1;

    const DWORD isEquippedAddr = getAbsoluteAddress("libunity.so", 0xC4CEC60);
    const int isEquippedHook = isEquippedAddr != 0
        ? DobbyHook((void *)isEquippedAddr, (void *)IsBlueprintEquipped, (void **)&orig_IsEquipped)
        : -1;

    const DWORD weaponIdAddr = getAbsoluteAddress("libunity.so", 0xC4CEDF0);
    const int weaponIdHook = weaponIdAddr != 0
        ? DobbyHook((void *)weaponIdAddr, (void *)CardWeaponId, (void **)&orig_WeaponId) 
        : -1;

    const DWORD weaponNameAddr = getAbsoluteAddress("libunity.so", 0xC4CEEFC);
    const int weaponNameHook = weaponNameAddr != 0
        ? DobbyHook((void *)weaponNameAddr, (void *)CardWeaponName, (void **)&orig_WeaponName) 
        : -1;

    const DWORD equipCheckAddr = getAbsoluteAddress("libunity.so", 0x654A168);
    const int equipCheckHook = equipCheckAddr != 0
        ? DobbyHook((void *)equipCheckAddr, (void *)IsWeaponEquipped, (void **)&orig_EquipCheck) 
        : -1;

    const DWORD itemClickAddr = getAbsoluteAddress("libunity.so", 0x654FF2C);
    const int itemClickHook = itemClickAddr != 0
        ? DobbyHook((void *)itemClickAddr, (void *)TraceItemClick, (void **)&orig_ItemClick)
        : -1;

    const DWORD safeHouseEquipAddr = getAbsoluteAddress("libunity.so", 0x861E48C);
    const int safeHouseEquipHook = safeHouseEquipAddr != 0
        ? DobbyHook((void *)safeHouseEquipAddr, (void *)TraceSafeHouseEquip, (void **)&orig_SafeHouseEquip)
        : -1;
}

}