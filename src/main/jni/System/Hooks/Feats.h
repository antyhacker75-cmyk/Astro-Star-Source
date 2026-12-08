#pragma once

#include <cstdint>
#include <string>
#include <vector>                                                     // ADDED (new)

/*extern bool flytier;
extern float flytierS;
extern bool flyFloating;
extern bool flyUp;
extern bool flyCenter;
extern bool flySpam;*/                                              // KEPT (old)

// ===================== EXTERNS =====================
extern bool SnowB;
extern float SnowBsize;
extern bool isSpeedHackEnabled;
extern float speedHackMultiplier;
extern bool isJumpAdjustmentEnabled;
extern float jumpHeightMultiplier;
extern float SlideRange;
extern bool UnlimitedAmmo;                                             // KEPT (old)
extern std::chrono::steady_clock::time_point lastAmmoRefillTime;       // KEPT (old)

// ===================== UNLOCK BLUEPRINT (new style) =====================
inline bool (*original_Unlockskin)(void *) = nullptr;                  // ADDED (new)
inline bool hooked_Unlockskin(void *instance)                          // ADDED (new)
{
    if (instance != nullptr && Config.ExtraMenu.UnlockBlueprint)
        return true;
    return original_Unlockskin(instance);
}

// KEPT (old) - old style Blueprint unlock; kept as reference, not hooked by default
inline bool (*orig_IsUnlocked)(void *instance);                        // KEPT (old)
inline bool IsUnlocked(void *instance) {                               // KEPT (old)
    if (instance != NULL) {
        if (Config.ExtraMenu.Blueprints) {
            return true;
        }
    }
    return orig_IsUnlocked(instance);
}

// KEPT (old) - Attachment unlock (only in old file)
inline bool (*orig_IsWeaponAttachmentUnlock)(void *instance);          // KEPT (old)
inline bool IsWeaponAttachmentUnlock(void *instance) {                 // KEPT (old)
    if (instance != NULL) {
        if (Config.ExtraMenu.Attachment) {
            return true;
        }
    }
    return orig_IsWeaponAttachmentUnlock(instance);
}

// ===================== UNLIMITED FLY (new active) =====================
/*  OLD (commented, kept as historical reference)
inline bool (*Orig_CheckForwardValid)(void*) = nullptr;
inline bool Hook_CheckForwardValid(void* instance) {
    if (flytier && flytierS > 0.0f) return true;
    return Orig_CheckForwardValid(instance);
}

inline void (*Orig_UpdateVelocityGravity)(void*) = nullptr;
inline void Hook_UpdateVelocityGravity(void* instance) {
    if (flytier && flytierS > 0.0f) return;
    Orig_UpdateVelocityGravity(instance);
}

inline void (*Orig_Move)(void*, Vector3, float) = nullptr;
inline void Hook_Move(void* instance, Vector3 deltaMove, float deltaTime) {
    if (flytier && flytierS > 0.0f) { ... }
    Orig_Move(instance, deltaMove, deltaTime);
}
*/                                                                     // KEPT (old)

inline bool (*orig_CheckForwardValid)(void *) = nullptr;               // ADDED (new)
inline bool hook_CheckForwardValid(void *instance)                     // ADDED (new)
{
    if (instance != nullptr && Config.ExtraMenu.UnlimitedFly)
        return true;

    return orig_CheckForwardValid != nullptr
        ? orig_CheckForwardValid(instance)
        : false;
}

using UpdateVelocityGravity_t = void (*)(void *, float, float);        // ADDED (new)
inline UpdateVelocityGravity_t orig_UpdateVelocityGravity = nullptr;   // ADDED (new)

inline void hook_UpdateVelocityGravity(void *instance, float deltaTime, float scale) // ADDED (new)
{
    if (instance != nullptr && Config.ExtraMenu.UnlimitedFly)
        return;

    if (orig_UpdateVelocityGravity != nullptr)
        orig_UpdateVelocityGravity(instance, deltaTime, scale);
}

using Move_t = void (*)(void *, Vector3, float);                       // ADDED (new)
inline Move_t orig_Move = nullptr;                                     // ADDED (new)

inline void hook_Move(void *instance, Vector3 deltaMove, float deltaTime) // ADDED (new)
{
    if (instance != nullptr && Config.ExtraMenu.UnlimitedFly) {
        const float speed = 1.0f;
        deltaMove.x *= speed;
        deltaMove.z *= speed;

        if (deltaMove.y < 0.0f)
            deltaMove.y = 0.0f;
    }

    if (orig_Move != nullptr)
        orig_Move(instance, deltaMove, deltaTime);
}

// ===================== SMART RELOAD (old only) =====================
namespace SmartReloadCfg                                                  // KEPT (old)
{
    constexpr uintptr_t CarriedAmmoCountRva = 0x50EC6E8;
    constexpr uintptr_t PawnTryChangeClipRva = 0x5262594;
}

inline bool g_SmartReloadPending = false;                                 // KEPT (old)

inline int SmartReloadCarriedAmmo(void *weapon) {                         // KEPT (old)
    using GetAmmoFn = int (*)(void *);
    static GetAmmoFn getCarriedAmmo = reinterpret_cast<GetAmmoFn>(
        getAbsoluteAddress("libunity.so", SmartReloadCfg::CarriedAmmoCountRva));
    return getCarriedAmmo != nullptr ? getCarriedAmmo(weapon) : 0;
}

inline void SmartReloadRequestChangeClip(Pawn *local) {                   // KEPT (old)
    using TryChangeClipFn = void (*)(Pawn *, bool);
    static TryChangeClipFn tryChangeClip = reinterpret_cast<TryChangeClipFn>(
        getAbsoluteAddress("libunity.so", SmartReloadCfg::PawnTryChangeClipRva));
    if (tryChangeClip != nullptr)
        tryChangeClip(local, true);
}

inline void SmartReloadMarkShotFired() {                                  // KEPT (old)
    if (!Config.ExtraMenu.SmartReload) return;
    Pawn *local = GamePlay::get_LocalPawn();
    if (!Tools::IsPtrValid(local) || !local->m_IsAlive()) return;
    g_SmartReloadPending = true;
}

inline bool SmartReloadCanRequestForPawn(Pawn *local) {                   // KEPT (old)
    if (!Config.ExtraMenu.SmartReload || !g_SmartReloadPending) return false;
    if (!Tools::IsPtrValid(local) || !local->m_IsAlive()) { g_SmartReloadPending = false; return false; }
    Pawn *currentLocal = GamePlay::get_LocalPawn();
    if (currentLocal != local) { g_SmartReloadPending = false; return false; }
    Weapon *weapon = local->get_CurrentWeapon();
    if (!Tools::IsPtrValid(weapon)) { g_SmartReloadPending = false; return false; }
    if (SmartReloadCarriedAmmo(weapon) <= 0) { g_SmartReloadPending = false; return false; }
    return true;
}

