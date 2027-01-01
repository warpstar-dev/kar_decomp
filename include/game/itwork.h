#ifndef GAME_ITWORK_H
#define GAME_ITWORK_H

/*
 * The item work block: the user data of an item GObj (gobj + 0x2C; GObj class 0x16, user-data kind 0x16),
 * 0x3A0 bytes from the HSD_ObjAlloc pool item_alloc_data, zeroed by Item_Create (item.c) and seeded by
 * Item_InitWork from the spawn description.  The kind's own data (data, itdata_GetKindDataEntry(kind)) is a
 * separate block.
 * field types come from every accessor-macro / raw access in the item units 0x8024E58C..0x80261CE8; names only where the code says what a field is, the rest keep
 * their offset (xNNN).  No per-kind union yet: the tail 0x35C..0x39F has too few users to show one.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/lbcolanim.h"
#include "game/hitcoll.h"

/*
 * item kinds, the index of itKindDescTable / ItWork.kind (0x45 kinds). Words: the debug item page's name table in
 * DbCommon.dat (root "dbLoadCommonData" R15, dbItemPrint prints names[kind]), upper-cased with the
 * label's '_' kept. Order checked against itKindDescTable's shared records: kinds 0..2 share the
 * box record (Box_Blue / Green / Red), 55..57 and 58..60 the Hydra / Dragoon parts records, 61..68 (the *_P kinds)
 * the records of 3, 5, .., 17 (Speed_Up, Max_Speed_Up, .., Weight_Up), and the debug page wraps at 0x44.
 */
typedef enum ItKind {
    It_Kind_None = -1, /* cpdata.c's assert */
    ITKIND_BOX_BLUE = 0x00, /* 0x00 */
    ITKIND_BOX_GREEN,
    ITKIND_BOX_RED,
    ITKIND_SPEED_UP,
    ITKIND_SPEED_DOWN, /* 0x04 */
    ITKIND_MAX_SPEED_UP,
    ITKIND_MAX_SPEED_DOWN,
    ITKIND_ATTACK_UP,
    ITKIND_ATTACK_DOWN, /* 0x08 */
    ITKIND_DEFENSE_UP,
    ITKIND_DEFENSE_DOWN,
    ITKIND_TURN_UP,
    ITKIND_TURN_DOWN, /* 0x0C */
    ITKIND_FLY_UP,
    ITKIND_FLY_DOWN,
    ITKIND_CHARGE_UP,
    ITKIND_CHARGE_DOWN, /* 0x10 */
    ITKIND_WEIGHT_UP,
    ITKIND_WEIGHT_DOWN,
    ITKIND_MAXHP_UP,
    ITKIND_ALL_UP, /* 0x14 */
    ITKIND_SPEED_UP_T,
    ITKIND_SPEED_DOWN_T,
    ITKIND_ATTACK_UP_T,
    ITKIND_DEFENSE_UP_T, /* 0x18 */
    ITKIND_CHARGE_UP_T,
    ITKIND_CHARGE_DOWN_T,
    ITKIND_MUTEKI,
    ITKIND_BOMB_COPY, /* 0x1C */
    ITKIND_FIRE_COPY,
    ITKIND_FREEZE_COPY,
    ITKIND_SLEEP_COPY,
    ITKIND_WHEEL_COPY, /* 0x20 */
    ITKIND_WING_COPY,
    ITKIND_PLASMA_COPY,
    ITKIND_TORNADO_COPY,
    ITKIND_SWORD_COPY, /* 0x24 */
    ITKIND_NEEDLE_COPY,
    ITKIND_MIKE_COPY,
    ITKIND_TOMATO,
    ITKIND_DRINK, /* 0x28 */
    ITKIND_SOFTCREAM,
    ITKIND_ONIGIRI,
    ITKIND_NIKU,
    ITKIND_CURRY, /* 0x2C */
    ITKIND_LAMEN,
    ITKIND_OMURICE,
    ITKIND_HAMBURGER,
    ITKIND_SUSHI, /* 0x30 */
    ITKIND_TENPURA,
    ITKIND_APPLE,
    ITKIND_HANABI,
    ITKIND_MININADO, /* 0x34 */
    ITKIND_TIKUTAKUBOMB,
    ITKIND_GORUSENBON,
    ITKIND_HYDRAPARTS_A,
    ITKIND_HYDRAPARTS_B, /* 0x38 */
    ITKIND_HYDRAPARTS_C,
    ITKIND_DRAGOONPARTS_A,
    ITKIND_DRAGOONPARTS_B,
    ITKIND_DRAGOONPARTS_C, /* 0x3C */
    ITKIND_SPEED_UP_P,
    ITKIND_MAX_SPEED_UP_P,
    ITKIND_ATTACK_UP_P,
    ITKIND_DEFENSE_UP_P, /* 0x40 */
    ITKIND_TURN_UP_P,
    ITKIND_FLY_UP_P,
    ITKIND_CHARGE_UP_P,
    ITKIND_WEIGHT_UP_P, /* 0x44 */
    It_Kind_Terminate /* 0x45; the name from plclearcheckerlib.c's assert */
} ItKind;

/* the item state machine (the EmWork / RdWork pattern). Item_Create registers the item GObj procs Item_AnimThink (1),
 * Item_PhysicsThink (4), Item_EnvColl (5), Item_PostColl (6) and Item_TriggerThink (7); procs 1/4/5/6 call
 * cb.anim/phys/coll/postcoll with the GObj, proc 7 calls trigger_cb. Item_ActionStateChange (enter state idx) copies
 * the four from the state's row and clears trigger_cb. */
struct HSD_GObj;
struct HSD_JObj;
struct HSD_DObj;
struct HitObject; /* game/hitcoll.h */
struct HitDamage;
typedef void (*ItWorkFn)(struct HSD_GObj*);
typedef struct ItStateCallbacks {
    ItWorkFn anim;                      /* 0x0328: Item_AnimThink (proc 1) */
    ItWorkFn phys;                      /* 0x032C: Item_PhysicsThink (proc 4) */
    ItWorkFn coll;                      /* 0x0330: Item_EnvColl (proc 5) */
    ItWorkFn postcoll;                  /* 0x0334: Item_PostColl (proc 6) */
} ItStateCallbacks;
/* a state table row: states_common[state] below common_num, else states_kind[state - common_num] */
typedef struct ItStateDesc {
    s32 anim;                           /* the kind's animation id (-1: none) */
    ItStateCallbacks cb;
} ItStateDesc; /* size 0x14 */

