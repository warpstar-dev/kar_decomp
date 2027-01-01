#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/hitcoll.h"
#include "game/lbairride.h"
#include "game/efrequest.h"
#include "game/clobject.h"
#include "game/lbaudio.h"

u32 clobject_GetSlotIndex(HitObject* o, HitCapsule* slot) {
    return ((u32)slot - (u32)o->slots) / sizeof(HitCapsule);
}

/* the damage effect per attack kind (HitInit.attack_kind), -1 none */
s32 clobject_DamageEffectTable[] = {
    EfKind_Hitmark,
    EfKind_HitmarkFire,
    EfKind_HitmarkThunder,
    EfKind_HitmarkSlash,
    EfKind_HitmarkFreeze,
    -1,
    -1,
    EfKind_Hitmark,
    EfKind_Hitmark,
    EfKind_Hitmark,
};

void clobject_RequestDamageEffect(struct HSD_GObj* owner, s32 group, s32 damaged, HitResult* seg, HitCapsule* src, f32 amount) {
    Vec3 wp;
    Vec3 d;
    s32 id;

    id = clobject_DamageEffectTable[src->init.attack_kind];
    if (id != -1) {
        JObj_GetWorldPosition(seg->bone, NULL, &wp);
        d.x = seg->coll_pos.x - wp.x;
        d.y = seg->coll_pos.y - wp.y;
        d.z = seg->coll_pos.z - wp.z;
        if (damaged != 0) {
            efRequest(owner, id, group, 0xD7, seg->bone, &d);
        } else {
            efRequest(owner, EfKind_HitmarkMuteki, group, 0xD7, seg->bone, &d);
        }
    }
}

void clobject_RequestDamageSFX(s32 track, s32 emitter, s32 damaged, HitCapsule* src, s32 (*hit_sfx)[3], s32* guard_sfx, f32 amount) {
    s32 idx;
    s32 id;
    f32 vol = 255.0f;

    idx = src->init.sfx;
    if (idx != 0) {
        if (damaged != 0) {
            id = hit_sfx[idx][src->init.sfx_severity];
        } else if (guard_sfx != NULL) {
            id = guard_sfx[(u8)idx];
        } else {
            return;
        }
        if (id != -1) {
            lbaudio_StartTrackWithVolume(id, track, emitter, (s32)vol);
        }
    }
}
