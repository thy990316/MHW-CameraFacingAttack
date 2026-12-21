#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"

// The test-only build reads synthetic key states from its host. Release builds contain
// none of these hooks and always use Windows input and foreground checks.
#ifdef CFA_TEST_INPUT
static SHORT test_key_state(int key) {
    typedef SHORT (*TestKeyFn)(int);
    FARPROC address=GetProcAddress(GetModuleHandleW(NULL),"CfaTestKeyState");
    TestKeyFn function=NULL; memcpy(&function,&address,sizeof(function));
    return function ? function(key) : 0;
}
#define GetAsyncKeyState test_key_state
#endif
#define CFA_VERSION "0.1.2"
#define CFA_MAX_FILE (64*1024)

typedef void (__fastcall *UpdateFn)(void *);
typedef void *(__fastcall *FindPlayerFn)(void *);
typedef void (__fastcall *CameraTargetFn)(void *, void *);
typedef void (__fastcall *DisplayMessageFn)(void *, const char *, float, unsigned, unsigned char);
typedef struct { unsigned char *base; size_t size; unsigned flags; } Section;
typedef struct { const char *name; void *volatile slot; } Singleton;

static unsigned char *g_image;
static size_t g_image_size;
static Section g_sections[32];
static size_t g_section_count;
static Singleton g_singletons[]={{"sPlayer",NULL},{"sMhCamera",NULL},{"sChat",NULL},{"sMhMain",NULL}};
#define CFA_SINGLETON_COUNT (sizeof(g_singletons)/sizeof(g_singletons[0]))
static UpdateFn g_original_update;
static FindPlayerFn g_find_player;
static DisplayMessageFn g_display_message;
static CfaConfig g_config;
static int g_enabled, g_was_down, g_pending_message, g_startup_delivered;
static ULONGLONG g_next_config_check, g_player_ready_at;
static FILETIME g_config_stamp;
static wchar_t g_config_path[32768], g_log_path[32768];
static HANDLE g_log=INVALID_HANDLE_VALUE;
static SRWLOCK g_log_lock=SRWLOCK_INIT;
static volatile LONG g_in_update, g_received_update;

static const char g_default_ini[]=
    "; CameraFacingAttack 0.1.2 | UTF-8\r\n"
    "; Place this file beside CameraFacingAttack.dll in nativePC\\plugins.\r\n"
    "; Saved changes reload automatically within one second. EnabledOnStartup applies at launch only.\r\n"
    "[CameraFacingAttack]\r\n"
    "EnabledOnStartup=1\r\n"
    "; F1-F24, A-Z, 0-9, SPACE, LALT, XBUTTON1, 0x75, CTRL+F6, ALT+SHIFT+K\r\n"
    "ToggleKey=F6\r\n"
    "; Physical attack buttons, separated by commas. Add your remapped keyboard buttons here.\r\n"
    "AttackKeys=LMB,RMB\r\n"
    "; Ignore mouse clicks while the Windows cursor is visible. Set to 0 if your setup keeps it visible.\r\n"
    "IgnoreWhenCursorVisible=1\r\n"
    "; Local system messages in the game's chat panel. No network chat message is sent.\r\n"
    "Notifications=1\r\n"
    "NotifyOnLoad=1\r\n"
    "EnabledMessage=[CameraFacingAttack] 已开启\r\n"
    "DisabledMessage=[CameraFacingAttack] 已关闭\r\n";