/* one item kind's hooks: itKindDescTable[kind] (0x45 entries; variants share one: kinds 0..2 the boxes, 55..57, 58..60,
 * and 61..68 = the records of kinds 3, 5, .., 17). */
typedef struct ItKindDesc {
    ItStateDesc* states;                /* 0x00: ItWork.states_kind (Item_InitWork) */
    void (*init)(void);                 /* 0x04: run once per kind by Item_Setup (NULL in every kind); WnKindDesc.init */
    ItWorkFn create;                    /* 0x08: Item_Create, after the collision data */
    ItWorkFn copy_attr;                 /* 0x0C: it<Kind>_CopyAttr (Item_InitParam, after attr): copies the kind's params into kind_work; as RdKindDesc.copy_attr */
    ItWorkFn reload_param;              /* 0x10: run by Item_ReloadParam after copy_attr */
    ItWorkFn free;                      /* 0x14: Item_FreeItemUserdata */
    ItWorkFn postcreate;                /* 0x18: the end of Item_Create (most kinds enter state 3 here: it<Kind>Spawn_Enter); WnKindDesc.postcreate */
} ItKindDesc; /* size 0x1C */
/* per item kind (itdata.c) */
extern ItKindDesc* itKindDescTable[0x45];

/* the item spawn description: Item_Create(desc) builds the GObj, Item_InitWork copies it into the ItWork. 0x5C bytes on
 * the spawners' stacks (Item_InitDesc fills it). */
typedef struct ItemSpawn {
    /* 0x00 */ struct HSD_GObj* owner;  /* -> ItWork.owner */
    /* 0x04 */ s32 kind;                /* -> ItWork.kind */
    /* 0x08 */ s32 spawn_tag;           /* -> ItWork.spawn_tag */
    /* 0x0C */ Vec3 pos;                /* -> ItWork.pos, prev_pos */
    /* 0x18 */ Vec3 forward;            /* CityItem_InitForwardAndUp(p, &forward, &up) (hoshi ItemDesc.forward) */
    /* 0x24 */ Vec3 up;                 /* (hoshi up) */
    /* 0x30 */ f32 scale;               /* * the global item scale -> ItWork.base_scale (hoshi scale) */
    /* 0x34 */ s32 exist_index;         /* -> ItWork.exist_index (hoshi exist_index) */
    /* 0x38 */ s32 spawn_point;         /* -> ItWork.spawn_point */
    /* 0x3C */ s32 spawn_point_kind;    /* -> ItWork.spawn_point_kind */
    /* 0x40 */ s32 gene_group;          /* -> ItWork.gene_group */
    /* 0x44 */ s32 drop_tier;           /* -> ItWork.drop_tier */
    /* 0x48 */ s32 lifetime;            /* -> ItWork.lifetime (hoshi lifetime) */
    /* 0x4C */ s32 coll_kind;           /* CityItem_AllocCollData(o, coll_kind) -> ItWork.coll_mode (hoshi coll_kind) */
    /* 0x50 */ s32 is_airborne;         /* -> ItWork.is_airborne (hoshi is_airborne: 0 = raycast and snap to the ground) */
    /* 0x54 */ s32 var_keep_coll;                 /* -> ItWork.var_keep_coll */
    /* 0x58 */ s32 flags;               /* -> ItWork.flags (hoshi flags) */
} ItemSpawn; /* size 0x5C */

/* the kind's data (ItWork.data): one 0x18-byte entry of the item archive's kind table (itdata_GetKindDataEntry(kind) =
 * &stc_itCommonDataAll->data[kind]). */
/* itparts.c model groups: a group lists entries of 8-byte {count, parts} rows whose parts are {count, dobj indices} */
typedef struct ItModelGroupPart {
    s32 count;                          /* 0x0 */
    u8* dobjs;                          /* 0x4: ItWork.parts.dobjs indices */
} ItModelGroupPart;
typedef struct ItModelGroupEntry {
    s32 count;                          /* 0x0 */
    ItModelGroupPart* parts;            /* 0x4 */
} ItModelGroupEntry;
typedef struct ItModelGroups {
    s32 num[3];                         /* 0x0: entries per group ("item parts model num over!" above 11) */
    ItModelGroupEntry* group[3];        /* 0xC */
} ItModelGroups;
typedef struct ItModelDesc {
    struct HSD_Joint* joint;            /* 0x0: the model joint desc: ItWork.joint_desc (Item_LoadModel, HSD_JObjLoadJoint) */
    u8 njobj;                           /* 0x4: the joint count ("item parts num not match!") */
    ItModelGroups groups;               /* 0x8: ItWork.group.groups points here (Item_InitDisplayGroups) */
} ItModelDesc;
/* one hurt segment: the joint index and the segment desc clobject_SetSegmentDesc copies */
typedef struct ItHurtDesc {
    s32 joint;                          /* 0x00: ItWork.joints index */
    HitDesc desc;                       /* 0x04 */
} ItHurtDesc; /* size 0x18 */
typedef struct ItHurtTable {
    ItHurtDesc* descs;                  /* 0x0 */
    s32 count;                          /* 0x4: the hurt segment count (CityItem_InitHurtData's collision handle size) */
} ItHurtTable;
/* the kind's common attributes (ItData.attr): copied whole into ItWork.attr by Item_InitParam */
typedef struct ItAttr {
    f32 scale;                          /* 0x00: the model scale: JObj_SetOrientationMtx(jobj, .., ItWork.scale * scale) (CityItem_UpdatePosition) */
    f32 x4;                             /* 0x04 */
    f32 cam_sphere_radius;                             /* 0x08: the camera visibility sphere radius (Item_IsInView lbcamera_IsSphereVisible) */
    f32 sphere_radius;                             /* 0x0C: the mp sphere radius (CityItem_InitCollData: * base_scale) */
    Vec3 sphere_offset;                           /* 0x10: the mp sphere offset (CityItem_InitCollData: * base_scale) */
    s32 box_color;                      /* 0x1C: the box colour the box generator files the kind under (0..2 = GrBoxGeneObj.grp[]: CityItemSpawn_InitItemFallChances, CityItemSpawn_InitPoolsA / CityItemSpawn_InitPoolsB) */
    u8 pad20[0x28 - 0x20];
    struct ItKindPairs* kind_pairs;     /* 0x28: the kind's {kind, value} pairs (Item_CopyKindPairs copies them out; itdata_GetKindPairs returns it) */
} ItAttr; /* size 0x2C */
/* the block ItAttr.kind_pairs points to (itdata_GetKindPairs returns it): the kind's {kind, value} pairs
 * Item_CopyKindPairs copies out for Machine_OnTouchItem (kind < 9: a stat, Machine_GivePatch; 9: all stats; 0xD..0x14:
 * VcWork.temp_effect_stats[slot][kind - 0xD]; MachineGObj_StartRunAmok / Rider_StartRunAmok read item 0x19's directly);
 * item_group 0 / 2 vs other values picks the patch sound set (CityItem_IsGoodPatch). */
