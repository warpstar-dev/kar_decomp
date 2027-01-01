#ifndef GAME_LBAREALIGHT_H
#define GAME_LBAREALIGHT_H

/* the area lights (lbarealight.c, lbarealightuser.c, lbarealightzone.c: the files of the pooled assert strings at
 * 0x8049AC90..). Lights ("alp") live in one list (lbarealight_Create links a new one at the head, lbarealight_Free
 * unlinks it: "not find Free!! alp = %x"); each frame a user ("alup") collects the lights that reach its position into
 * a priority-sorted list of 10 (lbarealight_UpdateUser -> lbarealight_AddUserLight). Member names are from the assert
 * strings ("l0->flag & LbALFlag_Ambient && l0->flag & LbALFlag_Diffuse") or from what the code does; offset names where
 * neither says more. */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"

struct LbAreaLightUser;
struct LbAreaLightEntry;

/* LbAreaLight.flag / LbAreaLightDesc.flag (lbarealight_Lerp asserts both bits of both blend sources). */
#define LbALFlag_Ambient 1
#define LbALFlag_Diffuse 2

/* a diffuse light: its colour and its vector (lbarealight_NormalizeParam normalizes it; lbarealight_SetDiffusePos / _SetDiffuseAPos set it) */
typedef struct LbAreaLightDiffuse {
    GXColor color;
    Vec3 pos;
} LbAreaLightDiffuse;

/* The light colours and vectors, 0x24 bytes (copied whole from the desc by lbarealight_Create; lbarealight_GetPosParam copies it
 * out member by member). */
typedef struct LbAreaLightParam {
    /* 0x00 */ GXColor ambient; /* lbarealight_Lerp blends them with GXColor_Lerp */
    /* 0x04 */ LbAreaLightDiffuse diffuse;     /* blended with GXColor_Lerp / lbvector_Lerp (lbarealight_GetUserAmbDif
                                             * returns ambient and this, the debug light page's AMB / DIF "C .. : P .."
                                             * lines, DbMapLight dif / difPos) */
    /* 0x14 */ LbAreaLightDiffuse diffuse_a;   /* lbarealight_Lerp scales its alpha when the flag has 4; the user's update
                                             * copies it whole (lbarealight_GetUserDifA returns it for the debug page's
                                             * "DIF_A" line, DbMapLight difa / difaPos) */
} LbAreaLightParam; /* size 0x24 */

/* The per-type shape of a light (LbAreaLight.zone, one HSD_ObjAllocData pool per type). The creates fill only the
 * shape part from the desc's (LbAreaLightSphereDesc / LbAreaLightDesc, at +8 relative to the zone). */
typedef struct LbAreaLightZone {
    u8 x0[0x24];
    union {
        struct {          /* type 1 (lbarealight_CreateSphere, pool lbAreaLight_sphere_alloc_data) */
            Vec3 pos;
            f32 radius;   /* lbarealight_AddSphereLight: lights a user closer than this */
            f32 inner;    /* full strength inside inner * radius, then a linear falloff */
            u8 flag;      /* set: the user takes the light's own vectors (lbarealight_GetPosParam), else the zone point */
        } sphere;
        struct {          /* type 2 (lbarealight_CreateLine, pool lbAreaLight_line_alloc_data): distance to the segment a-b (lbarealight_AddLineLight) */
            Vec3 a;
            Vec3 b;
            f32 radius;
            f32 inner;
            u8 flag;
        } line;
        struct {          /* type 3 (lbarealight_CreateZone, pool lbAreaLight_zone_alloc_data; lbarealightzone.c asserts `zone_desc`) */
            f32 fade_dist;              /* 0x24: the depth inside the zone at which the light is full, times the stage scale */
            Vec3 pos;
            u8 flag;
        } kind3;
    };
} LbAreaLightZone;

/* What lbarealight_Create creates a light from. A light of type 0 (lbarealight_CreateGlobal, fn_lbarealight_LerpGlobal) has only
 * this part: the stage's light (grAreaLight_Init) and the fog entries' (GrFogEntry.light). */
typedef struct LbAreaLightGlobalDesc {
    /* 0x00 */ s32 prio;
    /* 0x04 */ u8 var_priority;         /* -> LbAreaLight */
    /* 0x05 */ u8 flag; /* LbALFlag_* */
    u8 pad6[2];
    /* 0x08 */ LbAreaLightParam param;
} LbAreaLightGlobalDesc; /* size 0x2C */

/* The descs of the types with a shape: the global part, then the type's shape (as in LbAreaLightZone). Type 1 (lbarealight_CreateSphere)
 * alone, as the weapon and meteor parameters hold it: */
