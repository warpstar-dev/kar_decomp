#include "types.h"
#include "game/heap.h"
#include "msl/string.h"
#include "msl/stdio.h"
#include "game/fl_dvd.h"
#include "game/kar_cpp.h"
#include "dolphin/gx.h"
#include "game/fl_texture.h"

/* The factories are templates on the base class (three instances in the game): the file's own functions come ahead of them.
 * The texture of a CI format (8 C4, 9 C8); the palette follows the texels */
template <class Base>
Base* FL_CreateTextureCI(void* self, u8* image, s32 width, s32 height, s32 fmt, s32 tlutFmt)
{
    u8* tlut = image + width * height;
    if (fmt == GX_TF_C4) {
        switch (tlutFmt) {
        case 0: return new FL_Texture<Base, TexCIFormat<GX_TF_C4, 0> >(width, height, TexCIFormat<GX_TF_C4, 0>(image, tlut));
        case 1: return new FL_Texture<Base, TexCIFormat<GX_TF_C4, 1> >(width, height, TexCIFormat<GX_TF_C4, 1>(image, tlut));
        case 2: return new FL_Texture<Base, TexCIFormat<GX_TF_C4, 2> >(width, height, TexCIFormat<GX_TF_C4, 2>(image, tlut));
        }
    } else if (fmt == GX_TF_C8) {
        switch (tlutFmt) {
        case 0: return new FL_Texture<Base, TexCIFormat<GX_TF_C8, 0> >(width, height, TexCIFormat<GX_TF_C8, 0>(image, tlut));
        case 1: return new FL_Texture<Base, TexCIFormat<GX_TF_C8, 1> >(width, height, TexCIFormat<GX_TF_C8, 1>(image, tlut));
        case 2: return new FL_Texture<Base, TexCIFormat<GX_TF_C8, 2> >(width, height, TexCIFormat<GX_TF_C8, 2>(image, tlut));
        }
    }
    return 0;
}

/* the texture of a direct format; the switch follows GXTexFmt */
template <class Base>
Base* FL_CreateTexture(void* self, void* image, s32 width, s32 height, u32 fmt)
{
    switch (fmt) {
    case GX_TF_I4: return new FL_Texture<Base, TexFormat<GX_TF_I4> >(width, height, image);
    case GX_TF_I8: return new FL_Texture<Base, TexFormat<GX_TF_I8> >(width, height, image);
    case GX_TF_IA4: return new FL_Texture<Base, TexFormat<GX_TF_IA4> >(width, height, image);
    case GX_TF_IA8: return new FL_Texture<Base, TexFormat<GX_TF_IA8> >(width, height, image);
    case GX_TF_RGB565: return new FL_Texture<Base, TexFormat<GX_TF_RGB565> >(width, height, image);
    case GX_TF_RGB5A3: return new FL_Texture<Base, TexFormat<GX_TF_RGB5A3> >(width, height, image);
    case GX_TF_RGBA8: return new FL_Texture<Base, TexFormat<GX_TF_RGBA8> >(width, height, image);
    case GX_TF_CMPR: return new FL_Texture<Base, TexFormat<GX_TF_CMPR> >(width, height, image);
    default:
        return 0;
    }
}

#include "game/a2d_sheettex.h"

extern "C" {

FL_Texture2DBase* SheetTex_LoadTexture(ArcHdr** arc, char* name);

}

SheetTexMgr::SheetTexMgr(ArcHdr* p) : map()
{
    ArcHdr* data = p;
    char buf[128];
    ArcHdr* d;
    char* name;
    u32 i;
    s32 a, b, c, dd;

    d = data;
    i = 0;
    while (i < data->count) {
        u8 a8, b8, c8, d8;
        s32 n;
        FL_Texture2DBase* v;
        s32 len;
        char* dot = strchr(data->e[i].name + (char*)data, '.') + 1;
        len = dot - ((char*)data + data->e[i].name);
        name = new char[len];
        strncpy(name, (char*)data + data->e[i].name, len - 1);
        name[len - 1] = 0;
        sscanf(dot, "%d_%d_%d_%d", &a, &b, &c, &dd);
        a8 = a;
        b8 = b;
        c8 = c;
        d8 = dd;
        {
            char* s2 = (char*)data + data->e[i].name;
            n = strchr(dot, '.') - s2;
        }
        strncpy(buf, (char*)data + data->e[i].name, n);
        buf[n] = 0;
        v = SheetTex_LoadTexture(&d, buf);
        SheetTexMgrMapValue& value = map[name];
        value.texture = v;
        value.top = a8;
        value.bottom = b8;
        value.left = c8;
        value.right = d8;
        ++i;
    }
}

