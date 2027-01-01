/* item objects */
#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/itdata.h"
#include "game/itwork.h"
#include "sysdolphin/baselib/objalloc.h"
#include "msl/string.h"
#include "game/flagbits.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbnet.h"
#include "game/gmglobal.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/hitcoll.h"
#include "game/itmap.h"
#include "game/clobject.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/iflib.h"
#include "game/gmmain.h"
#include "game/itcommonstate.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/state.h"
#include "game/lbdebug.h"
#include "game/cmlib.h"
#include "game/lbairride.h"

/* the last kind of each kind group (Item_GetKindGroup) */
s32 var_itKindGroupEnds[25] = {
    2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 26, 27, 38, 50, 54, 57, 60, 68,
};

s32 Item_GetWorldNum(s32 num) {
    s32 count;
    s32 n;
    HSD_GObj* p;

    if (DbLevel >= 3) {
        p = HSD_GObjPLinkHead[13];
        count = 0;
        while (p != NULL) {
            p = p->next;
            count++;
        }
        n = itdataManager->count;
        if (count != n) {
            OSReport("*** Error : Item World Num is Deffarent!(%d : %d)\n", count, n);
            __assert("item.c", 0x6b, "0");
        }
    }
    return itdataManager->count;
}

s32 Item_GetSpawnedItemTotal(s32 unused)
{
    return itdataManager->total;
}

void Item_RegisterPickupItemGobj(ItWork* p) {
    ItPickupList* e = &itdataManager->pickup[p->attach_ply];
    ItPickupSlot* n = e->free;
    ItPickupSlot* q;
    if (n == NULL) {
        ItPickupSlot* t = e->next_reuse;
        n = t;
        if (t == NULL) {
            n = e->used;
        }
        if (n->gobj != NULL) {
            Item_Destroy(n->gobj);
            e->count--;
        }
        e->next_reuse = n->next;
    } else {
        e->free = n->next;
        if (n->prev != NULL) {
            n->prev->next = n->next;
        }
        if (n->next != NULL) {
            n->next->prev = n->prev;
        }
        if (e->used != NULL) {
            for (q = e->used; q->next != NULL; q = q->next) {
            }
            q->next = n;
            n->prev = q;
        } else {
            e->used = n;
            n->prev = NULL;
        }
        n->next = NULL;
        e->next_reuse = NULL;
    }
    e->count++;
    e->reg_count++;
    if (e->reg_count >= 4) {
        e->reg_count = 4;
    }
    n->gobj = p->gobj;
}

void Item_UnregisterPickupItemGobj(ItWork* p) {
    ItPickupList* e = &itdataManager->pickup[p->attach_ply];
    ItPickupSlot* q;
    s32 found;
    if (e->count == 1) {
        e->slots[0].prev = NULL;
        e->slots[0].next = &e->slots[1];
        e->slots[1].prev = &e->slots[0];
        e->slots[1].next = &e->slots[2];
        e->slots[2].prev = &e->slots[1];
        e->slots[2].next = &e->slots[3];
        e->slots[3].prev = &e->slots[2];
        e->slots[3].next = NULL;
        e->free = &e->slots[0];
        e->used = NULL;
        e->count = 0;
        e->reg_count = 0;
        e->next_reuse = 0;
    } else {
        found = 0;
        for (q = e->used; q != NULL; q = q->next) {
            if (q->gobj == p->gobj) {
                q->gobj = NULL;
                found = 1;
                break;
            }
        }
        if (found == 0) {
            OSReport("**** Error : PickUp Item GObj Not Found!\n");
            __assert("item.c", 0x13E, "0");
        }
        e->count--;
    }
}

f32 Item_GetPickupSlotOffset(ItWork* p)
{
    ItPickupList* e = &itdataManager->pickup[p->attach_ply];
    ItPickupSlot* q = e->used;
    s32 i;
    s32 found;

    for (i = 0; i < 4; i++) {
        if (q->gobj == p->gobj) {
            found = 1;
            break;
        }
        q = q->next;
    }
    if (found == 0 || e->reg_count == 0) {
        return 0.0f;
    }
    return ((f32*)&itCommonParam->pickup_slot_offset[e->reg_count - 1])[i];
}

