#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "MinHook.h"

typedef void (__fastcall *UpdateFn)(void *);
static UpdateFn original;
static void *target;
static LONG calls;
static void __fastcall detour(void *self) {
    InterlockedIncrement(&calls);
    original(self);
}
__declspec(dllexport) int Prepare(void *function) {
    target=function;
    MH_STATUS status=MH_Initialize();
    if (status!=MH_OK && status!=MH_ERROR_ALREADY_INITIALIZED) return 0;
    return MH_CreateHook(target,(void *)detour,(void **)&original)==MH_OK;
}
__declspec(dllexport) int Enable(void) { return MH_EnableHook(target)==MH_OK; }
__declspec(dllexport) int Disable(void) { return MH_DisableHook(target)==MH_OK; }
__declspec(dllexport) LONG Calls(void) { return InterlockedCompareExchange(&calls,0,0); }
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID reserved) {
    (void)module;(void)reason;(void)reserved;return TRUE;
}