inline void SmartReloadRequestAfterStopFire(Pawn *local) {                // KEPT (old)
    if (!SmartReloadCanRequestForPawn(local)) return;
    g_SmartReloadPending = false;
    SmartReloadRequestChangeClip(local);
}

inline void (*orig_Pawn_StopFire)(Pawn *instance, bool isImmidiately) = nullptr; // KEPT (old)
inline void hook_Pawn_StopFire(Pawn *instance, bool isImmidiately) {             // KEPT (old)
    orig_Pawn_StopFire(instance, isImmidiately);
    SmartReloadRequestAfterStopFire(instance);
}

// ===================== BLACK SKY (new only) =====================
inline void (*orig_SetBRMeshSkyBoxActive)(bool isActive) = nullptr;      // ADDED (new)
inline void hook_SetBRMeshSkyBoxActive(bool isActive)                    // ADDED (new)
{
    if (Config.ExtraMenu.BlackSky)
        isActive = false;
    return orig_SetBRMeshSkyBoxActive(isActive);
}

// ===================== CLEAR TERRAIN =====================
inline void (*orig_SetGrassShowState)(bool showGrass) = nullptr;
inline void hook_SetGrassShowState(bool showGrass)
{
    if (Config.ExtraMenu.ClearTerrain)
        showGrass = false;
    return orig_SetGrassShowState(showGrass);
}

inline void (*orig_SetGrassLODBias)(float lodBias, float midLodBias, bool showGrass) = nullptr;
inline void hook_SetGrassLODBias(float lodBias, float midLodBias, bool showGrass)
{
    if (Config.ExtraMenu.ClearTerrain) {
        lodBias = 0.0f;
        midLodBias = 0.0f;
        showGrass = false;
    }
    return orig_SetGrassLODBias(lodBias, midLodBias, showGrass);
}

// UPDATED (new): ApplyWorldVisualsRuntime now also handles BlackSky
inline void ApplyWorldVisualsRuntime()
{
    static bool lastBlackSky = false;                                    // ADDED (new)

    if (Config.ExtraMenu.BlackSky) {                                     // ADDED (new)
        if (orig_SetBRMeshSkyBoxActive)
            orig_SetBRMeshSkyBoxActive(false);
    } else if (lastBlackSky) {
        if (orig_SetBRMeshSkyBoxActive)
            orig_SetBRMeshSkyBoxActive(true);
    }

    lastBlackSky = Config.ExtraMenu.BlackSky;                            // ADDED (new)

    static bool lastClearTerrain = false;
    if (Config.ExtraMenu.ClearTerrain) {
        if (orig_SetGrassShowState)
            orig_SetGrassShowState(false);
        if (orig_SetGrassLODBias)
            orig_SetGrassLODBias(0.0f, 0.0f, false);
    } else if (lastClearTerrain) {
        if (orig_SetGrassShowState)
            orig_SetGrassShowState(true);
        if (orig_SetGrassLODBias)
            orig_SetGrassLODBias(1.0f, 1.0f, true);
    }
    lastClearTerrain = Config.ExtraMenu.ClearTerrain;
}

// ===================== AIM ASSIST =====================
inline float (*orig_GetAssitAimSpeed)(void *, Vector3, float, float, float, bool, bool) = nullptr;
inline float GetAssitAimSpeed(void * instance, Vector3 assistCentorPos, float assistDis, float dis, float angle, bool isPVE, bool gamepadInput) {
    if (instance != NULL) {
        if (Config.Aim.AimAssistSize > 0.0f) {
            return (float)Config.Aim.AimAssistSize;
        }
    }
    return orig_GetAssitAimSpeed(instance, assistCentorPos, assistDis, dis, angle, isPVE, gamepadInput);
}

// ===================== ANTI FLASHBANG =====================
inline void (*orig_OnFlashBangExplode)(void *, int, float, float, float) = nullptr;
inline void hook_OnFlashBangExplode(void *instance, int weaponItemID, float whiteTime, float whiteAlphaTime, float initIntensity) {
    if (instance != nullptr && Config.ExtraMenu.Flash) {
        whiteTime = 0.1f;
        whiteAlphaTime = 0.1f;
        initIntensity = 0.1f;
    }
    orig_OnFlashBangExplode(instance, weaponItemID, whiteTime, whiteAlphaTime, initIntensity);
}

// ===================== FIRE RATE =====================
inline float (*orig_get_FireBoltTime)(void *) = nullptr;
inline float get_FireBoltTime(void * instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Fire) return 0.00001f; }
    return orig_get_FireBoltTime(instance);
}

inline float (*orig_get_FireInterval)(void *) = nullptr;
inline float get_FireInterval(void * instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Fire) return 0.00001f; }
    return orig_get_FireInterval(instance);
}

inline float (*orig_get_DelaySprintFire)(void *) = nullptr;
inline float get_DelaySprintFire(void * instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Fire) return 0.00001f; }
    return orig_get_DelaySprintFire(instance);
}

// ===================== FPS BOOST (new structured version) =====================
namespace FpsBoostConfig                                                  // ADDED (new)
{
    inline constexpr uintptr_t SetUltraFrameRateDeviceInfoRva = 0xAFAB394;
    inline constexpr uintptr_t SetFrameRateRva = 0xAFAD000;
    inline constexpr int TargetFrameRate = 165;
}

using SetUltraFrameRateDeviceInfo_t = void (*)(void *, bool, int, int, int, bool); // ADDED (new)
inline SetUltraFrameRateDeviceInfo_t orig_SetUltraFrameRateDeviceInfo = nullptr;   // ADDED (new)

inline void hooked_SetUltraFrameRateDeviceInfo(                                    // ADDED (new)
    void *thiz,
    bool enableUltraFrameRate,
    int ultraFrameRate,
    int ultraFrameRateBR,
    int ultraFrameRateQualityLimit,
    bool customizedFrameRate)
{
    if (thiz != nullptr) {
        enableUltraFrameRate = true;
        ultraFrameRate = FpsBoostConfig::TargetFrameRate;
        ultraFrameRateBR = FpsBoostConfig::TargetFrameRate;
        ultraFrameRateQualityLimit = FpsBoostConfig::TargetFrameRate;
        customizedFrameRate = true;
    }

    if (orig_SetUltraFrameRateDeviceInfo != nullptr)
        orig_SetUltraFrameRateDeviceInfo(thiz, enableUltraFrameRate, ultraFrameRate, ultraFrameRateBR, ultraFrameRateQualityLimit, customizedFrameRate);
}

using SetFrameRate_t = void (*)(void *, int, bool);                                // ADDED (new)
inline SetFrameRate_t orig_SetFrameRate = nullptr;                                 // ADDED (new)

