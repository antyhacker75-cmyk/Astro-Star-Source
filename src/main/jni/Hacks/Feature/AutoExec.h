#pragma once
#include <vector>
#include <cstdint>
#include <cstddef>

struct ExecutionConfFields {
    bool     IsGeneric;
    uint8_t  pad11[3];
    int      BelongRoleID;
    float    DoDamageTime;
    float    Duration;
    int      ExecutionID;
    int      ExecutionID_3p;
    int      ID;
    int      MaxKillRange;
};

static_assert(offsetof(ExecutionConfFields, BelongRoleID)   == 0x04,
              "ExecutionConfFields.BelongRoleID layout changed");
static_assert(offsetof(ExecutionConfFields, ExecutionID)    == 0x10,
              "ExecutionConfFields.ExecutionID layout changed");
static_assert(offsetof(ExecutionConfFields, ExecutionID_3p) == 0x14,
              "ExecutionConfFields.ExecutionID_3p layout changed");

namespace Execution {
    constexpr uintptr_t ConfigCtor           = 0x73A7E18;
    constexpr uintptr_t BeginExecution       = 0x9944D9C;
    constexpr uintptr_t SpecialTypeObtained  = 0xBFC7B5C;
    constexpr uintptr_t GetSpecialTypeItemID = 0xBFC9400;
    constexpr uintptr_t SetCacheType         = 0xBFC944C;
    constexpr uintptr_t GetType              = 0xBFF4010;
    constexpr uintptr_t GetId                = 0xBFF42B4;
    constexpr uintptr_t SetBrLoadout         = 0x9139360;
}

std::vector<void *> ExecutionConfConfigInstance;

int  g_selectedExecutionID   = 0;
int  g_selectedExecutionID3P = 0;
bool g_executionUnlock       = false;

namespace ExecutionState {
    int activeRoleId   = 0;
    int resolvedRoleId = 0;

    inline void ResetSelection() {
        g_selectedExecutionID   = 0;
        g_selectedExecutionID3P = 0;
        g_executionUnlock       = false;
    }
}

inline void ClearExecution() {
    ExecutionState::ResetSelection();
    ExecutionState::activeRoleId   = 0;
    ExecutionState::resolvedRoleId = 0;
}

inline void SelectExecution(int executionID, int executionID3P) {
    if (executionID <= 0) return;
    g_selectedExecutionID   = executionID;
    g_selectedExecutionID3P = executionID3P;
    g_executionUnlock       = true;

    for (void *config : ExecutionConfConfigInstance) {
        if (!Tools::IsPtrValid(config)) continue;
        auto *fields = reinterpret_cast<ExecutionConfFields *>(
            reinterpret_cast<uintptr_t>(config) + 0x10);
        if (!Tools::IsPtrValid(fields) || !fields->IsGeneric) continue;
        fields->ExecutionID    = executionID;
        fields->ExecutionID_3p = executionID3P;
    }
}

inline bool ResolveExeActiveRole() {
    const int roleId = ExecutionState::activeRoleId;
    if (roleId <= 0) return false;
    if (g_executionUnlock && ExecutionState::resolvedRoleId == roleId) return true;

    for (void *config : ExecutionConfConfigInstance) {
        if (!Tools::IsPtrValid(config)) continue;
        auto *fields = reinterpret_cast<ExecutionConfFields *>(
            reinterpret_cast<uintptr_t>(config) + 0x10);
        if (!Tools::IsPtrValid(fields) || fields->IsGeneric ||
            fields->BelongRoleID != roleId || fields->ExecutionID <= 0)
            continue;
        SelectExecution(fields->ExecutionID, fields->ExecutionID_3p);
        ExecutionState::resolvedRoleId = roleId;
        LOGI("[Execution][Auto] role=%d exec=%d exec3p=%d configs=%zu",
             roleId, fields->ExecutionID, fields->ExecutionID_3p,
             ExecutionConfConfigInstance.size());
        return true;
    }

    ExecutionState::ResetSelection();
    ExecutionState::resolvedRoleId = 0;

    static int    lastRoleId      = 0;
    static size_t lastConfigCount = static_cast<size_t>(-1);
    if (lastRoleId != roleId ||
        lastConfigCount != ExecutionConfConfigInstance.size()) {
        LOGI("[Execution][Auto] pending role=%d configs=%zu",
             roleId, ExecutionConfConfigInstance.size());
        lastRoleId      = roleId;
        lastConfigCount = ExecutionConfConfigInstance.size();
    }
    return false;
}

inline bool SelectExeRole(int roleId) {
    if (roleId <= 0) {
        ClearExecution();
        return false;
    }
    ExecutionState::activeRoleId   = roleId;
    ExecutionState::resolvedRoleId = 0;
    ExecutionState::ResetSelection();
    return ResolveExeActiveRole();
}

inline void EnsureCharExe() {
    if (ExecutionState::activeRoleId > 0 &&
        (!g_executionUnlock ||
         ExecutionState::resolvedRoleId != ExecutionState::activeRoleId)) {
        ResolveExeActiveRole();
    }
}