/* The item allocators: the manager, the ItWork records, three small pools and the per-kind work pool */
ItDataManager* itdataManager;
ItCommonParam* itCommonParam;
HSD_ObjAllocData item_manager_alloc_data;
HSD_ObjAllocData item_alloc_data;
HSD_ObjAllocData item_joint_alloc_data;
HSD_ObjAllocData item_dobj_alloc_data;
HSD_ObjAllocData item_tobj_alloc_data;
HSD_ObjAllocData item_kind_work_alloc_data;

/* Every pickup list starts as the chain slot 0 <-> 1 <-> 2 <-> 3 on the free side, nothing in use. */
static inline void itManagerInitPickupLists(void)
{
    s32 i;
    ItPickupList* l;
    ItPickupSlot* n1;
    ItPickupSlot* n3;
    ItPickupSlot* n2;

    for (i = 0; i < 5; i++) {
        l = &itdataManager->pickup[i];
        n1 = &l->slots[1];
        n3 = &l->slots[3];
        n2 = &l->slots[2];
        l->slots[0].prev = NULL;
        l->slots[0].next = n1;
        l->slots[1].prev = &l->slots[0];
        l->slots[1].next = n2;
        l->slots[2].prev = n1;
        l->slots[2].next = n3;
        n3->prev = n2;
        n3->next = NULL;
        l->free = &l->slots[0];
        l->used = NULL;
        l->count = 0;
        l->reg_count = 0;
        l->next_reuse = NULL;
    }
}

/* Sets up the item allocators and the zeroed manager, then runs every item kind's one-time init hook. */
void Item_Setup(void)
{
    s32 i;

    HSD_ObjAllocInit(&item_manager_alloc_data, sizeof(ItDataManager), 4);
    HSD_ObjAllocInit(&item_alloc_data, 0x3A0, 4);
    ParseDatStructure_ItCommon();
    HSD_ObjAllocInit(&item_joint_alloc_data, 0x30, 4);
    HSD_ObjAllocInit(&item_dobj_alloc_data, 0x40, 4);
    HSD_ObjAllocInit(&item_tobj_alloc_data, 0x40, 4);
    Item_InitKindWorkPool();
    itdataManager = HSD_ObjAlloc(&item_manager_alloc_data);
    memset(itdataManager, 0, sizeof(ItDataManager));
    itManagerInitPickupLists();
    for (i = 0; i < 0x45; i++) {
        if (itKindDescTable[i]->init != NULL) {
            itKindDescTable[i]->init();
        }
    }
}

s32 Item_GetKindGroup(s32 x) {
    s32 i;
    s32 result = -1;
    for (i = 0; i < 25; i++) {
        if (x <= var_itKindGroupEnds[i]) {
            result = i;
            break;
        }
    }
    return result;
}

void Item_InitWork(HSD_GObj* gobj, ItemSpawn* in) {
    ItWork* p = gobj->user_data;
    p->owner = in->owner;
    memset(p->spawned, 0, 0x10);
    p->kind = in->kind;
    p->spawn_tag = in->spawn_tag;
    p->kind_group = Item_GetKindGroup(p->kind);
    p->base_scale = in->scale * itCommonParam->scale;
    if ((s32)lbNetIsLinked() == 0 && gmGetHumanPlayerNum() > 2) {
        p->base_scale = p->base_scale * itCommonParam->scale_4p;
    }
    p->gobj = gobj;
    p->data = itdata_GetKindDataEntry(in->kind);
    Item_InitParam(gobj);
    p->gene_group = in->gene_group;
    p->drop_tier = in->drop_tier;
    p->common_num = 3;
    p->states_common = itCommon_StateTable;
    p->states_kind = itKindDescTable[p->kind]->states;
    p->pos = in->pos;
    p->prev_pos = p->pos;
    CityItem_InitForwardAndUp(p, &in->forward, &in->up);
    p->is_airborne = in->is_airborne;
    fn_Item_SetMotionStateMode(gobj, 1);
    p->root_offset.x = p->root_offset.y = p->root_offset.z = 0.0f;
    p->local_move.x = p->local_move.y = p->local_move.z = 0.0f;
    p->spawn_ray = -1;
    p->land_pos.x = p->land_pos.y = p->land_pos.z = 0.0f;
    p->b01 = 0;
    p->coll_mode = 0;
    p->despawn_paused = 0;
    p->damage = 0;
    p->attacker_ply = 5;
    p->var_frame_damage = 0;
    p->b20 = 0;
    p->b06 = 0;
    p->spawn_point = in->spawn_point;
    p->spawn_point_kind = in->spawn_point_kind;
    p->exist_index = in->exist_index;
    p->lifetime = in->lifetime;
    p->var_bumpable = 0;
    p->trigger_off = 0;
    p->var_no_pickup = 0;
    p->respawn_waiting = 0;
    p->respawn_timer = -1;
    p->var_bounce_straight = 0;
    p->shadow_gobj = 0;
    p->no_shadow = 0;
    p->shadow_update = 1;
    p->city_spawned = 0;
    p->audio_emitter = 0;
    p->audio_track = 0;
    p->vanish_on_pickup = 0;
    p->var_keep_coll = in->var_keep_coll;
    p->flags = in->flags;
    p->model_hidden = 0;
    p->dbg_draw_u8 = 0;
    p->draw_switch.model = 1;
    p->damage_frame = 0.0f;
    p->attach_anim = -1;
    p->in_view = 1;
    p->bounce_num = 0;
}

