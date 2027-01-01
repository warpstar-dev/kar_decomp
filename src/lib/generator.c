#include "types.h"
#include "msl/math_ppc.h"
#include "msl/float.h"
#include "sysdolphin/baselib/list.h"

#include "msl/string.h"

#include "sysdolphin/baselib/memory.h"

#include "sysdolphin/baselib/particle.h"

#include "sysdolphin/baselib/generator.h"

#include "sysdolphin/baselib/jobj.h"

#include "sysdolphin/baselib/psstructs.h"

#include "sysdolphin/baselib/hsdtypes.h"

#include "sysdolphin/baselib/debug.h"

#include "sysdolphin/baselib/hsdproto.h"

#include "dolphin/mtxtypes.h"

#include "dolphin/mtx.h"

#include "sysdolphin/baselib/random.h"

#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/mtx.h"

#include "msl/math_inline.h"
#include "sysdolphin/baselib/class.h"
#include <sysdolphin/baselib/object.h>
#include "msl/trig_inline.h"

u16 var_psIdNum = 0x100;

u16 psGetNewIDNum(void)
{
    var_psIdNum++;
    if (var_psIdNum < 256) {
        var_psIdNum = 256;
    }
    return var_psIdNum;
}

static void (*var_psUserGeneratorEmit)(HSD_Generator* gen, Mtx mtx);
static void (*var_psUserGeneratorCreate)(HSD_Generator* gen);
static HSD_CObj* psCamera;
static HSD_Generator* freeGenerator;
HSD_Generator* activeGenerator;
static HSD_Generator* prevGenerator;
static HSD_SList* var_psPendingGenerators;

void psInitGenerator(s32 n)
{
    HSD_Generator* p;
    s32 i = n - 1;

    activeGenerator = NULL;
    freeGenerator = NULL;
    while (i >= 0) {
        p = HSD_Alloc(0x94);
        memset(p, 0, 0x94);
        if (p == NULL) {
            return;
        }
        i--;
        p->next = freeGenerator;
        freeGenerator = p;
    }
    numGenerators = 0;
    numPeakGenerators = 0;
    var_psPendingGenerators = NULL;
    psCamera = NULL;
    var_psUserGeneratorEmit = NULL;
    var_psUserGeneratorCreate = NULL;
    prevGenerator = NULL;
    var_psChildGeneratorCallback = NULL;
    var_psIdNum = 0x100;
}

void psRemoveGenerator(void)
{
    HSD_Generator* p;
    HSD_Generator* next;

    psKillAllParticle();
    psKillAllGenerator();
    for (p = freeGenerator; p != NULL; p = next) {
        next = p->next;
        HSD_Free(p);
    }
    freeGenerator = NULL;
    psSetBillboardCamera(0);
}

static inline HSD_Generator* removeGen(HSD_Generator* gen, HSD_Generator* prev)
{
    if (gen->type & 0x80) {
        psKillGeneratorChild(gen);
    }
    if (gen->numChild != 0) {
        gen->random = 0.0F;
        gen->genLife = 1;
        return gen;
    }
    if (gen->type & 0x100) {
        if (gen->jobj != NULL) {
            if (gen->type & 0x3800) {
                HSD_psAppSRT* srt = gen->appsrt;
                if (srt != NULL) {
                    if (srt->gp == gen) {
                        if (srt->usedCount != 1) {
                            gen->random = 0.0F;
                            gen->genLife = 1;
                            return gen;
                        }
                    }
                }
            }
        }
    }
    if (gen->callback != NULL) {
        gen->callback(gen);
    }
    if (prev == NULL) {
        activeGenerator = gen->next;
    } else {
        prev->next = gen->next;
    }
    if (gen->appsrt != NULL) {
        psRemoveGeneratorSRT(gen);
    }
    gen->next = freeGenerator;
    freeGenerator = gen;
    numGenerators--;
    if (gen->jobj != NULL) {
        HSD_JObjUnref(gen->jobj);
        gen->jobj = NULL;
    }
    return prev;
}

void psKillGeneratorByID(u16 id)
{
    HSD_Generator* gen;
    HSD_Generator* next;

    gen = activeGenerator;
    prevGenerator = NULL;
    while (gen != NULL) {
        next = gen->next;
        if (gen->idnum == id) {
            prevGenerator = removeGen(gen, prevGenerator);
        } else {
            prevGenerator = gen;
        }
        gen = next;
    }
}


void psKillAllGenerator(void)
{
    HSD_Generator* gen;
    HSD_Generator* next;
    HSD_Generator* p;

    gen = activeGenerator;
    while (gen != NULL) {
        next = gen->next;
        prevGenerator = NULL;
        for (p = activeGenerator; p != NULL; p = p->next) {
            if (p == gen) {
                prevGenerator = removeGen(gen, prevGenerator);
                if (prevGenerator != NULL) {
                    while (prevGenerator->next != NULL) {
                        prevGenerator = prevGenerator->next;
                    }
                } else if (activeGenerator != NULL) {
                    prevGenerator = activeGenerator;
                    while (prevGenerator->next != NULL) {
                        prevGenerator = prevGenerator->next;
                    }
                }
                break;
            }
            prevGenerator = p;
        }
        gen = next;
    }
    while (var_psPendingGenerators != NULL) {
        var_psPendingGenerators = HSD_SListRemove(var_psPendingGenerators);
    }
}