typedef struct LbAreaLightSphereDesc {
    /* 0x00 */ LbAreaLightGlobalDesc base;
    /* 0x2C */ Vec3 pos;
    /* 0x38 */ f32 radius;
    /* 0x3C */ f32 inner;
    /* 0x40 */ u8 flag;
} LbAreaLightSphereDesc; /* size 0x44 */

/* types 2 and 3 (lbarealight_CreateLine, lbarealight_CreateZone) */
typedef struct LbAreaLightDesc {
    /* 0x00 */ LbAreaLightGlobalDesc base;
    /* 0x2C */ union {
        struct { Vec3 a; Vec3 b; f32 radius; f32 inner; u8 flag; } line;
        struct { f32 fade_dist; Vec3 pos; u8 flag; } kind3;
    };
} LbAreaLightDesc;

/* One area light ("alp"), from the pool lbAreaLight_alloc_data. */
typedef struct LbAreaLight {
    /* 0x00 */ struct LbAreaLight* next;
    /* 0x04 */ s32 type;  /* lbAreaLightTypeFuncTable[type]: the per-type user test (lbarealight_UpdateUser) */
    /* 0x08 */ s32 prio;  /* desc prio; lbarealight_AddUserLight keeps a user's list sorted by it */
    /* 0x0C */ u8 var_priority;         /* the debug line prints it as "P" */
    /* 0x0D */ u8 flag;   /* LbALFlag_* (lbarealight_BlendUserLights tests bits 0 to 5) */
    u8 padE[2];
    /* 0x10 */ LbAreaLightParam param;
    /* 0x34 */ LbAreaLightZone* zone;
    /* 0x38 */ u8 enabled : 1; /* set at create; lbarealight_SetTypeEnabled sets it per type; lbarealight_UpdateUser skips the others */
} LbAreaLight;

/* lbAreaLightTypeFuncTable[LbAreaLight.type]: the per-type functions. */
typedef struct LbAreaLightTypeFuncs {
    void (*test)(struct LbAreaLightUser* user, LbAreaLight* light); /* lbarealight_UpdateUser: adds the light to the user's list */
    void (*destroy)(LbAreaLight* light); /* lbarealight_FreeAll destroys every light with it (lbarealight_FreeZone: type 3) */
    void (*get_param)(struct LbAreaLightUser* user, struct LbAreaLightEntry* e, LbAreaLightParam* out); /* lbarealight_BlendUserLights: one light's colours and vectors for the user */
} LbAreaLightTypeFuncs;

/* The light list root (lbAreaLightRoot, 8 bytes from the HSD heap: lbarealight_Init). */
typedef struct LbAreaLightRoot {
    /* 0x00 */ LbAreaLight* list;
    /* 0x04 */ void (*cb)(struct LbAreaLightUser*); /* called after the per-light tests (lbarealight_UpdateUser) */
} LbAreaLightRoot;

/* One light that reaches a user: the light, its strength and the zone point it reaches the user at. */
typedef struct LbAreaLightEntry {
    LbAreaLight* light;
    f32 w;
    Vec3 v;
} LbAreaLightEntry; /* size 0x14 */

typedef struct LbAreaLightList {
    LbAreaLightEntry e[10];
    s32 count;
} LbAreaLightList;

/* An area light user ("alup"), from the pool lbAreaLightUser_alloc_data, linked at lbAreaLightUserList. */
typedef struct LbAreaLightUser {
    /* 0x00 */ struct LbAreaLightUser* next;
    /* 0x04 */ Vec3 pos; /* lbarealight_UpdateUser */
    /* 0x10 */ u8 var_priority;   /* the var_priority of the flag-4 light that reaches the user (lbarealight_BlendUserLights) */
    /* 0x11 */ u8 flag;                 /* LbALFlag bits: 3, | 4 when a flag-4 light reaches the user */
    u8 pad12[2];
    /* 0x14 */ LbAreaLightParam param; /* the blended result of the reaching lights (lbarealight_BlendUserLights) */
    /* 0x38 */ LbAreaLightList list;
} LbAreaLightUser;

/* more functions of this file */
void lbarealight_Free(LbAreaLight* item);
void lbarealight_Lerp(LbAreaLightGlobalDesc* l0, LbAreaLightGlobalDesc* l1, LbAreaLight* it, f32 t);
void lbarealight_AddUserLight(LbAreaLightList* l, LbAreaLight* src, Vec3* v, f32 w);
/* normalize param's diffuse.pos / diffuse_a.pos (lbarealight_Create on a new light's param); set the light's param.diffuse.pos / diffuse_a.pos, then normalize both */
void lbarealight_NormalizeParam(LbAreaLightParam* p);
void lbarealight_SetDiffusePos(LbAreaLight* p, Vec3* src);
void lbarealight_SetDiffuseAPos(LbAreaLight* p, Vec3* src);