typedef struct ItKindPair {
    s32 kind;
    f32 val;
} ItKindPair;
typedef struct ItKindPairs {
    ItKindPair* pairs;
    s32 count;
    s32 item_group;                     /* 0x08: CityItem_GetItemGroup (0, 1 good patches, 2) */
} ItKindPairs;
/* one 0x10-byte anim row of a kind (ItData.anims[ItWork.anim], kept in ItWork.anim_row): the joint / material anims
 * Item_BindJobjAnimation passes to HSD_JObjAddAnimAll, the state's frame-command stream (Item_ActionStateChange hands
 * it to Item_SetFrameCommandStream) and flags (loop: loop the AObjs; wrap_ofs: itanim_AdvanceJobjAnimationFrame
 * accumulates anim_frame_ofs when the frame wraps; root_motion: Item_ActionStateChange resets prev_root_offset and
 * local_move). */
typedef struct ItAnimRow {
    struct HSD_AnimJoint* anim_joint;   /* 0x0 */
    struct HSD_MatAnimJoint* matanim_joint; /* 0x4 */
    u32* cmds;                          /* 0x8 */
    u8 root_motion : 1;                 /* 0xC: b80: joint 1 drives the root: EmWork root_offset / prev_root_offset / local_move from its translate (emanim.c),
                                         *  reset when the row starts (Enemy_ActionStateChange, Item_ActionStateChange)
                                         *  */
    u8 loop : 1;                        /* b40: the AObjs loop (JObj_SetAllAOBJLoopByFlags: wnBindJobjAnimation, Item_BindJobjAnimation, emanim.c) */
    u8 wrap_ofs : 1;                    /* b20: a wrapped frame adds the loop to anim_frame_ofs (wnAdvanceAnim, itanim.c, emanim.c) */
    u8 rest : 5;
    u8 padD[3];
} ItAnimRow; /* size 0x10 */

/* the 0x24-byte blocks at itCommonParam + 0x5C / + 0x80 that Item_AttachToOwner attaches an item to its collector
 * with (names from Item_AttachToOwner / itAttach_PostColl, the only users). */
typedef struct ItAttachParam {
    f32 scale_start;                    /* 0x00: ItWork.scale at attach */
    f32 scale_end;                      /* 0x04: reached after grow_frames (scale_step = |end - start| / grow_frames) */
    f32 up_offset;                      /* 0x08: owner_offset = up * it */
    f32 back_offset;                    /* 0x0C: pos moves this far against the owner's facing (MachineGObj_GetCamFront
                                         * / RiderGObj_GetCameraViewDir) every frame, after the pickup slot's side
                                         * offset (Item_GetPickupSlotOffset; itattach.c) */
    s32 grow_frames;                    /* 0x10: -> ItWork.grow_frames */
    f32 rise_step;                      /* 0x14: ItWork.rise_step = up * +-it (negated for attach[1]) */
    s32 hold_frames;                    /* 0x18: -> ItWork.attach_timer (phase 1) */
    s32 fade_in_frames;                 /* 0x1C: Item_BeginModelFadeIn(gobj, 1 / it) */
    s32 fade_out_frames;                /* 0x20: Item_BeginModelFadeOut(gobj, 1 / it) */
} ItAttachParam; /* size 0x24 */

/* the item common parameters, itCommonParam = the first word of the "itCommonDataAll" archive symbol
 * (ParseDatStructure_ItCommon).  gravity / max_fall_speed: itdata_GetGravity / itdata_GetMaxFallSpeed's defaults (the
 * manager's values replace them while flag 4 is set); lifetime_min + rand(lifetime_variance): the lifetime
 * (Item_InitDesc); drop_respawn_timer: the respawn time of a broken box's items (Box_Break);
 * drop_height_min..drop_yaw_spread: the box outcome ranges (Box_SpawnItems); pickup: per pickup count, the slot offsets
 * Item_GetPickupSlotOffset returns. */
