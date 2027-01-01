#include "types.h"
#include "game/fl_jobj.h"
#include "game/lbairride.h"
#include "dolphin/os/OSError.h"
#include "game/a2d_game_lib.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "msl/string.h"
#include "sysdolphin/baselib/archive.h"
#include "game/mnglobal.h"   /* SceneDesc */
#include "game/fl_texture.h"

/* the .sdata strings past the joint tree's own literals ("", "%s ", "\n", "%s\n", "  %s\n"): FL_FindModelAnims shares the ""
 * that FL_PrintJointTree's literals place after its own, so they stay definitions of their own */
extern char var_treeNoName[1];
extern char var_treeNameFormat[4];
extern char var_treeNewline[2];
extern char var_treeDescFormat[4];
extern char var_treeAnimFormat[6];

/* the dump's first strings have no code user left in the DOL (the joint / anim joint info dumpers were stripped) */
static char String__s__1[] = "■【%s】\n";
static char String__Joint_Info[] = "=== Joint Info ===\n";
static char String__08x_08x[] = "■【%08x, %08x】\n";
static char String__AnimJoint_Info[] = "=== AnimJoint Info ===\n";

static inline char* GetName(char* p)
{
    char* s = ((char**)p)[-1];
    if (s != NULL) {
        return s;
    }
    return var_treeNoName;
}

/* the anim set named `name` (an anim joint's name sits in the word before it): its anim / matanim / shapeanim joints */
void FL_FindModelAnims(const struct DynamicModelDesc* desc, const char* name, struct HSD_AnimJoint** ajoint, struct HSD_MatAnimJoint** mjoint,
                          struct HSD_ShapeAnimJoint** sjoint)
{
    char** list = (char**)desc->anims;
    s32 i;

    if (list != NULL) {
        for (i = 0; list[i] != NULL; i++) {
            char* n = GetName(list[i]);
            if (FL_GlobMatch(name, n)) {
                break;
            }
        }
        if (list[i] != NULL) {
            *ajoint = desc->anims != NULL ? desc->anims[i] : 0;
            *mjoint = desc->matanims != NULL ? desc->matanims[i] : 0;
            *sjoint = desc->shapeanims != NULL ? desc->shapeanims[i] : 0;
        } else {
            *ajoint = 0;
            *mjoint = 0;
            *sjoint = 0;
        }
    }
}

/* the number of models in a scene */
s32 FL_GetSceneModelNum(SceneDesc* p) {
    DynamicModelDesc** q = p->models;
    s32 n;
    if (q == NULL) {
        return 0;
    }
    n = 0;
    while (*q != NULL) {
        q++;
        n++;
    }
    return n;
}

static inline char* getname(void* x) {
    char* n = (*(char***)x)[-1];
    return n ? n : var_treeNoName;
}

/* the scene's model whose joint name (the word before the joint desc) matches `name` */
DynamicModelDesc* FL_FindModelByName(const SceneDesc* scene, const char* name) {
    DynamicModelDesc** p = scene->models;
    while (*p != NULL && !FL_GlobMatch(name, getname(*p))) {
        p++;
    }
    return *p != NULL ? *p : *p;
}

/* the number of lights in a scene */
s32 FL_GetSceneLightNum(SceneDesc* p) {
    LightList** q = p->lights;
    s32 n;
    if (q == NULL) {
        return 0;
    }
    n = 0;
    while (*q != NULL) {
        q++;
        n++;
    }
    return n;
}

extern "C" void FL_PrintJointTree(s32 ctx, HSD_Joint* n, s32 depth, u8* buf);

/* the joint tree dump: each desc's name sits in the word before it (FL_Joint_GetName) */
static inline char* nodeName(HSD_Joint* n)
{
    return ((char**)n)[-1] ? ((char**)n)[-1] : var_treeNoName;
}

static inline char* attrName(HSD_DObjDesc* a)
{
    return ((char**)a)[-1] ? ((char**)a)[-1] : var_treeNoName;
}

static inline void printSub(s32 ctx, HSD_Joint* n, s32 depth, u8* buf)
{
    u32 i;
    HSD_DObjDesc* a;

    buf[depth] = n->next != NULL;
    for (i = 1; i < depth; i++) {
        OSReport("%s", buf[i] ? "┃" : "　");
    }
    if (depth > 0) {
        OSReport("%s", buf[i] ? "┣" : (0 < depth ? "┗" : var_treeNoName));
    }
    OSReport("■【%s】 : ", FL_Joint_GetName(n));
    if (((n->flags & (JOBJ_PTCL | JOBJ_SPLINE)) ? 0 : 1)) {
        for (a = n->u.dobjdesc; a != NULL; a = a->next) {
            OSReport(var_treeNameFormat, FL_DObjDesc_GetName(a));
        }
    }
    OSReport(var_treeNewline);
    if (n->child != NULL) {
        FL_PrintJointTree(ctx, n->child, depth + 1, buf);
    }
    if (n->next != NULL) {
        FL_PrintJointTree(ctx, n->next, depth, buf);
    }
}

void FL_PrintJointTree(s32 ctx, HSD_Joint* n, s32 depth, u8* buf)
{
    HSD_DObjDesc* a;
    HSD_Joint* c;
    u32 i;

    buf[depth] = n->next != NULL;
    for (i = 1; i < depth; i++) {
        OSReport("%s", buf[i] ? "┃" : "　");
    }
    if (depth > 0) {
        OSReport("%s", buf[i] ? "┣" : (0 < depth ? "┗" : var_treeNoName));
    }
    OSReport("■【%s】 : ", nodeName(n));
    if (((n->flags & (JOBJ_PTCL | JOBJ_SPLINE)) ? 0 : 1)) {
        for (a = n->u.dobjdesc; a != NULL; a = a->next) {
            OSReport(var_treeNameFormat, attrName(a));
        }
    }
    OSReport(var_treeNewline);
    if (n->child != NULL) {
        printSub(ctx, n->child, depth + 1, buf);
    }
    if (n->next != NULL) {
        printSub(ctx, n->next, depth, buf);
    }
}

