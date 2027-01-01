/* fl_indirectload.cpp (name from its asserts): loads a joint tree whose "*INDIRECT*" joints draw through the
 * force_indirect_class_library classes: an MObj whose last TEV stage offsets the texture lookup of the one before it */
#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/robj.h"
#include "dolphin/mtx.h"
#include "msl/string.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/state.h"
#include "game/fl_jobj.h"
#include "dolphin/os.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/id.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/tev.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/mtx.h"

extern "C" {
s32 fn_TevStageToIndex(s32 i);

void forceIndirectJObjInfoInit(void);
void forceIndirectDObjInfoInit(void);
void forceIndirectMObjInfoInit(void);
void forceIndirectPObjInfoInit(void);
HSD_JObj* FL_LoadJointIndirectSub(HSD_Joint* desc, HSD_JObj* parent, bool b);

HSD_JObjInfo forceIndirectJObj = { forceIndirectJObjInfoInit };
HSD_MObjInfo forceIndirectMObj = { forceIndirectMObjInfoInit };
HSD_DObjInfo forceIndirectDObj = { forceIndirectDObjInfoInit };
HSD_PObjInfo forceIndirectPObj = { forceIndirectPObjInfoInit };

void forceIndirectJObjDisp(HSD_JObj* jobj, Mtx vmtx, Mtx pmtx, u32 trsp_mask, u32 rendermode)
{
    hsdJObj.disp(jobj, vmtx, pmtx, trsp_mask, rendermode);
}

void forceIndirectJObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&forceIndirectJObj), HSD_CLASS_INFO(&hsdJObj), "force_indirect_class_library", "force_indirect_mobj", sizeof(HSD_JObjInfo), sizeof(HSD_JObj));
    forceIndirectJObj.disp = forceIndirectJObjDisp;
}

void forceIndirectDObjDisp(HSD_DObj* dobj, Mtx vmtx, Mtx pmtx, u32 rendermode) {
    u32 i;
    hsdDObj.disp(dobj, vmtx, pmtx, rendermode);
    for (i = 0; i < GX_MAX_TEVSTAGE; i++) {
        GXSetTevDirect(i);
    }
    GXSetNumIndStages(0);
    HSD_StateInvalidate(-1);
}

void forceIndirectDObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&forceIndirectDObj), HSD_CLASS_INFO(&hsdDObj), "force_indirect_class_library", "force_indirect_dobj", sizeof(HSD_DObjInfo), sizeof(HSD_DObj));
    forceIndirectDObj.disp = forceIndirectDObjDisp;
}

