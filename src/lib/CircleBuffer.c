#include "types.h"
#include "dolphin/trk.h"
#include "msl/string.h"

u32 CBGetBytesAvailableForRead(CircleBuffer* cb) {
    return cb->used;
}

void CircleBufferInitialize(CircleBuffer* cb, u8* buf, u32 size) {
    cb->start = buf;
    cb->size = size;
    cb->get = cb->start;
    cb->put = cb->start;
    cb->used = 0;
    cb->free = cb->size;
    MWInitializeCriticalSection(&cb->section);
}

int CircleBufferWriteBytes(CircleBuffer* cb, u8* buf, u32 size) {
    u32 chunk;

    if (size > cb->free) {
        return -1;
    }
    MWEnterCriticalSection(&cb->section);
    chunk = cb->size - (cb->put - cb->start);
    if (chunk >= size) {
        memcpy(cb->put, buf, size);
        cb->put += size;
    } else {
        memcpy(cb->put, buf, chunk);
        memcpy(cb->start, buf + chunk, size - chunk);
        cb->put = cb->start + size - chunk;
    }
    if (cb->size == cb->put - cb->start) {
        cb->put = cb->start;
    }
    cb->free -= size;
    cb->used += size;
    MWExitCriticalSection(&cb->section);
    return 0;
}

int CircleBufferReadBytes(CircleBuffer* cb, u8* buf, u32 size) {
    u32 chunk;

    if (size > cb->used) {
        return -1;
    }
    MWEnterCriticalSection(&cb->section);
    chunk = cb->size - (cb->get - cb->start);
    if (size < chunk) {
        memcpy(buf, cb->get, size);
        cb->get += size;
    } else {
        memcpy(buf, cb->get, chunk);
        memcpy(buf + chunk, cb->start, size - chunk);
        cb->get = cb->start + size - chunk;
    }
    if (cb->size == cb->get - cb->start) {
        cb->get = cb->start;
    }
    cb->free += size;
    cb->used -= size;
    MWExitCriticalSection(&cb->section);
    return 0;
}