inline void (*orig_RecvBeginExe)(void *, void *) = nullptr;
inline void HookRecvBeginExe(void *instance, void *data) {
    EnsureCharExe();
    if (g_executionUnlock && Tools::IsPtrValid(data) && g_selectedExecutionID > 0)
        *reinterpret_cast<int *>(reinterpret_cast<uintptr_t>(data) + 0x4C) = g_selectedExecutionID;
    if (orig_RecvBeginExe) orig_RecvBeginExe(instance, data);
}

inline void (*orig_SetExeLoadout)(void *, void *) = nullptr;
inline void HookSetExeLoadout(void *instance, void *info) {
    EnsureCharExe();
    if (g_executionUnlock && Tools::IsPtrValid(info) && g_selectedExecutionID > 0)
        *reinterpret_cast<uint32_t *>(reinterpret_cast<uintptr_t>(info) + 0x18) =
            static_cast<uint32_t>(g_selectedExecutionID);
    if (orig_SetExeLoadout) orig_SetExeLoadout(instance, info);
}

inline void (*orig_SetExeType)(void *, int, int) = nullptr;
inline void HookSetExeType(void *instance, int gameMode, int executionType) {
    EnsureCharExe();
    if (g_executionUnlock) executionType = 1;
    if (orig_SetExeType) orig_SetExeType(instance, gameMode, executionType);
}

inline int (*orig_GetExeType)(void *, int) = nullptr;
inline int HookGetExeType(void *instance, int gameMode) {
    EnsureCharExe();
    if (g_executionUnlock) return 1;
    return orig_GetExeType ? orig_GetExeType(instance, gameMode) : 0;
}

inline uint32_t (*orig_GetExecutionID)(void *, int) = nullptr;
inline uint32_t HookGetExecutionID(void *instance, int gameMode) {
    EnsureCharExe();
    if (g_executionUnlock && g_selectedExecutionID > 0)
        return static_cast<uint32_t>(g_selectedExecutionID);
    return orig_GetExecutionID ? orig_GetExecutionID(instance, gameMode) : 0;
}

inline uint32_t (*orig_GetSpecialTypeItemID)(void *) = nullptr;
inline uint32_t HookGetSpecialTypeItemID(void *instance) {
    EnsureCharExe();
    if (g_executionUnlock && g_selectedExecutionID > 0)
        return static_cast<uint32_t>(g_selectedExecutionID);
    return orig_GetSpecialTypeItemID ? orig_GetSpecialTypeItemID(instance) : 0;
}

inline bool (*orig_IsSpecialExecutionTypeObtained)(void *) = nullptr;
inline bool HookIsSpecialExecutionTypeObtained(void *instance) {
    EnsureCharExe();
    if (g_executionUnlock) return true;
    return orig_IsSpecialExecutionTypeObtained
        ? orig_IsSpecialExecutionTypeObtained(instance)
        : false;
}

inline void InstallExecutionHooks() {
    const uintptr_t ctor =
        KittyMemory::getAbsoluteAddress("libunity.so", Execution::ConfigCtor);
    if (ctor != 0 && Tools::IsPtrValid(reinterpret_cast<void *>(ctor))) {
        hookConstructor(reinterpret_cast<void *>(ctor), ExecutionConfConfigInstance);
    } else {
        LOGW("[Execution][Install] invalid config ctor rva=0x%lX",
             static_cast<unsigned long>(Execution::ConfigCtor));
    }

    auto hook = [](uintptr_t rva, void *replacement, void **original,
                   const char *name) {
        const uintptr_t address =
            KittyMemory::getAbsoluteAddress("libunity.so", rva);
        if (address != 0 &&
            Tools::IsPtrValid(reinterpret_cast<void *>(address))) {
            Tools::Hook(reinterpret_cast<void *>(address), replacement, original);
            return;
        }
        LOGW("[Execution][Install] skip %s rva=0x%lX", name,
             static_cast<unsigned long>(rva));
    };

    hook(Execution::BeginExecution,
         reinterpret_cast<void *>(HookRecvBeginExe),
         reinterpret_cast<void **>(&orig_RecvBeginExe),
         "BeginExecution");
    hook(Execution::SetBrLoadout,
         reinterpret_cast<void *>(HookSetExeLoadout),
         reinterpret_cast<void **>(&orig_SetExeLoadout),
         "SetBrLoadout");
    hook(Execution::SetCacheType,
         reinterpret_cast<void *>(HookSetExeType),
         reinterpret_cast<void **>(&orig_SetExeType),
         "SetCacheType");
    hook(Execution::GetType,
         reinterpret_cast<void *>(HookGetExeType),
         reinterpret_cast<void **>(&orig_GetExeType),
         "GetType");
    hook(Execution::GetId,
         reinterpret_cast<void *>(HookGetExecutionID),
         reinterpret_cast<void **>(&orig_GetExecutionID),
         "GetId");
    hook(Execution::GetSpecialTypeItemID,
         reinterpret_cast<void *>(HookGetSpecialTypeItemID),
         reinterpret_cast<void **>(&orig_GetSpecialTypeItemID),
         "GetSpecialItemId");
    hook(Execution::SpecialTypeObtained,
         reinterpret_cast<void *>(HookIsSpecialExecutionTypeObtained),
         reinterpret_cast<void **>(&orig_IsSpecialExecutionTypeObtained),
         "IsSpecialObtained");

    LOGI("[Execution][Install] hooks=7 ctor=0x%lX",
         static_cast<unsigned long>(Execution::ConfigCtor));
}
