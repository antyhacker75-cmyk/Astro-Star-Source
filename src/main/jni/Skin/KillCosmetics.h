#pragma once
#include "../ctorHook/ConstructorHook.hpp"
#include <unordered_map>


struct SPKillBoardFields {
    bool     IsAutoDemolition;
    bool     ShowInBag;
    int      AssetID;
    int      ColorID;
    int      ColorSubID;
    uint     CurrencyID;
    int      GoGetPos;
    uint     ID;
    int      SecondTab;
    int      SellPrice;
    int      SellProtection;
    int      ShowEffectAssetID;
    int      ThirdTab;
    void*    BoardUIName;
};

struct SPKillBroadcastFields {
    bool     IsAutoDemolition;
    bool     ShowInBag;
    int      ColorID;
    int      ColorSubID;
    uint     CurrencyID;
    int      GoGetPos;
    uint     ID;
    int      SecondTab;
    int      SellPrice;
    int      SellProtection;
    int      ShowBroadcastAssetID;
};

struct SPKillIconFields {
    bool     IsAutoDemolition;
    bool     ShowInBag;
    int      AssetID;
    int      ColorID;
    int      ColorSubID;
    uint     CurrencyID;
    int      EffectAssetID;
    int      GoGetPos;
    uint     ID;
    int      SecondTab;
    int      SellPrice;
    int      SellProtection;
    int      ThirdTab;
    void*    BoardUIName;
    void*    GoGetUrl;
    void*    TieUIName;
};


std::vector<void *> spKillBoardInstance;
std::vector<void *> spKillBroadcastInstance;
std::vector<void *> spKillIconInstance;


struct KillCosmeticIDs {
    uint broadcastId;
    uint boardId;
    uint iconId;
};
static std::unordered_map<uint, KillCosmeticIDs> g_killCosmeticsMap;

static uint g_selectedKillBroadcastId = 0;
static uint g_selectedKillBoardId     = 0;
static uint g_selectedKillIconId      = 0;


uintptr_t SPKillBoardItemConfConfigAddress      = 0xBB097F8;
uintptr_t SPKillBroadcastItemConfConfigAddress  = 0xBB09B54;
uintptr_t SPKillIconItemConfConfigAddress       = 0xBB09E80;
uintptr_t InventoryInfoSetExtraInfoAddress      = 0xC0D3034;


static void (*orig_InventoryInfo_SetExtraInfo)(void*, void*) = nullptr;
static void hook_InventoryInfo_SetExtraInfo(void* self, void* extraInfo) {
    orig_InventoryInfo_SetExtraInfo(self, extraInfo);
    if (!self) return;

    uintptr_t base = (uintptr_t)self;

    uint blueprintId = *(uint*)(base + 0x38);
    if (blueprintId == 0)
        blueprintId = *(uint*)(base + 0x34);
    if (blueprintId == 0) return;

    auto it = g_killCosmeticsMap.find(blueprintId);
    if (it == g_killCosmeticsMap.end()) return;

    const KillCosmeticIDs& kc = it->second;
    if (kc.broadcastId > 0) *(uint*)(base + 0x58) = kc.broadcastId;
    if (kc.boardId     > 0) *(uint*)(base + 0x48) = kc.boardId;
    if (kc.iconId      > 0) *(uint*)(base + 0x4C) = kc.iconId;
}

static inline void AutoApplyKillCosmetics(const itemInfo& gi) {
    uint blueprintId  = (uint)gi.WeaponConf[2];
    uint broadcastId  = (uint)gi.WeaponConf[3];
    int  weaponIconID =       gi.Item2Inventory[2];

    uint boardId = 0, iconId = 0;

    if (weaponIconID > 0) {
        for (void* inst : spKillBoardInstance) {
            if (!inst) continue;
            auto* f = (SPKillBoardFields*)((uintptr_t)inst + 0x10);
            if (f->SecondTab == weaponIconID) { boardId = f->ID; break; }
        }
        for (void* inst : spKillIconInstance) {
            if (!inst) continue;
            auto* f = (SPKillIconFields*)((uintptr_t)inst + 0x10);
            if (f->SecondTab == weaponIconID) { iconId = f->ID; break; }
        }
    }

    
    if (blueprintId > 0)
        g_killCosmeticsMap[blueprintId] = { broadcastId, boardId, iconId };

    uint weaponItemId = (uint)gi.WeaponConf[0];
    if (weaponItemId > 0 && weaponItemId != blueprintId)
        g_killCosmeticsMap[weaponItemId] = { broadcastId, boardId, iconId };

    g_selectedKillBroadcastId = broadcastId;
    g_selectedKillBoardId     = boardId;
    g_selectedKillIconId      = iconId;
}

template<typename HookRvaFn>
static inline void StartKillCosmeticsHooks(HookRvaFn hookRva) {
    hookConstructor((void*)getRealOffset(SPKillBoardItemConfConfigAddress),     spKillBoardInstance);
    hookConstructor((void*)getRealOffset(SPKillBroadcastItemConfConfigAddress), spKillBroadcastInstance);
    hookConstructor((void*)getRealOffset(SPKillIconItemConfConfigAddress),      spKillIconInstance);
    hookRva(InventoryInfoSetExtraInfoAddress,
            (void*)hook_InventoryInfo_SetExtraInfo,
            (void**)&orig_InventoryInfo_SetExtraInfo);
}