SheetTexMgr::~SheetTexMgr()
{
    for (Map::iterator it = map.begin(); it != map.end(); ++it) {
        delete it->first;
        delete it->second.texture;
    }
}

#define GXWGFifo_f32 (*(volatile f32*)0xCC008000)

static inline void GXPosition2f32(f32 x, f32 y)
{
    GXWGFifo_f32 = x;
    GXWGFifo_f32 = y;
}

static inline void GXTexCoord2f32(f32 s, f32 t)
{
    GXWGFifo_f32 = s;
    GXWGFifo_f32 = t;
}

static inline void vtx(f32 x, f32 u, f32 v, f32 y)
{
    GXPosition2f32(x, y);
    GXTexCoord2f32(u, v);
}

void SheetTex::Draw(s32 x0, s32 y0, s32 x1, s32 y1) const
{
    f32 xs[4];
    f32 ys[4];
    f32 us[4];
    f32 vs[4];
    FL_Texture2DBase* tex;
    f32 d;
    u32 i;
    f32* pv;
    f32* py;
    u32 j;

    if (id != NULL) {
        tex = id->texture;
        tex->load();
        GXInvalidateVtxCache();
        GXClearVtxDesc();
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXBegin(0x80, 0, 0x24);
        xs[0] = x0 - id->left;
        xs[1] = x0;
        xs[2] = x1;
        xs[3] = x1 + id->right;
        ys[0] = y0 - id->top;
        ys[1] = y0;
        ys[2] = y1;
        ys[3] = y1 + id->bottom;
        us[0] = 0.0f;
        us[1] = (f32)id->left / (f32)tex->width();
        d = tex->width();
        us[2] = (f32)(tex->width() - id->right) / d;
        us[3] = 1.0f;
        vs[0] = 0.0f;
        vs[1] = (f32)id->top / (f32)tex->height();
        d = tex->height();
        vs[2] = (f32)(tex->height() - id->bottom) / d;
        vs[3] = 1.0f;
        pv = vs;
        py = ys;
        for (j = 0; j < 3; j++) {
            for (i = 0; i < 3; i++) {
                vtx(xs[i], us[i], pv[0], py[0]);
                vtx(xs[i + 1], us[i + 1], pv[0], py[0]);
                vtx(xs[i + 1], us[i + 1], pv[1], py[1]);
                vtx(xs[i], us[i], pv[1], py[1]);
            }
            pv++;
            py++;
        }
    }
}

s32 SheetTex::GetTop() const
{
    if (id != NULL) {
        return id->top;
    }
    return 0;
}

s32 SheetTex::GetBottom() const
{
    if (id != NULL) {
        return id->bottom;
    }
    return 0;
}

s32 SheetTex::GetLeft() const
{
    if (id != NULL) {
        return id->left;
    }
    return 0;
}

s32 SheetTex::GetRight() const
{
    if (id != NULL) {
        return id->right;
    }
    return 0;
}

extern "C" {

/* the sheet's texture object (direct or CI format), which the SheetTexMgr ctor stores in its map */
FL_Texture2DBase* SheetTex_LoadTexture(ArcHdr** arc, char* name)
{
    s32 width, height, fmt, ciFmt, tlutFmt;
    u8* image = FL_ArchiveFindTexture(arc, name, &width, &height, &fmt, &ciFmt, &tlutFmt);
    if (fmt != -1) {
        return FL_CreateTexture<FL_Texture2DBase>(arc, image, width, height, fmt);
    } else {
        return FL_CreateTextureCI<FL_Texture2DBase>(arc, image, width, height, ciFmt, tlutFmt);
    }
}

}

