/* the particle command interpreter (psInterpretParticle) with its stream readers and helpers, through
 * psInterpretParticles */
#include "types.h"
#include "msl/float.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/jobj.h"
#include "msl/trig_inline.h"
#include "sysdolphin/baselib/particle.h"

void psUpdateGeneratorFromJObj(HSD_Generator* gen)
{
    HSD_JObj* jobj;

    if (gen == NULL) {
        return;
    }
    if (gen->kind & 0x800) {
        return;
    }
    if (!(gen->type & 0x100)) {
        return;
    }
    if ((jobj = gen->jobj) == NULL) {
        return;
    }

    HSD_JObjSetupMatrix(jobj);

    if (gen->type & 0x200) {
        gen->pos.x = gen->jobj->mtx[0][3];
        gen->pos.y = gen->jobj->mtx[1][3];
        gen->pos.z = gen->jobj->mtx[2][3];
    }

    if (gen->type & 0x800) {
        if (gen->appsrt != NULL && gen->appsrt->gp == gen) {
            gen->appsrt->translate.x = gen->jobj->mtx[0][3];
            gen->appsrt->translate.y = gen->jobj->mtx[1][3];
            gen->appsrt->translate.z = gen->jobj->mtx[2][3];
        }
    }

    if (gen->type & 0x1000) {
        if (gen->appsrt != NULL && gen->appsrt->gp == gen) {
            HSD_MtxGetScale(gen->jobj->mtx, &gen->appsrt->scale);
        }
    }

    if (gen->type & 0x2000) {
        HSD_MtxGetRotation(gen->jobj->mtx, &gen->appsrt->rot);
    }
}

#include "types.h"

typedef union {
    u8 b[4];
    f32 f;
} FloatBytes;

void (*var_psChildGeneratorCallback)(HSD_Generator* parent, HSD_Generator* child, s32 bank, s32 idx);
static FloatBytes var_psReadFloatBuf;

u8* psReadFloat(u8* p, f32* out)
{
    var_psReadFloatBuf.b[0] = *p++;
    var_psReadFloatBuf.b[1] = *p++;
    var_psReadFloatBuf.b[2] = *p++;
    var_psReadFloatBuf.b[3] = *p++;
    *out = var_psReadFloatBuf.f;
    return p;
}

#include "types.h"

u8* psReadCount(u8* p, u16* out)
{
    *out = *p++;
    if (*out & 0x80) {
        *out = ((*out & 0x7F) << 8) + *p++;
    }
    return p;
}

#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "msl/math_inline.h"
#include "sysdolphin/baselib/psstructs.h"

typedef volatile f32 vf32;

static inline f32 atan2f(f32 y, f32 x)
{
    return (double)atan2(y, x);
}

void psSpreadVelAroundGenVel(HSD_Particle* pp, f32 angle, f32 ax, f32 ay, f32 az)
{
    f32 vz = pp->gen->vel.z + az;
    f32 cos_rand, sin_rand;
    f32 vx = pp->gen->vel.x + ax;
    f32 temp;
    f32 vy = pp->gen->vel.y + ay;
    vf32 magnitude;

    f32 sin_e, cos_e;
    f32 sin_a, cos_a;
    f32 rand_angle;
    f32 angle_copy;
    f32 sx, sy, sz;
    f32 sin_angle, cos_angle;
    {
        f32 azimuth;

        if (fabs(vz) < FLT_MIN) {
            if (vy >= 0.0f) {
                azimuth = 1.5707964f;
            } else {
                azimuth = -1.5707964f;
            }
        } else {
            azimuth = atan2f(vy, vz);
        }

        sin_a = psinterpret_sin(azimuth);
        cos_a = psinterpret_cos(azimuth);
    }

    {
        f32 azimuth;

        temp = vy * sin_a + vz * cos_a;
        if (fabs(temp) < FLT_MIN) {
            if (vx >= 0.0f) {
                azimuth = 1.5707964f;
            } else {
                azimuth = -1.5707964f;
            }
        } else {
            azimuth = atan2f(vx, temp);
        }

        sin_e = psinterpret_sin(azimuth);
        cos_e = psinterpret_cos(azimuth);
    }

    sx = pp->vel.x * pp->vel.x;
    sy = pp->vel.y * pp->vel.y;
    sz = pp->vel.z * pp->vel.z;
    vz = sx + sy + sz;
    if (vz > 0.0f) {
        f64 three = 3.0;
        f64 half = 0.5;
        f64 x = __frsqrte((f64) vz);
        x = half * x * -(((f64) vz * (x * x)) - three);
        x = half * x * -(((f64) vz * (x * x)) - three);
        x = half * x * -(((f64) vz * (x * x)) - three);
        magnitude = (f32) ((f64) vz * x);
        vz = magnitude;
    }

    rand_angle = (f32) (2.0 * (3.141592653589793 * HSD_Randf()));

    angle_copy = angle;
    sin_angle = vz * psinterpret_sin(angle_copy);
    cos_rand = sin_angle * psinterpret_cos(rand_angle);
    sin_rand = sin_angle * psinterpret_sin(rand_angle);
    cos_angle = vz * psinterpret_cos(angle_copy);

    pp->vel.x = cos_rand * cos_e + cos_angle * sin_e;
    pp->vel.y = cos_e * (cos_angle * sin_a) +
                (sin_e * (-cos_rand * sin_a) + sin_rand * cos_a);
    pp->vel.z = cos_e * (cos_angle * cos_a) +
                (sin_e * (-cos_rand * cos_a) - sin_rand * sin_a);
}

#include "types.h"

f32 psinterpret_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

#include "types.h"

f32 psinterpret_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "msl/math.h"
#include "sysdolphin/baselib/psstructs.h"

void psSpreadVel(HSD_Particle* pp, f32 angle)
{
    f32 temp;
    f32 vx = pp->vel.x;
    f32 cos_rand, sin_rand;
    f32 vz = pp->vel.z;
    f32 sin_a, cos_a;
    f32 vy = pp->vel.y;
    vf32 magnitude;
    f32 sin_e, cos_e;
    f32 rand_angle;
    f32 sin_angle, cos_angle;
    f32 angle_copy;

    {
        f32 azimuth;

        if (fabs(vz) < FLT_MIN) {
            if (vy >= 0.0f) {
                azimuth = 1.5707964f;
            } else {
                azimuth = -1.5707964f;
            }
        } else {
            azimuth = atan2f(vy, vz);
        }

        sin_a = psinterpret_sin(azimuth);
        cos_a = psinterpret_cos(azimuth);
    }

    {
        f32 azimuth;

        temp = vy * sin_a + vz * cos_a;
        if (fabs(temp) < FLT_MIN) {
            if (vx >= 0.0f) {
                azimuth = 1.5707964f;
            } else {
                azimuth = -1.5707964f;
            }
        } else {
            azimuth = atan2f(vx, temp);
        }

        sin_e = psinterpret_sin(azimuth);
        cos_e = psinterpret_cos(azimuth);
    }

    vx = (vx * vx + vy * vy) + vz * vz;
    if (vx > 0.0f) {
        f64 three = 3.0;
        f64 half = 0.5;
        f64 x = __frsqrte((f64) vx);
        x = half * x * -(((f64) vx * (x * x)) - three);
        x = half * x * -(((f64) vx * (x * x)) - three);
        x = half * x * -(((f64) vx * (x * x)) - three);
        magnitude = (f32) ((f64) vx * x);
        vx = magnitude;
    }

    rand_angle = (f32) (2.0 * (3.141592653589793 * HSD_Randf()));

    angle_copy = angle;
    sin_angle = vx * psinterpret_sin(angle_copy);
    cos_rand = sin_angle * psinterpret_cos(rand_angle);
    sin_rand = sin_angle * psinterpret_sin(rand_angle);
    cos_angle = vx * psinterpret_cos(angle_copy);

    pp->vel.x = cos_rand * cos_e + cos_angle * sin_e;
    pp->vel.y = cos_e * (cos_angle * sin_a) +
                (sin_e * (-cos_rand * sin_a) + sin_rand * cos_a);
    pp->vel.z = cos_e * (cos_angle * cos_a) +
                (sin_e * (-cos_rand * cos_a) - sin_rand * sin_a);
}

/* particle.c helper: re-aims a particle's velocity at a joint's world
 * position, keeping its speed. */
#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/psstructs.h"