static inline u32 count(void** p)
{
    void** q;
    u32 n;

    if (p == NULL) {
        n = 0;
        goto out;
    }
    q = p;
    n = 0;
    while (*q != NULL) {
        q++;
        n++;
    }
out:
    return n;
}

static inline u32 countOrZero(void** p)
{
    void** q;
    u32 n;

    if (p != NULL) {
        q = p;
        n = 0;
        while (*q != NULL) {
            q++;
            n++;
        }
    } else {
        n = 0;
    }
    return n;
}

static inline u32 countLess1(void** p)
{
    void** q;
    s32 n;

    if (p == NULL) {
        return 0;
    }
    q = p;
    n = 0;
    while (*q != NULL) {
        q++;
        n++;
    }
    return n - 1;
}

static inline char* name(void* n)
{
    return ((char**)n)[-1] ? ((char**)n)[-1] : var_treeNoName;
}

/* a light of a scene's list; NULL past an absent list */
static inline LightList* getLight(LightList** list, LightList** it)
{
    LightList* l;

    if (list == NULL && *it == NULL) {
        return 0;
    }
    l = *it;
    return l != NULL ? l : l;
}

static inline SceneCameraDesc* getCamera(const SceneDesc* scene)
{
    SceneCameraDesc* p = scene->cameras;
    if (p == NULL) {
        return 0;
    }
    return p;
}

static inline SceneFogDesc* getFog(const SceneDesc* scene)
{
    SceneFogDesc* p = scene->fogs;
    if (p == NULL) {
        return 0;
    }
    return p;
}

void FL_PrintSceneInfo(SceneDesc* obj)
{
    const SceneDesc* scene = obj;
    u32 j;
    DynamicModelDesc* e;
    DynamicModelDesc** list;
    u32 i;
    u8 buf[0x48];
    LightList* light;
    SceneCameraDesc* camera;
    SceneFogDesc* fog;

    OSReport("=== Scene Info ===\n");
    list = scene->models;
    for (i = 0; i < count((void**)list); i++) {
        OSReport("--- Joint %d ---\n", i);
        if (list == NULL || (e = list[i]) == NULL) {
            e = 0;
        }
        FL_PrintJointTree((s32)scene, e->joint, 0, buf);
        for (j = 0; j < countOrZero((void**)e->anims); j++) {
            OSReport(var_treeDescFormat, name(e->anims != NULL ? e->anims[j] : 0));
        }
        OSReport(var_treeNewline);
    }
    {
        u32 i;
        LightList** lights;
        LightList** it;

        lights = scene->lights;
        for (i = 0, it = lights; i < count((void**)lights); it++, i++) {
            OSReport("--- Light %d ---\n", i);
            light = getLight(lights, it);
            OSReport(var_treeDescFormat, name(light->desc));
            for (j = 0; j < countLess1((void**)light->anims); j++) {
                OSReport(var_treeAnimFormat, name(light->anims[j]));
            }
        }
    }
    OSReport("--- Camera ---\n");
    camera = getCamera(scene);
    if (camera != NULL) {
        for (j = 0; j < countLess1((void**)camera->anims); j++) {
            OSReport(var_treeDescFormat, name(camera->anims[j]));
        }
    }
    OSReport("--- Fog ---\n");
    fog = getFog(scene);
    if (fog != NULL) {
        for (j = 0; j < countLess1((void**)fog->anims); j++) {
            OSReport(var_treeDescFormat, name(fog->anims[j]));
        }
    }
}

/* relocates a raw ".tm" scene image in place (the 0x20-byte DAT header, then data / relocs / public / extern / names)
 * and returns its "scene_data" public symbol. The callers' placement operator new (a2d_kirbymgr.cpp, a2d_coursefactory.cpp,
 * a2d_racepanel.cpp: `new (image) T`, every other caller passes 0x14) gives it the object size first, unused. */
void* FL_LoadSceneData(u32 size, void* image)
{
    u8* p = (u8*)image;
    HSD_Archive h;
    u32 off;
    u32 i;
    memset(&h, 0, sizeof(HSD_Archive));
    memcpy(&h, p, 0x20);
    off = 0x20;
    if (h.header.data_size != 0) {
        h.data = p + 0x20;
        off = h.header.data_size + 0x20;
    }
    if (h.header.nb_reloc != 0) {
        h.reloc_info = (HSD_ArchiveRelocationInfo*)(p + off);
        off += h.header.nb_reloc * 4;
    }
    if (h.header.nb_public != 0) {
        h.public_info = (HSD_ArchivePublicInfo*)(p + off);
        off += h.header.nb_public * 8;
    }
    if (h.header.nb_extern != 0) {
        h.extern_info = (HSD_ArchiveExternInfo*)(p + off);
        off += h.header.nb_extern * 8;
    }
    if (off < h.header.file_size) {
        h.symbols = (char*)(p + off);
    }
    h.top_ptr = p;
    for (i = 0; i < h.header.nb_reloc; i++) {
        u32* ptr = (u32*)(h.data + h.reloc_info[i].offset);
        if (!(*ptr & 0x80000000)) {
            *ptr += (u32)h.data;
        }
    }
    return HSD_ArchiveGetPublicAddress(&h, "scene_data");
}

char var_treeNoName[] = "";
char var_treeNameFormat[] = "%s ";
char var_treeNewline[] = "\n";
char var_treeDescFormat[] = "%s\n";
char var_treeAnimFormat[] = "  %s\n";