static u32 id1[4] = { GX_KCOLOR0, GX_KCOLOR1, GX_KCOLOR2, GX_KCOLOR3 };
static u32 id2[3] = { GX_TEVREG0, GX_TEVREG1, GX_TEVREG2 };
#define clist (&texp->cnst)
void forceIndirectSetTevConstants(HSD_TExp* texp)
{
    u32 changed = 0;
    GXColor reg[8];
    s32 i;

    while (clist != NULL) {
        if (clist->type != HSD_TE_CNST) {
            __assert("fl_indirectload.cpp", 0x5D, "clist->type == HSD_TE_CNST");
        }
        if (clist->reg < 8) {
            changed |= (1 << clist->reg);
            if (clist->comp == HSD_TE_RGB) {
                switch (clist->ctype) {
                case HSD_TE_U8: {
                    GXColor col = *static_cast<GXColor*>(clist->val);
                    col.a = reg[clist->reg].a;
                    reg[clist->reg] = col;
                    break;
                }
                case HSD_TE_U32: {
                    u32* ptr = static_cast<u32*>(clist->val);
                    reg[clist->reg].r = ptr[0] < 0x100 ? ptr[0] : 0xFF;
                    reg[clist->reg].g = ptr[1] < 0x100 ? ptr[1] : 0xFF;
                    reg[clist->reg].b = ptr[2] < 0x100 ? ptr[2] : 0xFF;
                    break;
                }
                default: {
                    s32 r;
                    s32 g;
                    s32 b;
                    switch (clist->ctype) {
                    case HSD_TE_U16: {
                        u16* ptr = static_cast<u16*>(clist->val);
                        r = ptr[0];
                        g = ptr[1];
                        b = ptr[2];
                        break;
                    }
                    case HSD_TE_F32: {
                        f32* ptr = static_cast<f32*>(clist->val);
                        r = 255.0f * ptr[0];
                        g = 255.0f * ptr[1];
                        b = 255.0f * ptr[2];
                        break;
                    }
                    default: {
                        f64* ptr = static_cast<f64*>(clist->val);
                        r = 255.0 * ptr[0];
                        g = 255.0 * ptr[1];
                        b = 255.0 * ptr[2];
                        break;
                    }
                    }
                    reg[clist->reg].r = r > 0xFF ? 0xFF : r < 0 ? 0 : r;
                    reg[clist->reg].g = g > 0xFF ? 0xFF : g < 0 ? 0 : g;
                    reg[clist->reg].b = b > 0xFF ? 0xFF : b < 0 ? 0 : b;
                }
                }
            } else {
                u8 val;
                switch (clist->ctype) {
                case HSD_TE_U8:
                    val = *static_cast<u8*>(clist->val);
                    break;
                case HSD_TE_U16: {
                    s32 x = *static_cast<u16*>(clist->val);
                    val = x > 0xFF ? 0xFF : x < 0 ? 0 : x;
                    break;
                }
                case HSD_TE_U32: {
                    s32 x = *static_cast<u32*>(clist->val);
                    val = x > 0xFF ? 0xFF : x < 0 ? 0 : x;
                    break;
                }
                case HSD_TE_F32: {
                    s32 x = 255.0f * *static_cast<f32*>(clist->val);
                    val = x > 0xFF ? 0xFF : x < 0 ? 0 : x;
                    break;
                }
                default: {
                    s32 x = 255.0 * *static_cast<f64*>(clist->val);
                    val = x > 0xFF ? 0xFF : x < 0 ? 0 : x;
                    break;
                }
                }
                if (clist->reg < 4) {
                    switch (clist->idx) {
                    case 0:
                        reg[clist->reg].r = val;
                        break;
                    case 1:
                        reg[clist->reg].g = val;
                        break;
                    case 2:
                        reg[clist->reg].b = val;
                        break;
                    default:
                        reg[clist->reg].a = val;
                        break;
                    }
                } else if (clist->idx == 3) {
                    reg[clist->reg].a = val;
                } else {
                    reg[clist->reg].b = reg[clist->reg].g = reg[clist->reg].r = val;
                }
            }
        }
        texp = clist->next;
    }
    if (changed != 0) {
        GXPixModeSync();
        for (i = 0; i < 4; i++) {
            if (changed & (1 << i)) {
                GXSetTevKColor(id1[i], reg[i]);
            }
        }
        for (i = 4; i < 7; i++) {
            if (changed & (1 << i)) {
                GXSetTevColor(id2[i - 4], reg[i]);
            }
        }
        HSD_StateInvalidate(0x10);
        GXPixModeSync();
    }
}

void forceIndirectMObjSetup(HSD_MObj* mobj, u32 rendermode)
{
    HSD_TObj* tobj;
    HSD_TExpTevDesc* td;
    u32 max = 0;
    u32 n;
    f32 mtx[2][3];

    HSD_StateInitTev();
    rendermode = mobj->rendermode;
    HSD_SetMaterialColor(mobj->mat->ambient, mobj->mat->diffuse, mobj->mat->specular, mobj->mat->alpha);
    if (rendermode & 8) {
        HSD_SetMaterialShininess(mobj->mat->shininess);
    }
    tobj = mobj->tobj;
    HSD_TObjSetup(tobj);
    HSD_TObjSetupTextureCoordGen(tobj);
    for (td = mobj->tevdesc; td != NULL; td = (HSD_TExpTevDesc*)td->desc.next) {
        n = fn_TevStageToIndex(td->desc.stage);
        if (max < n) {
            max = n;
        }
    }
    if (max < 1 || tobj == NULL) {
        HSD_TExpSetupTev(mobj->tevdesc, mobj->texp);
    } else {
        forceIndirectSetTevConstants(mobj->texp);
        for (td = mobj->tevdesc; td != NULL; td = (HSD_TExpTevDesc*)td->desc.next) {
            if (td->tobj != NULL) {
                td->desc.map = static_cast<GXTexMapID>(td->tobj->id);
                td->desc.coord = static_cast<GXTexCoordID>(td->tobj->coord);
            }
            if ((s32)td->desc.stage == TevIndex2Stage[max]) {
                mtx[0][0] = 0.5f;
                mtx[0][1] = 0.0f;
                mtx[0][2] = 1.0f;
                mtx[1][0] = 0.0f;
                mtx[1][1] = 0.5f;
                mtx[1][2] = 1.0f;
                GXSetNumIndStages(1);
                GXSetIndTexOrder(GX_INDTEXSTAGE0, td->desc.coord, td->desc.map);
                GXSetIndTexMtx(GX_ITM_0, mtx, 1);
                GXSetTevIndirect(TevIndex2Stage[max - 1], GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_STU, GX_ITM_0, GX_ITW_256, GX_ITW_256, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
            } else {
                HSD_StateAssignTev();
                HSD_SetupTevStage(&td->desc);
                if ((s32)td->desc.stage == TevIndex2Stage[max - 1]) {
                    GXSetTevColorOp(td->desc.stage, td->desc.u.tevconf.clr_op, td->desc.u.tevconf.clr_bias, td->desc.u.tevconf.clr_scale, td->desc.u.tevconf.clr_clamp, GX_TEVPREV);
                    GXSetTevAlphaOp(td->desc.stage, td->desc.u.tevconf.alpha_op, td->desc.u.tevconf.alpha_bias, td->desc.u.tevconf.alpha_scale, td->desc.u.tevconf.alpha_clamp, GX_TEVPREV);
                }
            }
        }
    }
    HSD_SetupRenderModeWithCustomPE(rendermode, mobj->pe);
}

void forceIndirectMObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&forceIndirectMObj), HSD_CLASS_INFO(&hsdMObj), "force_indirect_class_library", "force_indirect_mobj", sizeof(HSD_MObjInfo), sizeof(HSD_MObj));
    forceIndirectMObj.setup = forceIndirectMObjSetup;
}