void Item_LoadModel(HSD_GObj* gobj) {
    ItWork* ip = gobj->user_data;
    HSD_JObj* j;
    ip->joint_desc = ip->data->model->joint;
    j = HSD_JObjLoadJoint(ip->joint_desc);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, j);
}

void Item_ResetItemMotionState(ItWork* p) {
    p->scale = p->base_scale;
    p->anim_rate = 1.0f;
    p->coll_desc_dirty = 0;
    p->anim_frame = 0.0f;
    p->anim_frame_ofs = 0.0f;
    p->anim_rate = 1.0f;
    p->script_signals.word = 0;
    p->script_timer = 0.0f;
    p->pos_delta.z = 0.0f;
    p->pos_delta.y = 0.0f;
    p->pos_delta.x = 0.0f;
}

HSD_GObj *Item_Create(ItemSpawn *desc)
{
  s32 pt = -1;
  HSD_GObj *gobj;
  ItWork* data;
  ItWork* io;
  Vec3 hit;
  Vec3 pos;
  Vec3 dir;
  ItWorkFn cb;
  s32 kind;
  f32 neg;
  if (DbLevel >= 3)
  {
    s32 n = 0;
    HSD_GObj *p = HSD_GObjPLinkHead[0xD];
    while (p != ((void *) 0))
    {
      p = p->next;
      n++;
    }

    if (n != itdataManager->count)
    {
      OSReport("*** Error : Item World Num is Deffarent!(%d : %d)\n", n, itdataManager->count);
      __assert("item.c", 0x6B, "0");
    }
  }
  if (itdataManager->count > 100)
  {
    if (DbLevel >= 3)
    {
      OSReport("Warning : Item num over. Can not Request!\n");
    }
    return (void *) 0;
  }
  if (((kind = desc->kind) == (-1)) || (kind >= 0x45))
  {
    OSReport("**** Item kind is irregul!\n", kind);
    __assert("item.c", 0x24E, "0");
  }
  if (desc->is_airborne != (-1))
  {
    itGetGravity(&desc->pos, &pos);
    neg = -1.0f;
    dir.x = pos.x * neg;
    dir.y = pos.y * neg;
    dir.z = pos.z * neg;
    pt = Item_Raycast(&desc->pos, &dir, &hit, 10, 100.0f);
    if ((Item_IsFaceIdInvalid(pt) == 1) && (desc->coll_kind == 3))
    {
      return (void *) 0;
    }
  }
  gobj = GObj_Create(0x16, 0xD, 0);
  GObj_SetupGXLink(gobj, Item_GX, 10, 1);
  data = HSD_ObjAlloc(&item_alloc_data);
  memset(data, 0, 0x3A0);
  GObj_InitUserData(gobj, 0x16, Item_FreeItemUserdata, data);
  Item_AllocKindWork(gobj);
  Item_InitWork(gobj, desc);
  Item_InitParam(gobj);
  io = gobj->user_data;
  io->joint_desc = io->data->model->joint;
  GObj_AddObject(gobj, HSD_GObj_JObjKind, HSD_JObjLoadJoint(io->joint_desc));
  Item_AllocModelLists(data);
  itparts_CollectModelPartTables(gobj);
  Item_InitDisplayGroups(gobj);
  Item_AllocEfGroups(gobj);
  CityItem_AllocCollData(data, desc->coll_kind);
  CityItem_InitCollData(data);
  cb = itKindDescTable[data->kind]->create;
  if (cb != ((void *) 0))
  {
    cb(gobj);
  }
  CityItem_InitHurtData(data);
  Item_InitAudio(data);
  HSD_GObj_SetupProc(gobj, fn_Item_ProcUpdateLifetimeAndCollision, 0);
  HSD_GObj_SetupProc(gobj, Item_AnimThink, 1);
  HSD_GObj_SetupProc(gobj, Item_PhysicsThink, 4);
  HSD_GObj_SetupProc(gobj, Item_EnvColl, 5);
  HSD_GObj_SetupProc(gobj, Item_PostColl, 6);
  HSD_GObj_SetupProc(gobj, Item_TriggerThink, 7);
  HSD_GObj_SetupProc(gobj, fn_Item_AttackThink, 8);
  HSD_GObj_SetupProc(gobj, Item_UpdateHitColl, 9);
  HSD_GObj_SetupProc(gobj, Item_DmgApply, 10);
  HSD_GObj_SetupProc(gobj, Item_LifetimeThink, 0x15);
  itUpdateGravity(data);
  if (desc->is_airborne != (-1))
  {
    data->spawn_ray = pt;
    data->land_pos = hit;
    if ((desc->is_airborne == 0) && (Item_IsFaceIdInvalid(pt) == 0))
    {
      CityItem_FindGroundBelow(data, 1, 0.0f);
    }
  }
  io = gobj->user_data;
  ((ItWork*) gobj->user_data)->scale = io->base_scale;
  io->anim_rate = 1.0f;
  io->coll_desc_dirty = 0;
  io->anim_frame = 0.0f;
  io->anim_frame_ofs = 0.0f;
  io->anim_rate = 1.0f;
  io->script_signals.word = 0;
  io->script_timer = 0.0f;
  io->pos_delta.z = 0.0f;
  io->pos_delta.y = 0.0f;
  io->pos_delta.x = 0.0f;
  CityItem_UpdatePosition(io);
  Item_ReloadParam(gobj);
  Item_ClearMotionAccelAndVelocity(io);
  clobject_ResetHandle(io->coll, 0, io->scale, 2, 0);
  Item_ResetFrameCommandCursor(io);
  HurtData_BeginIntangibility(io->coll);
  Item_InitTrigger(io);
  if (desc->coll_kind == 3)
  {
    itSetBounceStraight(data);
  }
  cb = itKindDescTable[data->kind]->postcreate;
  if (cb != ((void *) 0))
  {
    cb(gobj);
  }
  Item_UpdateProxAudio(data);
  CityItem_CreateSimpleShadowGObj(data);
  itdataManager->count++;
  itdataManager->total++;
  return gobj;
}