static void log_line(const char *format, ...) {
    char text[2048], line[2304]; SYSTEMTIME time; GetLocalTime(&time);
    va_list args; va_start(args,format); vsnprintf(text,sizeof(text),format,args); va_end(args);
    int length=snprintf(line,sizeof(line),"%04u-%02u-%02u %02u:%02u:%02u [%s] %s\r\n",
        time.wYear,time.wMonth,time.wDay,time.wHour,time.wMinute,time.wSecond,CFA_VERSION,text);
    if (length<0) return;
    if ((size_t)length>=sizeof(line)) length=(int)sizeof(line)-1;
    AcquireSRWLockExclusive(&g_log_lock);
    if (g_log!=INVALID_HANDLE_VALUE) { DWORD written; WriteFile(g_log,line,(DWORD)length,&written,NULL); FlushFileBuffers(g_log); }
    ReleaseSRWLockExclusive(&g_log_lock);
    OutputDebugStringA(line);
}
static int read_mem(const void *address, void *out, size_t size) {
    SIZE_T got=0;
    return address && ReadProcessMemory(GetCurrentProcess(),address,out,size,&got) && got==size;
}
static int in_image(uintptr_t p, size_t length) {
    uintptr_t base=(uintptr_t)g_image;
    return p>=base && p-base<=g_image_size && length<=g_image_size-(p-base);
}
static int executable(const void *p) {
    MEMORY_BASIC_INFORMATION info;
    if (!p || VirtualQuery(p,&info,sizeof(info))!=sizeof(info) || info.State!=MEM_COMMIT ||
        (info.Protect & (PAGE_GUARD|PAGE_NOACCESS))) return 0;
    return (info.Protect & (PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY))!=0;
}
static int object_name(void *object, char out[48]) {
    uintptr_t vtable=0, getter=0, dti=0, name=0; unsigned char code[8]; int32_t displacement;
    if (!read_mem(object,&vtable,sizeof(vtable)) || !in_image(vtable,0x28) ||
        !read_mem((void *)(vtable+0x20),&getter,sizeof(getter)) || !in_image(getter,8) ||
        !read_mem((void *)getter,code,sizeof(code))) return 0;
    if (code[0]!=0x48 || code[1]!=0x8d || code[2]!=0x05 || code[7]!=0xc3) return 0;
    memcpy(&displacement,code+3,4); dti=getter+7+(intptr_t)displacement;
    if (!in_image(dti,16) || !read_mem((void *)(dti+8),&name,8) || !in_image(name,48) ||
        !read_mem((void *)name,out,48)) return 0;
    out[47]=0;
    return 1;
}
static int inspect_image(void) {
    g_image=(unsigned char *)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER dos; IMAGE_NT_HEADERS64 nt;
    if (!read_mem(g_image,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew<0 || dos.e_lfanew>1024*1024 ||
        !read_mem(g_image+dos.e_lfanew,&nt,sizeof(nt)) || nt.Signature!=IMAGE_NT_SIGNATURE ||
        nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
        nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC || nt.FileHeader.NumberOfSections>32) return 0;
    g_image_size=nt.OptionalHeader.SizeOfImage;
    uintptr_t table=(uintptr_t)g_image+dos.e_lfanew+24+nt.FileHeader.SizeOfOptionalHeader;
    for (unsigned i=0; i<nt.FileHeader.NumberOfSections; ++i) {
        IMAGE_SECTION_HEADER s;
        if (!read_mem((void *)(table+i*sizeof(s)),&s,sizeof(s)) ||
            !in_image((uintptr_t)g_image+s.VirtualAddress,s.Misc.VirtualSize)) return 0;
        g_sections[g_section_count++]=(Section){g_image+s.VirtualAddress,s.Misc.VirtualSize,s.Characteristics};
    }
    return 1;
}
// Reads the loaded executable through Win32. The on-disk Steam image may have no code signatures.
static void *find_unique(const char *text, intptr_t adjustment, size_t *matches) {
    CfaPattern pattern; uintptr_t result=0; *matches=0;
    if (!cfa_parse_pattern(text,&pattern)) return NULL;
    for (size_t s=0; s<g_section_count; ++s) {
        Section *section=&g_sections[s];
        if (!(section->flags & IMAGE_SCN_MEM_EXECUTE)) continue;
        unsigned char *copy=malloc(section->size);
        if (!copy) return NULL;
        if (read_mem(section->base,copy,section->size)) {
            size_t first=0, count=cfa_scan(copy,section->size,&pattern,&first);
            if (count && !*matches) result=(uintptr_t)section->base+first+adjustment;
            *matches+=count;
        }
        free(copy);
    }
    return *matches==1 && in_image(result,16) && executable((void *)result) ? (void *)result : NULL;
}
static int all_singletons_found(void) {
    for (size_t i=0; i<CFA_SINGLETON_COUNT; ++i) if (!InterlockedCompareExchangePointer(&g_singletons[i].slot,NULL,NULL)) return 0;
    return 1;
}
// Singleton pointers live in the writable game image. Identify their class using the engine's
// DTI getter at vtable[4]. Decode its LEA instruction without calling unknown candidate objects.
static void discover_singletons(void) {
    for (size_t s=0; s<g_section_count && !all_singletons_found(); ++s) {
        Section *section=&g_sections[s];
        if (!(section->flags & IMAGE_SCN_MEM_WRITE) || (section->flags & IMAGE_SCN_MEM_EXECUTE)) continue;
        unsigned char *copy=malloc(section->size);
        if (!copy) return;
        if (!read_mem(section->base,copy,section->size)) { free(copy); continue; }
        MEMORY_BASIC_INFORMATION cached={0}; uintptr_t page_start=0,page_end=0;
        for (size_t o=0; o+sizeof(uintptr_t)<=section->size; o+=sizeof(uintptr_t)) {
            uintptr_t candidate=0; memcpy(&candidate,copy+o,8);
            if (candidate<0x10000 || candidate>0x00007ffffffffff0ULL || (candidate&7)) continue;
            if (candidate<page_start || candidate>=page_end) {
                if (VirtualQuery((void *)candidate,&cached,sizeof(cached))!=sizeof(cached)) continue;
                page_start=(uintptr_t)cached.BaseAddress;
                page_end=page_start+cached.RegionSize;
            }
            if (cached.State!=MEM_COMMIT || (cached.Protect&(PAGE_GUARD|PAGE_NOACCESS))) continue;
            char name[48];
            if (!object_name((void *)candidate,name)) continue;
            for (size_t i=0; i<CFA_SINGLETON_COUNT; ++i) {
                if (!strcmp(name,g_singletons[i].name) &&
                    InterlockedCompareExchangePointer(&g_singletons[i].slot,section->base+o,NULL)==NULL) {
                    log_line("Resolved %s at global RVA 0x%llx (object %p).",name,
                        (unsigned long long)(section->base+o-g_image),(void *)candidate);
                }
            }
            if (all_singletons_found()) break;
        }
        free(copy);
    }
}
static void *get_singleton(size_t index) {
    void *slot=InterlockedCompareExchangePointer(&g_singletons[index].slot,NULL,NULL), *object=NULL;
    char name[48];
    if (!slot || !read_mem(slot,&object,8) || !object_name(object,name) || strcmp(name,g_singletons[index].name)) return NULL;
    return object;
}
static int read_utf8_file(const wchar_t *path, char **out) {
    *out=NULL;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (file==INVALID_HANDLE_VALUE) return 0;
    LARGE_INTEGER length;
    if (!GetFileSizeEx(file,&length) || length.QuadPart<=0 || length.QuadPart>CFA_MAX_FILE) { CloseHandle(file); return 0; }
    DWORD size=(DWORD)length.QuadPart,got=0;
    unsigned char *bytes=calloc((size_t)size+2,1);
    int ok=bytes && ReadFile(file,bytes,size,&got,NULL) && got==size;
    CloseHandle(file);
    if (!ok) { free(bytes); return 0; }
    if (size>=2 && bytes[0]==0xff && bytes[1]==0xfe) {
        if (size%2) { free(bytes); return 0; }
        int chars=(int)((size-2)/2);
        int required=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,(wchar_t *)(bytes+2),chars,NULL,0,NULL,NULL);
        char *text=required>0 ? calloc((size_t)required+1,1) : NULL;
        if (!text || !WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,(wchar_t *)(bytes+2),chars,text,required,NULL,NULL)) {
            free(bytes); free(text); return 0;
        }
        free(bytes); *out=text; return 1;
    }
    // Reject embedded NULs and invalid encodings instead of truncating a configuration silently.
    if (memchr(bytes,0,size) || !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,(char *)bytes,(int)size,NULL,0)) {
        free(bytes); return 0;
    }
    *out=(char *)bytes; return 1;
}
static int config_stamp(FILETIME *stamp) {
    WIN32_FILE_ATTRIBUTE_DATA data;
    if (!GetFileAttributesExW(g_config_path,GetFileExInfoStandard,&data)) return 0;
    *stamp=data.ftLastWriteTime; return 1;
}
static int load_config(int startup) {
    char *text=NULL,error[256]; CfaConfig next;
    if (!read_utf8_file(g_config_path,&text)) { log_line("Configuration could not be read as UTF-8 or UTF-16LE. Keeping current settings."); return 0; }
    int ok=cfa_parse_config(text,&next,error,sizeof(error)); free(text);
    if (!ok) { log_line("Configuration rejected. %s. Keeping current settings.",error); return 0; }
    g_config=next;
    if (startup) g_enabled=next.enabled_on_startup;
    g_was_down=(GetAsyncKeyState(g_config.toggle.vk)&0x8000)!=0;
    log_line("Configuration loaded. Toggle VK 0x%02X, modifiers %u, attack keys %zu, notifications %d, enabled %d.",
        next.toggle.vk,next.toggle.modifiers,next.attack_count,next.notifications,g_enabled);
    return 1;
}
static int key_down(int vk) { return (GetAsyncKeyState(vk)&0x8000)!=0; }
static int binding_down(CfaKey key) {
    if (!key_down(key.vk)) return 0;
    unsigned actual=(key_down(VK_CONTROL)?CFA_MOD_CTRL:0) | (key_down(VK_MENU)?CFA_MOD_ALT:0) | (key_down(VK_SHIFT)?CFA_MOD_SHIFT:0);
    if (key.vk==VK_CONTROL || key.vk==VK_LCONTROL || key.vk==VK_RCONTROL) actual &= ~CFA_MOD_CTRL;
    if (key.vk==VK_MENU || key.vk==VK_LMENU || key.vk==VK_RMENU) actual &= ~CFA_MOD_ALT;
    if (key.vk==VK_SHIFT || key.vk==VK_LSHIFT || key.vk==VK_RSHIFT) actual &= ~CFA_MOD_SHIFT;
    return actual==key.modifiers;
}
static int game_foreground(void) {
#ifdef CFA_TEST_INPUT
    return 1;
#else
    DWORD pid=0; HWND window=GetForegroundWindow();
    if (!window) return 0;
    GetWindowThreadProcessId(window,&pid);
    return pid==GetCurrentProcessId();
#endif
}
static int cursor_blocks_input(void) {
#ifdef CFA_TEST_INPUT
    return 0;
#else
    CURSORINFO cursor={sizeof(cursor)};
    return g_config.ignore_cursor && GetCursorInfo(&cursor) && (cursor.flags & CURSOR_SHOWING);
#endif
}
static void notify_state(void *player, ULONGLONG now) {
    if (!player) { g_player_ready_at=0; return; }
    if (!g_player_ready_at) g_player_ready_at=now;
    if (now-g_player_ready_at<1500) return;
    if (!g_startup_delivered) {
        g_startup_delivered=1;
        if (g_config.notify_on_load) g_pending_message=1;
    }
    if (!g_pending_message) return;
    if (!g_config.notifications) { g_pending_message=0; return; }
    void *chat=get_singleton(2);
    if (!chat) return;
    const char *message=g_enabled ? g_config.enabled_message : g_config.disabled_message;
    // sChat treats groups 0..5 as repeat-suppressed messages. Its consumer drops another
    // message with the same group while that group is active (421810: 0x141a51702).
    // UINT32_MAX is the native uncategorized sentinel. It skips that suppression and the
    // enqueue routine's replacement pass, so rapid ON/OFF messages both reach local chat.
    // The game owns presentation timing. No send-message or network routine is called.
    g_display_message(chat,message,0.0f,UINT32_MAX,0);
    g_pending_message=0;
    log_line("Local notification submitted (%s, uncategorized).",g_enabled?"enabled":"disabled");
}
static void update_facing(void *player) {
    if (!g_enabled || !player || cursor_blocks_input()) return;
    int attack=0;
    for (size_t i=0; i<g_config.attack_count; ++i) if (key_down(g_config.attack_keys[i])) { attack=1; break; }
    if (!attack) return;
    void *camera_system=get_singleton(1), *camera=NULL;
    if (!camera_system || !read_mem((unsigned char *)camera_system+0x58,&camera,8) || !camera) return;
    CfaVec3 position; uintptr_t vtable=0, method=0;
    if (!read_mem((unsigned char *)camera+0x150,&position,sizeof(position)) || !read_mem(camera,&vtable,8) ||
        !in_image(vtable,34*8) || !read_mem((void *)(vtable+33*8),&method,8) || !executable((void *)method)) return;
    _Alignas(16) float target[4]={0};
    ((CameraTargetFn)method)(camera,target);
    CfaQuat rotation;
    if (!cfa_camera_rotation(position,(CfaVec3){target[0],target[1],target[2]},&rotation)) return;
    SIZE_T written=0;
    if (!WriteProcessMemory(GetCurrentProcess(),(unsigned char *)player+0x170,&rotation,sizeof(rotation),&written) || written!=sizeof(rotation)) {
        g_enabled=0; g_pending_message=1;
        log_line("Rotation write failed. Feature disabled for this session.");
    }
}
static void __fastcall hooked_update(void *main) {
    if (InterlockedCompareExchange(&g_received_update,1,0)==0)
        log_line("First game update received through sMhMain virtual dispatch.");
    // Avoid updating shared plugin state on a reentrant/parallel engine call.
    if (InterlockedCompareExchange(&g_in_update,1,0)==0) {
        ULONGLONG now=GetTickCount64();
        if (now>=g_next_config_check) {
            g_next_config_check=now+1000; FILETIME stamp;
            if (config_stamp(&stamp) && CompareFileTime(&stamp,&g_config_stamp)!=0) {
                g_config_stamp=stamp; load_config(0);
            }
        }
        int down=binding_down(g_config.toggle), foreground=game_foreground();
        if (foreground && down && !g_was_down) {
            g_enabled=!g_enabled; g_pending_message=1;
            log_line("Feature %s by shortcut.",g_enabled?"enabled":"disabled");
        }
        g_was_down=down;
        void *system=get_singleton(0), *player=system ? g_find_player(system) : NULL;
        // Verify the returned object before calling camera code or writing any rotation.
        uintptr_t player_vtable=0;
        if (player && (!read_mem(player,&player_vtable,8) || !in_image(player_vtable,0x28))) player=NULL;
        if (foreground) {
            notify_state(player,now);
            update_facing(player);
        }
        InterlockedExchange(&g_in_update,0);
    }
    g_original_update(main);
}
// sMain::move is vtable[6] in the published engine layout. The 421810 runtime
// identifies this concrete object as sMhMain. Changing its virtual dispatch slot leaves
// the update function's bytes intact, including inline hooks owned by other plugins.
static int install_update_dispatch(HMODULE module, void *resolved_update) {
    void *main=get_singleton(3);
    uintptr_t vtable=0;
    if (!main || !read_mem(main,&vtable,sizeof(vtable)) || !in_image(vtable,7*sizeof(void *))) {
        log_line("sMhMain vtable could not be validated. Update dispatch not installed.");
        return 0;
    }
    void *volatile *slot=(void *volatile *)(vtable+6*sizeof(void *));
    void *expected=NULL;
    if (!read_mem((const void *)slot,&expected,sizeof(expected)) || expected!=resolved_update) {
        log_line("sMhMain::move slot differs from the uniquely resolved update function. Update dispatch not installed.");
        return 0;
    }
    HMODULE pinned=NULL;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)(uintptr_t)module,&pinned)) {
        log_line("Could not pin plugin module. Update dispatch not installed.");
        return 0;
    }
    DWORD old_protection=0, ignored=0;
    if (!VirtualProtect((void *)slot,sizeof(void *),PAGE_READWRITE,&old_protection)) {
        log_line("Could not change vtable slot protection. Update dispatch not installed.");
        return 0;
    }
    g_original_update=(UpdateFn)expected;
    void *previous=InterlockedCompareExchangePointer(slot,(void *)hooked_update,expected);
    int installed=previous==expected;
    int restored=VirtualProtect((void *)slot,sizeof(void *),old_protection,&ignored)!=0;
    if (!restored) {
        if (installed) InterlockedCompareExchangePointer(slot,expected,(void *)hooked_update);
        VirtualProtect((void *)slot,sizeof(void *),old_protection,&ignored);
        log_line("Could not restore vtable protection. This plugin's update dispatch was rolled back.");
        return 0;
    }
    if (!installed) {
        log_line("Another writer changed sMhMain::move during installation. Its slot was preserved.");
        return 0;
    }
    log_line("Virtual update dispatch active at RVA 0x%llx. Original update and other plugins' inline hooks are preserved.",
        (unsigned long long)((unsigned char *)slot-g_image));
    return 1;
}
static int initialize_paths(HMODULE module) {
    DWORD n=GetModuleFileNameW(module,g_config_path,32768);
    if (!n || n>=32760) return 0;
    wchar_t *dot=wcsrchr(g_config_path,L'.');
    if (!dot) return 0;
    wcscpy(dot,L".ini"); wcscpy(g_log_path,g_config_path);
    dot=wcsrchr(g_log_path,L'.'); wcscpy(dot,L".log");
    g_log=CreateFileW(g_log_path,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if (GetFileAttributesW(g_config_path)==INVALID_FILE_ATTRIBUTES) {
        HANDLE file=CreateFileW(g_config_path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if (file!=INVALID_HANDLE_VALUE) { DWORD written; WriteFile(file,g_default_ini,(DWORD)strlen(g_default_ini),&written,NULL); CloseHandle(file); }
    }
    return 1;
}
static DWORD WINAPI bootstrap(void *parameter) {
    HMODULE module=(HMODULE)parameter;
    if (!initialize_paths(module)) return 0;
    log_line("Native x64 plugin starting. No SharpPluginLoader or CLR dependency.");
    wchar_t host[32768]; DWORD n=GetModuleFileNameW(NULL,host,32768);
    wchar_t *name=n ? wcsrchr(host,L'\\') : NULL;
    if (!name || _wcsicmp(name+1,L"MonsterHunterWorld.exe") || !inspect_image()) {
        log_line("Unsupported host. No hooks installed."); return 0;
    }
    cfa_defaults(&g_config); g_enabled=1; load_config(1); config_stamp(&g_config_stamp);
    void *update=NULL, *find=NULL, *display=NULL;
    size_t uc=0,fc=0,dc=0;
    ULONGLONG deadline=GetTickCount64()+120000;
    do {
        update=find_unique("48 8B 8B 88 F8 0A 00 48 8B 01 FF 50 48",-25,&uc);
        find=find_unique("49 8B 40 F8 48 39 81 40 AE 00 00 74 ? 41 FF C1 49 81 C0 40 07 00 00 41 83 F9 18 72 ? 33 C0 C3 49 8B 40 08 48 85 C0 74 06 F6 40 0C 0E 75 02 33 C0",-39,&fc);
        display=find_unique("0F 29 B4 24 B0 01 00 00 48 8B DA 0F 28 F2 48 8B F9 75 09",-25,&dc);
        if (update && find && display) break;
        Sleep(1000);
    } while (GetTickCount64()<deadline);
    if (!update || !find || !display) {
        log_line("Required signatures are missing or ambiguous (update=%zu, player=%zu, chat=%zu). No hooks installed.",uc,fc,dc); return 0;
    }
    log_line("Unique signature RVAs. update=0x%llx player=0x%llx chat=0x%llx.",
        (unsigned long long)((unsigned char *)update-g_image),(unsigned long long)((unsigned char *)find-g_image),
        (unsigned long long)((unsigned char *)display-g_image));
    g_find_player=(FindPlayerFn)find; g_display_message=(DisplayMessageFn)display;
    log_line("Waiting for engine singletons before installing virtual update dispatch.");
    deadline=GetTickCount64()+180000;
    do {
        discover_singletons();
        if (all_singletons_found()) {
            if (install_update_dispatch(module,update))
                log_line("Engine singletons ready. Awaiting a loaded local player.");
            return 0;
        }
        Sleep(1000);
    } while (GetTickCount64()<deadline);
    log_line("Timed out discovering engine singletons. The feature stays inactive while required objects are unavailable.");
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason==DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        HANDLE thread=CreateThread(NULL,0,bootstrap,module,0,NULL);
        if (thread) CloseHandle(thread);
    }
    return TRUE;
}