static inline f32 psSqrtf(f32 x)
{
    volatile f32 y;
    if (x > 0.0f) {
        f64 guess = __frsqrte((f64) x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32) (x * guess);
        return y;
    }
    return x;
}

void psAimVelAtJObj(HSD_Particle* pp, HSD_JObj* jobj)
{
    f32 speed;
    f32 dx, dy, dz;
    f32 dist;
    f32 t;

    if (jobj == NULL) {
        return;
    }
    HSD_JObjSetupMatrix(jobj);

    dx = jobj->mtx[0][3] - pp->pos.x;
    dy = jobj->mtx[1][3] - pp->pos.y;
    speed = pp->vel.z * pp->vel.z + (pp->vel.x * pp->vel.x + pp->vel.y * pp->vel.y);
    dz = jobj->mtx[2][3] - pp->pos.z;
    if (speed > 0.0f) {
        f64 guess = __frsqrte((f64) speed);
        volatile f32 y;
        guess = 0.5 * guess * (3.0 - guess * guess * speed);
        guess = 0.5 * guess * (3.0 - guess * guess * speed);
        guess = 0.5 * guess * (3.0 - guess * guess * speed);
        y = (f32) (speed * guess);
        speed = y;
    }
    t = dy * dy;
    t = dx * dx + t;
    dist = dz * dz + t;
    if (0.0f == dist) {
        return;
    }
    speed /= psSqrtf(dist);
    pp->vel.x = dx * speed;
    pp->vel.y = dy * speed;
    pp->vel.z = dz * speed;
}

#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/psstructs.h"

s32 applyForceJObj(HSD_Particle* pp, HSD_JObj* jobj, f32 force, f32 range)
{
    f32 dx, dy, dz;
    f32 dist_sq;
    f32 scale;

    if (jobj == NULL || range < 0.0f) {
        return 0;
    }

    HSD_JObjSetupMatrix(jobj);

    dx = jobj->mtx[0][3] - pp->pos.x;
    dy = jobj->mtx[1][3] - pp->pos.y;
    dz = jobj->mtx[2][3] - pp->pos.z;
    dist_sq = dx * dx + dy * dy + dz * dz;

    if (dist_sq <= range * range) {
        return 1;
    }

    if (0.0f == dist_sq) {
        return 0;
    }

    scale = force / dist_sq;
    pp->vel.x += scale * dx;
    pp->vel.y += scale * dy;
    pp->vel.z += scale * dz;
    return 0;
}

#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/psstructs.h"

#include "dolphin/mtxtypes.h"

#include "dolphin/gxcolor.h"
#include "msl/math.h"

#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/pslist.h"

extern f32 sqrtf(f32);

