#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/controller.h"
#include "game/dbmap.h"
#include "game/dbtext.h"
#include "game/lbarealight.h"
#include "game/dbcamera.h"
#include "game/lbdebug.h"

struct LbAreaLightUser;

void dbGroundLightPrint(struct DbgWin* db)
{
    DbMap* l = &dbMap;

    switch (l->lightState) {
    case 0: {
        LbAreaLightParam param;
        u8 p;
        struct LbAreaLightUser* obj;
        u8 pv;
        u8 has;
        obj = lbarealight_GetUserList();
        lbarealight_GetUserAmbDif(obj, &param.ambient, &param.diffuse.color, &param.diffuse.pos);
        has = lbarealight_GetUserDifA(obj, &param.diffuse_a.color, &param.diffuse_a.pos, &p);
        pv = p;
        dbPutString(db, "AMB C %3d %3d %3d\n", param.ambient.r, param.ambient.g, param.ambient.b);
        dbPutString(db, "DIF C %3d %3d %3d: P %1.2f %1.2f %1.2f\n", param.diffuse.color.r, param.diffuse.color.g, param.diffuse.color.b, param.diffuse.pos.x, param.diffuse.pos.y, param.diffuse.pos.z);
        if (has) {
            dbPutString(db, "DIF_A C %3d %3d %3d %3d: P %1.2f %1.2f %1.2f P %d", param.diffuse_a.color.r, param.diffuse_a.color.g, param.diffuse_a.color.b, param.diffuse_a.color.a, param.diffuse_a.pos.x, param.diffuse_a.pos.y, param.diffuse_a.pos.z, pv);
        } else {
            dbPutString(db, "DIF_A xxxxxxxxxxxxxxx");
        }
        break;
    }
    case 1:
        dbPutString(db, "AMB C %3d %3d %3d", l->light.amb.r, l->light.amb.g, l->light.amb.b);
        break;
    case 2:
        dbPutString(db, "DIF C %3d %3d %3d: P %1.2f %1.2f %1.2f", l->light.dif.r, l->light.dif.g, l->light.dif.b, l->light.difPos.x, l->light.difPos.y, l->light.difPos.z);
        break;
    case 3:
        if (l->difaEnable) {
            dbPutString(db, "DIF_A C %3d %3d %3d %3d: P %1.2f %1.2f %1.2f", l->light.difa.r, l->light.difa.g, l->light.difa.b, l->light.difa.a, l->light.difaPos.x, l->light.difaPos.y, l->light.difaPos.z);
        } else {
            dbPutString(db, "DIF_A xxxxxxxxxxxxxxx");
        }
        break;
    case 4:
        if (l->lightDir == 1) {
            dbPutString(db, "COLOR UP");
        } else {
            dbPutString(db, "COLOR DOWN");
        }
        break;
    case 5:
        if (l->difaEnable) {
            dbPutString(db, "DIF_A ENABLE");
        } else {
            dbPutString(db, "DIF_A DISABLE");
        }
        break;
    }
}

void dbGroundLightEditColor(s32 arg0, s32 held, s32 press, u8 alpha, GXColor* c)
{
    s32 step = dbMap.lightDir;
    s32 m = alpha ? 0 : 0x800;
    s32 mm;

    mm = m | 0x200;
    if (press & mm) {
        if (held & mm) {
            c->r += step;
        } else {
            c->r += step * 10;
        }
        if (c->r > 0xFF) {
            c->r = 0;
        }
    }
    mm = m | 0x100;
    if (press & mm) {
        if (held & mm) {
            c->g += step;
        } else {
            c->g += step * 10;
        }
        if (c->g > 0xFF) {
            c->g = 0;
        }
    }
    mm = m | 0x400;
    if (press & mm) {
        if (held & mm) {
            c->b += step;
        } else {
            c->b += step * 10;
        }
        if (c->b > 0xFF) {
            c->b = 0;
        }
    }
    if (alpha && (press & 0x800)) {
        if (held & 0x800) {
            c->a += step;
        } else {
            c->a += step * 10;
        }
        if (c->a > 0xFF) {
            c->a = 0;
        }
    }
}

void dbGroundLightInput(s32 port)
{
    u8 tmp;
    f32 sx;
    f32 sy;
    s32 held;
    s32 press;
    s32 rep;
    LbAreaLightUser* id;
    DbMapLight* s;
    HSD_PadStatus* pd;
    DbMap* p;

    pd = &HSD_PadMasterStatus[(u8)port];
    sx = pd->nml_subStickX;
    sy = pd->nml_subStickY;
    held = db_ButtonsDown(port);
    press = db_ButtonsPressed(port);
    rep = db_ButtonsRepeat(port);
    if (rep & 4) {
        p = &dbMap;
        if (++p->lightState > 5) {
            p->lightState = 0;
        }
    } else if (rep & 8) {
        p = &dbMap;
        if (--p->lightState < 0) {
            p->lightState = 5;
        }
    }
    p = &dbMap;
    switch (p->lightState) {
    case 0:
        if (rep & 0x100) {
            id = lbarealight_GetUserList();
            s = &dbMap.light;
            lbarealight_GetUserAmbDif(id, &s->amb, &s->dif, &s->difPos);
            if (lbarealight_GetUserDifA(id, &s->difa, &s->difaPos, &tmp) != 0) {
                dbMap.difaEnable = 1;
            } else {
                dbMap.difaEnable = 0;
            }
        }
        break;
    case 1:
        dbGroundLightEditColor(held, press, rep, 0, &p->light.amb);
        break;
    case 2:
        dbGroundLightEditColor(held, press, rep, 0, &p->light.dif);
        dbRotateLightDir(&dbMap.light.difPos, sx, sy);
        break;
    case 3:
        if (p->difaEnable) {
            dbGroundLightEditColor(held, press, rep, 1, &p->light.difa);
            dbRotateLightDir(&dbMap.light.difaPos, sx, sy);
        }
        break;
    case 4:
        if (rep & 0x100) {
            p->lightDir *= -1;
        }
        break;
    case 5:
        if (rep & 0x100) {
            p->difaEnable ^= 1;
        }
        break;
    }
}

void dbGroundLightInit(void)
{
    f32 b;
    f32 a;

    a = 0.0f;
    b = (-1.0f);
    dbMap.lightState = 0;
    dbMap.lightDir = 1;
    dbMap.difaEnable = 0;
    dbMap.light.amb.r = dbMap.light.amb.g = dbMap.light.amb.b = 0;
    dbMap.light.amb.a = 0xFF;
    dbMap.light.dif.r = dbMap.light.dif.g = dbMap.light.dif.b = 0;
    dbMap.light.dif.a = 0xFF;
    dbMap.light.difPos.x = a;
    dbMap.light.difPos.y = a;
    dbMap.light.difPos.z = b;
    dbMap.light.difa.r = dbMap.light.difa.g = dbMap.light.difa.b = 0;
    dbMap.light.difa.a = 0xFF;
    dbMap.light.difaPos.x = a;
    dbMap.light.difaPos.y = a;
    dbMap.light.difaPos.z = b;
}