void Item_Destroy(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    ItWork* o;
    s32 i;
    if (p == NULL) {
        OSReport("===== Not Found Item_Struct!! =====\n");
        __assert("item.c", 0x2D9, "0");
    }
    if (Item_IsLiveGObj(p->owner) == 1) {
        o = p->owner->user_data;
        for (i = 0; i < 4; i++) {
            if (o->spawned[i] == gobj) {
                o->spawned[i] = NULL;
            }
        }
    }
    fn_Game_DestroyBoxCt(gobj);
    HSD_GObjFree(gobj);
    itdataManager->count--;
}

void Item_ActionStateChange(HSD_GObj* gobj, s32 idx, u32 flags, f32 f1, f32 f2, f32 f3) {
    HSD_JObj* jobj;
    ItWork* p;
    ItStateDesc* st;
    HitObject* h;
    p = gobj->user_data;
    jobj = gobj->hsd_obj;
    p->state = idx;
    CityItem_UpdatePosition(p);
    clobject_DisableAllHitSlots(p->coll);
    if (p->coll_desc_dirty) {
        Item_RefreshCollisionSegments(p);
    }
    if (!(flags & 2)) {
        h = p->coll;
        if (h->base_state != 0) {
            h->base_state = 0;
        }
        clobject_ResetSegmentsState(p->coll);
    }
    p->trigger_off = 0;
    if (idx >= p->common_num) {
        st = p->states_kind + (idx - p->common_num);
    } else {
        st = p->states_common + idx;
    }
    if (!(flags & 8)) {
        p->anim = st->anim;
        if (p->anim != -1) {
            p->anim_row = &p->data->anims[p->anim];
            if (p->anim_row != NULL) {
                Item_BindJobjAnimation(gobj, f1, f2);
                itanim_AdvanceJobjAnimationFrame(p);
                if (!(flags & 1)) {
                    Item_SetFrameCommandStream(p, p->anim_row->cmds);
                    Item_RunFrameCommands(gobj);
                }
                if (p->anim_row->root_motion) {
                    p->local_move.x = p->local_move.y = p->local_move.z = 0.0f;
                    p->prev_root_offset = p->root_offset;
                }
            }
        } else {
            p->anim_row = NULL;
            if (flags != 0) {
                HSD_JObjReqAnimAllByFlags(jobj, 0x15, f1);
                HSD_JObjAnimAll(jobj);
            }
            itanim_RemoveJobjAnim(gobj);
            Item_ResetFrameCommandCursor(p);
        }
    }
    p->cb.anim = st->cb.anim;
    p->cb.phys = st->cb.phys;
    p->cb.coll = st->cb.coll;
    p->cb.postcoll = st->cb.postcoll;
    p->trigger_cb = NULL;
}