HSD_Particle* psInterpretParticle(HSD_Particle* pp, HSD_Particle* prev)
{
    u8* pc;
    u16 operand;
    s32 idx;
    u8 cls;
    u8 flags;
    HSD_Generator* gchild;
    HSD_Particle* child;
    u8 opcode;
    HSD_Particle* next;
    f32 v;
    f32 v2;
    f32 v3;
    f32 v4;

    if (pp->kind & 0x800) {
        return psGetNextParticle(pp);
    }

    if (pp->sizeCount != 0) {
        pp->size += (pp->sizeTarget - pp->size) / (f32) pp->sizeCount;
        pp->sizeCount--;
    }

    if (pp->primColCount != 0) {
        pp->primColRemain--;
        if (pp->primColRemain == 0) {
            pp->primColCount = 0;
            pp->primCol.r = pp->primColTarget.r;
            pp->primCol.g = pp->primColTarget.g;
            pp->primCol.b = pp->primColTarget.b;
            pp->primCol.a = pp->primColTarget.a;
        }
    }

    if (pp->envColCount != 0) {
        pp->envColRemain--;
        if (pp->envColRemain == 0) {
            pp->envColCount = 0;
            pp->envCol.r = pp->envColTarget.r;
            pp->envCol.g = pp->envColTarget.g;
            pp->envCol.b = pp->envColTarget.b;
            pp->envCol.a = pp->envColTarget.a;
        }
    }

    if (pp->matColCount != 0) {
        pp->matColRemain--;
        if (pp->matColRemain == 0) {
            pp->matColCount = 0;
            pp->matRGB = pp->matRGBTarget;
            pp->matA = pp->matATarget;
        }
    }

    if (pp->ambColCount != 0) {
        pp->ambColRemain--;
        if (pp->ambColRemain == 0) {
            pp->ambColCount = 0;
            pp->ambRGB = pp->ambRGBTarget;
            pp->ambA = pp->ambATarget;
        }
    }

    if (pp->aCmpCount != 0) {
        pp->aCmpRemain--;
        if (pp->aCmpRemain == 0) {
            pp->aCmpCount = 0;
            pp->aCmpParam1 = pp->aCmpParam1Target;
            pp->aCmpParam2 = pp->aCmpParam2Target;
        }
    }

    if (pp->rotateCount != 0) {
        if (pp->rotateAccel) {
            pp->rotate += pp->rotateTarget;
            if (pp->rotateTarget >= 0.0f) {
                pp->rotateTarget += pp->rotateAccel;
            } else {
                pp->rotateTarget -= pp->rotateAccel;
            }
            if (--pp->rotateCount == 0) {
                pp->rotateAccel = 0.0f;
                pp->rotateTarget = 0.0f;
            }
        } else {
            pp->rotate +=
                (pp->rotateTarget - pp->rotate) / (f32) pp->rotateCount;
            pp->rotateCount--;
        }
    }

    if (pp->cmdWait == 0) {
        goto do_life;
    }
    if (--pp->cmdWait != 0) {
        goto do_life;
    }

    operand = 0;
    pc = pp->cmdList + pp->cmdPtr;

    for (;;) {
        opcode = *pc++;

        if (opcode < 0x80) {
            operand = opcode & 0x1F;
            if (opcode & 0x20) {
                operand = (operand << 8) + *pc++;
            }
            switch (opcode & 0xC0) {
            case 0x00:
                break;
            case 0x40: {
                u8 pn = *pc++;
                pp->poseNum = pn;
                {
                    HSD_PSTexGroup** tga;
                    HSD_PSTexGroup* texGrp;
                    u8 bank = pp->bank;
                    u8 tgIdx = pp->texGroup;

                    tga = psTexGroupArray[bank];
                    texGrp = tga[tgIdx];
                    if (texGrp != NULL && texGrp->texTable != NULL) {
                        if (texGrp->texTable[pp->poseNum] != NULL) {
                            pp->kind |= 0x400;
                        }
                    }
                }
                break;
            }
            }
        } else {
            operand = 0;
            cls = opcode & 0xF8;
            if (cls > 0x98) {
                cls = opcode & 0xF0;
                if (cls != 0xC0 && cls != 0xD0) {
                    cls = opcode;
                }
            }

            switch (cls) {
            case 0x80: {
                if (opcode & 1) {
                    pc = psReadFloat(pc, &pp->pos.x);
                }
                if (opcode & 2) {
                    pc = psReadFloat(pc, &pp->pos.y);
                }
                if (opcode & 4) {
                    pc = psReadFloat(pc, &pp->pos.z);
                }
                break;
            }

            case 0x88: {
                if (opcode & 1) {
                    pc = psReadFloat(pc, &v);
                    pp->pos.x += v;
                }
                if (opcode & 2) {
                    pc = psReadFloat(pc, &v);
                    pp->pos.y += v;
                }
                if (opcode & 4) {
                    pc = psReadFloat(pc, &v);
                    pp->pos.z += v;
                }
                break;
            }

            case 0x90: {
                if (opcode & 1) {
                    pc = psReadFloat(pc, &pp->vel.x);
                }
                if (opcode & 2) {
                    pc = psReadFloat(pc, &pp->vel.y);
                }
                if (opcode & 4) {
                    pc = psReadFloat(pc, &pp->vel.z);
                }
                break;
            }

            case 0x98: {
                if (opcode & 1) {
                    pc = psReadFloat(pc, &v);
                    pp->vel.x += v;
                }
                if (opcode & 2) {
                    pc = psReadFloat(pc, &v);
                    pp->vel.y += v;
                }
                if (opcode & 4) {
                    pc = psReadFloat(pc, &v);
                    pp->vel.z += v;
                }
                break;
            }

            case 0xA0: {
                pc = psReadCount(pc, &pp->sizeCount);
                pc = psReadFloat(pc, &pp->sizeTarget);
                if (pp->sizeCount == 0) {
                    pp->size = pp->sizeTarget;
                }
                break;
            }

            case 0xA1:
                pp->kind &= ~0x400;
                break;

            case 0xA2: {
                pc = psReadFloat(pc, &pp->grav);
                if (0.0f == pp->grav) {
                    pp->kind &= ~1;
                } else {
                    pp->kind |= 1;
                }
                break;
            }

            case 0xA3: {
                pc = psReadFloat(pc, &pp->fric);
                if (1.0f == pp->fric) {
                    pp->kind &= ~2;
                } else {
                    pp->kind |= 2;
                }
                break;
            }

            case 0xA4: {
                s32 idx;
                idx = (u8)pc[0] << 8;
                idx += pc[1];
                pc += 2;

                child = psGenerateParticleID0(&pp->next,
                                               pp->linkNo, pp->bank, idx, 0);
                if (child != NULL) {
                    child->idnum = pp->idnum;
                    child->gen = pp->gen;
                    if (pp->gen != NULL) {
                        pp->gen->numChild++;
                    }
                    if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
                        psSetParticleAppSRT(child, pp->appsrt);
                    } else {
                        psAttachParticleAppSRT(child, pp->appsrt);
                    }
                    child->pos.x = pp->pos.x;
                    child->pos.y = pp->pos.y;
                    child->pos.z = pp->pos.z;
                    psInterpretParticle(child, pp);
                }
                break;
            }

            case 0xF1: {
                s32 idx;
                u8 bank = pp->bank;
                idx = (u8)pc[0] << 8;
                idx += pc[1];
                pc += 2;
                if (var_psRefArray[bank] != NULL) {
                    idx = var_psRefArray[bank][idx];
                }

                child = psGenerateParticleID0(&pp->next,
                                               pp->linkNo, bank, idx, 0);
                if (child != NULL) {
                    child->idnum = pp->idnum;
                    child->gen = pp->gen;
                    if (pp->gen != NULL) {
                        pp->gen->numChild++;
                    }
                    if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
                        psSetParticleAppSRT(child, pp->appsrt);
                    } else {
                        psAttachParticleAppSRT(child, pp->appsrt);
                    }
                    child->pos.x = pp->pos.x;
                    child->pos.y = pp->pos.y;
                    child->pos.z = pp->pos.z;
                    psInterpretParticle(child, pp);
                }
                break;
            }

            case 0xA5: {
                HSD_Generator* gchild;
                idx = (u8)pc[0] << 8;
                idx += pc[1];
                pc += 2;
                gchild = psCreateGenerator(pp->linkNo, pp->bank,
                                                       idx);
                if (gchild != NULL) {
                    gchild->idnum = pp->idnum;
                    if (pp->gen != NULL) {
                        psSetGeneratorJObj(gchild, pp->gen->jobj);
                    }
                    gchild->type |= 0x100;
                    if (pp->gen != NULL) {
                        gchild->type |= (u16) (pp->gen->type & 0x3E00);
                        if (gchild->kind & (1 << 17)) {
                            gchild->type &= ~0x200;
                        }
                    }
                    if (pp->appsrt != NULL) {
                        if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
                            psSetGeneratorAppSRT(gchild, pp->appsrt);
                        } else {
                            psAttachGeneratorAppSRT(gchild, pp->appsrt);
                        }
                    }
                    if (pp->appsrt != NULL) {
                        if (gchild->appsrt != NULL) {
                            gchild->pos.x = pp->pos.x;
                            gchild->pos.y = pp->pos.y;
                            gchild->pos.z = pp->pos.z;
                            if (gchild->appsrt != pp->appsrt) {
                                gchild->appsrt->translate =
                                    pp->appsrt->translate;
                            }
                        }
                    } else if (gchild->appsrt != NULL) {
                        gchild->appsrt->translate.x = pp->pos.x;
                        gchild->appsrt->translate.y = pp->pos.y;
                        gchild->appsrt->translate.z = pp->pos.z;
                        gchild->pos.x = pp->pos.x;
                        gchild->pos.y = pp->pos.y;
                        gchild->pos.z = pp->pos.z;
                    } else {
                        gchild->pos.x = pp->pos.x;
                        gchild->pos.y = pp->pos.y;
                        gchild->pos.z = pp->pos.z;
                    }
                    if (gchild->appsrt != pp->appsrt) {
                        if (pp->appsrt == NULL) {
                            if (gchild->appsrt != NULL) {
                                psUpdateGeneratorFromJObj(gchild);
                                gchild->pos.x -= gchild->appsrt->translate.x;
                                gchild->pos.y -= gchild->appsrt->translate.y;
                                gchild->pos.z -= gchild->appsrt->translate.z;
                            }
                        } else {
                            psUpdateGeneratorFromJObj(pp->appsrt->gp);
                            if (gchild->appsrt != NULL) {
                                psUpdateGeneratorFromJObj(gchild);
                                gchild->pos.x += pp->appsrt->translate.x -
                                                  gchild->appsrt->translate.x;
                                gchild->pos.y += pp->appsrt->translate.y -
                                                  gchild->appsrt->translate.y;
                                gchild->pos.z += pp->appsrt->translate.z -
                                                  gchild->appsrt->translate.z;
                            } else {
                                gchild->pos.x += pp->appsrt->translate.x;
                                gchild->pos.y += pp->appsrt->translate.y;
                                gchild->pos.z += pp->appsrt->translate.z;
                            }
                        }
                    }
                    if (var_psChildGeneratorCallback != NULL) {
                        var_psChildGeneratorCallback(pp->gen, gchild, pp->bank, idx);
                    }
                }
                break;
            }

            case 0xEF: {
                HSD_Generator* gchild;
                idx = (u8)pc[0] << 8;
                idx += pc[1];
                flags = pc[2];
                pc += 3;
                gchild = psCreateGenerator(pp->linkNo, pp->bank,
                                                       idx);
                if (gchild != NULL) {
                    gchild->idnum = pp->idnum;
                    if (pp->gen != NULL) {
                        psSetGeneratorJObj(gchild, pp->gen->jobj);
                    }
                    gchild->type |= 0x100;
                    if (pp->gen != NULL) {
                        gchild->type |= (u16) (pp->gen->type & 0x3E00);
                        if (gchild->kind & (1 << 17)) {
                            gchild->type &= ~0x200;
                        }
                    }
                    if (pp->appsrt != NULL) {
                        if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
                            psSetGeneratorAppSRT(gchild, pp->appsrt);
                        } else {
                            psAttachGeneratorAppSRT(gchild, pp->appsrt);
                        }
                    }
                    gchild->kind &= 0xF1FFFFFF;
                    gchild->kind |= (flags & 7) << 25;
                    if (pp->appsrt != NULL) {
                        if (gchild->appsrt != NULL) {
                            gchild->pos.x = pp->pos.x;
                            gchild->pos.y = pp->pos.y;
                            gchild->pos.z = pp->pos.z;
                            if (gchild->appsrt != pp->appsrt) {
                                gchild->appsrt->translate =
                                    pp->appsrt->translate;
                            }
                        }
                    } else if (gchild->appsrt != NULL) {
                        gchild->appsrt->translate.x = pp->pos.x;
                        gchild->appsrt->translate.y = pp->pos.y;
                        gchild->appsrt->translate.z = pp->pos.z;
                        gchild->pos.x = pp->pos.x;
                        gchild->pos.y = pp->pos.y;
                        gchild->pos.z = pp->pos.z;
                    } else {
                        gchild->pos.x = pp->pos.x;
                        gchild->pos.y = pp->pos.y;
                        gchild->pos.z = pp->pos.z;
                    }
                    if (gchild->appsrt != pp->appsrt) {
                        if (pp->appsrt == NULL) {
                            if (gchild->appsrt != NULL) {
                                psUpdateGeneratorFromJObj(gchild);
                                gchild->pos.x -= gchild->appsrt->translate.x;
                                gchild->pos.y -= gchild->appsrt->translate.y;
                                gchild->pos.z -= gchild->appsrt->translate.z;
                            }
                        } else {
                            psUpdateGeneratorFromJObj(pp->appsrt->gp);
                            if (gchild->appsrt != NULL) {
                                psUpdateGeneratorFromJObj(gchild);
                                gchild->pos.x += pp->appsrt->translate.x -
                                                  gchild->appsrt->translate.x;
                                gchild->pos.y += pp->appsrt->translate.y -
                                                  gchild->appsrt->translate.y;
                                gchild->pos.z += pp->appsrt->translate.z -
                                                  gchild->appsrt->translate.z;
                            } else {
                                gchild->pos.x += pp->appsrt->translate.x;
                                gchild->pos.y += pp->appsrt->translate.y;
                                gchild->pos.z += pp->appsrt->translate.z;
                            }
                        }
                    }
                    if (var_psChildGeneratorCallback != NULL) {
                        var_psChildGeneratorCallback(pp->gen, gchild, pp->bank, idx);
                    }
                }
                break;
            }

            case 0xF0: {
                idx = (u8)pc[0] << 8;
                idx += pc[1];
                flags = pc[2];
                pc += 3;
                if (var_psRefArray[pp->bank] != NULL) {
                    idx = var_psRefArray[pp->bank][idx];
                }
                gchild = psCreateGenerator(pp->linkNo, pp->bank,
                                                       idx);
                if (gchild != NULL) {
                    gchild->idnum = pp->idnum;
                    if (pp->gen != NULL) {
                        psSetGeneratorJObj(gchild, pp->gen->jobj);
                    }
                    gchild->type |= 0x100;
                    if (pp->gen != NULL) {
                        gchild->type |= (u16) (pp->gen->type & 0x3E00);
                        if (gchild->kind & (1 << 17)) {
                            gchild->type &= ~0x200;
                        }
                    }
                    if (pp->appsrt != NULL) {
                        if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
                            psSetGeneratorAppSRT(gchild, pp->appsrt);
                        } else {
                            psAttachGeneratorAppSRT(gchild, pp->appsrt);
                        }
                    }
                    gchild->kind &= 0xF1FFFFFF;
                    gchild->kind |= (flags & 7) << 25;
                    if (pp->appsrt != NULL) {
                        if (gchild->appsrt != NULL) {
                            gchild->pos.x = pp->pos.x;
                            gchild->pos.y = pp->pos.y;
                            gchild->pos.z = pp->pos.z;
                            if (gchild->appsrt != pp->appsrt) {
                                gchild->appsrt->translate =
                                    pp->appsrt->translate;
                            }
                        }
                    } else if (gchild->appsrt != NULL) {
                        gchild->appsrt->translate.x = pp->pos.x;
                        gchild->appsrt->translate.y = pp->pos.y;
                        gchild->appsrt->translate.z = pp->pos.z;
                        gchild->pos.x = pp->pos.x;
                        gchild->pos.y = pp->pos.y;
                        gchild->pos.z = pp->pos.z;
                    } else {
                        gchild->pos.x = pp->pos.x;
                        gchild->pos.y = pp->pos.y;
                        gchild->pos.z = pp->pos.z;
                    }
                    if (gchild->appsrt != pp->appsrt) {
                        if (pp->appsrt == NULL) {
                            if (gchild->appsrt != NULL) {
                                psUpdateGeneratorFromJObj(gchild);
                                gchild->pos.x -= gchild->appsrt->translate.x;
                                gchild->pos.y -= gchild->appsrt->translate.y;
                                gchild->pos.z -= gchild->appsrt->translate.z;
                            }
                        } else {
                            psUpdateGeneratorFromJObj(pp->appsrt->gp);
                            if (gchild->appsrt != NULL) {
                                psUpdateGeneratorFromJObj(gchild);
                                gchild->pos.x += pp->appsrt->translate.x -
                                                  gchild->appsrt->translate.x;
                                gchild->pos.y += pp->appsrt->translate.y -
                                                  gchild->appsrt->translate.y;
                                gchild->pos.z += pp->appsrt->translate.z -
                                                  gchild->appsrt->translate.z;
                            } else {
                                gchild->pos.x += pp->appsrt->translate.x;
                                gchild->pos.y += pp->appsrt->translate.y;
                                gchild->pos.z += pp->appsrt->translate.z;
                            }
                        }
                    }
                    if (var_psChildGeneratorCallback != NULL) {
                        var_psChildGeneratorCallback(pp->gen, gchild, pp->bank, idx);
                    }
                }
                break;
            }

            case 0xA6: {
                s32 baseLife;
                s32 randomRange;
                baseLife = (u8)pc[0] << 8;
                baseLife += pc[1];
                randomRange = (u8)pc[2] << 8;
                randomRange += pc[3];
                pc += 4;
                pp->life = (u16) (baseLife +
                                   (s32) ((f32) randomRange * HSD_Randf()));
                break;
            }

            case 0xA7: {
                u8 threshold = *pc++;
                if (threshold >= (s32) (100.0f * HSD_Randf())) {
                    pp->life = 1;
                    goto exit_loop;
                }
                break;
            }

            case 0xA8: {
                pc = psReadFloat(pc, &v);
                pp->pos.x += 2.0f * v * HSD_Randf() - v;
                pc = psReadFloat(pc, &v);
                pp->pos.y += 2.0f * v * HSD_Randf() - v;
                pc = psReadFloat(pc, &v);
                pp->pos.z += 2.0f * v * HSD_Randf() - v;
                break;
            }

            case 0xA9: {
                pc = psReadFloat(pc, &v);
                psSpreadVel(pp, v);
                break;
            }

            case 0xF4: {
                pc = psReadFloat(pc, &v2);
                pc = psReadFloat(pc, &v3);
                pc = psReadFloat(pc, &v4);
                pc = psReadFloat(pc, &v);
                if (pp->gen != NULL) {
                    psSpreadVelAroundGenVel(pp, v, v2, v3, v4);
                }
                break;
            }

            case 0xF5: {
                if (pp->gen != NULL && pp->gen->appsrt != NULL) {
                    s32 was = pp->gen->type & 0x2000;
                    pp->gen->type |= 0x2000;
                    pp->gen->appsrt->var_billboard = 0;
                    if (was == 0) {
                        psUpdateGeneratorFromJObj(pp->gen);
                    }
                }
                break;
            }

            case 0xF6: {
                if (pp->gen != NULL && pp->gen->appsrt != NULL) {
                    s32 was = pp->gen->type & 0x1000;
                    pp->gen->type |= 0x1000;
                    if (was == 0) {
                        psUpdateGeneratorFromJObj(pp->gen);
                    }
                }
                break;
            }

            case 0xF7:
                pp->kind |= 0x10000000;
                break;

            case 0xAA: {
                s32 randomRange;
                u8 bank;
                idx = (u8)pc[0] << 8;
                idx += pc[1];
                randomRange = (u8)pc[2] << 8;
                randomRange += pc[3];
                pc += 4;

                idx += (s32) ((f32) randomRange * HSD_Randf());
                bank = pp->bank;
                if (var_psRefArray[bank] != NULL) {
                    idx = var_psRefArray[bank][idx];
                }

                child = psGenerateParticleID0(&pp->next,
                                               pp->linkNo, bank, idx, 0);
                if (child != NULL) {
                    child->pos.x = pp->pos.x;
                    child->pos.y = pp->pos.y;
                    child->pos.z = pp->pos.z;
                    child->idnum = pp->idnum;
                    child->gen = pp->gen;
                    if (pp->gen != NULL) {
                        pp->gen->numChild++;
                    }
                    if (pp->appsrt != NULL) {
                        if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
                            psSetParticleAppSRT(child, pp->appsrt);
                        } else {
                            psAttachParticleAppSRT(child, pp->appsrt);
                        }
                    }
                    psInterpretParticle(child, pp);
                }
                break;
            }

            case 0xAB: {
                pc = psReadFloat(pc, &v);
                pp->vel.x *= v;
                pp->vel.y *= v;
                pp->vel.z *= v;
                break;
            }

            case 0xAC: {
                pc = psReadCount(pc, &pp->sizeCount);
                pc = psReadFloat(pc, &pp->sizeTarget);
                pc = psReadFloat(pc, &v);
                pp->sizeTarget += v * HSD_Randf();
                if (pp->sizeCount == 0) {
                    pp->size = pp->sizeTarget;
                }
                break;
            }

            case 0xAD:
                pp->kind |= 0x80;
                break;

            case 0xAE:
                pp->kind &= ~(0x20 | 0x40);
                break;

            case 0xAF:
                pp->kind &= ~0x40;
                pp->kind |= 0x20;
                break;

            case 0xB0:
                pp->kind &= ~0x20;
                pp->kind |= 0x40;
                break;

            case 0xB1:
                pp->kind |= (0x20 | 0x40);
                break;

            case 0xB2: {
                HSD_psAppSRT* srt = pp->appsrt;
                if (srt == NULL) {
                    break;
                }
                if (srt->var_billboard != 0) {
                    break;
                }
                psUpdateGeneratorFromJObj(srt->gp);
                srt = pp->appsrt;
                {
                    Vec3 t = srt->translate;
                    t.x += srt->translate_ofs.x;
                    t.y += srt->translate_ofs.y;
                    t.z += srt->translate_ofs.z;
                    fn_psMtxSRT(srt->mmtx, &srt->scale,
                                                 &srt->rot, &t, NULL);
                }
                srt = pp->appsrt;
                {
                    f32 x = pp->pos.x, y = pp->pos.y, z = pp->pos.z;
                    f32 nx, ny, nz;
                    nx = srt->mmtx[0][0] * x + srt->mmtx[0][1] * y +
                                srt->mmtx[0][2] * z + srt->mmtx[0][3];
                    ny = srt->mmtx[1][0] * x + srt->mmtx[1][1] * y +
                                srt->mmtx[1][2] * z + srt->mmtx[1][3];
                    nz = srt->mmtx[2][0] * x + srt->mmtx[2][1] * y +
                                srt->mmtx[2][2] * z + srt->mmtx[2][3];
                    pp->pos.x = nx;
                    pp->pos.y = ny;
                    pp->pos.z = nz;
                }
                (s32)psRemoveParticleAppSRT(pp);
                break;
            }

            case 0xB3: {
                s32 step;
                if (pp->aCmpCount != 0) {
                    step = ((s32) pp->aCmpRemain << 16) / (s32) pp->aCmpCount;
                    pp->aCmpParam1 =
                        (u8) ((((s32) pp->aCmpParam1Target << 16) +
                               step * ((s32) pp->aCmpParam1 -
                                       (s32) pp->aCmpParam1Target)) >>
                              16);
                    pp->aCmpParam2 =
                        (u8) ((((s32) pp->aCmpParam2Target << 16) +
                               step * ((s32) pp->aCmpParam2 -
                                       (s32) pp->aCmpParam2Target)) >>
                              16);
                }
                pc = psReadCount(pc, &pp->aCmpCount);
                pp->aCmpMode = *pc++;
                pp->aCmpParam1Target = *pc++;
                pp->aCmpParam2Target = *pc++;
                if (pp->aCmpCount == 0) {
                    pp->aCmpParam1 = pp->aCmpParam1Target;
                    pp->aCmpParam2 = pp->aCmpParam2Target;
                    pp->aCmpRemain = 0;
                    pp->aCmpCount = 0;
                } else {
                    pp->aCmpRemain = pp->aCmpCount;
                }
                break;
            }

            case 0xB4:
                pp->kind |= 0x200;
                break;

            case 0xB5:
                pp->kind &= ~0x200;
                break;

            case 0xB6: {
                pc = psReadCount(pc, &pp->rotateCount);
                pc = psReadFloat(pc, &v);
                pp->rotateTarget += v;
                if (pp->rotateCount == 0) {
                    pp->rotate = pp->rotateTarget;
                }
                break;
            }

            case 0xB7: {
                idx = *pc++;
                psAimVelAtJObj(
                    pp, psPointJObj[idx + pp->pJObjOfs]);
                break;
            }

            case 0xB8: {
                idx = *pc++ + pp->pJObjOfs;
                pc = psReadFloat(pc, &v);
                pc = psReadFloat(pc, &v2);
                if (applyForceJObj(pp, psPointJObj[idx], v, v2) != 0) {
                    pp->life = 1;
                    goto exit_loop;
                }
                break;
            }

            case 0xB9: {
                idx = (u8)pc[0] << 8;
                idx += pc[1];
                pc += 2;

                child = psGenerateParticleID0(&pp->next,
                                               pp->linkNo, pp->bank, idx, 0);
                if (child != NULL) {
                    child->pos.x = pp->pos.x;
                    child->pos.y = pp->pos.y;
                    child->pos.z = pp->pos.z;
                    child->vel.x = pp->vel.x;
                    child->vel.y = pp->vel.y;
                    child->vel.z = pp->vel.z;
                    child->idnum = pp->idnum;
                    child->gen = pp->gen;
                    if (pp->gen != NULL) {
                        pp->gen->numChild++;
                    }
                    if (pp->appsrt != NULL) {
                        if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
                            psSetParticleAppSRT(child, pp->appsrt);
                        } else {
                            psAttachParticleAppSRT(child, pp->appsrt);
                        }
                    }
                    psInterpretParticle(child, pp);
                }
                break;
            }

            case 0xF2: {
                u8 bank = pp->bank;
                idx = (u8)pc[0] << 8;
                idx += pc[1];
                pc += 2;
                if (var_psRefArray[bank] != NULL) {
                    idx = var_psRefArray[bank][idx];
                }

                child = psGenerateParticleID0(&pp->next,
                                               pp->linkNo, bank, idx, 0);
                if (child != NULL) {
                    child->pos.x = pp->pos.x;
                    child->pos.y = pp->pos.y;
                    child->pos.z = pp->pos.z;
                    child->vel.x = pp->vel.x;
                    child->vel.y = pp->vel.y;
                    child->vel.z = pp->vel.z;
                    child->idnum = pp->idnum;
                    child->gen = pp->gen;
                    if (pp->gen != NULL) {
                        pp->gen->numChild++;
                    }
                    if (pp->appsrt != NULL) {
                        if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
                            psSetParticleAppSRT(child, pp->appsrt);
                        } else {
                            psAttachParticleAppSRT(child, pp->appsrt);
                        }
                    }
                    psInterpretParticle(child, pp);
                }
                break;
            }

            case 0xBA: {
                s32 step;

                if (pp->primColCount != 0) {
                    step = ((s32) pp->primColRemain << 16) /
                           (s32) pp->primColCount;
                    pp->primCol.r = (u8) ((((s32) pp->primColTarget.r << 16) +
                                           step * ((s32) pp->primCol.r -
                                                   (s32) pp->primColTarget.r)) >>
                                          16);
                    pp->primCol.g = (u8) ((((s32) pp->primColTarget.g << 16) +
                                           step * ((s32) pp->primCol.g -
                                                   (s32) pp->primColTarget.g)) >>
                                          16);
                    pp->primCol.b = (u8) ((((s32) pp->primColTarget.b << 16) +
                                           step * ((s32) pp->primCol.b -
                                                   (s32) pp->primColTarget.b)) >>
                                          16);
                    pp->primCol.a = (u8) ((((s32) pp->primColTarget.a << 16) +
                                           step * ((s32) pp->primCol.a -
                                                   (s32) pp->primColTarget.a)) >>
                                          16);
                }

                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->primColTarget.r = (u8) psAddColorClamped(pp->primColTarget.r, v);
                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->primColTarget.g = (u8) psAddColorClamped(pp->primColTarget.g, v);
                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->primColTarget.b = (u8) psAddColorClamped(pp->primColTarget.b, v);
                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->primColTarget.a = (u8) psAddColorClamped(pp->primColTarget.a, v);

                if (pp->primColCount == 0) {
                    pp->primCol = pp->primColTarget;
                } else {
                    pp->primColRemain = pp->primColCount;
                }
                break;
            }

            case 0xBB: {
                s32 step;

                if (pp->envColCount != 0) {
                    step = ((s32) pp->envColRemain << 16) /
                           (s32) pp->envColCount;
                    pp->envCol.r = (u8) ((((s32) pp->envColTarget.r << 16) +
                                          step * ((s32) pp->envCol.r -
                                                  (s32) pp->envColTarget.r)) >>
                                         16);
                    pp->envCol.g = (u8) ((((s32) pp->envColTarget.g << 16) +
                                          step * ((s32) pp->envCol.g -
                                                  (s32) pp->envColTarget.g)) >>
                                         16);
                    pp->envCol.b = (u8) ((((s32) pp->envColTarget.b << 16) +
                                          step * ((s32) pp->envCol.b -
                                                  (s32) pp->envColTarget.b)) >>
                                         16);
                    pp->envCol.a = (u8) ((((s32) pp->envColTarget.a << 16) +
                                          step * ((s32) pp->envCol.a -
                                                  (s32) pp->envColTarget.a)) >>
                                         16);
                }

                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->envColTarget.r = (u8) psAddColorClamped(pp->envColTarget.r, v);
                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->envColTarget.g = (u8) psAddColorClamped(pp->envColTarget.g, v);
                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->envColTarget.b = (u8) psAddColorClamped(pp->envColTarget.b, v);
                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->envColTarget.a = (u8) psAddColorClamped(pp->envColTarget.a, v);

                if (pp->envColCount == 0) {
                    pp->envCol = pp->envColTarget;
                } else {
                    pp->envColRemain = pp->envColCount;
                }
                break;
            }

            case 0xBC: {
                s32 randRange;
                pp->poseNum = *pc++;
                v = *pc++;
                pp->poseNum = (u8) (s32) (v * HSD_Randf() +
                                           (f32) pp->poseNum);
                {
                    u8 bank = pp->bank;
                    u8 tgIdx = pp->texGroup;
                    HSD_PSTexGroup** tga =
                        psTexGroupArray[bank];
                    HSD_PSTexGroup* texGrp = tga[tgIdx];
                    if (texGrp != NULL && texGrp->texTable != NULL) {
                        if (texGrp->texTable[pp->poseNum] != NULL) {
                            pp->kind |= 0x400;
                        }
                    }
                }
                break;
            }

            case 0xBD: {
                pc = psReadFloat(pc, &v);
                pc = psReadFloat(pc, &v2);
                v = v + v2 * HSD_Randf();
                v2 = sqrtf(pp->vel.x * pp->vel.x + pp->vel.y * pp->vel.y +
                      pp->vel.z * pp->vel.z);
                if (v2 > 1e-10f) {
                    v /= v2;
                    pp->vel.x *= v;
                    pp->vel.y *= v;
                    pp->vel.z *= v;
                }
                break;
            }

            case 0xBE: {
                pc = psReadFloat(pc, &v);
                pp->vel.x *= v;
                pc = psReadFloat(pc, &v);
                pp->vel.y *= v;
                pc = psReadFloat(pc, &v);
                pp->vel.z *= v;
                break;
            }

            case 0xBF: {
                u8 idx = *pc++;
                pp->kind |= (((idx + pp->pJObjOfs) & 7) << 12) | 0x8000;
                break;
            }

            case 0xC0: {
                s32 step;
                if (pp->primColCount != 0) {
                    step = ((s32) pp->primColRemain << 16) /
                           (s32) pp->primColCount;
                    pp->primCol.r = (u8) ((((s32) pp->primColTarget.r << 16) +
                                           step * ((s32) pp->primCol.r -
                                                   (s32) pp->primColTarget.r)) >>
                                          16);
                    pp->primCol.g = (u8) ((((s32) pp->primColTarget.g << 16) +
                                           step * ((s32) pp->primCol.g -
                                                   (s32) pp->primColTarget.g)) >>
                                          16);
                    pp->primCol.b = (u8) ((((s32) pp->primColTarget.b << 16) +
                                           step * ((s32) pp->primCol.b -
                                                   (s32) pp->primColTarget.b)) >>
                                          16);
                    pp->primCol.a = (u8) ((((s32) pp->primColTarget.a << 16) +
                                           step * ((s32) pp->primCol.a -
                                                   (s32) pp->primColTarget.a)) >>
                                          16);
                }
                pc = psReadCount(pc, &pp->primColCount);
                pp->primColTarget = pp->primCol;
                if (opcode & 1) {
                    pp->primColTarget.r = *pc++;
                }
                if (opcode & 2) {
                    pp->primColTarget.g = *pc++;
                }
                if (opcode & 4) {
                    pp->primColTarget.b = *pc++;
                }
                if (opcode & 8) {
                    pp->primColTarget.a = *pc++;
                }
                if (pp->primColCount == 0) {
                    pp->primCol = pp->primColTarget;
                    pp->primColRemain = 0;
                } else {
                    pp->primColRemain = pp->primColCount;
                }
                break;
            }

            case 0xD0: {
                s32 step;
                if (pp->envColCount != 0) {
                    step = ((s32) pp->envColRemain << 16) /
                           (s32) pp->envColCount;
                    pp->envCol.r = (u8) ((((s32) pp->envColTarget.r << 16) +
                                          step * ((s32) pp->envCol.r -
                                                  (s32) pp->envColTarget.r)) >>
                                         16);
                    pp->envCol.g = (u8) ((((s32) pp->envColTarget.g << 16) +
                                          step * ((s32) pp->envCol.g -
                                                  (s32) pp->envColTarget.g)) >>
                                         16);
                    pp->envCol.b = (u8) ((((s32) pp->envColTarget.b << 16) +
                                          step * ((s32) pp->envCol.b -
                                                  (s32) pp->envColTarget.b)) >>
                                         16);
                    pp->envCol.a = (u8) ((((s32) pp->envColTarget.a << 16) +
                                          step * ((s32) pp->envCol.a -
                                                  (s32) pp->envColTarget.a)) >>
                                         16);
                }
                pc = psReadCount(pc, &pp->envColCount);
                pp->envColTarget = pp->envCol;
                if (opcode & 1) {
                    pp->envColTarget.r = *pc++;
                }
                if (opcode & 2) {
                    pp->envColTarget.g = *pc++;
                }
                if (opcode & 4) {
                    pp->envColTarget.b = *pc++;
                }
                if (opcode & 8) {
                    pp->envColTarget.a = *pc++;
                }
                if (pp->envColCount == 0) {
                    pp->envCol = pp->envColTarget;
                    pp->envColRemain = 0;
                } else {
                    pp->envColRemain = pp->envColCount;
                }
                break;
            }

            case 0xE0: {
                s32 step;
                if (pp->primColCount != 0) {
                    step = ((s32) pp->primColRemain << 16) /
                           (s32) pp->primColCount;
                    pp->primCol.r = (u8) ((((s32) pp->primColTarget.r << 16) +
                                           step * ((s32) pp->primCol.r -
                                                   (s32) pp->primColTarget.r)) >>
                                          16);
                    pp->primCol.g = (u8) ((((s32) pp->primColTarget.g << 16) +
                                           step * ((s32) pp->primCol.g -
                                                   (s32) pp->primColTarget.g)) >>
                                          16);
                    pp->primCol.b = (u8) ((((s32) pp->primColTarget.b << 16) +
                                           step * ((s32) pp->primCol.b -
                                                   (s32) pp->primColTarget.b)) >>
                                          16);
                    pp->primCol.a = (u8) ((((s32) pp->primColTarget.a << 16) +
                                           step * ((s32) pp->primCol.a -
                                                   (s32) pp->primColTarget.a)) >>
                                          16);
                }
                if (pp->envColCount != 0) {
                    step = ((s32) pp->envColRemain << 16) /
                           (s32) pp->envColCount;
                    pp->envCol.r = (u8) ((((s32) pp->envColTarget.r << 16) +
                                          step * ((s32) pp->envCol.r -
                                                  (s32) pp->envColTarget.r)) >>
                                         16);
                    pp->envCol.g = (u8) ((((s32) pp->envColTarget.g << 16) +
                                          step * ((s32) pp->envCol.g -
                                                  (s32) pp->envColTarget.g)) >>
                                         16);
                    pp->envCol.b = (u8) ((((s32) pp->envColTarget.b << 16) +
                                          step * ((s32) pp->envCol.b -
                                                  (s32) pp->envColTarget.b)) >>
                                         16);
                    pp->envCol.a = (u8) ((((s32) pp->envColTarget.a << 16) +
                                          step * ((s32) pp->envCol.a -
                                                  (s32) pp->envColTarget.a)) >>
                                         16);
                }

                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->primColTarget.r = (u8) psAddColorClamped(pp->primColTarget.r, v);
                pp->envColTarget.r = (u8) psAddColorClamped(pp->envColTarget.r, v);
                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->primColTarget.g = (u8) psAddColorClamped(pp->primColTarget.g, v);
                pp->envColTarget.g = (u8) psAddColorClamped(pp->envColTarget.g, v);
                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->primColTarget.b = (u8) psAddColorClamped(pp->primColTarget.b, v);
                pp->envColTarget.b = (u8) psAddColorClamped(pp->envColTarget.b, v);
                v = HSD_Randf() * (f32) ((s8) *pc++ * 2);
                pp->primColTarget.a = (u8) psAddColorClamped(pp->primColTarget.a, v);
                pp->envColTarget.a = (u8) psAddColorClamped(pp->envColTarget.a, v);

                if (pp->primColCount == 0) {
                    pp->primCol = pp->primColTarget;
                }
                pp->primColRemain = pp->primColCount;

                if (pp->envColCount == 0) {
                    pp->envCol = pp->envColTarget;
                }
                pp->envColRemain = pp->envColCount;
                break;
            }

            case 0xE9: {
                s32 step;

                if (pp->primColCount != 0) {
                    step = ((s32) pp->primColRemain << 16) /
                           (s32) pp->primColCount;
                    pp->primCol.r = (u8) ((((s32) pp->primColTarget.r << 16) +
                                           step * ((s32) pp->primCol.r -
                                                   (s32) pp->primColTarget.r)) >>
                                          16);
                    pp->primCol.g = (u8) ((((s32) pp->primColTarget.g << 16) +
                                           step * ((s32) pp->primCol.g -
                                                   (s32) pp->primColTarget.g)) >>
                                          16);
                    pp->primCol.b = (u8) ((((s32) pp->primColTarget.b << 16) +
                                           step * ((s32) pp->primCol.b -
                                                   (s32) pp->primColTarget.b)) >>
                                          16);
                    pp->primCol.a = (u8) ((((s32) pp->primColTarget.a << 16) +
                                           step * ((s32) pp->primCol.a -
                                                   (s32) pp->primColTarget.a)) >>
                                          16);
                }
                if (pp->envColCount != 0) {
                    step = ((s32) pp->envColRemain << 16) /
                           (s32) pp->envColCount;
                    pp->envCol.r = (u8) ((((s32) pp->envColTarget.r << 16) +
                                          step * ((s32) pp->envCol.r -
                                                  (s32) pp->envColTarget.r)) >>
                                         16);
                    pp->envCol.g = (u8) ((((s32) pp->envColTarget.g << 16) +
                                          step * ((s32) pp->envCol.g -
                                                  (s32) pp->envColTarget.g)) >>
                                         16);
                    pp->envCol.b = (u8) ((((s32) pp->envColTarget.b << 16) +
                                          step * ((s32) pp->envCol.b -
                                                  (s32) pp->envColTarget.b)) >>
                                         16);
                    pp->envCol.a = (u8) ((((s32) pp->envColTarget.a << 16) +
                                          step * ((s32) pp->envCol.a -
                                                  (s32) pp->envColTarget.a)) >>
                                         16);
                }

                flags = pc[0];
                idx = pc[1];
                pc += 2;
                if (idx != 0) {
                    v = (f32) (s32) ((f32) (idx + 1) * HSD_Randf()) /
                        (f32) idx;
                } else {
                    v = HSD_Randf();
                }
                if (flags & 1) {
                    v2 = v * (f32) ((s8) *pc++ * 2);
                    if (flags & 0x10) {
                        pp->primColTarget.r = (u8) psAddColorClamped(pp->primColTarget.r, v2);
                    }
                    if (flags & 0x20) {
                        pp->envColTarget.r = (u8) psAddColorClamped(pp->envColTarget.r, v2);
                    }
                }
                if (flags & 2) {
                    v2 = v * (f32) ((s8) *pc++ * 2);
                    if (flags & 0x10) {
                        pp->primColTarget.g = (u8) psAddColorClamped(pp->primColTarget.g, v2);
                    }
                    if (flags & 0x20) {
                        pp->envColTarget.g = (u8) psAddColorClamped(pp->envColTarget.g, v2);
                    }
                }
                if (flags & 4) {
                    v2 = v * (f32) ((s8) *pc++ * 2);
                    if (flags & 0x10) {
                        pp->primColTarget.b = (u8) psAddColorClamped(pp->primColTarget.b, v2);
                    }
                    if (flags & 0x20) {
                        pp->envColTarget.b = (u8) psAddColorClamped(pp->envColTarget.b, v2);
                    }
                }
                if (flags & 8) {
                    if (idx != 0) {
                        v = (f32) ((s8) *pc++ * 2) *
                            (f32) (s32) ((f32) (idx + 1) * HSD_Randf()) /
                            (f32) idx;
                    } else {
                        v = (f32) ((s8) *pc++ * 2) * HSD_Randf();
                    }
                    if (flags & 0x10) {
                        pp->primColTarget.a = (u8) psAddColorClamped(pp->primColTarget.a, v);
                    }
                    if (flags & 0x20) {
                        pp->envColTarget.a = (u8) psAddColorClamped(pp->envColTarget.a, v);
                    }
                }

                if (pp->primColCount == 0) {
                    pp->primCol = pp->primColTarget;
                }
                pp->primColRemain = pp->primColCount;

                if (pp->envColCount == 0) {
                    pp->envCol = pp->envColTarget;
                }
                pp->envColRemain = pp->envColCount;
                break;
            }

            case 0xE1: {
                idx = *pc++;
                if (idx == 0) {
                    pp->callback = NULL;
                } else {
                    pp->callback = psCallback[idx - 1];
                }
                break;
            }

            case 0xEC: {
                idx = *pc++;
                pc = psReadFloat(pc, &v);
                if (pp->gen->userfunc != NULL &&
                    pp->gen->userfunc->setUserData != NULL)
                {
                    pp->gen->userfunc->setUserData(pp, (u8) idx, v);
                } else if (pp->userdata != NULL) {
                    pp->userdata[idx] = v;
                }
                break;
            }

            case 0xE2:
                pp->kind |= 8;
                break;

            case 0xE3:
                pp->palNum = *pc++;
                break;

            case 0xE4: {
                u8 mode = *pc++ & 3;
                switch (mode) {
                case 0:
                    pp->kind &= ~0x40000;
                    break;
                case 1:
                    pp->kind |= 0x40000;
                    break;
                case 2:
                    pp->kind ^= 0x40000;
                    break;
                case 3:
                    if (HSD_Randf() < 0.5f) {
                        pp->kind &= ~0x40000;
                    } else {
                        pp->kind |= 0x40000;
                    }
                    break;
                }
                break;
            }

            case 0xE5: {
                u8 mode = *pc++ & 3;
                switch (mode) {
                case 0:
                    pp->kind &= ~0x80000;
                    break;
                case 1:
                    pp->kind |= 0x80000;
                    break;
                case 2:
                    pp->kind ^= 0x80000;
                    break;
                case 3:
                    if (HSD_Randf() < 0.5f) {
                        pp->kind &= ~0x80000;
                    } else {
                        pp->kind |= 0x80000;
                    }
                    break;
                }
                break;
            }

            case 0xE6:
                pp->kind |= 0x200000;
                break;

            case 0xE7:
                pp->kind &= ~0x200000;
                break;

            case 0xE8: {
                pc = psReadFloat(pc, &v);
                if (v < 0.0f) {
                    pp->kind &= ~0x100000;
                } else {
                    pp->kind |= 0x100000;
                    pp->trail = v;
                }
                break;
            }

            case 0xEA: {
                s32 step;

                if (pp->matColCount != 0) {
                    step = ((s32) pp->matColRemain << 16) /
                           (s32) pp->matColCount;
                    pp->matRGB = (u8) ((((s32) pp->matRGBTarget << 16) +
                                        step * ((s32) pp->matRGB -
                                                (s32) pp->matRGBTarget)) >>
                                       16);
                    pp->matA = (u8) ((((s32) pp->matATarget << 16) +
                                      step * ((s32) pp->matA -
                                              (s32) pp->matATarget)) >>
                                     16);
                }
                pc = psReadCount(pc, &pp->matColCount);
                flags = *pc++;
                pp->matRGBTarget = pp->matRGB;
                if (flags & 1) {
                    pp->matRGBTarget = *pc++;
                }
                if (flags & 8) {
                    pp->matATarget = *pc++;
                }
                if (pp->matColCount == 0) {
                    pp->matRGB = pp->matRGBTarget;
                    pp->matColRemain = 0;
                } else {
                    pp->matColRemain = pp->matColCount;
                }
                break;
            }

            case 0xEB: {
                s32 step;

                if (pp->ambColCount != 0) {
                    step = ((s32) pp->ambColRemain << 16) /
                           (s32) pp->ambColCount;
                    pp->ambRGB = (u8) ((((s32) pp->ambRGBTarget << 16) +
                                        step * ((s32) pp->ambRGB -
                                                (s32) pp->ambRGBTarget)) >>
                                       16);
                    pp->ambA = (u8) ((((s32) pp->ambATarget << 16) +
                                      step * ((s32) pp->ambA -
                                              (s32) pp->ambATarget)) >>
                                     16);
                }
                pc = psReadCount(pc, &pp->ambColCount);
                flags = *pc++;
                pp->ambRGBTarget = pp->ambRGB;
                if (flags & 1) {
                    pp->ambRGBTarget = *pc++;
                }
                if (flags & 8) {
                    pp->ambATarget = *pc++;
                }
                if (pp->ambColCount == 0) {
                    pp->ambRGB = pp->ambRGBTarget;
                    pp->ambColRemain = 0;
                } else {
                    pp->ambColRemain = pp->ambColCount;
                }
                break;
            }

            case 0xED: {
                s32 timing;
                pc = psReadFloat(pc, &v);
                pc = psReadFloat(pc, &v2);
                timing = *pc++;

                if (timing != 0) {
                    v = v + v2 * (f32) (s32) ((f32) (timing + 1) * HSD_Randf()) / (f32) timing;
                } else {
                    v = v + v2 * HSD_Randf();
                }
                pp->rotateTarget += v;
                pp->rotate += v;
                break;
            }

            case 0xF3: {
                s32 mode = *pc++;
                pc = psReadFloat(pc, &pp->rotateTarget);
                pc = psReadFloat(pc, &pp->rotateAccel);
                pc = psReadCount(pc, &pp->rotateCount);
                if (pp->rotateCount != 0) {
                    if (mode == 0) {
                        f64 half = 0.5;
                        pp->rotateTarget = pp->rotateAccel * half +
                                            pp->rotateTarget;
                    } else {
                        f64 half;
                        f32 neg = -1.0f;
                        pp->rotateTarget = pp->rotateTarget * neg;
                        half = 0.5;
                        pp->rotateTarget =
                            pp->rotateTarget - pp->rotateAccel * half;
                    }
                } else {
                    pp->rotateTarget = 0.0f;
                    pp->rotateAccel = 0.0f;
                }
                break;
            }

            case 0xFA:
                pp->loopCount = *pc++;
                pp->cmdLoopPtr = (u16) (pc - pp->cmdList);
                break;

            case 0xFB:
                if (--pp->loopCount != 0) {
                    pc = pp->cmdList + pp->cmdLoopPtr;
                }
                break;

            case 0xFC:
                pp->cmdMarkPtr = (u16) (pc - pp->cmdList);
                break;

            case 0xFD:
                pc = pp->cmdList + pp->cmdMarkPtr;
                break;

            case 0xFE:
            case 0xFF:
                pp->life = 1;
                goto exit_loop;

            default:
                break;
            }
        }

        if (operand != 0) {
            break;
        }
    }