struct GXColor;
void lbarealight_SetTypeEnabled(s32 type, u8 flag);
void GXColor_Lerp(struct GXColor* a, struct GXColor* b, struct GXColor* out, f32 t);

/* the light create / free / update entry points (the creates return the new light: lbarealight_CreateGlobal returns
 * lbarealight_Create's result, and every caller stores it). */
LbAreaLight* lbarealight_Create(s32 type, LbAreaLightGlobalDesc* desc, LbAreaLightZone* zone);
LbAreaLight* lbarealight_CreateSphere(LbAreaLightSphereDesc* d);
void lbarealight_FreeSphere(LbAreaLight* it);
void lbarealight_GetSpherePos(LbAreaLight* it, Vec3* out);
void lbarealight_SetSpherePos(LbAreaLight* it, Vec3* in);
f32 lbarealight_GetSphereRadius(LbAreaLight* it);
void lbarealight_SetSphereRadius(LbAreaLight* it, f32 radius);
LbAreaLight* lbarealight_CreateLine(LbAreaLightDesc* d);
void lbarealight_FreeLine(LbAreaLight* it);

void lbarealight_UpdateUser(LbAreaLightUser* o, Vec3* v);
void lbarealight_GetUserAmbDif(LbAreaLightUser* o, GXColor* amb, GXColor* dif, Vec3* pos); /* the user's blended ambient / diffuse colours and diffuse position */
void lbarealight_GetPosParam(LbAreaLightUser* o, LbAreaLightEntry* e, u8 flag, LbAreaLightParam* out);
/* the per-type functions of lbAreaLightTypeFuncTable (lbarealight.c's table), in the slots' and the definitions' forms */
void lbarealight_AddGlobalLight(LbAreaLightUser* o, LbAreaLight* src);
void lbarealight_FreeGlobal(LbAreaLight* a);
void lbarealight_GetGlobalParam(LbAreaLightUser* o, LbAreaLightEntry* e, LbAreaLightParam* out);
void lbarealight_AddSphereLight(LbAreaLightUser* o, LbAreaLight* it);
void lbarealight_GetSphereParam(LbAreaLightUser* o, LbAreaLightEntry* e, LbAreaLightParam* out);
void lbarealight_AddLineLight(LbAreaLightUser* o, LbAreaLight* h);
void lbarealight_GetLineParam(LbAreaLightUser* o, LbAreaLightEntry* e, LbAreaLightParam* out);
void lbarealight_FreeZone(LbAreaLight* p);
void lbarealight_GetZoneParam(LbAreaLightUser* a, LbAreaLightEntry* b, LbAreaLightParam* d);
void lbarealight_InitUser(void);
void lbarealight_SetCallback(void (*cb)(struct LbAreaLightUser*)); /* 0x800793AC: sets lbAreaLightRoot->cb */
struct LbAreaLight* lbarealight_CreateGlobal(LbAreaLightGlobalDesc* desc);
void fn_lbarealight_LerpGlobal(LbAreaLightGlobalDesc* a, LbAreaLightGlobalDesc* b, LbAreaLight* c, f32 t);
struct Vec3;
void fn_lbarealightuser_Update(struct LbAreaLightUser* a, struct Vec3* b);

struct LbAreaLight;
struct LbAreaLightUser;
struct LbAreaLightUser* lbarealight_CreateUser(void);
void lbarealight_AddPosLight(struct LbAreaLightUser* o, struct LbAreaLight* it, u8 flag, struct Vec3* pos, f32 t);
void lbarealight_BlendUserLights(LbAreaLightUser* o);

extern LbAreaLightRoot* lbAreaLightRoot;
extern LbAreaLightTypeFuncs lbAreaLightTypeFuncTable[];

extern struct HSD_ObjAllocData lbAreaLight_alloc_data;
extern struct HSD_ObjAllocData lbAreaLightUser_alloc_data;
extern struct HSD_ObjAllocData lbAreaLight_sphere_alloc_data;
extern struct HSD_ObjAllocData lbAreaLight_line_alloc_data;
extern struct HSD_ObjAllocData lbAreaLight_zone_alloc_data;
/* the area light users, newest first (lbarealight_CreateUser links them, lbarealight_InitUser clears the list) */
LbAreaLightUser* lbarealight_GetUserList(void); /* returns lbAreaLightUserList (the dbmap light readers take the newest user) */

s32 lbarealight_GetUserDifA(LbAreaLightUser* o, GXColor* a, Vec3* v, u8* c);

#ifdef __cplusplus
extern "C" {
#endif
void lbarealight_Init(void);
void lbarealight_FreeAll(void);
#ifdef __cplusplus
}
#endif

#endif
