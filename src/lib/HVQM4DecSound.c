#include "types.h"
#include "game/gcpmemcard.h"
#include "game/hvqm4playerdx.h"

HVQM4DecSound* HVQM4DecSoundCreate(HVQM4AudioInfo* info) {
    HVQM4DecSound* handle = HVQM4Alloc(sizeof(HVQM4DecSound));

    if (handle == NULL) {
        return NULL;
    }
    handle->info = *info;
    handle->format = handle->info.format;
    return handle;
}

BOOL HVQM4DecSoundClose(HVQM4DecSound* handle) {
    if (handle == NULL) {
        return FALSE;
    }
    HVQM4Free(handle);
    return TRUE;
}

u32 HVQM4DecSoundDecode(HVQM4DecSound* handle, RecHeader* rech, u32 samples, void* recd, s32 track, void* outp)
{
    u8 fmt;
    u16 kind;
    u32 l;
    s32 ret;

    if (handle == NULL) {
        return 0;
    }
    if (outp == NULL) {
        return 0;
    }
    fmt = handle->info.format;
    kind = rech->kind;
    l = samples;
    if (fmt & 0x80) {
        l = samples >> 1;
    }
    if (handle->info.channels == 1) {
        ret = samples << 2;
        switch (fmt & 0x7F) {
        case 0:
            HVQM4DecAdpcmMono(handle->state, recd, outp, kind, l, track);
            break;
        case 1:
            HVQM4DecPcmMono(recd, outp, kind, l, track);
            break;
        default:
            ret = 0;
            break;
        }
    } else {
        ret = samples << 2;
        switch (fmt & 0x7F) {
        case 0:
            HVQM4DecAdpcmStereo(handle->state, recd, outp, kind, l, track);
            break;
        case 1:
            HVQM4DecPcmStereo(recd, outp, kind, l, track);
            break;
        case 4:
            HVQM4DecDeltaStereo(handle->state, recd, outp, kind, l, track);
            break;
        default:
            ret = 0;
            break;
        }
    }
    return ret;
}

u32 HVQM4DecSoundMaxDecodeSize(HVQM4DecSound* handle, u32 max_audio_record_size, u32 tracks) {
    if (handle == 0) {
        return 0;
    }
    if (max_audio_record_size == 0) {
        return 0;
    }
    if (tracks == 0) {
        return 0;
    }
    {
        u32 fl = handle->format;
        u32 t = fl & 0x7f;
        u32 den;
        u32 n;
        u32 r;
        switch (t) {
        case 0:
            den = 4;
            break;
        case 1:
            den = 0x10;
            break;
        case 4:
            den = 8;
            break;
        default:
            den = 4;
            break;
        }
        n = max_audio_record_size * 8;
        r = n / den;
        r = r + 2;
        r = r / tracks;
        if (handle->info.channels == 1) r = r * 2;
        r = r * 2;
        r += 0x1f;
        r &= ~0x1f;
        if (fl & 0x80) r = r * 2;
        return r;
    }
}