int forceIndirectPObjLoad(HSD_PObj* pobj, HSD_PObjDesc* desc) {
    s32 pn;
    u8* dl;
    u8* dst;
    HSD_VtxDescList* v;
    s32 r;
    s32 stride;
    s32 i;
    s32 len;
    u8* src;
    s32 j;
    s32 n;
    s32 a;
    s32 tex;

    r = hsdPObj.load(pobj, desc);
    if (r != 0) {
        return r;
    }
    if (!(HSD_PObjGetFlags(pobj) & 0x2000)) {
        return 0;
    }
    stride = 0;
    pn = -1;
    tex = -1;
    for (v = pobj->verts; v != NULL && (a = v->attr) != GX_VA_NULL; v++) {
        switch (a) {
        case GX_VA_TEX0MTXIDX: case GX_VA_TEX1MTXIDX: case GX_VA_TEX2MTXIDX: case GX_VA_TEX3MTXIDX:
        case GX_VA_TEX4MTXIDX: case GX_VA_TEX5MTXIDX: case GX_VA_TEX6MTXIDX: case GX_VA_TEX7MTXIDX:
            tex = stride++;
            break;
        case GX_VA_PNMTXIDX:
            pn = stride++;
            break;
        case GX_VA_POS: case GX_VA_NRM:
        case GX_VA_TEX0: case GX_VA_TEX1: case GX_VA_TEX2: case GX_VA_TEX3:
        case GX_VA_TEX4: case GX_VA_TEX5: case GX_VA_TEX6: case GX_VA_TEX7:
            if (v->attr_type == GX_INDEX16) {
                stride += 2;
            } else {
                stride += 1;
            }
            break;
        case GX_VA_CLR0: case GX_VA_CLR1:
            switch (v->attr_type) {
            case GX_INDEX16:
                stride += 2;
                break;
            case GX_INDEX8:
                stride += 1;
                break;
            default:
                switch (v->comp_type) {
                case GX_RGB565: case GX_RGBA4:
                    stride += 2;
                    break;
                case GX_RGB8: case GX_RGBA6:
                    stride += 3;
                    break;
                case GX_RGBX8:
                    stride += 4;
                    break;
                }
                break;
            }
            break;
        }
    }
    if (pn == -1 || tex == -1) {
        return 0;
    }
    dl = pobj->display;
    i = 0;
    src = dl + pn;
    dst = dl + tex;
    len = pobj->n_display << 5;
    while (i < len) {
        u8* p;
        if (!(dl[i++] & 0xF8)) {
            break;
        }
        p = dl + i;
        i += 2;
        n = (p[0] << 8) | p[1];
        for (j = 0; j < n; j++) {
            dl[tex + i] = dl[pn + i];
            i += stride;
        }
    }
    DCFlushRange(dl, len);
    return 0;
}

void forceIndirectPObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&forceIndirectPObj), HSD_CLASS_INFO(&hsdPObj), "force_indirect_class_library", "force_indirect_pobj", sizeof(HSD_PObjInfo), sizeof(HSD_PObj));
    forceIndirectPObj.load = forceIndirectPObjLoad;
}