inline void hook_SetFrameRate(void *instance, int target, bool gameMode)           // ADDED (new)
{
    if (instance != nullptr)
        target = FpsBoostConfig::TargetFrameRate;

    if (orig_SetFrameRate != nullptr)
        orig_SetFrameRate(instance, target, gameMode);
}

// ===================== HIGH JUMP =====================
inline float (*orig_GetMaxJumpHeight)(void*) = nullptr;
inline float hook_GetMaxJumpHeight(void* instance) {
    float orig_ = orig_GetMaxJumpHeight(instance);
    return (jumpHeightMultiplier > 1.0f) ? orig_ * jumpHeightMultiplier : orig_;
}

// ===================== DAMAGE INCREASE =====================
inline bool (*orig_SingleLineCheckPhysics)(void* instance, int hitType, void* hitTarget, void* hitCollider, Vector3 startPos, Vector3 dir, void* impactInfo) = nullptr;
inline bool SingleLineCheckPhysics(void* instance, int hitType, void* hitTarget, void* hitCollider, Vector3 startPos, Vector3 dir, void* impactInfo) {
    if (instance != NULL) { if (Config.ExtraMenu.Hit) return true; }
    return orig_SingleLineCheckPhysics(instance, hitType, hitTarget, hitCollider, startPos, dir, impactInfo);
}

// ===================== LONG SLIDE =====================
inline float (*o_get_SlideTackleAcclerationSpeed)(void*) = nullptr;
inline float h_get_SlideTackleAcclerationSpeed(void* ins) {
    if (SlideRange > 0.0f) return SlideRange + 1;
    return o_get_SlideTackleAcclerationSpeed(ins);
}

inline float (*o_PawnGetMaxSpeed)(void*) = nullptr;
inline float h_PawnGetMaxSpeed(void* ins) {
    if (SlideRange > 0.0f) return SlideRange + 256;
    return o_PawnGetMaxSpeed(ins);
}

inline float (*o_get_SlideTackleSpeed)(void*) = nullptr;
inline float h_get_SlideTackleSpeed(void* ins) {
    if (SlideRange > 0.0f) return SlideRange;
    return o_get_SlideTackleSpeed(ins);
}

inline float (*o_GetSuperSlideRate)(void*) = nullptr;
inline float h_GetSuperSlideRate(void* ins) {
    if (SlideRange > 0.0f) return SlideRange + 256;
    return o_GetSuperSlideRate(ins);
}

inline void (*o_TickLocalPlayer)(void*, float) = nullptr;
// UPDATED (new): always calls orig (old skipped tick when SlideRange > 0)
inline void h_TickLocalPlayer(void* ins, float deltaTime) {
    // OLD: if (SlideRange <= 0.0f) { o_TickLocalPlayer(ins, deltaTime); }
    if (o_TickLocalPlayer) {
        o_TickLocalPlayer(ins, deltaTime);
    }
}

// ===================== NO OVERHEAT =====================
inline float (*orig_get_AddHotTime)(void* instance) = nullptr;
inline float get_AddHotTime(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Rpd) return 0.00001f; }
    return orig_get_AddHotTime(instance);
}

// ===================== NO PARACHUTE =====================
inline void (*orig_OpenParachute)(void* instance, bool isAuto) = nullptr;
inline void OpenParachute(void* instance, bool isAuto) {
    if (instance != NULL) { if (Config.ExtraMenu.Parachute) return; }
    return orig_OpenParachute(instance, isAuto);
}

// ===================== QUICK RELOAD =====================
inline float (*orig_get_ChangeClipTime)(void* instance) = nullptr;
inline float get_ChangeClipTime(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Reload) return 0.0001f; }
    return orig_get_ChangeClipTime(instance);
}

inline float (*orig_get_ChangeClipLoopTime)(void* instance) = nullptr;
inline float get_ChangeClipLoopTime(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Reload) return 0.0001f; }
    return orig_get_ChangeClipLoopTime(instance);
}

// ===================== QUICK SCOPE =====================
inline float (*orig_get_AimingTime)(void* instance) = nullptr;
inline float get_AimingTime(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Scope) return 0.0001f; }
    return orig_get_AimingTime(instance);
}

// ===================== QUICK SWITCH =====================
inline float (*orig_get_EquipTime)(void* instance) = nullptr;
inline float get_EquipTime(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Switch) return 0.0001f; }
    return orig_get_EquipTime(instance);
}

inline float (*orig_get_UnequipTime)(void* instance) = nullptr;
inline float get_UnequipTime(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Switch) return 0.0001f; }
    return orig_get_UnequipTime(instance);
}

// ===================== FAST ARMOR PLATE (new) =====================
inline constexpr float kPlateTime = 2.75f;                                        // ADDED (new)
inline constexpr uintptr_t kPlateTimeOff = 0x30;                                  // ADDED (new)
inline constexpr uintptr_t kUseCompTimeOff = 0xC8;                                // ADDED (new)

inline void SetObjFloat(void *instance, uintptr_t offset, float value)             // ADDED (new)
{
    if (instance != nullptr)
        *reinterpret_cast<float *>(reinterpret_cast<uintptr_t>(instance) + offset) = value;
}

inline int (*orig_BRUseItemArmorPlate_SetUseItemTime)(void *instance, uint32_t playerId) = nullptr; // ADDED (new)
inline void *g_fastPlateInst = nullptr;                                                            // ADDED (new)

inline int hook_BRUseItemArmorPlate_SetUseItemTime(void *instance, uint32_t playerId)             // ADDED (new)
{
    int ret = orig_BRUseItemArmorPlate_SetUseItemTime(instance, playerId);
    if (Config.ExtraMenu.FastArmorPlate && instance != nullptr && ret == 1) {
        g_fastPlateInst = instance;
        SetObjFloat(instance, kPlateTimeOff, kPlateTime);
    }
    return ret;
}

inline void (*orig_BRUseItemArmorPlate_Tick)(void *instance, void *useItemComponent) = nullptr;    // ADDED (new)
inline void hook_BRUseItemArmorPlate_Tick(void *instance, void *useItemComponent)                 // ADDED (new)
{
    orig_BRUseItemArmorPlate_Tick(instance, useItemComponent);
    if (Config.ExtraMenu.FastArmorPlate && instance == g_fastPlateInst) {
        SetObjFloat(instance, kPlateTimeOff, kPlateTime);
        SetObjFloat(useItemComponent, kUseCompTimeOff, kPlateTime);
    }
}

// ===================== RED WALLHACK =====================
bool (*orig_IsInEM3Eye)(void *instance);
bool get_IsInEM3Eye(void *instance) {
    if (instance != NULL) { if (Config.ExtraMenu.RedWallhack) return true; }
    return orig_IsInEM3Eye(instance);
}

