#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"
static int checks, real_calls, message_count, target_calls, expected_updates;
static char message[512];
static unsigned visible_group_mask, last_message_group;
// The native sChat consumer discards queued groups 0..5 while a matching group is active.
// Model that guard so a second toggle cannot pass tests merely because the API was called.
static int chat_accepts(unsigned message_group) {
    last_message_group=message_group;
    if (message_group<6u) {
        unsigned bit=1u<<message_group;
        if (visible_group_mask & bit) return 0;
        visible_group_mask|=bit;
    }
    return 1;
}
static SHORT keys[256];
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
__declspec(dllexport) SHORT CfaTestKeyState(int key) { return key>=0 && key<256 ? keys[key] : 0; }
// These functions deliberately carry the published signatures at their documented offsets.
// The first instruction jumps to a synthetic implementation. No game code is distributed.
__attribute__((used,noinline)) void real_update(void *main) { (void)main; ++real_calls; }
void *real_find(void *system);
__attribute__((used,noinline)) void real_chat(void *chat,const char *text,float delay,unsigned flags,unsigned char important) {
    CHECK(chat!=NULL && delay==0.0f && important==0);
    if (!chat_accepts(flags)) return;
    snprintf(message,sizeof(message),"%s",text); ++message_count;
}
__attribute__((naked,noinline)) void mock_update(void *main) {
    __asm__(".byte 0xe9; .long real_update - . - 4\n.fill 20,1,0x90\n.byte 0x48,0x8b,0x8b,0x88,0xf8,0x0a,0x00,0x48,0x8b,0x01,0xff,0x50,0x48\nret");
}
__attribute__((naked,noinline)) void *mock_find(void *system) {
    __asm__(".byte 0xe9; .long real_find - . - 4\n.fill 34,1,0x90\n.byte 0x49,0x8b,0x40,0xf8,0x48,0x39,0x81,0x40,0xae,0x00,0x00,0x74,0x13,0x41,0xff,0xc1,0x49,0x81,0xc0,0x40,0x07,0x00,0x00,0x41,0x83,0xf9,0x18,0x72,0xcc,0x33,0xc0,0xc3,0x49,0x8b,0x40,0x08,0x48,0x85,0xc0,0x74,0x06,0xf6,0x40,0x0c,0x0e,0x75,0x02,0x33,0xc0\nret");
}
__attribute__((naked,noinline)) void mock_chat(void *chat,const char *text,float delay,unsigned flags,unsigned char important) {
    __asm__(".byte 0xe9; .long real_chat - . - 4\n.fill 20,1,0x90\n.byte 0x0f,0x29,0xb4,0x24,0xb0,0x01,0x00,0x00,0x48,0x8b,0xda,0x0f,0x28,0xf2,0x48,0x8b,0xf9,0x75,0x09\nret");
}
typedef struct { void *vtable; const char *name; char rest[48]; } TestDti;
const char name_system[64]="sPlayer", name_camera_system[64]="sMhCamera",name_chat[64]="sChat",name_hunter[64]="uPlayer",name_main[64]="sMhMain";
TestDti dti_system={NULL,name_system,{0}}, dti_camera_system={NULL,name_camera_system,{0}},dti_chat={NULL,name_chat,{0}},dti_hunter={NULL,name_hunter,{0}},dti_main={NULL,name_main,{0}};
#define GETTER(name,dti) __attribute__((naked,noinline)) void *name(void) { __asm__("lea " #dti "(%rip),%rax\nret"); }
GETTER(get_system,dti_system)
GETTER(get_camera_system,dti_camera_system)
GETTER(get_chat,dti_chat)
GETTER(get_hunter,dti_hunter)
GETTER(get_main,dti_main)
static void camera_target(void *camera,float out[4]) { (void)camera; out[0]=1;out[1]=0;out[2]=0;out[3]=0;++target_calls; }
void *vt_system[5]={[4]=(void *)get_system}, *vt_camera_system[5]={[4]=(void *)get_camera_system},
    *vt_chat[5]={[4]=(void *)get_chat}, *vt_hunter[5]={[4]=(void *)get_hunter}, *vt_camera[34]={[33]=(void *)camera_target};
