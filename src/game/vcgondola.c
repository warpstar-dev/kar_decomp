#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/vcwork.h"
#include "game/vcdata.h"
#include "game/machine.h"
#include "game/grlib.h"
#include "game/lbvector.h"

void vcStartGondola(VcWork* p)
{
    Vec3 pos;
    Vec3 b;
    Vec3 a;

    p->no_hit_coll = 1;
    p->no_trail |= 1;
    p->in_gondola = 1;
    vcClearAllVel(p);
    p->riding_yaku = 1;
    vcStartRumble(p, 3, 0);
    p->mv.gondola.slide_frames = stc_vcCommonParam->gondola_slide_frames;
    grGetYakuReferencePositionAndVectors(p->yaku_gobj, &pos, &a, &b);
    p->mv.gondola.ofs.x = p->pos.x - pos.x;
    p->mv.gondola.ofs.y = p->pos.y - pos.y;
    p->mv.gondola.ofs.z = p->pos.z - pos.z;
}

void vcStartGondolaFromSave(VcWork* p, VcWorkSave* save)
{
    p->no_hit_coll = 1;
    p->no_trail |= 1;
    p->in_gondola = 1;
    vcClearAllVel(p);
    p->riding_yaku = 1;
    p->mv.gondola.slide_frames = save->mv.gondola.slide_frames;
    p->mv.gondola.ofs = save->mv.gondola.ofs;
}

void vcFollowGondola(VcWork* o)
{
    Vec3 a;
    Vec3 b;
    Vec3 c;
    f32 t;

    grGetYakuReferencePositionAndVectors(o->yaku_gobj, &a, &b, &c);
    if (o->mv.gondola.slide_frames != 0) {
        f32 k = 1.0f / (f32)o->mv.gondola.slide_frames;
        Vec3 d;
        d.x = o->mv.gondola.ofs.x * k;
        d.y = o->mv.gondola.ofs.y * k;
        d.z = o->mv.gondola.ofs.z * k;
        o->mv.gondola.ofs.x = o->mv.gondola.ofs.x - d.x;
        o->mv.gondola.ofs.y = o->mv.gondola.ofs.y - d.y;
        o->mv.gondola.ofs.z = o->mv.gondola.ofs.z - d.z;
        o->mv.gondola.slide_frames--;
        t = (f32)o->mv.gondola.slide_frames / (f32)stc_vcCommonParam->gondola_slide_frames;
    } else {
        t = 0.0f;
    }
    if (t) {
        lbvector_Slerp(&c, &o->up, t, &c);
        lbvector_SlerpAboutAxis(&b, &o->forward, &c, &b, t);
    }
    vcSetOrientation(o, &b, &c);
    {
        f32 x = a.x + o->mv.gondola.ofs.x;
        f32 y = a.y + o->mv.gondola.ofs.y;
        f32 z = a.z + o->mv.gondola.ofs.z;
        o->vel.x = x - o->pos.x;
        o->vel.y = y - o->pos.y;
        o->vel.z = z - o->pos.z;
    }
}

void vcGondola_Coll(struct VcWork* p) {
    vcGondolaEnvColl(p);
}