float (*orig_GetAccDistance)(void *instance);
float GetAccDistance(void *instance) {
    if (instance != NULL) { if (Config.ExtraMenu.RedWallhack) return 50.0f; }
    return orig_GetAccDistance(instance);
}

// ===================== SKIP TUTORIAL =====================
inline bool IsTutorialEnabled() { return false; }

// ===================== IN-GAME RADAR (new) =====================
inline bool InGameRadarEnabled()                                                  // ADDED (new)
{
    return false;
}

inline bool (*orig_get_AdvanceUAVEnabled)(void*) = nullptr;                       // ADDED (new)
inline bool hook_get_AdvanceUAVEnabled(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_get_AdvanceUAVEnabled(instance);
}

inline bool (*orig_ShowFireLocOnRadar)(void*) = nullptr;                          // ADDED (new)
inline bool hook_ShowFireLocOnRadar(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_ShowFireLocOnRadar(instance);
}

inline bool (*orig_get_ShowOnRadarBySonar)(void*) = nullptr;                      // ADDED (new)
inline bool hook_get_ShowOnRadarBySonar(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_get_ShowOnRadarBySonar(instance);
}

inline bool (*orig_get_ShowOnRadarByThreat)(void*) = nullptr;                     // ADDED (new)
inline bool hook_get_ShowOnRadarByThreat(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_get_ShowOnRadarByThreat(instance);
}

inline bool (*orig_CanShowOnRadarForEnemy)(void*) = nullptr;                      // ADDED (new)
inline bool hook_CanShowOnRadarForEnemy(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_CanShowOnRadarForEnemy(instance);
}

inline bool (*orig_get_NeedShowOnMap)(void*) = nullptr;                           // ADDED (new)
inline bool hook_get_NeedShowOnMap(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_get_NeedShowOnMap(instance);
}

inline bool (*orig_NeedToShowEnemySpriteOnRadar)(void*) = nullptr;                // ADDED (new)
inline bool hook_NeedToShowEnemySpriteOnRadar(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_NeedToShowEnemySpriteOnRadar(instance);
}

inline bool (*orig_BRGameInfo_WillShowEnemyOnRadar)(void*) = nullptr;             // ADDED (new)
inline bool hook_BRGameInfo_WillShowEnemyOnRadar(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_BRGameInfo_WillShowEnemyOnRadar(instance);
}

inline bool (*orig_BRGameInfo_ShouldShowEnemyOnRadar)(void*, void*) = nullptr;    // ADDED (new)
inline bool hook_BRGameInfo_ShouldShowEnemyOnRadar(void* instance, void* pawn) {
    if (instance != nullptr && pawn != nullptr && InGameRadarEnabled()) return true;
    return orig_BRGameInfo_ShouldShowEnemyOnRadar(instance, pawn);
}

inline bool (*orig_BRArmored_WillShowEnemyOnRadar)(void*) = nullptr;              // ADDED (new)
inline bool hook_BRArmored_WillShowEnemyOnRadar(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_BRArmored_WillShowEnemyOnRadar(instance);
}

inline bool (*orig_BRArmored_ShouldShowEnemyOnRadar)(void*, void*) = nullptr;     // ADDED (new)
inline bool hook_BRArmored_ShouldShowEnemyOnRadar(void* instance, void* pawn) {
    if (instance != nullptr && pawn != nullptr && InGameRadarEnabled()) return true;
    return orig_BRArmored_ShouldShowEnemyOnRadar(instance, pawn);
}

inline bool (*orig_TacticalRadarViewBR_PreDeterminedShouldShowEnemyPawnList)(void*) = nullptr; // ADDED (new)
inline bool hook_TacticalRadarViewBR_PreDeterminedShouldShowEnemyPawnList(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_TacticalRadarViewBR_PreDeterminedShouldShowEnemyPawnList(instance);
}

inline bool (*orig_TacticalRadarViewBR_UpdateEnemyShowOnMap)(void*, void*, void*, bool) = nullptr; // ADDED (new)
inline bool hook_TacticalRadarViewBR_UpdateEnemyShowOnMap(void* instance, void* inSprite, void* inPawn, bool onEdge) {
    if (instance != nullptr && inPawn != nullptr && InGameRadarEnabled()) return true;
    return orig_TacticalRadarViewBR_UpdateEnemyShowOnMap(instance, inSprite, inPawn, onEdge);
}

inline bool (*orig_TacticalMapViewBR_PreDeterminedShouldShowEnemyPawnList)(void*) = nullptr; // ADDED (new)
inline bool hook_TacticalMapViewBR_PreDeterminedShouldShowEnemyPawnList(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_TacticalMapViewBR_PreDeterminedShouldShowEnemyPawnList(instance);
}

inline bool (*orig_TacticalMapViewBR_UpdateEnemyShowOnMap)(void*, void*, void*, bool) = nullptr; // ADDED (new)
inline bool hook_TacticalMapViewBR_UpdateEnemyShowOnMap(void* instance, void* inSprite, void* inPawn, bool onEdge) {
    if (instance != nullptr && inPawn != nullptr && InGameRadarEnabled()) return true;
    return orig_TacticalMapViewBR_UpdateEnemyShowOnMap(instance, inSprite, inPawn, onEdge);
}

inline bool (*orig_BRArmored_IsScanEnable)(void*) = nullptr;                      // ADDED (new)
inline bool hook_BRArmored_IsScanEnable(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_BRArmored_IsScanEnable(instance);
}

inline bool (*orig_BRArmored_IsPawnShouldOnRadar)(void*, void*, float) = nullptr; // ADDED (new)
inline bool hook_BRArmored_IsPawnShouldOnRadar(void* instance, void* pawn, float range) {
    if (instance != nullptr && pawn != nullptr && InGameRadarEnabled()) return true;
    return orig_BRArmored_IsPawnShouldOnRadar(instance, pawn, range);
}

inline bool (*orig_TacticalRadarViewMP_IsUAVActive)(void*) = nullptr;             // ADDED (new)
inline bool hook_TacticalRadarViewMP_IsUAVActive(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_TacticalRadarViewMP_IsUAVActive(instance);
}

inline bool (*orig_TacticalRadarViewMP_ShowEnemySpriteByUAVEffect)(void*) = nullptr; // ADDED (new)
inline bool hook_TacticalRadarViewMP_ShowEnemySpriteByUAVEffect(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_TacticalRadarViewMP_ShowEnemySpriteByUAVEffect(instance);
}

inline bool (*orig_TacticalRadarView_IsUAVActive)(void*) = nullptr;               // ADDED (new)
inline bool hook_TacticalRadarView_IsUAVActive(void* instance) {
    if (instance != nullptr && InGameRadarEnabled()) return true;
    return orig_TacticalRadarView_IsUAVActive(instance);
}