exit_loop:
    pp->cmdPtr = (u16) (pc - pp->cmdList);
    pp->cmdWait = (u16) operand;

do_life:
    if (--pp->life == 0) {
    do_kill:
        if (pp->gen != NULL && pp->gen->userfunc != NULL &&
            pp->gen->userfunc->hookDelete != NULL)
        {
            pp->gen->userfunc->hookDelete(pp);
        }

        if (pp->gen != NULL) {
            pp->gen->numChild--;
        }
        next = psGetNextParticle(pp);
        if (pp->appsrt != NULL) {
            if ((s32)psRemoveParticleAppSRT(pp) == 0 && prev == NULL) {
                if (_psListGetFirst(pp->linkNo) != next) {
                    next = _psListGetFirst(pp->linkNo);
                }
            }
        }
        psDeletePntJObjwithParticle(pp);
        _psListDelete(pp, prev);
        return next;
    }

    if (pp->kind & 4) {
        HSD_Generator* gp = pp->gen;
        f32 sinA, sinB, cosA, cosB;
        f32 R;
        f32 d, e, vz;

        sinA = psinterpret_sin(pp->grav);
        sinB = psinterpret_sin(pp->fric);
        cosA = psinterpret_cos(pp->grav);
        cosB = psinterpret_cos(pp->fric);

        pp->vel.z += gp->aux.tornado.vel;

        R = gp->radius < 0.0f ? -gp->radius : gp->radius;
        {
            f32 ang;
            if ((ang = gp->angle) < 0.0f) {
                ang = -ang;
            }
            R += pp->vel.z * tanf(ang);
            R *= pp->vel.y;
        }
        pp->vel.x += gp->grav;

        d = R * psinterpret_cos(pp->vel.x);
        e = R * psinterpret_sin(pp->vel.x);
        vz = pp->vel.z;

        pp->pos.x = gp->pos.x + (d * cosB + vz * sinB);
        pp->pos.y =
            gp->pos.y + (cosB * (vz * sinA) + (sinB * (-d * sinA) + e * cosA));
        pp->pos.z =
            gp->pos.z + (cosB * (vz * cosA) + (sinB * (-d * cosA) - e * sinA));
    } else {
        if (pp->kind & 1) {
            pp->vel.y -= pp->grav;
        }
        if (pp->kind & 2) {
            pp->vel.x *= pp->fric;
            pp->vel.y *= pp->fric;
            pp->vel.z *= pp->fric;
        }
        if (pp->vel_flags & 2) {
            pp->vel2.x *= pp->fric2;
            pp->vel2.y *= pp->fric2;
            pp->vel2.z *= pp->fric2;
        }
        if (pp->vel_flags & 1) {
            pp->vel_flags &= ~1;
        } else {
            pp->pos.x += pp->vel.x;
            pp->pos.y += pp->vel.y;
            pp->pos.z += pp->vel.z;
            if (pp->vel_flags & 2) {
                pp->pos.x += pp->vel2.x;
                pp->pos.y += pp->vel2.y;
                pp->pos.z += pp->vel2.z;
            }
        }
    }

    if (pp->kind & 0x8000) {
        s32 jobjIdx = (pp->kind >> 12) & 7;
        HSD_JObj* jobj;

        if (psPointJObj[jobjIdx] == NULL) {
            HSD_JObj* newJObj = HSD_JObjAlloc();
            if (newJObj != NULL) {
                psSetPointJObj(jobjIdx + 1, newJObj);
                HSD_JObjUnref(newJObj);
            }
        }

        jobj = psPointJObj[jobjIdx];
        if (jobj != NULL) {
            HSD_JObjSetupMatrix(jobj);
            jobj = psPointJObj[jobjIdx];
            HSD_JObjAddTranslationX(jobj, pp->pos.x - jobj->mtx[0][3]);
            jobj = psPointJObj[jobjIdx];
            HSD_JObjAddTranslationY(jobj, pp->pos.y - jobj->mtx[1][3]);
            jobj = psPointJObj[jobjIdx];
            HSD_JObjAddTranslationZ(jobj, pp->pos.z - jobj->mtx[2][3]);
        }
    }

    if (pp->callback != NULL) {
        if (pp->callback(pp) == -1) {
            goto do_kill;
        }
    }
    return psGetNextParticle(pp);
}