typedef struct ItCommonParam {
    f32 scale;                          /* 0x00: (hoshi ItemCommonParam.scale) Item_InitWork: base_scale = desc scale * scale */
    f32 scale_4p;                            /* 0x04: Item_InitWork: base_scale is also scaled by it when more than two humans play offline (the four-way split screen; as CmMainParam fov_4p) */
    f32 shadow_size;                    /* 0x08: the simple shadow's width, times scale (CityItem_UpdateShadowSizeAndVis; boxes use box_shadow_size) */
    f32 box_shadow_size;                /* 0x0C: the same for kind_group 0 (the boxes) */
    u8 pad10[0x20 - 0x10];
    s32 hurt_intangibility;             /* 0x20: frames of hurt intangibility after a hit (Item_DmgApply: HurtData_UpdateIntangibility(coll, n)) */
    s32 lifetime_min;                   /* 0x24: (hoshi lifetime_min) */
    s32 lifetime_variance;              /* 0x28: (hoshi; added onto lifetime_min) */
    s32 drop_respawn_timer;                  /* 0x2C: the box break: each item a broken box drops gets ItWork.respawn_timer = it (no pickup until it runs out; as the yaku break descs' respawn_timer) */
    f32 drop_height_min;                /* 0x30: a box drop's throw height range (Box_SpawnItems ->
                                         * itlib_ThrowItemToHeight: speed = sqrt(2 * gravity * height) /
                                         * sin(angle)) */
    f32 drop_height_max;                /* 0x34: */
    f32 drop_angle_min;                 /* 0x38: the multi-item drop's throw angle range, degrees (Box_SpawnItems; a single drop throws at 90) */
    f32 drop_angle_max;                 /* 0x3C: */
    f32 drop_yaw_spread;                /* 0x40: a random +- yaw, degrees, added to the 180 / 90 / -90 direction offsets of the drops after the first (Box_SpawnItems) */
    f32 gravity;                        /* 0x44 */
    f32 max_fall_speed;                 /* 0x48 */
    f32 bounce_normal_scale;            /* 0x4C: ItemColl_BounceLand scales the reflected velocity's normal part by it (itdata_GetBounceNormalScale) */
    f32 bounce_min_speed;               /* 0x50: ItemColl_BounceLand: a normal part this slow ends the bounce (vel = the
                                         * tangent part); faster ones lose this much (itdata_GetBounceMinSpeed) */
    f32 bounce_dir_share;                 /* 0x54: ItemColl_BounceLand: the new direction, slerped this far from -gravity_dir to the bounce direction (1 keeps it) (itdata_GetBounceDirShare) */
    f32 var_box_spin_speed_min;                            /* 0x58 */
    ItAttachParam attach[2];            /* 0x5C: Item_AttachToOwner (attach[1] when CityItem_IsGoodPatch(kind) != 1) */
    f32 pickup_slot_offset[4][4];       /* 0xA4: the side offset of an attached pickup item: row ItPickupList.reg_count - 1, column the item's slot
                                         *  (Item_GetPickupSlotOffset; itattach.c moves the item that far across the
                                         *  owner) */
} ItCommonParam; /* size >= 0xE4 */

typedef struct ItData {
    ItAttr* attr;                       /* 0x00 */
    void* params;                       /* 0x04: the kind's own parameter block (the per-kind callbacks' `*kind_work = *(u32*)params`) */
    ItModelDesc* model;                 /* 0x08 */
    ItAnimRow* anims;                   /* 0x0C: the anim rows: ItWork.anim_row = &anims[anim] */
    ItHurtTable* hurt;                  /* 0x10: the hurt segments (CityItem_InitHurtData, Item_RefreshCollisionSegments) */
    HitTriggerSrc* trigger;             /* 0x14: the pickup trigger desc {joint, HitTriggerDesc} (Item_InitTrigger; hoshi itData.trigger) */
} ItData; /* size 0x18 */

/* ItWork 0x98: the model's DObj/TObj tables (Item_AllocModelLists allocates them, itparts.c
 * itparts_CollectModelPartTables fills up to 16 of each, Item_HideDisplayGroupChannel reads dobjs) */
typedef struct ItPartTables {
    void* x0;                           /* 0x0 */
    struct HSD_DObj** dobjs;            /* 0x4: HSD_ObjAlloc(item_dobj_alloc_data) */
    void* x8;                           /* 0x8 */
    void** tobjs;                       /* 0xC: HSD_ObjAlloc(item_tobj_alloc_data) */
} ItPartTables;
/* ItWork 0x14C: the model group visibility state (itparts.c) */
typedef struct ItModelGroupPair {
    s8 a;                               /* 0x0 */
    s8 b;                               /* 0x1: the shown value (Item_SetDisplayGroupState; -2 after init) */
} ItModelGroupPair;
typedef struct ItModelGroupState {
    ItModelGroups* groups;              /* 0x00: &data->model->groups (NULL: no groups) */
    u8 dirty[4];                        /* 0x04: per group, cleared by Item_HideDisplayGroupChannel */
    ItModelGroupPair pairs[12];         /* 0x08 */
} ItModelGroupState; /* size 0x20 */

/* the box kinds' (0..2) parameter block: data->params, copied whole into kind_work by the box defaults hooks
 * (itBox_CopyAttr / itBox_ReloadParam); the other kinds copy one word. Fields from the box functions' reads. */
typedef struct ItBoxParams {
    s32 fall_spin_min;                             /* 0x00: the fall spin range: spin_step = +-(fall_spin_min + HSD_Randi(|fall_spin_max - fall_spin_min|)) (itBoxFall_StartSpin) */
    s32 fall_spin_max;                  /* 0x04: the fall spin range's other end (itBoxFall_StartSpin) */
    f32 bounce_spin_damp;                             /* 0x08: the bounce spin damping: spin_step *= -bounce_spin_damp (itBoxFall_PostColl) */
    s32 hurt_intangibility;             /* 0x0C: frames: Box_OnTakeDamage's HurtData_UpdateIntangibility(coll, n) (HitObject.intangible_timer) */
    s32 hp_min;                         /* 0x10: ItWork.hp = hp_min + HSD_Randi(|hp_max - hp_min|) (itBox_Create) */
    s32 hp_max;                         /* 0x14 */
    f32 hit_tilt_step;                            /* 0x18: the hit tilt step (fn_itBoxHit_Phys) */
    f32 hit_tilt_decel;                 /* 0x1C: times 1 + damage / hp: ItWork.hit_tilt_decel (Box_OnTakeDamage) */
    s32 var_relaunch_damage_min;       /* 0x20: a hit that does at least this much damage (HitDamage.taken) throws a box that has already bounced up again (Box_OnTakeDamage) */
    f32 bounce_speed;                            /* 0x24: the bounce-up speed (vel = -gravity_dir * bounce_speed) */
    f32 bounce_accel;                            /* 0x28: the bounce accel (accel = gravity_dir * bounce_accel) */
    f32 fall_speed_max;                            /* 0x2C: the max fall speed (fn_itBoxHit_Phys Item_ClampFallSpeed) */
    u8 pad30[0x34 - 0x30];
    f32 idle_spin_speed;                            /* 0x34: the idle spin speed (itBoxGround_Phys) */
} ItBoxParams; /* size 0x38 */

