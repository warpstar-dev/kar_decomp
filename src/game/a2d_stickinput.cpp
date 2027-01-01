#include "types.h"
#include "msl/vector_t.h"
#include "game/heap.h"
#include "game/kar_vector.h"
#include "game/a2d_base.h"
#include "game/a2d_gamemode.h"
#include "msl/math_ppc.h"
#include "msl/stdlib.h"
#include "game/a2d_kirby.h"
#include "msl/string.h"

extern "C" {

static inline u16* back(Vector<u16>* v)
{
    return &v->data[v->size] - 1;
}

void TopRide_RecordStickInput(KeyRecord* self, f32* a, f32* b, u8 c)
{
    if (self->keys.size < self->keys.cap) {
        u16 id = TopRide_PackStickInput(c, *a, *b);
        self->keys.push_back(id);
        TopRide_UnpackStickInput(*back(&self->keys), a, b, &c);
    }
}
}

typedef struct Packed {
    s16 a : 7;
    s16 b : 7;
    u16 c : 1;
    u16 d : 1;
} Packed;

typedef union PackedU {
    Packed p;
    u16 v;
} PackedU;

f32 var_stickXMax = 1.0f;
f32 var_stickXMin = -1.0f;
f32 var_stickYMax = 1.0f;
f32 var_stickYMin = -1.0f;

static inline f32* fmin_ref(f32* a, f32* b)
{
    return (*b < *a) ? b : a;
}

static inline f32* fmax_ref(f32* a, f32* b)
{
    return (*a < *b) ? b : a;
}

u16 TopRide_PackStickInput(u8 push, f32 fx, f32 fy)
{
    f32 new_var;
    PackedU u;
    fx = *fmin_ref(&fx, &var_stickXMax);
    fx = *fmax_ref(&fx, &var_stickXMin);
    fy = *fmin_ref(&fy, &var_stickYMax);
    new_var = *fmax_ref(&fy, &var_stickYMin);
    fy = new_var;
    u.p.a = (s8)(s32)(63.0f * fx);
    u.p.b = (63.0f * fy);
    u.p.c = push;
    return u.v;
}

void TopRide_UnpackStickInput(u16 key, f32* x, f32* y, u8* push)
{
    PackedU u;
    u.v = key;
    *push = u.p.c != 0;
    *x = (s8)u.p.a / 63.0f;
    *y = (s16)u.p.b / 63.0f;
}

void StickHist_Clear(StickHist* p)
{
    int i;
    p->n = 0;
    for (i = 0; i < 10; i++) {
        p->b[i] = 0;
        p->a[i] = 0;
    }
}

void StickHist_Push(StickHist* p, f32 x, f32 y)
{
    p->a[p->n] = 81.0f * x;
    p->b[p->n] = 81.0f * y;
    p->n = (s8)(((s32)p->n + 1) % 10);
}

s32 StickHist_SpinDir(StickHist* p)
{
    u32 n = p->n;
    u32 i;
    u32 sum = 0;
    s32 d;
    for (i = 1; i < 10; i++) {
        d = p->a[(n + i) % 10] - p->a[(n + i - 1) % 10];
        sum += abs(d);
    }
    if (sum > 200) {
        return d >= 0 ? -1 : 1;
    }
    return 0;
}

f32 var_stickSpeedMax = 1.0f;

extern "C" f32 StickHist_LastSpeed(const StickHist& h)
{
    f32 dx = (f32) (h.a[(h.n + 9) % 10] - h.a[(h.n + 8) % 10]) / 81.0f;
    f32 dy = (f32) (h.b[(h.n + 9) % 10] - h.b[(h.n + 8) % 10]) / 81.0f;
    f32 len = sqrtf(dx * dx + dy * dy);
    return *fmin_ref(&len, &var_stickSpeedMax);
}

static inline u16* __ir1(u16* v) { return v; }

/* copy_backward for a POD range: the destination end is stepped back in place (target: add r3; subf r3,r5,r3) */
static inline void moveBack(u16* first, u32 cnt, u16* dlast) { dlast -= cnt; memmove(dlast, first, cnt * sizeof(u16)); }

static inline u32 addSize(u32 size, u32 n) { return size + n; }

template <>
void std::__vector_pod<u16>::insert(u16* pos, u32 n, const u16& x)
{
    u16* d;
    u32 newsize;
    u16* old;
    u16* end;
    s32 off;
    u32 i;
    const u16* xp;
    u16* p;
    u16* opos;
    u32 cap;
    u32 tail;

    if (n == 0) {
        return;
    }
    if (n > 0x7FFFFFFF || this->size > 0x7FFFFFFF - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        abort();
    }
    newsize = addSize(this->size, n);
    if (newsize <= this->cap) {
        end = this->data + this->size;
        xp = &x;
        tail = end - pos;
        if (end - (tail - n) <= &x && &x < end) {
            xp += n;
        }
        if (tail != 0) {
            moveBack(pos, tail, end + n);
        }
        for (d = pos, i = n; i != 0; i--) {
            *d++ = *xp;
        }
        this->size += n;
    } else {
        old = __ir1(this->data);
        off = pos - old;
        cap = this->cap ? this->cap : 1;
        while (newsize > cap) {
            if (cap < 0x3FFFFFFF) {
                cap *= 2;
            } else {
                cap = 0x7FFFFFFF;
            }
        }
        p = (u16*)operator new(cap * sizeof(u16));
        if (p == NULL) {
            fprintf(&__files[2], "Memory allocation failure");
            abort();
        }
        this->data = p;
        for (d = this->data + off, i = n; i != 0; i--) {
            *d++ = x;
        }
        if (old != NULL) {
            memcpy(this->data, old, (old + off - old) * sizeof(u16));
            opos = old + off;
            memcpy(this->data + off + n, opos, (old + this->size - opos) * sizeof(u16));
            operator delete(old);
        }
        this->size = newsize;
        this->cap = cap;
    }
}
