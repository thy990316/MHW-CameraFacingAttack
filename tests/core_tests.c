#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static int near(float a,float b) { return fabsf(a-b)<0.0001f; }
int main(void) {
    CfaKey key; CfaConfig config, previous; char error[256];
    CHECK(cfa_parse_vk("F6")==0x75);
    CHECK(cfa_parse_vk("F24")==0x87);
    CHECK(cfa_parse_vk("F0")==-1);
    CHECK(cfa_parse_vk("F25")==-1);
    CHECK(cfa_parse_vk("F6garbage")==-1);
    CHECK(cfa_parse_vk("a")=='A'); CHECK(cfa_parse_vk("7")=='7');
    CHECK(cfa_parse_vk("0x52")=='R'); CHECK(cfa_parse_vk("0x00")==-1);
    CHECK(cfa_parse_vk("0x100")==-1); CHECK(cfa_parse_vk("0x")==-1);
    CHECK(cfa_parse_vk("LALT")==164); CHECK(cfa_parse_vk("rctrl")==163);
    CHECK(cfa_parse_vk("LMB")==1); CHECK(cfa_parse_vk("RMB")==2);
    CHECK(cfa_parse_vk("NUMPAD5")==0x65); CHECK(cfa_parse_vk("NUMPADZ")==-1);
    CHECK(cfa_parse_vk("unknown")==-1); CHECK(cfa_parse_vk("")==-1);
    CHECK(cfa_parse_key("ctrl + ALT + f6",&key)); CHECK(key.vk==0x75); CHECK(key.modifiers==3);
    CHECK(cfa_parse_key("SHIFT+K",&key)); CHECK(key.modifiers==4);
    CHECK(cfa_parse_key("LALT",&key)); CHECK(key.vk==164 && !key.modifiers);
    CHECK(!cfa_parse_key("CTRL+CTRL+K",&key)); CHECK(!cfa_parse_key("CTRL+",&key));
    CHECK(!cfa_parse_key("CTRL++K",&key)); CHECK(!cfa_parse_key("F6+K",&key));
    CHECK(!cfa_parse_key("CTRL+LCTRL",&key)); CHECK(!cfa_parse_key("",&key));
    cfa_defaults(&config); CHECK(config.enabled_on_startup==1); CHECK(config.toggle.vk==0x75);
    CHECK(config.attack_count==2 && config.attack_keys[0]==1 && config.attack_keys[1]==2);
    CHECK(config.notifications==1);
    const char *good="\xef\xbb\xbf; test\r\n[CameraFacingAttack]\r\nToggleKey=CTRL+F8\r\nAttackKeys=LMB, RMB, V\nNotifications=false\nEnabledOnStartup=0\nNotifyOnLoad=yes\nIgnoreWhenCursorVisible=no\nEnabledMessage=测试开启\nDisabledMessage=测试关闭\n";
    CHECK(cfa_parse_config(good,&config,error,sizeof(error)));
    CHECK(config.toggle.vk==0x77 && config.toggle.modifiers==1);
    CHECK(config.attack_count==3 && config.attack_keys[2]=='V');
    CHECK(config.enabled_on_startup==0 && config.notifications==0 && config.ignore_cursor==0);
    CHECK(!strcmp(config.enabled_message,"测试开启"));
    CHECK(!strcmp(config.disabled_message,"测试关闭"));
    previous=config;
    CHECK(!cfa_parse_config("[CameraFacingAttack]\nToggleKey=NOPE",&config,error,sizeof(error)));
    CHECK(!memcmp(&previous,&config,sizeof(config)));
    CHECK(strstr(error,"ToggleKey")!=NULL);
    CHECK(!cfa_parse_config("[CameraFacingAttack]\nNotifications=maybe",&config,error,sizeof(error)));
    CHECK(!cfa_parse_config("[CameraFacingAttack]\nAttackKeys=LMB,",&config,error,sizeof(error)));
    CHECK(!cfa_parse_config("[CameraFacingAttack]\nAttackKeys=",&config,error,sizeof(error)));
    CHECK(!cfa_parse_config("[CameraFacingAttack]\nTyop=1",&config,error,sizeof(error)));
    CHECK(!cfa_parse_config("[CameraFacingAttack]\nToggleKey F6",&config,error,sizeof(error)));
    CHECK(!cfa_parse_config("; [CameraFacingAttack]\n[Wrong]\nToggleKey=F6",&config,error,sizeof(error)));
    CHECK(!cfa_parse_config("",&config,error,sizeof(error)));
    CHECK(!cfa_parse_config("a",&config,error,sizeof(error)));
    CHECK(cfa_parse_config("[camerafacingattack]\ntogglekey=f9\n[Other]\nhello=world",&config,error,sizeof(error)));
    CHECK(config.toggle.vk==0x78);
    char oversized[4096]; memset(oversized,'x',sizeof(oversized)); oversized[sizeof(oversized)-1]=0;
    CHECK(!cfa_parse_config(oversized,&config,error,sizeof(error)));
    char long_message[1024]="[CameraFacingAttack]\nEnabledMessage=";
    memset(long_message+strlen(long_message),'a',600); long_message[635]=0;
    CHECK(!cfa_parse_config(long_message,&config,error,sizeof(error)));
    CfaQuat q; CfaVec3 origin={0};
    CHECK(cfa_camera_rotation(origin,(CfaVec3){0,0,1},&q)); CHECK(near(q.y,0) && near(q.w,1));
    CHECK(cfa_camera_rotation(origin,(CfaVec3){1,3,0},&q)); CHECK(near(q.y,0.70710678f) && near(q.w,0.70710678f));
    CHECK(cfa_camera_rotation(origin,(CfaVec3){-1,0,0},&q)); CHECK(near(q.y,-0.70710678f));
    CHECK(cfa_camera_rotation(origin,(CfaVec3){0,0,-1},&q)); CHECK(near(fabsf(q.y),1) && near(q.w,0));
    CHECK(!cfa_camera_rotation(origin,origin,&q)); CHECK(!cfa_camera_rotation(origin,(CfaVec3){0,10,0},&q));
    CHECK(!cfa_camera_rotation(origin,(CfaVec3){NAN,0,1},&q));
    CHECK(!cfa_camera_rotation(origin,(CfaVec3){1,INFINITY,1},&q));
    CHECK(!cfa_camera_rotation(origin,(CfaVec3){1e-4f,0,0},&q));
    for (int degree=-180; degree<=180; ++degree) {
        float angle=(float)degree*0.017453292519943295f;
        CfaVec3 p={125,13,-47}, t={125+sinf(angle)*100,67,-47+cosf(angle)*100};
        CHECK(cfa_camera_rotation(p,t,&q));
        CHECK(near(q.x,0) && near(q.z,0));
        CHECK(near(q.y*q.y+q.w*q.w,1));
        CHECK(near(2*q.y*q.w,sinf(angle)));
        CHECK(near(1-2*q.y*q.y,cosf(angle)));
    }
    CfaPattern pattern; size_t first=999;
    const unsigned char bytes[]={0x48,0x8b,0xaa,0xc3,0x48,0x8b,0xbb,0xc3};
    CHECK(cfa_parse_pattern("48 8B ?? C3",&pattern));
    CHECK(cfa_scan(bytes,sizeof(bytes),&pattern,&first)==2 && first==0);
    CHECK(cfa_scan(bytes,3,&pattern,&first)==0);
    CHECK(cfa_parse_pattern("BB C3",&pattern)); CHECK(cfa_scan(bytes,sizeof(bytes),&pattern,&first)==1 && first==6);
    CHECK(cfa_parse_pattern("? c3",&pattern)); CHECK(cfa_scan(bytes,sizeof(bytes),&pattern,&first)==2);
    CHECK(!cfa_parse_pattern("",&pattern)); CHECK(!cfa_parse_pattern("GG",&pattern));
    CHECK(!cfa_parse_pattern("4",&pattern)); CHECK(!cfa_parse_pattern("???",&pattern));
    CHECK(!cfa_parse_pattern("488B",&pattern)); CHECK(!cfa_parse_pattern("?G",&pattern));
    printf("PASS %d checks (configuration, key bindings, camera rotation, signature scanner).\n",checks);
    return 0;
}