void fn_Item_ProcUpdateLifetimeAndCollision(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    if (!p->var_no_pickup && p->respawn_waiting == 1 && p->respawn_timer != -1) {
        p->respawn_timer = p->respawn_timer - 1;
        if (p->respawn_timer == 0) {
            Item_ClearPickupWait(gobj);
        }
    }
    clobject_ClearDamage(p->coll);
    if (itIsEventActive(4) == 0 && p->flags != 0) {
        p->flags = 0;
    }
}

void Item_AnimThink(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    ItWorkFn f;
    HurtData_TickTimers(p->coll);
    Item_UpdateAnim(p);
    f = p->cb.anim;
    if (f != NULL) {
        f(gobj);
    }
}

void Item_PhysicsThink(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    ItWorkFn f = p->cb.phys;
    if (f != NULL) {
        f(gobj);
    }
    p->vel.x = p->vel.x + p->accel.x;
    p->vel.y = p->vel.y + p->accel.y;
    p->vel.z = p->vel.z + p->accel.z;
    p->pos.x = p->pos.x + p->vel.x;
    p->pos.y = p->pos.y + p->vel.y;
    p->pos.z = p->pos.z + p->vel.z;
}

void Item_EnvColl(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    ItWorkFn f = p->cb.coll;
    if (f != NULL) {
        f(gobj);
    }
}

void Item_PostColl(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    ItWorkFn f = p->cb.postcoll;
    if (f != NULL) {
        f(gobj);
    }
    CityItem_UpdatePosition(p);
}

void Item_TriggerThink(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    ItWorkFn f = p->trigger_cb;
    if (f != NULL) {
        f(gobj);
    }
    clobject_Update(p->coll, NULL, p->scale, 2, NULL);
    Item_UpdateTrigger(p);
    Item_UpdateProxAudio(p);
}

void fn_Item_AttackThink(HSD_GObj* gobj)
{
}

void Item_UpdateHitColl(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    if (p->kind_group == 0) {
        HitColl_Init(p->coll);
        Box_CheckRiderCollision(p);
        Box_CheckMachineCollision(p);
        Box_CheckProjectileCollision(p);
        Box_CheckEventActorCollision(p);
        HitColl_ActOnCollision(p->coll);
        Item_UpdateAttackerPly(p);
    }
}

void Item_DmgApply(HSD_GObj* gobj) {
    HitDamage* v;
    HitObject* h;
    ItWork* p;
    f32 a;
    f32 b;
    void (*f)(HSD_GObj*, HitDamage*);
    p = gobj->user_data;
    h = p->coll;
    v = &h->damage;
    a = v->amount;
    b = v->taken;
    if (a) {
        Item_AddDamage(p, b);
        HurtData_UpdateIntangibility(p->coll, itCommonParam->hurt_intangibility);
        f = p->damage_cb;
        if (f != NULL) {
            f(gobj, v);
        }
    }
    if (!a && b) {
        Item_AddDamage(p, b);
    }
    p->var_frame_damage = 0;
}