void psApplyJObjToGenerator(HSD_Generator* gen)
{
    HSD_JObj* jobj;
    Vec3 col;
    f32 col0_x, col0_y, col0_z;
    f32 col1_x, col1_y, col1_z;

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

    col.x = jobj->mtx[0][0];
    col.y = jobj->mtx[1][0];
    col.z = jobj->mtx[2][0];
    PSVECNormalize(&col, &col);
    col0_x = col.x;
    col0_y = col.y;
    col0_z = col.z;

    col.x = jobj->mtx[0][1];
    col.y = jobj->mtx[1][1];
    col.z = jobj->mtx[2][1];
    PSVECNormalize(&col, &col);
    col1_x = col.x;
    col1_y = col.y;
    col1_z = col.z;

    col.x = jobj->mtx[0][2];
    col.y = jobj->mtx[1][2];
    col.z = jobj->mtx[2][2];
    PSVECNormalize(&col, &col);

    {
        f32 cx = col.x;
        f32 cy = col.y;
        f32 cz = col.z;
        f32 vx = gen->vel.x;
        f32 vy = gen->vel.y;
        f32 vz = gen->vel.z;
        gen->vel.x = col0_x * vx + col1_x * vy + cx * vz;
        gen->vel.y = col0_y * vx + col1_y * vy + cy * vz;
        gen->vel.z = col0_z * vx + col1_z * vy + cz * vz;
    }

    if ((gen->type & 0xF) == 1) {
        f32 ax = gen->aux.line.x2;
        f32 ay = gen->aux.line.y2;
        f32 az = gen->aux.line.z2;
        gen->aux.line.x2 = jobj->mtx[0][0] * ax + jobj->mtx[0][1] * ay + jobj->mtx[0][2] * az;
        gen->aux.line.y2 = jobj->mtx[1][0] * ax + jobj->mtx[1][1] * ay + jobj->mtx[1][2] * az;
        gen->aux.line.z2 = jobj->mtx[2][0] * ax + jobj->mtx[2][1] * ay + jobj->mtx[2][2] * az;
    }
}




#include "sysdolphin/baselib/wobj.h"

#define F_0 0.0F
#define F_1 1.0F
#define D_HALF 0.5
#define D_3 3.0
#define F_PI2 1.5707964F
#define F_NPI2 -1.5707964F
#define D_2 2.0
#define D_PI 3.141592653589793
#define D_2PI 6.283185307179586
#define D_PI2 1.5707963267948966
#define F_HALF 0.5F

#define sinf generator_sin
#define cosf generator_cos
static inline f32 atan2f(f32 y, f32 x)
{
    return (f32) atan2(y, x);
}

static inline f32 fabsf_(f32 value)
{
    return __fabsf(value);
}


