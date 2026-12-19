#include "Scanner.hpp"

#include <RED4ext/RED4ext.hpp>
#include <RED4ext/RTTITypes.hpp>
#include <RED4ext/Scripting/IScriptable.hpp>

#include <Windows.h>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>

namespace
{

std::filesystem::path g_logPath;
std::mutex g_logMutex;
std::atomic<int> g_queryLogCount{0};

void LogLine(const std::string& msg)
{
    if (g_logPath.empty())
        return;
    std::lock_guard lock(g_logMutex);
    std::ofstream out(g_logPath, std::ios::app);
    if (out.is_open())
        out << msg << '\n';
}

struct AtelierBodyCompatNative : RED4ext::IScriptable
{
    RED4ext::CClass* GetNativeType();
};

RED4ext::TTypedClass<AtelierBodyCompatNative> g_nativeClass("AtelierBodyCompatNative");

RED4ext::CClass* AtelierBodyCompatNative::GetNativeType()
{
    return &g_nativeClass;
}

std::filesystem::path GetGameDirectory()
{
    wchar_t exePath[MAX_PATH]{};
    DWORD len = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH)
        return {};
    // <game_dir>/bin/x64/Cyberpunk2077.exe -> <game_dir>
    return std::filesystem::path(exePath).parent_path().parent_path().parent_path();
}

void Native_IsAvailable(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, bool* aOut, int64_t)
{
    aFrame->code++;
    if (aOut)
        *aOut = true;
}

void Native_GetActiveBody(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, RED4ext::CName* aOut, int64_t)
{
    aFrame->code++;
    if (aOut)
    {
        std::string body = AtelierBodyCompat::CompatScanner::Get().GetActiveBodyId();
        *aOut = RED4ext::CNamePool::Add(body.c_str());
    }
}

void Native_GetActiveBodyDisplayName(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, RED4ext::CString* aOut,
                                     int64_t)
{
    aFrame->code++;
    if (aOut)
    {
        std::string disp = AtelierBodyCompat::CompatScanner::Get().GetActiveBodyDisplayName();
        *aOut = RED4ext::CString(disp.c_str());
    }
}

void Native_HasToggleableFeet(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, bool* aOut, int64_t)
{
    aFrame->code++;
    if (aOut)
        *aOut = AtelierBodyCompat::CompatScanner::Get().HasToggleableFeet();
}

void Native_SetActiveBodyOverride(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, void*, int64_t)
{
    RED4ext::CName bodyName{};
    RED4ext::GetParameter(aFrame, &bodyName);
    aFrame->code++;

    const char* str = bodyName.ToString();
    std::string bodyStr = str ? str : "auto";
    AtelierBodyCompat::CompatScanner::Get().SetBodyOverride(bodyStr);
    if (g_queryLogCount.load() < 3)
        LogLine("SetActiveBodyOverride: " + bodyStr);
}

void Native_GetItemStatusRaw(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, int32_t* aOut, int64_t)
{
    RED4ext::TweakDBID tid{};
    RED4ext::GetParameter(aFrame, &tid);
    aFrame->code++;

    if (aOut)
    {
        auto res = AtelierBodyCompat::CompatScanner::Get().QueryItem(tid.value);
        *aOut = static_cast<int32_t>(res.status);
        int c = g_queryLogCount.fetch_add(1);
        if (c < 10)
        {
            LogLine("QueryItem tid=0x" + std::to_string(tid.value) + " status=" + std::to_string(*aOut) +
                    " bodies=" + res.supportedBodies);
        }
    }
}

void Native_GetItemConfidence(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, int32_t* aOut, int64_t)
{
    RED4ext::TweakDBID tid{};
    RED4ext::GetParameter(aFrame, &tid);
    aFrame->code++;

    if (aOut)
    {
        auto res = AtelierBodyCompat::CompatScanner::Get().QueryItem(tid.value);
        *aOut = res.confidence;
    }
}

void Native_GetItemTfStatusRaw(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, int32_t* aOut, int64_t)
{
    RED4ext::TweakDBID tid{};
    RED4ext::GetParameter(aFrame, &tid);
    aFrame->code++;

    if (aOut)
    {
        auto res = AtelierBodyCompat::CompatScanner::Get().QueryItem(tid.value);
        *aOut = static_cast<int32_t>(res.tfStatus);
    }
}

void Native_IsItemUniversal(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, bool* aOut, int64_t)
{
    RED4ext::TweakDBID tid{};
    RED4ext::GetParameter(aFrame, &tid);
    aFrame->code++;

    if (aOut)
    {
        auto res = AtelierBodyCompat::CompatScanner::Get().QueryItem(tid.value);
        *aOut = res.isUniversal;
    }
}

void Native_GetItemSupportedBodies(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, RED4ext::CString* aOut, int64_t)
{
    RED4ext::TweakDBID tid{};
    RED4ext::GetParameter(aFrame, &tid);
    aFrame->code++;

    if (aOut)
    {
        auto res = AtelierBodyCompat::CompatScanner::Get().QueryItem(tid.value);
        *aOut = RED4ext::CString(res.supportedBodies.c_str());
    }
}

