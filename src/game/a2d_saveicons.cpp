#include "types.h"
#include "game/a2d_tuningdb.h"
#include "dolphin/card.h"
#include "msl/string.h"

void SaveIcons_ctor(SaveIcons* self, u8 speed, const void* icon, const void* iconTlut)
{
    self->banner = NULL;
    self->bannerTlut = NULL;
    self->numIcons = 1;
    self->anim = 1;
    self->icon[0] = icon;
    self->iconTlut[0] = iconTlut;
    self->speed[0] = speed;
}

void SaveIcons_AddIcon(SaveIcons* self, u8 speed, const void* icon, const void* iconTlut)
{
    self->icon[self->numIcons] = icon;
    self->iconTlut[self->numIcons] = iconTlut;
    self->speed[self->numIcons] = speed;
    self->numIcons++;
}

#define CARDSetBannerFormat(stat, f) ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~3) | (f)))
#define CARDSetIconAnim(stat, f) ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~4) | (f)))
#define CARDSetIconFormat(stat, n, f) ((stat)->iconFormat = (u16)(((stat)->iconFormat & ~(3 << (2 * (n)))) | ((f) << (2 * (n)))))
#define CARDSetIconSpeed(stat, n, f) ((stat)->iconSpeed = (u16)(((stat)->iconSpeed & ~(3 << (2 * (n)))) | ((f) << (2 * (n)))))

s32 SaveIcons_Write(SaveIcons* src, u8* buf, CARDStat* stat)
{
    u8* p;
    s32 tlut;
    u32 i;

    memset(buf, 0, 0x40);
    stat->commentAddr = 0;
    stat->iconAddr = 0x40;
    p = buf + 0x40;
    if (src->banner != NULL) {
        if (src->bannerTlut != NULL) {
            memcpy(p, src->banner, 0xC00);
            memcpy(p + 0xC00, src->bannerTlut, 0x200);
            CARDSetBannerFormat(stat, 1);
            p += 0xE00;
        } else {
            memcpy(p, src->banner, 0x1800);
            p += 0x1800;
        }
    } else {
        CARDSetBannerFormat(stat, 0);
    }
    tlut = -1;
    for (i = 0; i < src->numIcons; i++) {
        if (src->iconTlut[i] != NULL) {
            memcpy(p, src->icon[i], 0x400);
            CARDSetIconFormat(stat, i, 1);
            tlut = i;
            p += 0x400;
        } else {
            memcpy(p, src->icon[i], 0x800);
            CARDSetIconFormat(stat, i, 2);
            p += 0x800;
        }
        CARDSetIconSpeed(stat, i, src->speed[i]);
    }
    for (; i < 8; i++) {
        CARDSetIconFormat(stat, i, 0);
        CARDSetIconSpeed(stat, i, 0);
    }
    if (tlut != -1) {
        memcpy(p, src->iconTlut[tlut], 0x200);
        p += 0x200;
    }
    CARDSetIconAnim(stat, src->anim ? 0 : 4);
    return p - buf;
}

s32 SaveIcons_GetSize(SaveIcons* self)
{
    s32 size = 0x40;
    u8 flag;
    u32 i;
    if (self->banner != NULL) {
        size += (self->bannerTlut != NULL) ? 0xe00 : 0x1800;
    }
    flag = 0;
    for (i = 0; i < self->numIcons; i++) {
        if (self->iconTlut[i] != NULL) {
            flag = 1;
            size += 0x400;
        } else {
            size += 0x800;
        }
    }
    if (flag) {
        size += 0x200;
    }
    return size;
}
