#ifndef FHD_PLUGIN_API_H
#define FHD_PLUGIN_API_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) || defined(__MINGW32__) || defined(_MSC_VER)
  #ifndef FHD_API_NO_WINDOWS_H
    #ifndef WIN32_LEAN_AND_MEAN
      #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
  #else
    typedef int BOOL;
    typedef unsigned long DWORD;
    typedef void* HMODULE;
    #ifndef WINAPI
      #define WINAPI __stdcall
    #endif
  #endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define FHD_NATIVE_HOST_API_V1 1u

/* Exclusive capability flags (prevent two plugins from hooking the same engine subsystem) */
#define FHD_PLUGIN_CAP_NONE              (0ull)
#define FHD_PLUGIN_CAP_GALAXY_GENERATOR  (1ull << 0)
#define FHD_PLUGIN_CAP_NEXT_DAY_ENGINE   (1ull << 1)
#define FHD_PLUGIN_CAP_STABILITY_CORE    (1ull << 2)
#define FHD_PLUGIN_CAP_UI_SCALER         (1ull << 3)

/* Host callbacks */
typedef void (WINAPI* FhdHostLogFn)(const wchar_t* pluginId, const wchar_t* message);
typedef BOOL (WINAPI* FhdConfigGetBoolFn)(
    const wchar_t* configPath,
    const wchar_t* section,
    const wchar_t* key,
    BOOL defaultValue);
typedef int (WINAPI* FhdConfigGetIntFn)(
    const wchar_t* configPath,
    const wchar_t* section,
    const wchar_t* key,
    int defaultValue,
    int minimumValue,
    int maximumValue);
typedef DWORD (WINAPI* FhdConfigGetStringFn)(
    const wchar_t* configPath,
    const wchar_t* section,
    const wchar_t* key,
    const wchar_t* defaultValue,
    wchar_t* buffer,
    DWORD bufferCharacters);

/* Universal Name-Based Symbol Resolver & Safe x86-32 Hook Engine callbacks */
typedef void* (WINAPI* FhdResolveSymbolFn)(const char* symbolName);
typedef void* (WINAPI* FhdResolveClassVmtFn)(
    const char* className,
    uint32_t* outInstanceSize,
    void** outParentVmt);
typedef void* (WINAPI* FhdResolveRScriptFuncFn)(const char* funcName);
typedef void* (WINAPI* FhdFindPatternFn)(
    const char* pattern,
    int32_t offset,
    uint32_t* outMatchCount);
typedef BOOL (WINAPI* FhdInstallHookFn)(
    void* targetAddress,
    void* detourAddress,
    void** outTrampoline);
typedef BOOL (WINAPI* FhdRemoveHookFn)(void* targetAddress);
typedef BOOL (WINAPI* FhdPatchBytesFn)(
    void* targetAddress,
    const void* patchData,
    uint32_t patchSize,
    void* outOriginalBytes);
typedef uint32_t (WINAPI* FhdGetResolverStatsFn)(
    uint32_t* outVmtCount,
    uint32_t* outRScriptCount,
    uint32_t* outNamedSymbolCount);

typedef struct FhdPluginHostV1 {
    uint32_t size;
    uint32_t apiVersion;
    HMODULE gameModule;
    const wchar_t* gameRoot;
    const wchar_t* executablePath;
    const wchar_t* pluginRoot;
    const wchar_t* configPath;
    FhdHostLogFn log;
    FhdConfigGetBoolFn configGetBool;
    FhdConfigGetIntFn configGetInt;
    FhdConfigGetStringFn configGetString;
    /* Name-based symbol resolver & safe x86 hook engine */
    FhdResolveSymbolFn resolveSymbol;
    FhdResolveClassVmtFn resolveClassVmt;
    FhdResolveRScriptFuncFn resolveRScriptFunc;
    FhdFindPatternFn findPattern;
    FhdInstallHookFn installHook;
    FhdRemoveHookFn removeHook;
    FhdPatchBytesFn patchBytes;
    FhdGetResolverStatsFn getResolverStats;
} FhdPluginHostV1;

typedef struct FhdPluginInfoV1 {
    uint32_t size;
    uint32_t requiredHostApi;
    wchar_t id[64];
    wchar_t version[32];
    wchar_t description[160];
    uint64_t exclusiveCapabilities;
} FhdPluginInfoV1;

typedef BOOL (WINAPI* FhdPluginQueryFn)(FhdPluginInfoV1* info);
typedef DWORD (WINAPI* FhdPluginInitializeFn)(const FhdPluginHostV1* host);

#ifdef __cplusplus
}
#endif

#endif /* FHD_PLUGIN_API_H */
