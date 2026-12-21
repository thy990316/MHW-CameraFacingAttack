#ifndef CFA_CORE_H
#define CFA_CORE_H
#include <stddef.h>
#include <stdint.h>

#define CFA_TEXT_MAX 512
#define CFA_MAX_ATTACK_KEYS 16
#define CFA_MOD_CTRL 1
#define CFA_MOD_ALT 2
#define CFA_MOD_SHIFT 4

typedef struct { int vk; unsigned modifiers; } CfaKey;
typedef struct { float x, y, z, w; } CfaQuat;
typedef struct { float x, y, z; } CfaVec3;
typedef struct {
    int enabled_on_startup;
    CfaKey toggle;
    int attack_keys[CFA_MAX_ATTACK_KEYS];
    size_t attack_count;
    int notifications;
    int notify_on_load;
    int ignore_cursor;
    char enabled_message[CFA_TEXT_MAX];
    char disabled_message[CFA_TEXT_MAX];
} CfaConfig;

typedef struct { unsigned char bytes[128], mask[128]; size_t length; } CfaPattern;
void cfa_defaults(CfaConfig *config);
int cfa_parse_vk(const char *text);
int cfa_parse_key(const char *text, CfaKey *out);
int cfa_parse_config(const char *utf8, CfaConfig *out, char *error, size_t error_size);
int cfa_camera_rotation(CfaVec3 position, CfaVec3 target, CfaQuat *out);
int cfa_parse_pattern(const char *text, CfaPattern *out);
size_t cfa_scan(const unsigned char *data, size_t length, const CfaPattern *pattern, size_t *first);
#endif