typedef struct ItWork {
    struct HSD_GObj* gobj;              /* 0x0000: the item GObj (Item_InitWork) */
    struct HSD_GObj* owner;             /* 0x0004: the item that spawned this one (ItemSpawn.owner); Item_Destroy clears this item from the owner's spawned[] */
    struct HSD_GObj* spawned[4];        /* 0x0008: the items this one spawned (cleared by Item_InitWork); box: Box_Break sets each one's respawn timer, itBreak_Anim waits until all four are gone */
    struct HSD_GObj* shadow_gobj;       /* 0x0018: the shadow GObj (CityItem_CreateSimpleShadowGObj; hoshi shadow_gobj) */
    s32 kind;                           /* 0x001C: item kind: desc->kind, < 0x45 (item.c:0x24E); indexes the kind table itKindDescTable */
    s32 spawn_tag;                      /* 0x0020: who spawned it (Item_InitDesc's 3rd argument): 0 the debug menu
                                         *  (dbitem.c), 1 the City Trial sky drop (CityItemSpawn_CreateItem), 2 a box's
                                         *  contents (Box_SpawnItems), 3 a dropped patch (spawnDroppedPatch), 4 Tac's
                                         *  scatter (plIncrementItemCollectNum counts tag 4 as tac_item_num), 5 Dyna
                                         *  Blade, 6 the meteors, 8 the secret chamber (cpCheerItemGet tests it), 9 the
                                         *  UFO, 0xB grYakuBreakHpColl_SpawnAltDebris; the yaku break descs carry their
                                         *  own */
    s32 kind_group;                     /* 0x0024: Item_GetKindGroup(kind) (Item_InitWork): 0 = box (kinds 0..2), 24 = kinds 61..68 */
    struct HSD_Joint* joint_desc;              /* 0x0028: the model joint desc (data->model->joint, Item_Create), loaded by HSD_JObjLoadJoint */
    ItData* data;                       /* 0x002C: the kind's data: itdata_GetKindDataEntry(kind) (Item_InitWork) */
    s32 exist_index;                    /* 0x0030: desc exist_index: the item's audio emitter instance (lbaudio_AllocItemEmitter; hoshi exist_index) */
    s32 spawn_point;                    /* 0x0034: the item location index it dropped at (CityItemSpawn_CreateItem's spawn_point: the id CityItemSpawn_DetermineBoxPos
                                         *  picked; CityItemSpawn_DecrementNum frees position_exist[it] through
                                         *  Item_GetSpawnPoint); -1 elsewhere (dbItemInput's clear destroys those) */
    s32 spawn_point_kind;               /* 0x0038: the location table spawn_point indexes: 0 grGetItempos, 1 CityItemSpawn_LoadAreaSpot (CityItemSpawn_Think's
                                         *  type) */
    s32 gene_group;                     /* 0x003C: boxes: the GrBoxGeneObj group CityItemSpawn_GetRandomItemID draws the contents from (0..2; -1 = all three;
                                         *  Box_SpawnItems); the debug menu sets the box kind 0..2 */
    s32 drop_tier;                      /* 0x0040: boxes: how many items a power-up box drops: 1 -> 2, 2 -> 4, else 1 (Box_SpawnItems);
                                         *  CityItemSpawn_DetermineBoxColSize picks it with gene_group, the debug menu
                                         *  HSD_Randi(3) */
    s32 lifetime;                       /* 0x0044: frames left: counted down by Item_LifetimeThink, itExpire_Enter at 0; -1 = no limit (Item_SetInfiniteLifetime); desc lifetime (hoshi lifetime) */
    s32 flags;                          /* 0x0048: desc flags (hoshi flags) */
    s32 state;                          /* 0x004C: the current state (Item_ActionStateChange's idx) */
    s32 common_num;                     /* 0x0050: states below it are in states_common, the rest in states_kind (3: Item_InitWork) */
    s32 anim;                           /* 0x0054: the state row's anim id (-1: none) */
    ItStateDesc* states_common;         /* 0x0058: itCommon_StateTable (Item_InitWork) */
    ItStateDesc* states_kind;           /* 0x005C: the first word of the kind's itKindDescTable entry */
    ItAnimRow* anim_row;                     /* 0x0060: the kind's anim row: &data->anims[anim] (NULL: none) */
    Script script;                      /* 0x0064: the state's frame-command script (Item_SetFrameCommandStream, run by Item_RunFrameCommands) */
    u8 pad78[0x88 - 0x78];
    f32 anim_frame;                     /* 0x0088: the anim frame (itanim.c: += anim_rate, or the AObj's frame; = WnWork.anim_frame, EmWork.frame) */
    f32 anim_frame_ofs;                 /* 0x008C: += a wrapped loop (itanim.c); the frame-command script runs at
                                         *  anim_frame + anim_frame_ofs (itscript.c; = WnWork.anim_frame_ofs,
                                         *  EmWork.frame_ofs) */
    f32 anim_rate;                      /* 0x0090: the anim rate (itanim.c; the script timer counts down by it,
                                         *  itscript.c; = WnWork.anim_rate, EmWork.frame_rate) */
    struct HSD_JObj** joints;           /* 0x0094: the model joint table, HSD_JObj* per joint index (HSD_ObjAlloc pool item_joint_alloc_data, Item_AllocModelLists; the EmWork.joints pattern) */
    ItPartTables parts;                 /* 0x0098 */
    f32 base_scale;                            /* 0x00A8: desc->scale * the global scale (Item_InitWork); scale = base_scale (Item_Create) */
    f32 scale;                          /* 0x00AC: the model scale (JObj_SetOrientationMtx(jobj, .., scale * attr.scale)); hoshi scale */
    f32 alpha;                          /* 0x00B0: model alpha: Box_FadeAlpha applies it and adds alpha_step; Item_TickModelFadeOut fades it out (Item_ApplyTranslucentMaterialToModel) */
    f32 alpha_step;                     /* 0x00B4: the per-frame alpha change (Item_BeginModelFadeIn / Item_BeginModelFadeOut set it with the start alpha) */
    Vec3 accel;                         /* 0x00B8: added to vel every frame (Item_PhysicsThink); cleared with vel by Item_ClearMotionAccelAndVelocity */
    Vec3 vel;                           /* 0x00C4: added to pos every frame (Item_PhysicsThink); vel.y is clamped by Item_ClampFallSpeed */
    Vec3 pos_delta;                     /* 0x00D0: pos - prev_pos of the last frame (Item_LifetimeThink) */
    Vec3 pos;                           /* 0x00DC: position: desc pos (Item_InitWork), copied to prev_pos */
    Vec3 prev_pos;                      /* 0x00E8: the position of the previous frame (Item_LifetimeThink) */
    f32 xF4;                            /* 0x00F4: write-only (fn_Item_SetMotionStateMode) */
    f32 xF8;                            /* 0x00F8: write-only */
    f32 xFC;                            /* 0x00FC: write-only */
    Vec3 forward;                       /* 0x0100: the model's forward axis: CityItem_InitForwardAndUp(p, forward, up) orthogonalises desc forward against up; JObj_SetOrientationMtx(jobj, &forward, &up, &pos, scale) */
    Vec3 up;                            /* 0x010C: the model's up axis (at first the spawn descriptor's up, normalised; then the ground normal, CityItem_FindGroundBelow, or the owner's up, Item_AttachToOwner) */
    ItAttr attr;                        /* 0x0118: *data->attr (Item_InitParam) */
    u32* kind_work;                     /* 0x0144: per-kind work: HSD_ObjAlloc(item_kind_work_alloc_data) (Item_AllocKindWork), freed by Item_FreeItemUserdata; the kinds' copy_attr callbacks copy their params into it */
    struct HitObject* coll;             /* 0x0148: collision object: clobject_AllocHandle (CityItem_InitHurtData), clobject_ResetHandle / HurtData_BeginIntangibility (Item_Create) */
    ItModelGroupState group;            /* 0x014C */
    u8 pad16C[0x17C - 0x16C];
    Vec3 root_offset;                   /* 0x017C: EmWork.root_offset's twin: a root_motion anim row starting saves it into prev_root_offset and zeroes
                                         *  local_move (Item_ActionStateChange, Item_StartAttachAnim; EmWork:
                                         *  emanim.c); zero at spawn (Item_InitWork); no other writer in C */
    Vec3 prev_root_offset;              /* 0x0188: last frame's root_offset (EmWork.prev_root_offset) */
    Vec3 local_move;                    /* 0x0194: root_offset - prev_root_offset (EmWork.local_move); zeroed with it */
    s32 attach_ply;                     /* 0x01A0: the player of attach_gobj (Item_AttachToOwner: MachineGObj_GetRiderPly / RiderGObj_GetPly); the attached
                                         *  item follows that player's machine or rider, and fn_Item_UpdateOwnerViewMObjFlag draws it
                                         *  differently in that player's camera */
    struct MpColl* coll_data;           /* 0x01A4: the mp sphere handle (CityItem_InitCollData: mpInitSphere; mpFreeSphereHandle; hoshi coll_data) */
    s32 spawn_ray;                           /* 0x01A8: the ground face under the item: the spawn raycast's result (Item_Raycast, Item_Create), then the last ground trace's (itmap.c) */
    Vec3 land_pos;                      /* 0x01AC: spawn_ray's hit position (hoshi point_coll.land_pos) */
    Vec3 land_normal;                   /* 0x01B8: the normal of spawn_ray's face at land_pos (grGetFaceNormal, else (0, 1, 0); itmap.c bounces vel off it with
                                         *  PSVECReflect) */
    f32 gravity;                        /* 0x01C4: the gravity strength at pos (itUpdateGravity: grGetGravity(&pos, &gravity_dir) returns it, as RdWork / VcWork.gravity) */
    Vec3 gravity_dir;                   /* 0x01C8: the stage gravity direction (itUpdateGravity: grGetGravity(&pos, &gravity_dir)); the fall states set accel = gravity_dir * itdata_GetGravity */
    s32 is_airborne;                    /* 0x01D4: desc is_airborne, then 1 in the air, 0 on the ground (itSetAirborne / itSetGrounded; -1: skipped by the ground checks of coll_mode 0) (hoshi is_airborne) */
    s8 var_blink_visible;                    /* 0x01D8: Item_TickBlinkVisibility toggles it (1: the model is shown, flag 0x10 cleared) */
    u8 blink_num;                       /* 0x01D9: blinks done; TickBlinkVisibility returns 0 at its limit */
    u8 pad1DA[0x1DC - 0x1DA];
    s32 blink_timer;                    /* 0x01DC: frames until the next toggle (reset to TickBlinkVisibility's reset arg) */
    u8 pad1E0[0x1E4 - 0x1E0];
    struct ItAttachParam* attach_param;         /* 0x01E4: itCommonParam + 0x5C / + 0x80 (Item_AttachToOwner, by CityItem_IsGoodPatch(kind)) */
    struct HSD_GObj* attach_gobj;              /* 0x01E8: the machine / rider GObj Item_AttachToOwner attaches the item to (MachineGObj_GetPos / Rider_GetPos) */
    s8 attach_phase;                    /* 0x01EC: itAttach_PostColl's phase: 0 fade in, 1 hold for attach_timer frames, 2 fade out */
    u8 pad1ED[0x1F0 - 0x1ED];
    Vec3 owner_offset;                          /* 0x01F0: offset from the owner, up * attach_param->up_offset, plus rise_step every frame */
    Vec3 rise_step;                     /* 0x01FC: up * +-attach_param->rise_step (Item_AttachToOwner), zeroed when grow_frames runs out */
    s32 grow_frames;                    /* 0x0208: frames scale still grows by scale_step */
    u8 pad20C[0x210 - 0x20C];
    f32 scale_step;                     /* 0x0210: |scale_end - scale_start| / grow_frames (attach_param) */
    s32 attach_timer;                   /* 0x0214: attach_param->hold_frames (Item_AttachToOwner), counted down in phase 1; 2 when
                                         * attached with vanish_on_pickup (fn_itAttach_Anim destroys the item when it runs out) */
    s32 attach_anim;                    /* 0x0218: the anim row Item_StartAttachAnim plays when the item attaches to
                                         * its picker (Item_AttachToOwner, and again when the fade-in ends,
                                         * itAttach_PostColl); -1 = none (spawn), 1 for the All-Up
                                         * (Item_SetAttachAnim from itAllUp_Create) */
    s32 damage;                         /* 0x021C: damage taken: Item_AddDamage adds to it, clamped to 9999 (hoshi dmg) */
    s32 attacker_ply;                   /* 0x0220: the player whose hit last damaged the item: Item_UpdateAttackerPly takes the damage log's
                                         *  attacker (RiderGObj_GetPly / MachineGObj_GetRiderPly /
                                         *  WeaponGObj_GetOwnerPly, 5 = none, 5 at spawn); the box break credits it
                                         *  (plIncrementBoxCollectNum); = EmWork.attacker_ply */
    s32 var_frame_damage;               /* 0x0224: zeroed only, at spawn and at the end of Item_DmgApply, after the hit's damage went into damage: by its place Melee's Item xCA0 (this frame's damage) */
    f32 damage_frame;                   /* 0x0228: box: the damage look, 0..3 (a frame per quarter of hp taken,
                                         * Box_OnTakeDamage): the frame the hit state 7 and the expire state
                                         * (itExpire_Enter) start at */
    s32 ef_group[2];                    /* 0x022C: effect groups (Item_AllocEfGroups: efAllocGroup each at spawn; Item_FreeEfGroups kills / frees them;
                                         *  Item_RequestEffect picks one for efRequest; [0] is
                                         *  Item_CollisionDamageEffectCallback's group), as RdWork / EmWork /
                                         *  WnWork.ef_group */
    u8 pad234[0x238 - 0x234];
    u64 effect_key;                           /* 0x0238: effect key: the last requested effect's (Item_RequestEffect, Box_RequestHitEffect; efIsEffectKeyActive tests it) */
    s32 audio_emitter;                  /* 0x0240: lbaudio_AllocItemEmitter (-1: none); lbaudio_CheckVolumeAndPlay(id, audio_track, audio_emitter) */
    s32 audio_track;                    /* 0x0244: lbaudio_AllocItemSingleTrack (hoshi audio_track) */
    s32 respawn_timer;                  /* 0x0248: Item_SetPickupWait / Item_DisablePickup (-1) / Item_ClearPickupWait (-1); counted down by fn_Item_ProcUpdateLifetimeAndCollision */
    s32 bounce_num;                     /* 0x024C: incremented on each bounce (with CityItem_PlayBounceSound) and when the item comes to rest (itStopColl; hoshi bounce_num) */
    HitTrigger hit_trigger;             /* 0x0250: the pickup trigger (Item_InitTrigger: Trigger_Init from data->trigger) */
    ItStateCallbacks cb;                /* 0x0328 */
    ItWorkFn trigger_cb;                      /* 0x0338: Item_TriggerThink's hook (proc 7); cleared on every state change */
    void (*damage_cb)(struct HSD_GObj*, struct HitDamage* damage); /* 0x033C: the hit taken (Item_DmgApply; Box_OnTakeDamage);
                                         *  run after Item_AddDamage when the hit did damage, as EmWork / WnWork.damage_cb */
    u8 pad340[0x350 - 0x340];
    ScriptSignals script_signals;       /* 0x0350: zeroed whole by Item_Create / Item_ResetItemMotionState; set by the script command ItemScript_SetSignal */
    f32 script_timer;                           /* 0x0354: the script timer at ItemScript_SetSignal's arg 0 */
    /* 0x0358 */
    u8 var_spawned : 1;                 /* 0x80: set by the *Spawn state enters (fn_Item_SetSpawned); no reader */
    u8 coll_desc_dirty : 1;             /* 0x40: Item_ActionStateChange re-points the hurt object's segments at the joints (Item_RefreshCollisionSegments, which
                                         *  clears it) while set; cleared at spawn; no setter in C (= RdWork / VcWork
                                         *  coll_desc_dirty) */
    u8 in_view : 1;                     /* 0x20: the GX pass 3 camera test (Item_GX: Item_IsInView's lbcamera_IsSphereVisible; 1 at spawn); the draw passes and
                                         *  the shadow skip the item while clear (= RdWork / VcWork in_view) */
    u8 : 2;
    u8 b06 : 2;                         /* only cleared (Item_InitWork), as b01 */
    u8 b01 : 1;
    /* 0x0359 */
    u8 var_motion_mode : 2;             /* 0xC0: fn_Item_SetMotionStateMode: 1 at spawn, 0 at the state enters; no reader */
    u8 b20 : 1;                         /* only cleared (Item_InitWork) */
    u8 coll_mode : 3;                   /* 0 = no sphere (spawn ray / land trace, Item_GroundEnvColl), 1 = coll_data
                                         *  swept with mpRunDefaultCollisionResponse, 2 / 3 = ground traces
                                         *  (ItemColl_HandleLand), after mpRunPassThroughCollisionResponse if there is a
                                         *  coll_data; CityItem_AllocCollData(o, mode) sets it */
    u8 despawn_paused : 1;              /* 0x02: Item_LifetimeThink does not count lifetime down while set (Item_SetDespawnPauseFlag /
                                         *  Item_ClearDespawnPauseFlag; 0 at spawn) */
    u8 var_bumpable : 1;                /* 0x01: boxes: the rider and machine bump scans take the item */
    /* 0x035A */
    u8 trigger_off : 1;                 /* 0x80: hit_trigger ignored: set by Item_DisableTrigger (itBreak_Anim at break_timer 0), cleared by
                                         *  Item_InitTrigger, Item_ActionStateChange and spawn; the rider / machine
                                         *  scans (rdhittrigger.c, vchittrigger.c), Item_IsBumpable and the
                                         *  debug draw skip it */
    u8 respawn_waiting : 1;             /* 0x40: respawn_timer runs (Item_SetPickupWait / Item_DisablePickup set it, Item_ClearPickupWait clears
                                         *  it when fn_Item_ProcUpdateLifetimeAndCollision counts the timer to 0);
                                         *  Item_IsPickupEnabled is 0 while set */
    u8 var_no_pickup : 1;         /* 0x20: boxes: not picked up by touch */
    u8 var_bounce_straight : 1;         /* 0x10: the next bounce goes straight up against gravity */
    u8 no_shadow : 1;                   /* 0x08: CityItem_UpdateShadowSizeAndVis keeps shadow_active clear while set (0 at spawn); = VcWork / WnWork no_shadow
                                         *  */
    u8 shadow_active : 1;               /* 0x04: the simple-shadow volume is shown: set by CityItem_CreateSimpleShadowGObj, updated each frame by
                                         *  CityItem_UpdateShadowSizeAndVis (updB2); Item_UpdateSimpleShadowRender shows
                                         *  it while set and in_view (= RdWork / VcWork / EmWork shadow_active) */
    u8 shadow_update : 1;               /* 0x02: CityItem_UpdateShadowSizeAndVis re-places the shadow only while set: 1 at spawn and on a box bounce
                                         *  (CityItem_SetShadowUpdate), cleared once the item rests on the ground
                                         *  (coll_mode 0, Item_IsSpawnRayOnMoveFace == 0, var_keep_coll clear) */
    u8 city_spawned : 1;                /* 0x01: spawned by the city box generator (itSetCitySpawned, right after Item_Create in grboxgenerator.c);
                                         *  itReleaseCitySpawn gives the count back on free */
    /* 0x035B */
    u8 vanish_on_pickup : 1;            /* 0x80: set only by Item_SetVanishOnPickup, cleared at spawn; itattach.c tests it */
    u8 var_keep_coll : 1;         /* 0x40: the collision sphere is not released on landing */
    u8 model_hidden : 1;                /* 0x20: set by Item_HideModel, cleared by Item_ShowModel (each with Item_HideJObj / Item_ShowJObj) and at spawn;
                                         *  Item_IsModelVisible returns !model_hidden */
    u8 : 5;
    s32 content_kind;                   /* 0x035C: box: the item kind it drops (Box_SpawnItems; set by
                                         * Item_SetBoxContentKind, read by Item_GetBoxContentKind): -1 = a random draw
                                         * (itBox_Create), -2 = nothing (Box_Break); a hit sets lifetime_min on a box
                                         * without one (Box_OnTakeDamage) */
    s32 break_timer;                    /* 0x0360: box: 8 at Box_Break; itBreak_Anim counts it down once the break
                                         * effect ends, then waits for the spawned items to go */
    s32 hp;                             /* 0x0364: hit points: the box breaks once damage reaches it (Box_OnTakeDamage); the box create hook rolls it from ItBoxParams hp_min..hp_max (hoshi hp) */
    s32 last_bounce_num;                           /* 0x0368: box: bounce_num at the last bounce, -1 once the tilt has stopped (itBoxFall_PostColl) */
    f32 hit_tilt;                       /* 0x036C: box: the tilt so far after a hit, up to hit_tilt_end (Box_OnTakeDamage, fn_itBoxHit_Phys) */
    f32 hit_tilt_end;                   /* 0x0370: box: the hit's tilt angle, degrees (Box_OnTakeDamage) */
    f32 hit_tilt_speed;                 /* 0x0374: box: added to hit_tilt each frame (fn_itBoxHit_Phys); hit_tilt_step at the hit (Box_OnTakeDamage) */
    f32 hit_tilt_decel;                 /* 0x0378: box: taken from hit_tilt_speed each frame, which it also floors; its
                                         * sign is the tilt side (Box_OnTakeDamage: ItBoxParams.hit_tilt_decel * (1 +
                                         * damage / hp), negated for the other side) */
    u8 pad37C[0x388 - 0x37C];
    f32 fall_tilt;                           /* 0x0388: box: the fall tilt angles (itBoxFall_PostColl, itBoxFall_StartSpin) */
    f32 fall_yaw;                       /* 0x038C: box: the fall's turn about up, degrees, a random +-45 (itBoxFall_StartSpin, itBoxFall_PostColl) */
    f32 x390;                           /* 0x0390: write-only (itBoxFall_StartSpin) */
    f32 spin_step;                           /* 0x0394: box: the spin step added to fall_tilt each frame */
    /* 0x0398: a box's state flags */
    u8 tilt_done : 1;                   /* 0x80: the hit tilt is done (fn_itBoxHit_Phys, fn_itBoxHit_Coll) */
    u8 landed : 1;                      /* 0x40: Item_UpdateEnvColl returned 1, or the box was hit on the ground (the same two) */
    u8 var_tilting : 1;                 /* 0x20: it tilts while falling (itBoxFall_PostColl) */
    u8 : 5;
    u8 pad399[0x39C - 0x399];
    union {                             /* 0x039C: the debug draw flags: cleared as a byte, draw_switch.model
                                         * set at spawn */
        u8 dbg_draw_u8;                 /* the byte the debug menu stores (dbItemInput) */
        DrawSwitch draw_switch;         /* Item_GX's draw switches */
    };
    u8 pad39D[0x3A0 - 0x39D];
} ItWork; /* size 0x3A0 */

s32 Item_GetSpawnPoint(struct HSD_GObj* gobj);
s32 Item_GetSpawnPointKind(struct HSD_GObj* gobj);

#endif
