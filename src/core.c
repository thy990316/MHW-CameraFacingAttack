#include "core.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int equal_ci(const char *a, const char *b) {
    while (*a && *b) {
        if (toupper((unsigned char)*a++) != toupper((unsigned char)*b++)) return 0;
    }
    return !*a && !*b;
}
static char *trim(char *s) {
    while (isspace((unsigned char)*s)) ++s;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n-1])) s[--n] = 0;
    return s;
}
static int copy_text(char *dst, size_t capacity, const char *src) {
    size_t n = strlen(src);
    if (n >= capacity) return 0;
    memcpy(dst, src, n+1);
    return 1;
}
void cfa_defaults(CfaConfig *c) {
    memset(c, 0, sizeof(*c));
    c->enabled_on_startup = 1;
    c->toggle.vk = 0x75;
    c->attack_keys[0] = 1;
    c->attack_keys[1] = 2;
    c->attack_count = 2;
    c->notifications = 1;
    c->notify_on_load = 1;
    c->ignore_cursor = 1;
    copy_text(c->enabled_message, sizeof(c->enabled_message), "[CameraFacingAttack] 已开启");
    copy_text(c->disabled_message, sizeof(c->disabled_message), "[CameraFacingAttack] 已关闭");
}
int cfa_parse_vk(const char *text) {
    struct { const char *name; int vk; } keys[] = {
        {"LMB",1},{"LBUTTON",1},{"RMB",2},{"RBUTTON",2},{"MMB",4},{"MBUTTON",4},
        {"XBUTTON1",5},{"XBUTTON2",6},{"MOUSE4",5},{"MOUSE5",6},
        {"BACKSPACE",8},{"TAB",9},{"ENTER",13},{"RETURN",13},{"SHIFT",16},
        {"CTRL",17},{"CONTROL",17},{"ALT",18},{"CAPSLOCK",20},{"ESC",27},
        {"ESCAPE",27},{"SPACE",32},{"PAGEUP",33},{"PAGEDOWN",34},{"END",35},
        {"HOME",36},{"LEFT",37},{"UP",38},{"RIGHT",39},{"DOWN",40},
        {"INSERT",45},{"DELETE",46},{"LSHIFT",160},{"RSHIFT",161},
        {"LCTRL",162},{"RCTRL",163},{"LCONTROL",162},{"RCONTROL",163},
        {"LALT",164},{"RALT",165},{"NUMLOCK",144},{"SCROLLLOCK",145},
        {"PAUSE",19},{"PRINTSCREEN",44},{"PLUS",187},{"MINUS",189}
    };
    if (!text || !*text) return -1;
    if (!text[1] && isalnum((unsigned char)text[0])) return toupper((unsigned char)text[0]);
    if (toupper((unsigned char)text[0]) == 'F' && isdigit((unsigned char)text[1])) {
        char *end; long n = strtol(text+1, &end, 10);
        if (!*end && n >= 1 && n <= 24) return 0x6f + (int)n;
    }
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        char *end; long n = strtol(text+2, &end, 16);
        if (end != text+2 && !*end && n >= 1 && n <= 254) return (int)n;
    }
    for (size_t i=0; i<sizeof(keys)/sizeof(keys[0]); ++i)
        if (equal_ci(text, keys[i].name)) return keys[i].vk;
    if (strlen(text) == 7 && toupper((unsigned char)text[0]) == 'N' &&
        toupper((unsigned char)text[1]) == 'U' && toupper((unsigned char)text[2]) == 'M' &&
        toupper((unsigned char)text[3]) == 'P' && toupper((unsigned char)text[4]) == 'A' &&
        toupper((unsigned char)text[5]) == 'D' && text[6] >= '0' && text[6] <= '9')
        return 0x60 + text[6]-'0';
    return -1;
}
int cfa_parse_key(const char *text, CfaKey *out) {
    char buffer[128]; CfaKey result = {0};
    if (!text || !copy_text(buffer, sizeof(buffer), text)) return 0;
    char *p = buffer;
    for (;;) {
        char *plus = strchr(p, '+');
        if (plus) *plus = 0;
        char *part = trim(p);
        if (!*part) return 0;
        if (plus) {
            unsigned mod = equal_ci(part,"CTRL") || equal_ci(part,"CONTROL") ? CFA_MOD_CTRL :
                equal_ci(part,"ALT") ? CFA_MOD_ALT : equal_ci(part,"SHIFT") ? CFA_MOD_SHIFT : 0;
            if (!mod || (result.modifiers & mod)) return 0;
            result.modifiers |= mod;
        } else {
            result.vk = cfa_parse_vk(part);
            if (result.vk < 0) return 0;
            break;
        }
        p = plus+1;
    }
    if (((result.modifiers & CFA_MOD_CTRL) && (result.vk==17 || result.vk==162 || result.vk==163)) ||
        ((result.modifiers & CFA_MOD_ALT) && (result.vk==18 || result.vk==164 || result.vk==165)) ||
        ((result.modifiers & CFA_MOD_SHIFT) && (result.vk==16 || result.vk==160 || result.vk==161))) return 0;
    *out = result;
    return 1;
}
static int boolean(const char *s, int *out) {
    if (equal_ci(s,"1") || equal_ci(s,"true") || equal_ci(s,"yes")) { *out=1; return 1; }
    if (equal_ci(s,"0") || equal_ci(s,"false") || equal_ci(s,"no")) { *out=0; return 1; }
    return 0;
}
int cfa_parse_config(const char *utf8, CfaConfig *out, char *error, size_t error_size) {
    CfaConfig c; cfa_defaults(&c);
    if (!utf8) return 0;
    if (strlen(utf8)>=3 && (unsigned char)utf8[0]==0xef && (unsigned char)utf8[1]==0xbb && (unsigned char)utf8[2]==0xbf) utf8+=3;
    size_t line_no=0; int in_section=0, found_section=0;
    for (const char *p=utf8; *p;) {
        char line[2048]; const char *end=strchr(p,'\n'); size_t n=end ? (size_t)(end-p) : strlen(p);
        ++line_no;
        if (n>=sizeof(line)) { snprintf(error,error_size,"Line %zu is too long",line_no); return 0; }
        memcpy(line,p,n); line[n]=0; p=end ? end+1 : p+n;
        char *key=trim(line);
        if (!*key || *key==';' || *key=='#') continue;
        if (*key=='[') { in_section=equal_ci(key,"[CameraFacingAttack]"); if (in_section) found_section=1; continue; }
        if (!in_section) continue;
        char *equals=strchr(key,'=');
        if (!equals) { snprintf(error,error_size,"Line %zu needs an equals sign",line_no); return 0; }
        *equals=0; char *value=trim(equals+1); key=trim(key); int ok=1;
        if (equal_ci(key,"EnabledOnStartup")) ok=boolean(value,&c.enabled_on_startup);
        else if (equal_ci(key,"ToggleKey")) ok=cfa_parse_key(value,&c.toggle);
        else if (equal_ci(key,"Notifications")) ok=boolean(value,&c.notifications);
        else if (equal_ci(key,"NotifyOnLoad")) ok=boolean(value,&c.notify_on_load);
        else if (equal_ci(key,"IgnoreWhenCursorVisible")) ok=boolean(value,&c.ignore_cursor);
        else if (equal_ci(key,"EnabledMessage")) ok=copy_text(c.enabled_message,sizeof(c.enabled_message),value);
        else if (equal_ci(key,"DisabledMessage")) ok=copy_text(c.disabled_message,sizeof(c.disabled_message),value);
        else if (equal_ci(key,"AttackKeys")) {
            c.attack_count=0; char *part=value;
            for (;;) {
                char *comma=strchr(part,','); if (comma) *comma=0;
                int vk=cfa_parse_vk(trim(part));
                if (vk<0 || c.attack_count>=CFA_MAX_ATTACK_KEYS) { ok=0; break; }
                c.attack_keys[c.attack_count++]=vk;
                if (!comma) break;
                part=comma+1;
            }
        } else { snprintf(error,error_size,"Line %zu has an unknown setting (%s)",line_no,key); return 0; }
        if (!ok) { snprintf(error,error_size,"Line %zu has an invalid value for %s",line_no,key); return 0; }
    }
    if (!found_section) { snprintf(error,error_size,"Missing [CameraFacingAttack] section"); return 0; }
    *out=c;
    if (error_size) *error=0;
    return 1;
}
int cfa_camera_rotation(CfaVec3 p, CfaVec3 t, CfaQuat *out) {
    float x=t.x-p.x, z=t.z-p.z;
    if (!isfinite(p.x) || !isfinite(p.y) || !isfinite(p.z) ||
        !isfinite(t.x) || !isfinite(t.y) || !isfinite(t.z) || !isfinite(x) || !isfinite(z)) return 0;
    double length=(double)x*x+(double)z*z;
    if (length<1e-6) return 0;
    float angle=atan2f(x,z)*0.5f;
    *out=(CfaQuat){0.0f,sinf(angle),0.0f,cosf(angle)};
    return 1;
}
int cfa_parse_pattern(const char *text, CfaPattern *out) {
    CfaPattern p={0};
    while (*text) {
        while (isspace((unsigned char)*text)) ++text;
        if (!*text) break;
        if (p.length==sizeof(p.bytes)) return 0;
        if (*text=='?') {
            ++text; if (*text=='?') ++text;
            if (*text && !isspace((unsigned char)*text)) return 0;
            p.mask[p.length++]=0;
        } else {
            if (!isxdigit((unsigned char)text[0]) || !isxdigit((unsigned char)text[1])) return 0;
            char token[3]={text[0],text[1],0};
            p.bytes[p.length]=(unsigned char)strtoul(token,NULL,16);
            p.mask[p.length++]=0xff; text+=2;
            if (*text && !isspace((unsigned char)*text)) return 0;
        }
    }
    if (!p.length) return 0;
    *out=p; return 1;
}
size_t cfa_scan(const unsigned char *data, size_t length, const CfaPattern *p, size_t *first) {
    if (!p->length || p->length>length) return 0;
    size_t count=0;
    for (size_t i=0; i<=length-p->length; ++i) {
        size_t j=0;
        for (; j<p->length; ++j) if (p->mask[j] && data[i+j]!=p->bytes[j]) break;
        if (j==p->length) { if (!count && first) *first=i; ++count; }
    }
    return count;
}
