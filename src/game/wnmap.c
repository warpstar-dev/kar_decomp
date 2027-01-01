#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/wnwork.h"
#include "game/wnlib.h"
#include "game/mpcoll.h"
#include "game/mplib.h"
#include "game/grcoll.h"

void wnRebuildCollShape(WnWork* p) {
    if (p->env_sphere != NULL) {
        WnSphereDesc* d = p->data->sphere;
        mpInitSphere(p->env_sphere, &p->pos, &p->forward, &p->up, &d->offset, 0, d->radius, 0.0f);
    }
}

void wnAllocEnvSphere(WnWork* p) {
    if (p->data->sphere != NULL) {
        p->env_sphere = mpAllocSphereHandle(p->gobj);
        mpSetSphereZoneEnabled(p->env_sphere, 1);
    } else {
        p->env_sphere = NULL;
    }
}

void wnFreeEnvSphere(WnWork* p) {
    if (p->env_sphere != NULL) {
        mpFreeSphereHandle(p->env_sphere);
    }
}

void wnUpdateDefaultEnvColl(WnWork* p) {
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->forward, &p->up, 0, 0.0f, (-1.0f));
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (mpCollReportHasHit(p->env_sphere->contacts.report)) {
        p->env_contact = 1;
    }
}

void wnUpdateEnvCollAtOffset(WnWork* p, Vec3* d, f32 f) {
    Vec3 b;
    Vec3 a;
    a.x = p->pos.x + d->x;
    a.y = p->pos.y + d->y;
    a.z = p->pos.z + d->z;
    mpUpdateSweptSphereSegment(p->env_sphere, &a, &p->forward, &p->up, 0, 0.0f, f);
    mpRunDefaultCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &b);
    p->pos.x = b.x - d->x;
    p->pos.y = b.y - d->y;
    p->pos.z = b.z - d->z;
    if (mpCollReportHasHit(p->env_sphere->contacts.report)) {
        p->env_contact = 1;
    }
}

void wnUpdateUnderEnvColl(WnWork* p) {
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->forward, &p->up, 0, 0.0f, (-1.0f));
    mpRunUnderCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (p->env_sphere->contacts.report->bykind[MpCollKind_Under].n != 0) {
        p->env_contact = 1;
    }
}

void wnUpdateEnvColl(WnWork* p) {
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->forward, &p->up, 0, 0.0f, (-1.0f));
    mpRunNoWallPushCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (mpCollReportHasHit(p->env_sphere->contacts.report)) {
        p->env_contact = 1;
    }
}

void wnUpdateEnvCollFirstHit(WnWork* p) {
    mpUpdateSweptSphereSegment(p->env_sphere, &p->pos, &p->forward, &p->up, 0, 0.0f, (-1.0f));
    mpRunFirstContactCollisionResponse(p->env_sphere);
    mpGetSphereOwnerPos(p->env_sphere, &p->pos);
    if (mpCollReportHasHit(p->env_sphere->contacts.report)) {
        p->env_contact = 1;
    }
}

BOOL wnHasUnderContact(WnWork* p) {
    return p->env_sphere->contacts.report->bykind[MpCollKind_Under].n != 0;
}

s32 wnGetUnderContactFaceId(WnWork* p) {
    return mpCollFaceGetUnderId(p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0], 0);
}

void wnGetUnderContactNormal(WnWork* p, Vec3* out) {
    grGetFaceNormal(mpCollFaceGetUnderId(p->env_sphere->contacts.report->bykind[MpCollKind_Under].face[0], 0), out);
}

BOOL wnHasWallContact(WnWork* p) {
    return p->env_sphere->contacts.report->bykind[MpCollKind_Wall].n != 0;
}
