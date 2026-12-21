#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "MinHook.h"
static int (__fastcall *original)(int);
static volatile int bonus=7;
static __declspec(noinline) int __fastcall target(int value) { return value+bonus; }
static int __fastcall detour(int value) { return original(value)*3; }
int main(void) {
    int (__fastcall *volatile call)(int)=target;
    if (call(5)!=12 || MH_Initialize()!=MH_OK || MH_CreateHook((void *)target,(void *)detour,(void **)&original)!=MH_OK ||
        MH_EnableHook((void *)target)!=MH_OK || call(5)!=36 || MH_DisableHook((void *)target)!=MH_OK || call(5)!=12 ||
        MH_RemoveHook((void *)target)!=MH_OK || MH_Uninitialize()!=MH_OK) { puts("FAIL MinHook integration"); return 1; }
    puts("PASS MinHook x64 detour, original trampoline, disable and removal."); return 0;
}