static f32 generateParticle(HSD_Generator* gen)
{
    Vec3 vel_copy;
    f32 tmp;
    Vec3 emit_pos;
    Vec3 tmpvec;
    Vec3 vec;
    Mtx rot_mtx;
    Mtx jobj_mtx;
    Vec3 look_dir;
    Vec3 cam_up;
    Vec3 cross1;
    Vec3 vel_norm;
    Mtx trig_mtx;
    f32 cur_angle;
    f32 angle_step;
    f32 vel_mag_sq;
    f32 angle1;
    f32 sin_az;
    f32 cos_az;
    f32 sin_el;
    f32 cone_angle;
    f32 elevation;
    f32 angle3;
    f32 one;
    f32 sin_az_5;
    f32 radius;

    angle3 = angle1 = F_0;
    if (gen->count < F_1) {
        return gen->count;
    }

    vel_copy.x = gen->vel.x;
    vel_copy.y = gen->vel.y;
    vel_copy.z = gen->vel.z;

    vel_mag_sq = vel_copy.z * vel_copy.z +
                       (vel_copy.x * vel_copy.x + vel_copy.y * vel_copy.y);
    {
        volatile f32 y;
        if (vel_mag_sq > F_0) {
            f64 guess = __frsqrte((f64) vel_mag_sq);
            guess = D_HALF * guess * (D_3 - guess * guess * vel_mag_sq);
            guess = D_HALF * guess * (D_3 - guess * guess * vel_mag_sq);
            guess = D_HALF * guess * (D_3 - guess * guess * vel_mag_sq);
            y = (f32) (vel_mag_sq * guess);
            vel_mag_sq = y;
        }
    }

    PSMTXIdentity(rot_mtx);

    if ((gen->type & 0x100) && gen->jobj != NULL && (gen->type & 0x400) &&
        !(gen->kind & 0x30000))
    {
        PSMTXCopy(gen->jobj->mtx, jobj_mtx);

        vec.x = jobj_mtx[0][0];
        vec.y = jobj_mtx[1][0];
        vec.z = jobj_mtx[2][0];
        PSVECNormalize(&vec, &vec);
        rot_mtx[0][0] = vec.x;
        rot_mtx[1][0] = vec.y;
        rot_mtx[2][0] = vec.z;

        vec.x = jobj_mtx[0][1];
        vec.y = jobj_mtx[1][1];
        vec.z = jobj_mtx[2][1];
        PSVECNormalize(&vec, &vec);
        rot_mtx[0][1] = vec.x;
        rot_mtx[1][1] = vec.y;
        rot_mtx[2][1] = vec.z;

        vec.x = jobj_mtx[0][2];
        vec.y = jobj_mtx[1][2];
        vec.z = jobj_mtx[2][2];
        PSVECNormalize(&vec, &vec);
        rot_mtx[0][2] = vec.x;
        rot_mtx[1][2] = vec.y;
        rot_mtx[2][2] = vec.z;

        rot_mtx[2][3] = F_0;
        rot_mtx[1][3] = F_0;
        rot_mtx[0][3] = F_0;
    }

    if (gen->kind & 0x10000) {
        if (!psCamera) {
            __assert("generator.c", 0x22E, "psCamera");
        }
        look_dir.x = psCamera->eyepos->pos.x - gen->pos.x;
        look_dir.y = psCamera->eyepos->pos.y - gen->pos.y;
        look_dir.z = psCamera->eyepos->pos.z - gen->pos.z;
        PSVECNormalize(&look_dir, &look_dir);
        HSD_CObjGetUpVector(psCamera, &cam_up);
        PSVECNormalize(&cam_up, &cam_up);
        PSVECCrossProduct(&cam_up, &look_dir, &cross1);
        PSVECCrossProduct(&look_dir, &cross1, &cam_up);

        rot_mtx[0][0] = cross1.x;
        rot_mtx[1][0] = cross1.y;
        rot_mtx[2][0] = cross1.z;
        rot_mtx[0][1] = cam_up.x;
        rot_mtx[1][1] = cam_up.y;
        rot_mtx[2][1] = cam_up.z;
        rot_mtx[0][2] = look_dir.x;
        rot_mtx[1][2] = look_dir.y;
        rot_mtx[2][2] = look_dir.z;
    }

    if ((gen->type & 0xF) != 1 && vel_mag_sq > FLT_EPSILON) {
        vel_norm.x = gen->vel.x;
        vel_norm.y = gen->vel.y;
        vel_norm.z = gen->vel.z;
        PSVECNormalize(&vel_norm, &vel_norm);

        if (__fabsf(vel_norm.z) < FLT_MIN) {
            if (vel_norm.y >= F_0) {
                sin_az = F_PI2;
            } else {
                sin_az = F_NPI2;
            }
        } else {
            sin_az = atan2f(vel_norm.y, vel_norm.z);
        }
        cos_az = sinf(sin_az);
        sin_az = cosf(sin_az);

        {
            f32 projected_z = vel_norm.y * cos_az + vel_norm.z * sin_az;
            if (__fabsf(projected_z) < FLT_MIN) {
                if (vel_norm.x >= F_0) {
                    elevation = F_PI2;
                } else {
                    elevation = F_NPI2;
                }
            } else {
                elevation = atan2f(vel_norm.x, projected_z);
            }
        }
        sin_el = sinf(elevation);
        {
            f32 cos_el = cosf(elevation);
            f32 neg_cos_az = -cos_az;

            trig_mtx[0][0] = cos_el;
            trig_mtx[0][1] = F_0;
            trig_mtx[0][2] = sin_el;
            trig_mtx[0][3] = F_0;
            trig_mtx[1][0] = neg_cos_az * sin_el;
            trig_mtx[1][1] = sin_az;
            trig_mtx[1][2] = cos_az * cos_el;
            trig_mtx[1][3] = F_0;
            trig_mtx[2][0] = -sin_az * sin_el;
            trig_mtx[2][1] = neg_cos_az;
            trig_mtx[2][2] = sin_az * cos_el;
            trig_mtx[2][3] = F_0;
        }
        PSMTXConcat(rot_mtx, trig_mtx, rot_mtx);
    }
    elevation = vel_mag_sq;

    if ((gen->type & 0xF) == 2) {
        if (__fabsf(rot_mtx[2][2]) < FLT_MIN) {
            if (rot_mtx[1][2] >= F_0) {
                angle1 = F_PI2;
            } else {
                angle1 = F_NPI2;
            }
        } else {
            angle1 = atan2f(rot_mtx[1][2], rot_mtx[2][2]);
        }
        {
            f32 first = rot_mtx[2][2] * cosf(angle1);
            f32 comb = first + rot_mtx[1][2] * sinf(angle1);
            if (__fabsf(comb) < FLT_MIN) {
                if (rot_mtx[0][2] >= F_0) {
                    angle3 = F_PI2;
                } else {
                    angle3 = F_NPI2;
                }
            } else {
                angle3 = atan2f(rot_mtx[0][2], comb);
            }
        }
    }

    if (gen->angle < F_0) {
        switch (gen->type & 0xF) {
        case 0:
        case 3:
        case 4: {
            f32 min_a = gen->aux.disc.minAngle;
            f32 rnd = HSD_Randf();
            tmp = (gen->aux.disc.maxAngle - min_a) / (f32) (s32) gen->count;
            angle_step = tmp;
            cur_angle = tmp * rnd + min_a;
            break;
        }
        case 6:
        case 7: {
            f32 min_a = gen->aux.cone.minAngle;
            f32 rnd = HSD_Randf();
            tmp = (gen->aux.cone.maxAngle - min_a) / (f32) (s32) gen->count;
            angle_step = tmp;
            cur_angle = tmp * rnd + min_a;
            break;
        }
        default: {
            f64 t;
            cur_angle = (f32) (D_2 * (t = D_PI * HSD_Randf()));
            angle_step = (f32) (D_2PI / (f64) (s32) gen->count);
            break;
        }
        }
    }

    one = F_1;
    while (gen->count >= one) {
        switch (gen->type & 0xF) {
        case 0:
        case 3:
        case 4:
        case 6:
        case 7: {
            if (gen->radius < F_0) {
                sin_az_5 = -gen->radius;
                radius = F_1;
            } else {
                radius = HSD_Randf();
                if ((gen->type & 0xF) == 3 || (gen->type & 0xF) == 4) {
                    radius = sqrtf(radius);
                }
                sin_az_5 = radius * gen->radius;
            }

            switch (gen->type & 0xF) {
            case 6:
                if (gen->angle < F_0) {
                    tmp = cur_angle + angle_step;
                    cur_angle = tmp;
                    if (fabsf_(sin_az_5) < FLT_MIN) {
                        if (gen->aux.cone.height >= F_0) {
                            cone_angle = -gen->angle;
                        } else {
                            cone_angle = (f32) (D_PI - gen->angle);
                        }
                    } else {
                        cone_angle = (f32) (D_PI2 - atan2f(gen->aux.cone.height, sin_az_5) -
                                            gen->angle);
                    }
                } else {
                    {
                        f32 min_angle = gen->aux.cone.minAngle;
                        cur_angle = min_angle;
                    }
                    {
                        f32 rnd = HSD_Randf();
                        cone_angle = gen->aux.cone.maxAngle - cur_angle;
                        cur_angle = cone_angle * rnd + cur_angle;
                        cone_angle = radius * gen->angle;
                    }
                    if (fabsf_(sin_az_5) < FLT_MIN) {
                        if (gen->aux.cone.height >= F_0) {
                            cone_angle = gen->angle;
                        } else {
                            cone_angle = (f32) (D_PI + gen->angle);
                        }
                    } else {
                        cone_angle = (f32) (gen->angle +
                                            (D_PI2 - atan2f(gen->aux.cone.height, sin_az_5)));
                    }
                }
                break;
            case 7:
                if (gen->angle < F_0) {
                    cone_angle = (f32) (D_PI2 - gen->angle);
                    tmp = cur_angle + angle_step;
                    cur_angle = tmp;
                } else {
                    {
                        f32 min_angle = gen->aux.disc.minAngle;
                        cur_angle = min_angle;
                    }
                    {
                        f32 rnd = HSD_Randf();
                        cone_angle = gen->aux.disc.maxAngle - cur_angle;
                        cur_angle = cone_angle * rnd + cur_angle;
                        cone_angle = (f32) (D_PI2 + gen->angle);
                    }
                }
                break;
            default:
                if (gen->angle < F_0) {
                    cone_angle = -gen->angle;
                    cur_angle += angle_step;
                    cone_angle = radius * cone_angle;
                } else {
                    cur_angle = gen->aux.disc.minAngle;
                    {
                        f32 rnd = HSD_Randf();
                        sin_el = gen->aux.disc.maxAngle - cur_angle;
                        cur_angle = sin_el * rnd + cur_angle;
                        cone_angle = radius * gen->angle;
                    }
                }
                break;
            }

            cos_az = cur_angle;
            emit_pos.x = sin_az_5 * cosf(cos_az);
            emit_pos.y = sin_az_5 * sinf(cos_az);

            if ((gen->type & 0xF) == 6 || (gen->type & 0xF) == 7) {
                emit_pos.z = HSD_Randf();
                if ((gen->type & 0xF) == 6) {
                    emit_pos.x *= (F_1 - emit_pos.z);
                    emit_pos.y *= (F_1 - emit_pos.z);
                }
                emit_pos.z *= gen->aux.cone.height;
            } else {
                emit_pos.z = F_0;
            }

            {
                f32 sin_ca = elevation * sinf(cone_angle);
                vec.x = sin_ca * cosf(cos_az);
                vec.y = sin_ca * sinf(cos_az);
                vec.z = elevation * cosf(cone_angle);
            }

            if ((gen->type & 0xF) == 3) {
                vec.x *= radius;
                vec.y *= radius;
                vec.z *= radius;
            }

            PSMTXMultVec(rot_mtx, &emit_pos, &emit_pos);
            emit_pos.x += gen->pos.x;
            emit_pos.y += gen->pos.y;
            emit_pos.z += gen->pos.z;

            PSMTXMultVec(rot_mtx, &vec, &vec);

            cur_angle = cos_az;
            psGenerateParticle(gen->linkNo, gen->bank, 0, gen->kind, gen->texGroup, gen->cmdList,
                        gen->life, 0, emit_pos.x, emit_pos.y, emit_pos.z, vec.x, vec.y,
                        vec.z, gen->size, gen->grav, gen->fric, gen);
            break;
        }

        case 1: {
            f32 rnd = HSD_Randf();
            emit_pos.x = rnd * gen->aux.line.x2;
            emit_pos.y = rnd * gen->aux.line.y2;
            emit_pos.z = rnd * gen->aux.line.z2;

            PSMTXMultVec(rot_mtx, &emit_pos, &emit_pos);
            emit_pos.x += gen->pos.x;
            emit_pos.y += gen->pos.y;
            emit_pos.z += gen->pos.z;

            PSMTXMultVec(rot_mtx, &vel_copy, &vec);

            psGenerateParticle(gen->linkNo, gen->bank, 0, gen->kind, gen->texGroup, gen->cmdList,
                        gen->life, 0, emit_pos.x, emit_pos.y, emit_pos.z, vec.x, vec.y,
                        vec.z, gen->size, gen->grav, gen->fric, gen);
            break;
        }

        case 2: {
            if (gen->radius < F_0) {
                sin_az_5 = F_1;
            } else {
                sin_az_5 = HSD_Randf();
            }
            if (gen->angle < F_0) {
                tmp = cur_angle + angle_step;
            } else {
                f64 t = D_PI * HSD_Randf();
                tmp = (f32) (D_2 * t);
            }
            gen->aux.line.x2 = elevation;
            cur_angle = tmp;
            psGenerateParticle(gen->linkNo, gen->bank, 0, gen->kind | 4, gen->texGroup, gen->cmdList,
                        gen->life, 0, F_0, F_0, F_0, cur_angle, sin_az_5, F_0, gen->size,
                        angle1, angle3, gen);
            break;
        }

        case 5: {
            emit_pos.x = HSD_Randf();
            emit_pos.y = HSD_Randf();
            emit_pos.z = HSD_Randf();

            switch (gen->aux.rect.flag) {
            case 0:
                break;
            case 1:
                emit_pos.x = emit_pos.x > F_HALF ? F_1 : F_0;
                break;
            case 2:
                emit_pos.y = emit_pos.y > F_HALF ? F_1 : F_0;
                break;
            case 3: {
                f32 rnd = HSD_Randf();
                f32 a2 = gen->aux.rect.x;
                if (rnd > a2 / (a2 + gen->aux.rect.y)) {
                    emit_pos.y = emit_pos.y > F_HALF ? F_1 : F_0;
                } else {
                    emit_pos.x = emit_pos.x > F_HALF ? F_1 : F_0;
                }
                break;
            }
            case 4:
                emit_pos.z = emit_pos.z > F_HALF ? F_1 : F_0;
                break;
            case 5: {
                f32 rnd = HSD_Randf();
                f32 a2 = gen->aux.rect.x;
                if (rnd > a2 / (a2 + gen->aux.rect.z)) {
                    emit_pos.z = emit_pos.z > F_HALF ? F_1 : F_0;
                } else {
                    emit_pos.x = emit_pos.x > F_HALF ? F_1 : F_0;
                }
                break;
            }
            case 6: {
                f32 rnd = HSD_Randf();
                f32 a2 = gen->aux.rect.y;
                if (rnd > a2 / (a2 + gen->aux.rect.z)) {
                    emit_pos.z = emit_pos.z > F_HALF ? F_1 : F_0;
                } else {
                    emit_pos.y = emit_pos.y > F_HALF ? F_1 : F_0;
                }
                break;
            }
            case 7: {
                f32 rnd = HSD_Randf();
                f32 a2 = gen->aux.rect.z;
                f32 b2 = gen->aux.rect.y;
                f32 c2 = gen->aux.rect.x;
                f32 r0 = F_1 / (c2 * (b2 + a2) + b2 * a2);
                if (rnd < r0 * (c2 * b2)) {
                    emit_pos.z = emit_pos.z > F_HALF ? F_1 : F_0;
                } else {
                    if (rnd > F_1 - r0 * (c2 * a2)) {
                        emit_pos.y = emit_pos.y > F_HALF ? F_1 : F_0;
                    } else {
                        emit_pos.x = emit_pos.x > F_HALF ? F_1 : F_0;
                    }
                }
                break;
            }
            default:
                break;
            }

            emit_pos.x -= F_HALF;
            emit_pos.y -= F_HALF;
            emit_pos.z -= F_HALF;

            tmpvec.x = gen->aux.rect.xx * emit_pos.x + gen->aux.rect.yx * emit_pos.y +
                       gen->aux.rect.zx * emit_pos.z;
            tmpvec.y = gen->aux.rect.xy * emit_pos.x + gen->aux.rect.yy * emit_pos.y +
                       gen->aux.rect.zy * emit_pos.z;
            tmpvec.z = gen->aux.rect.xz * emit_pos.x + gen->aux.rect.yz * emit_pos.y +
                       gen->aux.rect.zz * emit_pos.z;

            PSMTXMultVec(rot_mtx, &tmpvec, &emit_pos);
            emit_pos.x += gen->pos.x;
            emit_pos.y += gen->pos.y;
            emit_pos.z += gen->pos.z;

            {
                {
                    f32 scale = elevation / sqrtf(gen->aux.rect.zx * gen->aux.rect.zx +
                          gen->aux.rect.zy * gen->aux.rect.zy +
                          gen->aux.rect.zz * gen->aux.rect.zz);
                    vec.x = gen->aux.rect.zx * scale;
                    vec.y = gen->aux.rect.zy * scale;
                    vec.z = gen->aux.rect.zz * scale;
                }
            }

            PSMTXMultVec(rot_mtx, &vec, &vec);

            psGenerateParticle(gen->linkNo, gen->bank, 0, gen->kind, gen->texGroup, gen->cmdList,
                        gen->life, 0, emit_pos.x, emit_pos.y, emit_pos.z, vec.x, vec.y,
                        vec.z, gen->size, gen->grav, gen->fric, gen);
            break;
        }

        case 8: {
            f32 r;
            f32 phi;
            {
                if (F_0 == gen->aux.cone.height) {
                    r = (f32) (D_PI * HSD_Randf());
                } else {
                    r = gen->aux.cone.height * HSD_Randf();
                }
                radius = r;
            }
            {
                f64 t = D_PI * HSD_Randf();
                phi = (f32) (D_2 * t);
                {
                    f32 r2 = gen->radius;
                    if (r2 < F_0) {
                        sin_az_5 = -r2;
                    } else {
                        sin_az_5 = r2 * HSD_Randf();
                    }
                }
            }
            {
                f32 cos_r;
                
                cos_r = cosf(phi);
                cos_az = sinf(radius);
                vec.x = cos_az * cos_r;
                sin_el = sinf(phi);
                
                cos_az = sinf(radius);
                vec.y = cos_az * sin_el;
                vec.z = cosf(radius);
            }

            PSMTXMultVec(rot_mtx, &vec, &emit_pos);

            vec.x = emit_pos.x * gen->aux.rect.x;
            vec.y = emit_pos.y * gen->aux.rect.x;
            vec.z = emit_pos.z * gen->aux.rect.x;

            if (gen->radius >= F_0 && gen->aux.rect.x < F_0) {
                f32 scale = sin_az_5 / gen->radius;
                vec.x *= scale;
                vec.y *= scale;
                vec.z *= scale;
            }

            emit_pos.x = sin_az_5 * emit_pos.x + gen->pos.x;
            emit_pos.y = sin_az_5 * emit_pos.y + gen->pos.y;
            emit_pos.z = sin_az_5 * emit_pos.z + gen->pos.z;

            psGenerateParticle(gen->linkNo, gen->bank, 0, gen->kind, gen->texGroup, gen->cmdList,
                        gen->life, 0, emit_pos.x, emit_pos.y, emit_pos.z, vec.x, vec.y,
                        vec.z, gen->size, gen->grav, gen->fric, gen);
            break;
        }

        default:
            if (var_psUserGeneratorEmit != NULL) {
                var_psUserGeneratorEmit(gen, rot_mtx);
            }
            break;
        }

        gen->count -= one;
    }
    return gen->count;
}