typedef struct { void **vtable; unsigned char pad[0x150-8]; CfaVec3 position; unsigned char rest[16]; } TestCamera;
typedef struct { void **vtable; unsigned char pad[0x58-8]; TestCamera *camera; } TestCameraSystem;
typedef struct { void **vtable; unsigned char pad[0x170-8]; CfaQuat rotation; } TestHunter;
typedef struct { void **vtable; unsigned char pad[64]; } TestObject;
void *vt_main[7]={[4]=(void *)get_main,[6]=(void *)mock_update};
TestObject main_object={vt_main,{0}};
TestObject *volatile main_slot=&main_object;
TestObject system_object={vt_system,{0}},chat_object={vt_chat,{0}};
TestCamera camera_object={vt_camera,{0},{0},{0}};
TestCameraSystem camera_system_object={vt_camera_system,{0},&camera_object};
TestHunter hunter_object={vt_hunter,{0},{0,0,0,1}};
// Volatile globals retain real pointer slots in the image's writable sections.
TestObject *volatile system_slot=&system_object,*volatile chat_slot=&chat_object;
TestCameraSystem *volatile camera_slot=&camera_system_object;
__attribute__((used,noinline)) void *real_find(void *system) { CHECK(system==&system_object); return &hunter_object; }
static void config(const char *key,int notify,int enabled) {
    FILE *f=fopen("CameraFacingAttack.ini","wb"); CHECK(f!=NULL);
    fprintf(f,"[CameraFacingAttack]\nEnabledOnStartup=%d\nToggleKey=%s\nAttackKeys=LMB,RMB\nIgnoreWhenCursorVisible=0\nNotifications=%d\nNotifyOnLoad=1\nEnabledMessage=开启测试\nDisabledMessage=关闭测试\n",enabled,key,notify);
    CHECK(fclose(f)==0);
}
static int ready(void) {
    FILE *f=fopen("CameraFacingAttack.log","rb"); if (!f) return 0;
    char log[16384]={0}; fread(log,1,sizeof(log)-1,f); fclose(f);
    return strstr(log,"Engine singletons ready")!=NULL;
}
static void tick(void) {
    ++expected_updates;
    void (__fastcall *volatile function)(void *)=(void (__fastcall *)(void *))main_object.vtable[6];
    function(&main_object);
}
int main(int argc,char **argv) {
    const char *mode=argc>1 ? argv[1] : "none";
    int peer_first=!strcmp(mode,"peer-first"), peer_after=!strcmp(mode,"peer-after");
    int peer_stale=!strcmp(mode,"peer-prepared-before");
    int (__cdecl *prepare)(void *)=NULL, (__cdecl *enable)(void)=NULL;
    int (__cdecl *disable)(void)=NULL;
    LONG (__cdecl *peer_calls)(void)=NULL;
    if (peer_first || peer_after || peer_stale) {
        HMODULE peer=LoadLibraryW(L"PeerUpdateHook.dll"); CHECK(peer!=NULL);
        FARPROC symbol=GetProcAddress(peer,"Prepare"); memcpy(&prepare,&symbol,sizeof(prepare));
        symbol=GetProcAddress(peer,"Enable"); memcpy(&enable,&symbol,sizeof(enable));
        symbol=GetProcAddress(peer,"Disable"); memcpy(&disable,&symbol,sizeof(disable));
        symbol=GetProcAddress(peer,"Calls"); memcpy(&peer_calls,&symbol,sizeof(peer_calls));
        CHECK(prepare && enable && disable && peer_calls);
        if (peer_first || peer_stale) CHECK(prepare((void *)mock_update));
        if (peer_first) CHECK(enable());
    }
    CHECK(offsetof(TestHunter,rotation)==0x170 && offsetof(TestCamera,position)==0x150 && offsetof(TestCameraSystem,camera)==0x58);
    // Force all raw-signature functions to remain in the final executable.
    CHECK((void *)mock_find!=(void *)mock_chat);
    CHECK(chat_accepts(0));
    CHECK(!chat_accepts(0));
    CHECK(chat_accepts(UINT32_MAX));
    CHECK(chat_accepts(UINT32_MAX));
    visible_group_mask=0;
    unsigned char code_before[16];
    memcpy(code_before,(const void *)mock_update,sizeof(code_before));
    config("F6",1,1);
    HMODULE module=LoadLibraryW(L"CameraFacingAttack.dll"); CHECK(module!=NULL);
    ULONGLONG deadline=GetTickCount64()+20000;
    while (!ready() && GetTickCount64()<deadline) Sleep(50);
    CHECK(ready());
    CHECK(!memcmp(code_before,(const void *)mock_update,sizeof(code_before)));
    CHECK(main_object.vtable[6]!=(void *)mock_update);
    if (peer_after) { CHECK(prepare((void *)mock_update)); CHECK(enable()); }
    if (peer_stale) CHECK(enable());
    tick(); Sleep(1600); tick(); CHECK(message_count==1 && !strcmp(message,"开启测试"));
    keys[0x75]=(SHORT)0x8000; tick(); CHECK(message_count==2 && !strcmp(message,"关闭测试"));
    tick(); CHECK(message_count==2); // Hold must not repeatedly toggle.
    keys[0x75]=0; tick(); keys[0x75]=(SHORT)0x8000; tick();
    CHECK(message_count==3 && !strcmp(message,"开启测试")); keys[0x75]=0;
    CHECK(last_message_group==UINT32_MAX);
    // Rapid alternations keep the previous message active in the consumer model throughout.
    for (int i=0; i<20; ++i) {
        keys[0x75]=0; tick();
        int count=message_count;
        keys[0x75]=(SHORT)0x8000; tick();
        CHECK(message_count==count+1);
        CHECK(!strcmp(message,(i%2==0)?"关闭测试":"开启测试"));
        CHECK(last_message_group==UINT32_MAX);
        tick(); CHECK(message_count==count+1);
    }
    keys[0x75]=0; tick();
    keys[1]=(SHORT)0x8000; tick();
    CHECK(target_calls>0 && fabsf(hunter_object.rotation.y-0.70710678f)<0.0001f);
    CHECK(fabsf(hunter_object.rotation.w-0.70710678f)<0.0001f);
    keys[1]=0; hunter_object.rotation=(CfaQuat){0,0,0,1}; tick(); CHECK(hunter_object.rotation.y==0);
    config("CTRL+F8",1,0); Sleep(1100); tick(); // Initial-state setting must not change a running session.
    keys[1]=(SHORT)0x8000; tick(); CHECK(hunter_object.rotation.y>0.7f); keys[1]=0;
    int before=message_count; keys[0x75]=(SHORT)0x8000; tick(); CHECK(message_count==before); keys[0x75]=0; tick();
    keys[VK_CONTROL]=(SHORT)0x8000; keys[0x77]=(SHORT)0x8000; tick(); CHECK(message_count==before+1 && !strcmp(message,"关闭测试"));
    keys[VK_CONTROL]=keys[0x77]=0; tick();
    config("INVALID",1,0); Sleep(1100); tick(); // Invalid settings retain the last valid binding.
    keys[VK_CONTROL]=(SHORT)0x8000; keys[0x77]=(SHORT)0x8000; tick(); CHECK(!strcmp(message,"开启测试"));
    keys[VK_CONTROL]=keys[0x77]=0; tick();
    config("F6",0,0); Sleep(1100); tick(); before=message_count;
    keys[0x75]=(SHORT)0x8000; tick(); CHECK(message_count==before);
    keys[1]=(SHORT)0x8000; hunter_object.rotation=(CfaQuat){0,0,0,1}; tick(); CHECK(hunter_object.rotation.y==0);
    CHECK(real_calls>=20);
    if (peer_calls) {
        CHECK(peer_calls()>20);
        CHECK(disable());
        keys[0x75]=0; tick();
        keys[0x75]=(SHORT)0x8000; tick();
        keys[1]=(SHORT)0x8000; hunter_object.rotation=(CfaQuat){0,0,0,1}; tick();
        CHECK(hunter_object.rotation.y>0.7f);
    }
    CHECK(real_calls==expected_updates);
    printf("Scenario %s. ",mode);
    printf("PASS %d integration checks (DLL bootstrap, unique signatures, singleton discovery, virtual dispatch, rotation, shortcut, local chat ABI, rapid-toggle notifications, UTF-8, config reload and peer-hook coexistence).\n",checks);
    return 0;
}