inline bool (*orig_TacticalRadarView_IsRadarEnemyShowDurationByUAV)(void*, void*) = nullptr; // ADDED (new)
inline bool hook_TacticalRadarView_IsRadarEnemyShowDurationByUAV(void* instance, void* pawn) {
    if (instance != nullptr && pawn != nullptr && InGameRadarEnabled()) return true;
    return orig_TacticalRadarView_IsRadarEnemyShowDurationByUAV(instance, pawn);
}

// ===================== SKY DIVING =====================
inline float (*orig_get_AccelerationForwardSpeedUp)(void* instance) = nullptr;
inline float get_AccelerationForwardSpeedUp(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Diving) return 200.0f; }
    return orig_get_AccelerationForwardSpeedUp(instance);
}

inline float (*orig_get_MaxVelocityForwardSpeedUp)(void* instance) = nullptr;
inline float get_MaxVelocityForwardSpeedUp(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Diving) return 200.0f; }
    return orig_get_MaxVelocityForwardSpeedUp(instance);
}

// ===================== SNOWBOARD BOOST =====================
inline float (*get_m_PhysSkisMaxSpeed)(void*) = nullptr;
inline float hooked_get_m_PhysSkisMaxSpeed(void* instance) {
    if (SnowBsize > 0.0f) return SnowBsize;
    return get_m_PhysSkisMaxSpeed(instance);
}

// ===================== SPEED HACK =====================
inline float (*original_CalcFinalMoveScale)(void*) = nullptr;
inline float hooked_CalcFinalMoveScale(void* instance) {
    if (instance == nullptr) return original_CalcFinalMoveScale(instance);
    if (speedHackMultiplier > 1.0f && speedHackMultiplier <= 100.0f) return speedHackMultiplier;
    return original_CalcFinalMoveScale(instance);
}

// ===================== WEAPON KINETIC =====================
inline bool (*orig_get_IsKineticArmor)(void* instance) = nullptr;
inline bool get_IsKineticArmor(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Kinetic) return true; }
    return orig_get_IsKineticArmor(instance);
}

// ===================== ZERO RECOIL =====================
inline float (*orig_GetScaleRecoil)(void* instance) = nullptr;
inline float GetScaleRecoil(void* instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Recoil) return 0.00001f; }
    return orig_GetScaleRecoil(instance);
}

// ===================== ZERO SPREAD =====================
inline float (*orig_MinInaccuracy)(void *) = nullptr;
inline float MinInaccuracy(void * instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Spread) return 0.00001f; }
    return orig_MinInaccuracy(instance);
}

inline float (*orig_MaxInaccuracy)(void *) = nullptr;
inline float MaxInaccuracy(void * instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Spread) return 0.00001f; }
    return orig_MaxInaccuracy(instance);
}

inline float (*orig_DisperseBase)(void *) = nullptr;
inline float DisperseBase(void * instance) {
    if (instance != NULL) { if (Config.ExtraMenu.Spread) return 0.00001f; }
    return orig_DisperseBase(instance);
}

// ===================== SPECTATE (old only) =====================
inline bool (*o_NeedDelayProcess)(void *instance, int a, int b);                  // KEPT (old)
inline bool h_NeedDelayProcess(void *instance, int a, int b) {                    // KEPT (old)
    bool orig_val = o_NeedDelayProcess(instance, a, b);
    if (Config.ExtraMenu.Spectatex) return 0;
    return orig_val;
}

inline bool (*o_ProcessForDelay)(void *instance, byte* packData, int PackDataCount, int Sequence, float timeQueued, int aiIndex); // KEPT (old)
inline bool h_ProcessForDelay(void *instance, byte* packData, int PackDataCount, int Sequence, float timeQueued, int aiIndex) {   // KEPT (old)
    bool orig_val = o_ProcessForDelay(instance, packData, PackDataCount, Sequence, timeQueued, aiIndex);
    if (Config.ExtraMenu.Spectatex) return false;
    return orig_val;
}

inline bool (*o_get_IsObserver)(void *);                                          // KEPT (old)
inline bool h_get_IsObserver(void *instance) {                                    // KEPT (old)
    bool orig_val = o_get_IsObserver(instance);
    if (Config.ExtraMenu.Spectatex) return true;
    return orig_val;
}

inline float (*o_GetDelayCountDown)(void *);                                      // KEPT (old)
inline float h_GetDelayCountDown(void *instance) {                                // KEPT (old)
    float orig_val = o_GetDelayCountDown(instance);
    if (Config.ExtraMenu.Spectatex) return 0;
    return orig_val;
}

// ===================== DEVICE CAPACITY (old only) =====================
int (*orig_get_DeviceCapacityLevel)(void *instance);                              // KEPT (old)
int get_DeviceCapacityLevel(void *instance) {                                     // KEPT (old)
    if (instance != NULL) { if (Config.ExtraMenu.Grap) return 6; }
    return orig_get_DeviceCapacityLevel(instance);
}

// ===================== LONG EXECUTE (old only) =====================
inline bool (*orig_CheckTargetIsValid_DyingInAzurGameMode)(void* instance, void* targetPawn); // KEPT (old)
inline bool CheckTargetIsValid_DyingInAzurGameMode_Hook(void* instance, void* targetPawn) {   // KEPT (old)
    if (instance != nullptr && targetPawn != nullptr) { if (isExecute) return true; }
    return orig_CheckTargetIsValid_DyingInAzurGameMode(instance, targetPawn);
}

inline bool (*orig_CheckTargetIsValid_PhysState)(void* instance, void* targetPawn);            // KEPT (old)
inline bool CheckTargetIsValid_PhysState_Hook(void* instance, void* targetPawn) {              // KEPT (old)
    if (instance != nullptr && targetPawn != nullptr) { if (isExecute) return true; }
    return orig_CheckTargetIsValid_PhysState(instance, targetPawn);
}

inline bool (*orig_CheckTargetIsValid_ManualParameter)(void* instance, void* tempPawn, float* distance); // KEPT (old)
inline bool CheckTargetIsValid_ManualParameter_Hook(void* instance, void* tempPawn, float* distance) {   // KEPT (old)
    if (instance != nullptr && tempPawn != nullptr) { if (isExecute) return true; }
    return orig_CheckTargetIsValid_ManualParameter(instance, tempPawn, distance);
}

inline bool (*orig_CheckTargetIsValid_Ult)(void* instance, void* targetPawn);                 // KEPT (old)
inline bool CheckTargetIsValid_Ult_Hook(void* instance, void* targetPawn) {                   // KEPT (old)
    if (instance != nullptr && targetPawn != nullptr) { if (isExecute) return true; }
    return orig_CheckTargetIsValid_Ult(instance, targetPawn);
}