static bool var_FL_ForceIndirectClassSet;
s32 FL_JObjLoadIndirect(HSD_JObj* jobj, HSD_Joint* joint, HSD_JObj* parent, bool a, bool b)
{
    HSD_SList* sl;
    if (!(joint->flags & JOBJ_INSTANCE)) {
        bool c;
        if (a || b) {
            c = true;
        } else {
            c = false;
        }
        jobj->child = FL_LoadJointIndirectSub(joint->child, jobj, c);
    }
    jobj->next = FL_LoadJointIndirectSub(joint->next, parent, b);
    jobj->parent = parent;
    jobj->flags |= joint->flags;
    if ((jobj->flags >> 14) & 1) {
        jobj->u.spline = joint->u.spline;
    } else if (jobj->flags & JOBJ_PTCL) {
        jobj->u.ptcl = joint->u.ptcl;
        sl = joint->u.ptcl;
        while (sl != NULL) {
            sl->data = (void*) ((u32) sl->data | 0x80000000);
            sl = sl->next;
        }
    } else {
        if (a || b) {
            if (!var_FL_ForceIndirectClassSet) {
                HSD_DObjSetDefaultClass(HSD_CLASS_INFO(&forceIndirectDObj));
                HSD_MObjSetDefaultClass(HSD_CLASS_INFO(&forceIndirectMObj));
                var_FL_ForceIndirectClassSet = true;
            }
        } else if (var_FL_ForceIndirectClassSet) {
            HSD_DObjSetDefaultClass(0);
            HSD_MObjSetDefaultClass(0);
            var_FL_ForceIndirectClassSet = false;
        }
        jobj->u.dobj = HSD_DObjLoadDesc(joint->u.dobjdesc);
    }
    jobj->robj = HSD_RObjLoadDesc(joint->robjdesc);
    jobj->rotate.x = joint->rotation.x;
    jobj->rotate.y = joint->rotation.y;
    jobj->rotate.z = joint->rotation.z;
    jobj->scale.x = joint->scale.x;
    jobj->scale.y = joint->scale.y;
    jobj->scale.z = joint->scale.z;
    jobj->translate.x = joint->position.x;
    jobj->translate.y = joint->position.y;
    jobj->translate.z = joint->position.z;
    PSMTXIdentity(jobj->mtx);
    jobj->scl = 0;
    if (joint->mtx != NULL) {
        jobj->envelopemtx = static_cast<MtxPtr>(HSD_MtxAlloc());
        memcpy(jobj->envelopemtx, joint->mtx, 0x30);
    }
    HSD_IDInsertToTable(0, (u32) joint, jobj);
    jobj->id = (u32) joint;
    return 0;
}

/* the name in the word in front of the desc, "" for none */
static inline char* getName(HSD_Joint* d)
{
    char* n = ((char**)d)[-1];
    return n != NULL ? n : "";
}
HSD_JObj* FL_LoadJointIndirectSub(HSD_Joint* desc, HSD_JObj* parent, bool b)
{
    HSD_JObj* jobj;
    bool n;
    HSD_ClassInfo* info;
    if (desc == NULL) {
        return 0;
    }
    n = FL_GlobMatch("*INDIRECT*", getName(desc));
    if (desc->class_name == NULL || (info = hsdSearchClassInfo(desc->class_name)) == NULL) {
        jobj = HSD_JObjAlloc();
    } else {
        jobj = static_cast<HSD_JObj*>(hsdNew(info));
        if (jobj == NULL) {
            __assert("fl_indirectload.cpp", 0x26b, "jobj");
        }
    }
    FL_JObjLoadIndirect(jobj, desc, parent, n, b);
    return jobj;
}

HSD_JObj* FL_LoadJointIndirect(HSD_Joint* desc)
{
    bool b;
    bool n;
    HSD_JObj* jobj;
    HSD_ClassInfo* info;
    var_FL_ForceIndirectClassSet = false;
    b = FL_GlobMatch("*INDIRECT*", getName(desc)) != 0;
    if (desc == NULL) {
        jobj = 0;
    } else {
        n = FL_GlobMatch("*INDIRECT*", getName(desc));
        if (desc->class_name == NULL || (info = hsdSearchClassInfo(desc->class_name)) == NULL) {
            jobj = HSD_JObjAlloc();
        } else {
            jobj = static_cast<HSD_JObj*>(hsdNew(info));
            if (jobj == NULL) {
                __assert("fl_indirectload.cpp", 0x26b, "jobj");
            }
        }
        FL_JObjLoadIndirect(jobj, desc, 0, n, b);
    }
    HSD_JObjResolveRefsAll(jobj, desc);
    HSD_DObjSetDefaultClass(0);
    HSD_MObjSetDefaultClass(0);
    return jobj;
}
}

extern "C" {
int TevStageToIndex[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

/* only fl_indirectload.cpp calls it */
s32 fn_TevStageToIndex(s32 i) {
    return TevStageToIndex[i];
}
}