void Native_GetItemReason(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, RED4ext::CString* aOut, int64_t)
{
    RED4ext::TweakDBID tid{};
    RED4ext::GetParameter(aFrame, &tid);
    aFrame->code++;

    if (aOut)
    {
        auto res = AtelierBodyCompat::CompatScanner::Get().QueryItem(tid.value);
        *aOut = RED4ext::CString(res.reason.c_str());
    }
}

void Native_Rescan(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, void*, int64_t)
{
    aFrame->code++;
    std::thread([]() { AtelierBodyCompat::CompatScanner::Get().Rescan(); }).detach();
}

template <typename Fn>
void RegisterStaticFunc(const char* name, Fn fn, const char* returnType, const char* paramType = nullptr,
                        const char* paramName = nullptr)
{
    RED4ext::CBaseFunction::Flags flags{};
    flags.isNative = true;
    flags.isStatic = true;

    auto func = RED4ext::CClassStaticFunction::Create(&g_nativeClass, name, name, fn, flags);
    if (paramType && paramName)
        func->AddParam(paramType, paramName);
    if (returnType)
        func->SetReturnType(returnType);
    g_nativeClass.RegisterFunction(func);
}

} // namespace

RED4EXT_C_EXPORT void RED4EXT_CALL RegisterTypes()
{
    RED4ext::CNamePool::Add("AtelierBodyCompatNative");
    g_nativeClass.flags = {.isNative = true};
    RED4ext::CRTTISystem::Get()->RegisterType(&g_nativeClass);
}

RED4EXT_C_EXPORT void RED4EXT_CALL PostRegisterTypes()
{
    auto rtti = RED4ext::CRTTISystem::Get();
    g_nativeClass.parent = rtti->GetClass("IScriptable");

    RegisterStaticFunc("IsAvailable", &Native_IsAvailable, "Bool");
    RegisterStaticFunc("GetActiveBody", &Native_GetActiveBody, "CName");
    RegisterStaticFunc("GetActiveBodyDisplayName", &Native_GetActiveBodyDisplayName, "String");
    RegisterStaticFunc("HasToggleableFeet", &Native_HasToggleableFeet, "Bool");
    RegisterStaticFunc("SetActiveBodyOverride", &Native_SetActiveBodyOverride, nullptr, "CName", "bodyId");
    RegisterStaticFunc("GetItemStatusRaw", &Native_GetItemStatusRaw, "Int32", "TweakDBID", "tweakId");
    RegisterStaticFunc("GetItemConfidence", &Native_GetItemConfidence, "Int32", "TweakDBID", "tweakId");
    RegisterStaticFunc("GetItemTfStatusRaw", &Native_GetItemTfStatusRaw, "Int32", "TweakDBID", "tweakId");
    RegisterStaticFunc("IsItemUniversal", &Native_IsItemUniversal, "Bool", "TweakDBID", "tweakId");
    RegisterStaticFunc("GetItemSupportedBodies", &Native_GetItemSupportedBodies, "String", "TweakDBID", "tweakId");
    RegisterStaticFunc("GetItemReason", &Native_GetItemReason, "String", "TweakDBID", "tweakId");
    RegisterStaticFunc("Rescan", &Native_Rescan, nullptr);
}

RED4EXT_C_EXPORT bool RED4EXT_CALL Main(RED4ext::v1::PluginHandle, RED4ext::v1::EMainReason aReason,
                                        const RED4ext::v1::Sdk*)
{
    switch (aReason)
    {
    case RED4ext::v1::EMainReason::Load:
    {
        auto rtti = RED4ext::CRTTISystem::Get();
        rtti->AddRegisterCallback(RegisterTypes);
        rtti->AddPostRegisterCallback(PostRegisterTypes);

        auto gameDir = GetGameDirectory();
        if (!gameDir.empty())
        {
            g_logPath = gameDir / "red4ext" / "plugins" / "AtelierBodyCompat" / "AtelierBodyCompat.log";
            std::ofstream trunc(g_logPath, std::ios::trunc);
            LogLine("AtelierBodyCompat loaded. GameDir=" + gameDir.string());
            std::thread([gameDir]() {
                AtelierBodyCompat::CompatScanner::Get().Initialize(gameDir);
                LogLine("Initial scan complete. ActiveBody=" +
                        AtelierBodyCompat::CompatScanner::Get().GetActiveBodyId());
            }).detach();
        }
        break;
    }
    case RED4ext::v1::EMainReason::Unload:
        break;
    }
    return true;
}

RED4EXT_C_EXPORT void RED4EXT_CALL Query(RED4ext::v1::PluginInfo* aInfo)
{
    aInfo->name = L"AtelierBodyCompat";
    aInfo->author = L"AtelierBodyCompat";
    aInfo->version = RED4EXT_V1_SEMVER(1, 0, 0);
    aInfo->runtime = RED4EXT_V1_RUNTIME_VERSION_LATEST;
    aInfo->sdk = RED4EXT_V1_SDK_VERSION_CURRENT;
}

RED4EXT_C_EXPORT uint32_t RED4EXT_CALL Supports()
{
    return RED4EXT_API_VERSION_1;
}