inline bool (*orig_CalculateObstacleSide)(void* instance, float* backDis, float* beforeDis); // KEPT (old)
inline bool CalculateObstacleSide_Hook(void* instance, float* backDis, float* beforeDis) {   // KEPT (old)
    if (instance != nullptr) { if (isExecute) return false; }
    return orig_CalculateObstacleSide(instance, backDis, beforeDis);
}

inline bool (*orig_CalculateObstacleTop)(void* instance, Vector3 pawnPos);                   // KEPT (old)
inline bool CalculateObstacleTop_Hook(void* instance, Vector3 pawnPos) {                     // KEPT (old)
    if (instance != nullptr) { if (isExecute) return false; }
    return orig_CalculateObstacleTop(instance, pawnPos);
}

int (*oCheckTargetIsValid)(void *ins, void* tempPawn, float distance);                       // KEPT (old)
int CheckTargetIsValid(void *ins, void* tempPawn, float distance) {                          // KEPT (old)
    if (ins != nullptr) { if (isExecute) return (int)true; }
    return oCheckTargetIsValid(ins, tempPawn, distance);
}

inline bool (*oCheckCanExcution_Extra)(void *ins);                                           // KEPT (old)
inline bool CheckCanExcution_Extra(void *ins) {                                              // KEPT (old)
    if (ins != nullptr) { if (isExecute) return true; }
    return oCheckCanExcution_Extra(ins);
}

inline bool (*o_CheckExecution_ObstacleAround)(void *ins);                                   // KEPT (old)
inline bool CheckExecution_ObstacleAround(void *ins) {                                       // KEPT (old)
    if (ins != nullptr) { if (isExecute) return true; }
    return o_CheckExecution_ObstacleAround(ins);
}

// ===================== FPS LEVEL ADJUST (old only) =====================
int (*original_Fpslevel)(void*) = nullptr;                                                   // KEPT (old)
int hooked_Fpslevel(void* ins) {
    return (ins && Config.ExtraMenu.EnhanceFPS) ? 7 : original_Fpslevel(ins);
}

int (*original_Fpslevel1)(void*) = nullptr;                                                  // KEPT (old)
int hooked_Fpslevel1(void* ins) {
    return (ins && Config.ExtraMenu.EnhanceFPS) ? 7 : original_Fpslevel1(ins);
}

int (*orig_GetFrameRateValue)(void*, int, int) = nullptr;                                    // KEPT (old)
int GetFrameRateValue(void* ins, int f, int m) {
    if (ins) return 360;
    return orig_GetFrameRateValue(ins, f, m);
}

int (*orig_GetUltraFrameRateFinalFPS)(void*) = nullptr;                                      // KEPT (old)
int GetUltraFrameRateFinalFPS(void* g) {
    return (g && Config.ExtraMenu.EnhanceFPS) ? 360 : orig_GetUltraFrameRateFinalFPS(g);
}

inline bool (*original_Extremequality)(void*) = nullptr;                                     // KEPT (old)
inline bool hooked_Extremequality(void* ins) {
    return (ins && Config.ExtraMenu.EnhanceFPS) ? true : original_Extremequality(ins);
}

// ===================== WALK UNDER WATER (old only) =====================
inline bool (*oPawn_GetCurrentDistToWaterSurface)(void *instance);                           // KEPT (old)
inline bool Pawn_GetCurrentDistToWaterSurface(void *instance) {                              // KEPT (old)
    if (instance != NULL) { if (Config.ExtraMenu.WalkUnderWater) return false; }
    return oPawn_GetCurrentDistToWaterSurface(instance);
}

inline bool (*oPlayerPawn_IsUnderWaterSurface)(void *instance);                              // KEPT (old)
inline bool PlayerPawn_IsUnderWaterSurface(void *instance) {                                 // KEPT (old)
    if (instance != NULL) { if (Config.ExtraMenu.WalkUnderWater) return false; }
    return oPlayerPawn_IsUnderWaterSurface(instance);
}

inline bool (*oCheckInWaterComponent_get_CurrentWaterSurfaceHeight)(void *instance);         // KEPT (old)
inline bool CheckInWaterComponent_get_CurrentWaterSurfaceHeight(void *instance) {            // KEPT (old)
    if (instance != NULL) { if (Config.ExtraMenu.WalkUnderWater) return true; }
    return oCheckInWaterComponent_get_CurrentWaterSurfaceHeight(instance);
}

// ===================== CAMERA POV (old only) =====================
float (*oInputSettingConfig_Instant_GetMainCameraFov_3p)(void *instance);                    // KEPT (old)
float InputSettingConfig_Instant_GetMainCameraFov_3p(void *instance) {                       // KEPT (old)
    if (instance && Config.ExtraMenu.CameraPov) {
        return (float)Config.ExtraMenu.CameraPovSize;
    }
    return oInputSettingConfig_Instant_GetMainCameraFov_3p(instance);
}