s32 psAddColorClamped(u8 old, f32 delta) {
    f32 v = (f32)old + delta;
    if (v < 0.0f) {
        v = 0.0f;
    }
    if (v > 255.0f) {
        v = 255.0f;
    }
    return (s32)v;
}

#include "types.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/psstructs.h"

void fn_psMtxSRT(Mtx m, Vec3* s, Quaternion* r, Vec3* t, Vec3* ss)
{
    HSD_MtxSRT(m, s, r, t, ss);
}

#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/psstructs.h"

#include "sysdolphin/baselib/object.h"

void psSetGeneratorJObj(HSD_Generator* gp, HSD_JObj* jobj)
{
    if (gp != NULL) {
        gp->jobj = jobj;
        if (jobj != NULL) {
            HSD_JObjRef(jobj);
        }
    }
}

#include "types.h"
#include "sysdolphin/baselib/psstructs.h"

HSD_Particle* psGetNextParticle(HSD_Particle* pp)
{
    return pp->next;
}

#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/pslist.h"

void psInterpretParticles(u32 mask)
{
    HSD_Particle* p;
    HSD_Particle* next;
    HSD_Particle* lastPP;
    s32 i;
    HSD_Particle* r;

    for (i = 0; i < 32; i++, mask >>= 1) {
        if (mask & 0x10000) {
            continue;
        }
        lastPP = NULL;
        for (p = _psListGetFirst(i); p != NULL; p = next) {
            next = p->next;
            r = psInterpretParticle(p, lastPP);
            if (next != NULL) {
                if (p->next == next) {
                    lastPP = p;
                } else if (r != next) {
                    for (lastPP = r; lastPP->next != next; lastPP = lastPP->next) {
                        if (!lastPP) {
                            __assert(__FILE__, 0x739, "lastPP");
                        }
                    }
                }
            }
        }
    }
}