void Item_LifetimeThink(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    Vec3 v;
    p->pos_delta.x = p->pos.x - p->prev_pos.x;
    p->pos_delta.y = p->pos.y - p->prev_pos.y;
    p->pos_delta.z = p->pos.z - p->prev_pos.z;
    p->prev_pos = p->pos;
    CityItem_UpdateShadowSizeAndVis(p);
    if (!p->despawn_paused && p->state != 0) {
        if (p->lifetime > 0) {
            p->lifetime = p->lifetime - 1;
        }
        if (p->lifetime == 0) {
            itExpire_Enter(gobj);
        }
    }
    if (Item_IsOutOfBounds(p) != 0) {
        Item_Destroy(gobj);
    }
    if (DbLevel >= 3) {
        fn_Item_GetPrimaryJobjPosition(gobj, &v);
        if (0.0f == v.x && 0.0f == v.z) {
            OSReport("*** Error : Why? Item pos is ground center(%d:%d,%d)\n", p->spawn_tag, p->spawn_point, p->spawn_point_kind);
            __assert("item.c", 0x44E, "0");
        }
    }
}

/* Frees an item's user data: shadow, collision handle, effect groups, audio, the kind's own free hook, the city
 * collision data, then the joint / dobj / tobj / kind-work records and the ItWork itself. */
void Item_FreeItemUserdata(void* user_data) {
    ItWork* p = user_data;
    ItWorkFn f;
    Item_FreeShadow(p);
    Item_FreeCollisionHandle(p);
    Item_FreeEfGroups(p->gobj);
    Item_ReleaseAudio(p);
    f = itKindDescTable[p->kind]->free;
    if (f != NULL) {
        f(p->gobj);
    }
    CityItem_FreeCollData(p);
    HSD_ObjFree(&item_joint_alloc_data, p->joints);
    HSD_ObjFree(&item_dobj_alloc_data, p->parts.dobjs);
    HSD_ObjFree(&item_tobj_alloc_data, p->parts.tobjs);
    HSD_ObjFree(&item_kind_work_alloc_data, p->kind_work);
    HSD_ObjFree(&item_alloc_data, p);
}

void Item_GX(HSD_GObj* gobj, u32 pass) {
    ItWork* p = gobj->user_data;
    u32 inv;
    if (pass == 3) {
        p->in_view = Item_IsInView(p, HSD_CObjGetCurrent());
        Item_UpdateSimpleShadowRender(p);
    } else if (p->in_view) {
        inv = 0;
        if (p->draw_switch.model) {
            fn_Item_UpdateOwnerViewMObjFlag(p);
            HSD_GObj_JObjCallback(gobj, pass);
        }
        if (p->draw_switch.hit_coll && Hit_DrawCollision(p->coll, pass) != 0) {
            inv = 1;
        }
        if (p->draw_switch.trigger && !p->trigger_off &&
            Trigger_DrawCollision(&p->hit_trigger, pass, p->scale) != 0) {
            inv = 1;
        }
        if (p->draw_switch.axes && dbItemDrawAxes(gobj, pass) != 0) {
            inv = 1;
        }
        if (p->draw_switch.velocity && dbItemDrawVelocity(gobj, pass) != 0) {
            inv = 1;
        }
        if (inv != 0) {
            HSD_StateInvalidate(-1);
        }
    }
}

void fn_Item_UpdateOwnerViewMObjFlag(ItWork* p) {
    HSD_CObj* cobj;
    s32 n;
    s32 i;
    if (p->state == 2) {
        cobj = HSD_CObjGetCurrent();
        n = camGetCameraMax();
        for (i = 0; i < n; i++) {
            if (camGetCObj(i) == cobj) {
                if (p->attach_ply == i) {
                    JObj_SetAllMOBJFlags(p->gobj->hsd_obj, 0x08000000);
                } else {
                    JObj_ClearAllMOBJFlags(p->gobj->hsd_obj, 0x08000000);
                }
                return;
            }
        }
    }
}