// ===================== NO SMOKE (old only) =====================
inline bool NameHasSmokeToken(const char *name)                                               // KEPT (old)
{
    if (!name) return false;
    std::string s(name);
    for (char &c : s) { if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a'); }
    return s.find("smoke") != std::string::npos ||
           s.find("smog")  != std::string::npos ||
           s.find("smk")   != std::string::npos;
}

inline String *(*UnityObject_get_name)(void *instance) = nullptr;                             // KEPT (old)
inline void (*orig_GameObjectSetActive)(void *instance, bool value) = nullptr;                // KEPT (old)
inline void hook_GameObjectSetActive(void *instance, bool value)                              // KEPT (old)
{
    if (Config.ExtraMenu.NoSmoke && value && instance && UnityObject_get_name) {
        String *name = UnityObject_get_name(instance);
        if (name && NameHasSmokeToken(name->CString()))
            value = false;
    }
    return orig_GameObjectSetActive(instance, value);
}

// ===================== OLD SET ULTRA FRAME (superseded by FpsBoostConfig) =====================
// NOTE (new): superseded by FpsBoostConfig block above — kept commented for reference
// typedef void (*SetUltraFrameRateDeviceInfo_t)(void*, bool, int, int, int, bool);
// inline SetUltraFrameRateDeviceInfo_t orig_SetUltraFrameRateDeviceInfo = nullptr;
//
//  void hooked_SetUltraFrameRateDeviceInfo(void* thiz, bool enableUltraFrameRate, int ultraFrameRate, int ultraFrameRateBR, int ultraFrameRateQualityLimit, bool customizedFrameRate) {
//     if (thiz != NULL) {
//         enableUltraFrameRate = true;
//         ultraFrameRate = 165;
//         ultraFrameRateBR = 165;
//         ultraFrameRateQualityLimit = 165;
//         customizedFrameRate = true;
//     }
//     orig_SetUltraFrameRateDeviceInfo(thiz, enableUltraFrameRate, ultraFrameRate, ultraFrameRateBR, ultraFrameRateQualityLimit, customizedFrameRate);
// }

// ===================== INITIALIZE ALL HOOKS =====================
inline void InitializeAllHooks() {

    //-- Unlimited Fly (new active — old was commented)
    HOOK_LIB("libunity.so", "0x5AB9BA0", hook_CheckForwardValid, orig_CheckForwardValid);      // ADDED (new) - old: 0x6178E48 commented
    HOOK_LIB("libunity.so", "0x5AB6D70", hook_UpdateVelocityGravity, orig_UpdateVelocityGravity); // ADDED (new) - old: 0x5DEDD34 commented
    HOOK_LIB("libunity.so", "0x5AB9EF4", hook_Move, orig_Move);                                // ADDED (new) - old: 0x6178FFC commented

    //-- Long Slide (new RVAs — old was commented)
    HOOK_LIB("libunity.so", "0x7C687C8", h_GetSuperSlideRate, o_GetSuperSlideRate);            // ADDED (new) - old: 0x8BF62D4 commented
    HOOK_LIB("libunity.so", "0x53A5E48", h_PawnGetMaxSpeed, o_PawnGetMaxSpeed);                // ADDED (new) - old: 0xA579758 commented
    HOOK_LIB("libunity.so", "0x7C8BD54", h_TickLocalPlayer, o_TickLocalPlayer);                // ADDED (new) - old: 0x8F141B8 commented
    HOOK_LIB("libunity.so", "0x7C696E8", h_get_SlideTackleSpeed, o_get_SlideTackleSpeed);      // ADDED (new) - old: 0x8BF71F0 commented

    //-- Smart Reload (old only)
    HOOK_LIB("libunity.so", "0x5260B78", hook_Pawn_StopFire, orig_Pawn_StopFire);              // KEPT (old)

    //-- Aim Assist
    HOOK_LIB("libunity.so", "0x66BD7F0", GetAssitAimSpeed, orig_GetAssitAimSpeed);             // NEW (old: 0x666FD90)

    //-- Anti Flashbang
    HOOK_LIB("libunity.so", "0x53BC2E8", hook_OnFlashBangExplode, orig_OnFlashBangExplode);    // NEW (old: 0x51E977C)

    //-- Fire Rate
    HOOK_LIB("libunity.so", "0x54AC7A0", get_FireBoltTime, orig_get_FireBoltTime);             // NEW (old: 0x51237F4)
    HOOK_LIB("libunity.so", "0x548DF60", get_FireInterval, orig_get_FireInterval);             // NEW (old: 0x5105C74)
    HOOK_LIB("libunity.so", "0x54C9924", get_DelaySprintFire, orig_get_DelaySprintFire);       // NEW (old: 0x513CBC4)

    //-- FPS Boost
    DobbyHook((void*)getAbsoluteAddress("libunity.so", FpsBoostConfig::SetUltraFrameRateDeviceInfoRva),
              (void*)hooked_SetUltraFrameRateDeviceInfo, (void**)&orig_SetUltraFrameRateDeviceInfo); // ADDED (new)
    DobbyHook((void*)getAbsoluteAddress("libunity.so", FpsBoostConfig::SetFrameRateRva),
              (void*)hook_SetFrameRate, (void**)&orig_SetFrameRate);                           // ADDED (new)

    //-- Old FPS boost hooks (kept from old, still use old RVAs)
    HOOK_LIB("libunity.so", "0x9FE01CC", GetFrameRateValue, orig_GetFrameRateValue);           // KEPT (old)
    HOOK_LIB("libunity.so", "0x9FDFBBC", GetUltraFrameRateFinalFPS, orig_GetUltraFrameRateFinalFPS); // KEPT (old)
    HOOK_LIB("libunity.so", "0x9FDFC58", hooked_Fpslevel, original_Fpslevel);                  // KEPT (old)
    HOOK_LIB("libunity.so", "0x9FDFC58", hooked_Fpslevel1, original_Fpslevel1);                // KEPT (old)
    HOOK_LIB("libunity.so", "0x9FE3FB4", hooked_Extremequality, original_Extremequality);      // KEPT (old)

    //-- Clear Terrain
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0x7FDABE8), (void *)&hook_SetGrassShowState, (void **)&orig_SetGrassShowState); // NEW (old: 0xAE2E1B0)
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0x9999EBC), (void *)&hook_SetGrassLODBias,  (void **)&orig_SetGrassLODBias);   // NEW (old: 0x7B4E290)

    //-- Black Sky (new only)
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0x7FD9050), (void *)&hook_SetBRMeshSkyBoxActive, (void **)&orig_SetBRMeshSkyBoxActive); // ADDED (new)

    //-- High Jump
    HOOK_LIB("libunity.so", "0x53F7E7C", hook_GetMaxJumpHeight, orig_GetMaxJumpHeight);        // NEW (old: 0x5221D00)

    //-- Damage Increase
    HOOK_LIB("libunity.so", "0xC2BE0C8", SingleLineCheckPhysics, orig_SingleLineCheckPhysics); // NEW (old: 0xC1514C0)

    //-- Unlock Blueprint (new Unlockskin — old IsUnlocked kept commented)
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0x97CC1D0), (void *)hooked_Unlockskin, (void **)&original_Unlockskin); // ADDED (new)
    // HOOK_LIB("libunity.so", "0x901F988", IsUnlocked, orig_IsUnlocked);                     // KEPT (old) - disabled, new uses hooked_Unlockskin

    //-- Unlock Attachment (old only)
    HOOK_LIB("libunity.so", "0xA61AA00", IsWeaponAttachmentUnlock, orig_IsWeaponAttachmentUnlock); // KEPT (old)

    //-- No Parachute
    HOOK_LIB("libunity.so", "0x89A3BB0", OpenParachute, orig_OpenParachute);                   // NEW (old: 0x5DC662C)

    //-- Quick Reload
    HOOK_LIB("libunity.so", "0x54752F8", get_ChangeClipTime, orig_get_ChangeClipTime);         // NEW (old: 0x50ECADC)

    //-- Quick Scope
    HOOK_LIB("libunity.so", "0x5474160", get_AimingTime, orig_get_AimingTime);                 // NEW (old: 0x50EB944)

    //-- Quick Switch
    HOOK_LIB("libunity.so", "0x54760F0", get_EquipTime, orig_get_EquipTime);                   // NEW (old: 0x50ED8D4)

    //-- Fast Armor Plate (new only)
    HOOK_LIB("libunity.so", "0x6D9BC4C", hook_BRUseItemArmorPlate_SetUseItemTime, orig_BRUseItemArmorPlate_SetUseItemTime); // ADDED (new)
    HOOK_LIB("libunity.so", "0x6D9B670", hook_BRUseItemArmorPlate_Tick, orig_BRUseItemArmorPlate_Tick);                    // ADDED (new)

    //-- Red Wallhack
    HOOK_LIB("libunity.so", "0xA0B6018", get_IsInEM3Eye, orig_IsInEM3Eye);                     // NEW (old: 0x9677554)
    HOOK_LIB("libunity.so", "0xB1A2814", GetAccDistance, orig_GetAccDistance);                 // NEW (old: 0xAD1DD78)

    //-- Skip Tutorial
    HOOK_LIB_NO_ORIG("libunity.so", "0xCCC3240", IsTutorialEnabled);                           // NEW (old: 0x9DE0E58)

    //-- In-Game Radar (new only)
    HOOK_LIB("libunity.so", "0x6AE9A70", hook_get_AdvanceUAVEnabled, orig_get_AdvanceUAVEnabled); // ADDED (new)
    // NOTE: other radar hooks declared but not hooked in new file (kept as declarations only)

    //-- Sky Diving
    HOOK_LIB("libunity.so", "0x5AB2784", get_AccelerationForwardSpeedUp, orig_get_AccelerationForwardSpeedUp); // NEW (old: 0x5DE981C)
    HOOK_LIB("libunity.so", "0x5AB27E8", get_MaxVelocityForwardSpeedUp, orig_get_MaxVelocityForwardSpeedUp);   // NEW (old: 0x5DE9880)

    //-- Snowboard Boost
    HOOK_LIB("libunity.so", "0x53FE7FC", hooked_get_m_PhysSkisMaxSpeed, get_m_PhysSkisMaxSpeed); // NEW (old: 0x522860C)

    //-- Speed Hack
    HOOK_LIB("libunity.so", "0x53A5280", hooked_CalcFinalMoveScale, original_CalcFinalMoveScale); // NEW (old: 0x51D2EB8)

    //-- Weapon Kinetic
    HOOK_LIB("libunity.so", "0x5385AC8", get_IsKineticArmor, orig_get_IsKineticArmor);         // NEW (old: 0x51B3D64)

    //-- Zero Recoil
    HOOK_LIB("libunity.so", "0xD535A6C", GetScaleRecoil, orig_GetScaleRecoil);                 // NEW (old: 0xC9BAFF8)

    //-- Zero Spread
    HOOK_LIB("libunity.so", "0xD5339F8", MinInaccuracy, orig_MinInaccuracy);                   // NEW (old: 0xC9B8F78)
    HOOK_LIB("libunity.so", "0xC2C6060", MaxInaccuracy, orig_MaxInaccuracy);                   // NEW (old: 0xC159288)
    HOOK_LIB("libunity.so", "0xD541D2C", DisperseBase, orig_DisperseBase);                     // NEW (old: 0xC9C76C4)

    //-- Spectate (old only)
    HOOK_LIB("libunity.so", "0x519676C", h_ProcessForDelay, o_ProcessForDelay);                // KEPT (old)
    HOOK_LIB("libunity.so", "0x51966D8", h_NeedDelayProcess, o_NeedDelayProcess);              // KEPT (old)
    // duplicate from old file kept as-is:
    HOOK_LIB("libunity.so", "0x519676C", h_ProcessForDelay, o_ProcessForDelay);                // KEPT (old) - duplicate of above

    //-- Unlimited Bullets (old commented)
    // HOOK_LIB("libunity.so", "0x5984C18", IsInfiniteBullet, orig_IsInfiniteBullet);         // KEPT (old, commented)
    // HOOK_LIB("libunity.so", "0xBF93BA4", IsNoCostAmmo, orig_IsNoCostAmmo);                 // KEPT (old, commented)
    // HOOK_LIB("libunity.so", "0x50EB73C", hk_AmmoCanFire, orig_AmmoCanFire);                // KEPT (old, commented)
    // HOOK_LIB("libunity.so", "0x5107904", hk_HasAmmo, orig_HasAmmo);                        // KEPT (old, commented)
    // HOOK_LIB("libunity.so", "0xC14E570", hk_HasAmmo_IgnoreInfinite, orig_HasAmmo_IgnoreInfinite); // KEPT (old, commented)
    // HOOK_LIB("libunity.so", "0xC14D614", hk_ServerStopFire, orig_ServerStopFire);          // KEPT (old, commented)
    // HOOK_LIB("libunity.so", "0x50EC794", hk_get_ShotCost, orig_get_ShotCost);              // KEPT (old, commented)
    // HOOK_LIB("libunity.so", "0x510CE2C", hk_IsAmmoFree, orig_IsAmmoFree);                  // KEPT (old, commented)

    //-- Long Execute (old commented)
    // HOOK_LIB("libunity.so", "0x5947970", CheckTargetIsValid_DyingInAzurGameMode_Hook, orig_CheckTargetIsValid_DyingInAzurGameMode); // KEPT (old, commented)
    // HOOK_LIB("libunity.so", "0x5947A24", CheckTargetIsValid_PhysState_Hook, orig_CheckTargetIsValid_PhysState);                     // KEPT (old, commented)
    // HOOK_LIB("libunity.so", "0x5947C18", CheckTargetIsValid_ManualParameter_Hook, orig_CheckTargetIsValid_ManualParameter);         // KEPT (old, commented)

    //-- No Smoke (old only)
    UnityObject_get_name = reinterpret_cast<String *(*)(void *)>(
        getAbsoluteAddress("libunity.so", 0x5052F10));                                         // KEPT (old)
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0x5036EB8),                            // KEPT (old)
              (void *)&hook_GameObjectSetActive,
              (void **)&orig_GameObjectSetActive);

    //-- Throwable Alert (old only)
    DobbyHook((void *)getAbsoluteAddress("libunity.so", ThrowAlertCfg::TickRva),               // KEPT (old)
              (void *)&hook_WeaponProjectileTick,
              (void **)&orig_WeaponProjectileTick);

    //-- Walk Under Water (old only)
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0x51D31BC), (void *)&Pawn_GetCurrentDistToWaterSurface, (void **)&oPawn_GetCurrentDistToWaterSurface);                      // KEPT (old)
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0x521D558), (void *)&PlayerPawn_IsUnderWaterSurface,      (void **)&oPlayerPawn_IsUnderWaterSurface);                       // KEPT (old)
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0x5F01CC4), (void *)&CheckInWaterComponent_get_CurrentWaterSurfaceHeight, (void **)&oCheckInWaterComponent_get_CurrentWaterSurfaceHeight); // KEPT (old)

    //-- Camera POV (old only)
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0xC0B4584), (void *)&InputSettingConfig_Instant_GetMainCameraFov_3p, (void **)&oInputSettingConfig_Instant_GetMainCameraFov_3p); // KEPT (old)
}