f32 generator_cos(f32 x)
{
    f32 zero = 0.0F;
    if (x != zero) {
        x += 1.5707963267948966;
        if (x < 0.0F) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0F;
}

f32 generator_sin(f32 x)
{
    f32 zero = 0.0F;
    if (x != zero) {
        if (x < 0.0F) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0F;
}


static inline void updatePos(HSD_Generator* gen)
{
    HSD_JObj* jobj;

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

void psUpdateGenerators(u32 mask)
{
    HSD_Generator* gp;
    HSD_Generator* gen;

    while (var_psPendingGenerators != NULL) {
        gp = var_psPendingGenerators->data;
        psApplyJObjToGenerator(gp);
        var_psPendingGenerators = HSD_SListRemove(var_psPendingGenerators);
        if (gp->jobj != NULL) {
            HSD_JObjUnref(gp->jobj);
            gp->jobj = NULL;
        }
    }

    gen = activeGenerator;
    prevGenerator = NULL;

    while (gen != NULL) {
        if (mask & (1 << (gen->linkNo + 16))) {
            prevGenerator = gen;
            gen = gen->next;
            continue;
        }
        if (gen->kind & 0x800) {
            prevGenerator = gen;
            gen = gen->next;
            continue;
        }
        updatePos(gen);
        if (gen->random < 0.0F) {
            gen->count -= gen->random;
        } else if (0.0F != gen->random || gen->genLife != 1) {
            gen->count += gen->random * HSD_Randf();
        }
        if (gen->count >= 1.0F) {
            gen->count = generateParticle(gen);
        }
        if (gen->genLife != 0) {
            if (--gen->genLife == 0) {
                prevGenerator = removeGen(gen, prevGenerator);
                if (prevGenerator != NULL) {
                    gen = prevGenerator->next;
                } else {
                    gen = activeGenerator;
                }
                continue;
            }
        }
        prevGenerator = gen;
        gen = gen->next;
    }
}

HSD_Generator* psCreateGeneratorOnJObj(s32 linkNo, s32 bank, s32 gfx_id, void* jobj)
{
    HSD_Generator* gen;

    gen = psCreateGenerator(linkNo, bank, gfx_id);
    if (gen == NULL) {
        return NULL;
    }
    if (gen != NULL) {
        gen->jobj = jobj;
        if (jobj != NULL) {
            HSD_JObjRef(jobj);
        }
    }
    gen->type |= (gen->kind & 0x20000) ? 0x500 : 0x700;
    return gen;
}

static inline u16 nextId(void)
{
    var_psIdNum++;
    if (var_psIdNum < 256) {
        var_psIdNum = 256;
    }
    return var_psIdNum;
}

static inline HSD_Generator* allocGen(void)
{
    HSD_Generator* gen;

    if (freeGenerator == NULL) {
        freeGenerator = HSD_Alloc(0x94);
        memset(freeGenerator, 0, 0x94);
    }
    gen = freeGenerator;
    if (gen == NULL) {
        return NULL;
    }

    numGenerators++;
    if (numGenerators > numPeakGenerators) {
        numPeakGenerators = numGenerators;
    }
    freeGenerator = gen->next;

    if (prevGenerator == NULL || prevGenerator->next == NULL) {
        if (activeGenerator == NULL) {
            gen->next = NULL;
            activeGenerator = gen;
        } else {
            gen->next = activeGenerator->next;
            activeGenerator->next = gen;
        }
    } else {
        gen->next = prevGenerator->next->next;
        prevGenerator->next->next = gen;
    }

    gen->idnum = nextId();
    gen->appsrt = NULL;
    gen->userfunc = NULL;
    gen->callback = NULL;
    return gen;
}

HSD_Generator* psCreateGenerator(s32 linkNo, s32 bank, s32 idx)
{
    HSD_Generator* gen;
    f32 zero;

    if (bank >= 0x40) {
        return NULL;
    }
    if (linkNo >= 0x20) {
        return NULL;
    }
    if (idx >= psNumCmdList[bank]) {
        return NULL;
    }
    if (psCmdListArray[bank][idx] == NULL) {
        return NULL;
    }

    gen = allocGen();
    if (gen != NULL) {
        gen->type = psCmdListArray[bank][idx]->type;
        gen->bank = bank;
        gen->linkNo = linkNo;
        gen->kind = psCmdListArray[bank][idx]->kind;
        gen->texGroup = psCmdListArray[bank][idx]->texGroup;
        gen->life = psCmdListArray[bank][idx]->life;
        gen->genLife = psCmdListArray[bank][idx]->genLife;
        zero = 0.0F;
        gen->pos.x = gen->pos.y = gen->pos.z = zero;
        gen->vel.x = psCmdListArray[bank][idx]->vx;
        gen->vel.y = psCmdListArray[bank][idx]->vy;
        gen->vel.z = psCmdListArray[bank][idx]->vz;
        gen->grav = psCmdListArray[bank][idx]->grav;
        gen->fric = psCmdListArray[bank][idx]->fric;
        gen->size = psCmdListArray[bank][idx]->size;
        gen->cmdList = psCmdListArray[bank][idx]->cmdList;
        gen->radius = psCmdListArray[bank][idx]->radius;
        gen->angle = psCmdListArray[bank][idx]->angle;
        gen->random = psCmdListArray[bank][idx]->random;

        if (gen->kind & 0x100) {
            if (gen->random < zero) {
                gen->count = (1.0F + gen->random > FLT_EPSILON) ? 1.0F : zero;
            } else {
                gen->count = 1.0F - FLT_EPSILON;
            }
        } else if (gen->random < zero) {
            gen->count = zero;
        } else {
            gen->count = HSD_Randf();
        }

        {
            HSD_PSTexGroup* tg = psTexGroupArray[bank][gen->texGroup];
            if (tg != NULL && tg->palflag != 0) {
                gen->kind |= 0x10;
            }
        }

        gen->jobj = NULL;
        gen->numChild = 0;

        switch (gen->type & 0xF) {
        case 0:
        case 3:
        case 4: {
            HSD_PSCmdList* c = psCmdListArray[bank][idx];
            f32 p1 = c->param1;
            if (0.0F == p1 && 0.0F == c->param2) {
                gen->aux.disc.minAngle = 0.0F;
                gen->aux.disc.maxAngle = 6.2831854820251465F;
            } else {
                gen->aux.disc.minAngle = p1;
                gen->aux.disc.maxAngle = psCmdListArray[bank][idx]->param2;
            }
            break;
        }
        case 1:
            gen->aux.line.x2 = psCmdListArray[bank][idx]->param1;
            gen->aux.line.y2 = psCmdListArray[bank][idx]->param2;
            gen->aux.line.z2 = psCmdListArray[bank][idx]->param3;
            break;
        case 2:
            break;
        case 6:
        case 7: {
            HSD_PSCmdList* c = psCmdListArray[bank][idx];
            f32 p1 = c->param1;
            if (0.0F == p1 && 0.0F == c->param2) {
                gen->aux.cone.minAngle = 0.0F;
                gen->aux.cone.maxAngle = 6.2831854820251465F;
            } else {
                gen->aux.cone.minAngle = p1;
                gen->aux.cone.maxAngle = psCmdListArray[bank][idx]->param2;
            }
            gen->aux.cone.height = psCmdListArray[bank][idx]->param3;
            break;
        }
        case 5: {
            gen->aux.rect.xx = gen->aux.rect.x = psCmdListArray[bank][idx]->param1;
            gen->aux.rect.yy = gen->aux.rect.y = psCmdListArray[bank][idx]->param2;
            gen->aux.rect.zz = gen->aux.rect.z = psCmdListArray[bank][idx]->param3;
            gen->aux.rect.zy = 0.0F;
            gen->aux.rect.zx = 0.0F;
            gen->aux.rect.yz = 0.0F;
            gen->aux.rect.yx = 0.0F;
            gen->aux.rect.xz = 0.0F;
            gen->aux.rect.xy = 0.0F;
            gen->aux.rect.flag = 0;
            if (psCmdListArray[bank][idx]->param1 < 0.0F) {
                gen->aux.rect.flag |= 1;
            }
            if (psCmdListArray[bank][idx]->param2 < 0.0F) {
                gen->aux.rect.flag |= 2;
            }
            if (psCmdListArray[bank][idx]->param3 < 0.0F) {
                gen->aux.rect.flag |= 4;
            }
            break;
        }
        case 8: {
            f32 mag;

            gen->aux.sphere.speed = sqrtf(gen->vel.z * gen->vel.z + (gen->vel.x * gen->vel.x + gen->vel.y * gen->vel.y));

            mag = sqrtf(gen->vel.x * gen->vel.x + gen->vel.z * gen->vel.z);

            if (mag < FLT_MIN) {
                if (gen->vel.y >= 0.0F) {
                    gen->aux.sphere.latMid = 1.5707964F;
                } else {
                    gen->aux.sphere.latMid = -1.5707964F;
                }
            } else {
                gen->aux.sphere.latMid = atan2f(gen->vel.y, mag);
            }

            if (fabs(gen->vel.x) < FLT_MIN) {
                if (gen->vel.z >= 0.0F) {
                    gen->aux.sphere.lonMid = 1.5707964F;
                } else {
                    gen->aux.sphere.lonMid = -1.5707964F;
                }
            } else {
                gen->aux.sphere.lonMid = atan2f(gen->vel.z, gen->vel.x);
            }
            gen->aux.sphere.latRange = psCmdListArray[bank][idx]->param1;
            if (gen->aux.sphere.latRange < 0.0F) {
                gen->aux.sphere.latRange = -gen->aux.sphere.latRange;
                gen->aux.sphere.speed = -gen->aux.sphere.speed;
            }
            gen->aux.sphere.lonRange = psCmdListArray[bank][idx]->param2;
            break;
        }
        default:
            if (var_psUserGeneratorCreate != NULL) {
                var_psUserGeneratorCreate(gen);
            }
            break;
        }

        if (gen->kind & 0x20000) {
            gen->type |= 0x800;
            psAddGeneratorAppSRT_begin(gen, 0);
            if (gen->appsrt != NULL) {
                gen->appsrt->var_billboard = 1;
                gen->appsrt->gp = gen;
            }
        }
    }
    return gen;
}


HSD_Generator* psCreateGeneratorAtJObj(s32 linkNo, s32 bank, s32 gfx_id, HSD_JObj* jobj)
{
    HSD_Generator* gen;

    gen = psCreateGenerator(linkNo, bank, gfx_id);
    if (gen == NULL) {
        return NULL;
    }
    if (gen != NULL) {
        gen->jobj = jobj;
        if (jobj != NULL) {
            HSD_JObjRef(jobj);
        }
    }
    gen->type |= (gen->kind & 0x20000) ? 0x500 : 0x700;
    var_psPendingGenerators = HSD_SListAllocAndAppend(var_psPendingGenerators, gen);
    return gen;
}

static inline void HSD_CObjRef(HSD_CObj* cobj)
{
    if (cobj != NULL) {
        ref_INC(cobj);
    }
}

static inline void HSD_CObjUnref(HSD_CObj* cobj)
{
    if (cobj != NULL && ref_DEC(cobj)) {
        hsdDelete(cobj);
    }
}

void psSetBillboardCamera(HSD_CObj* cobj)
{
    if (psCamera != NULL) {
        HSD_CObjUnref(psCamera);
    }
    if (cobj != NULL) {
        HSD_CObjRef(cobj);
    }
    psCamera = cobj;
}

