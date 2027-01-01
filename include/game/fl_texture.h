#ifndef _GAME_FL_TEXTURE_H_
#define _GAME_FL_TEXTURE_H_

/*
 * FL_Texture<Base, Format>: one GX texture of a compile-time format over a texture base class
 * (CW RTTI: FL_Texture<Stardust::Texture, TexFormat<14>> 804BEB2C, ...; bases
 * Stardust::Texture, SimpleShadowMgr::Texture and FL_Texture2DBase, 14 formats each).
 *   TexFormat<F>        F = GXTexFmt (0 I4 .. 6 RGBA8, 14 CMPR)
 *   TexCIFormat<F, T>   F = 8 C4 / 9 C8, T = GXTlutFmt (0 IA8, 1 RGB565, 2 RGB5A3)
 * Each instance's vtable +0x0C slot (FL_Texture_Stardust_Texture_TexCIFormat_9_2_Load .. FL_Texture_SimpleShadowMgr_Texture_TexFormat_0_Load, load__49FL_Texture<16FL_Texture2DBase,16TexCIFormat<9,2>>CFv .. load__45FL_Texture<16FL_Texture2DBase,12TexFormat<0>>CFv) is
 *   GXInvalidateTexAll(); FL_SetupTexObjTev(); <Format>(width(), height(), F[, image, T, tlut]);
 * with FL_LoadTexObj (direct formats) or FL_LoadTexObjCI (CI formats, with the TLUT).
 *
 * Include after "types.h"; the class view and the loaders are C++ only.
 */

#include "dolphin/gx/GXEnum.h"
#include "dolphin/mtxtypes.h"

/* FL_Texture<Base, TexFormat<F>> as the C factories build it (FL_CreateTexture, FL_TextureArchive::create) */
typedef struct FL_Texture2D {
    void* vt;
    u16 width;              /* 0x04 */
    u16 height;             /* 0x06 */
    void* image;            /* 0x08 texel data */
} FL_Texture2D;             /* 0x0C */

/* FL_Texture<Base, TexCIFormat<F, T>> as the C factories build it (FL_CreateTextureCI, FL_TextureArchive::createCI): the palette
 * follows the texels */
typedef struct FL_Texture2DCI {
    void* vt;
    u16 width;              /* 0x04 */
    u16 height;             /* 0x06 */
    u8* image;              /* 0x08 texel data */
    u8* tlut;               /* 0x0C */
} FL_Texture2DCI;           /* 0x10 */


extern "C" {
void GXInvalidateTexAll(void);
void FL_SetupTexObjTev(void);
void FL_LoadTexObj(u32 width, u32 height, GXTexFmt fmt, void* image);
void FL_LoadTexObjCI(u32 width, u32 height, GXTexFmt fmt, void* image, s32 tlutFmt, void* lut);
}

/* The virtual interface the three bases share (a call-through view; the slots are per instance). */
class FL_TextureBase {
public:
    virtual ~FL_TextureBase();  /* +0x08 */
    virtual void load();        /* +0x0C  FL_Texture<Base, Format>: the format's GX setup */
    virtual void draw(const Vec3* pos, f32 angle, f32 size);
                                /* +0x10  draw__Q28Stardust7TextureCFRC3Vecff (shared by every instance): a camera-facing quad of this
                                 * texture at pos, rotated by angle, size across (the Stardust particles) */
    virtual u32 width();        /* +0x14  u16 at +0x4 */
    virtual u32 height();       /* +0x18  u16 at +0x6 */
    s32 x4;                     /* u16 width, height */
    void* image;                /* 0x08 texel data */
    void* tlut;                 /* 0x0C TexCIFormat: the palette */
};

/* The 2D image base (__vt__16FL_Texture2DBase; its members out of line in game/fl_texture.cpp). */
class FL_Texture2DBase {
public:
    FL_Texture2DBase(u16 width, u16 height) : width_(width), height_(height) {}
    virtual ~FL_Texture2DBase() {}
    virtual void load() const = 0;      /* +0x0C the format's GX setup */
    virtual void draw(s32 x, s32 y) const; /* +0x10 draw__16FL_Texture2DBaseCFll: a textured quad with its top left at (x, y) */
    virtual u32 width() const { return width_; }    /* +0x14 */
    virtual u32 height() const { return height_; }  /* +0x18 */

    u16 width_;                         /* 0x04 */
    u16 height_;                        /* 0x06 */
};

/* the texel data of a direct format F (GXTexFmt) */
template <GXTexFmt F>
struct TexFormat {
    TexFormat(void* i) : image(i) {}
    template <class Texture>
    void load(const Texture* t) const { FL_LoadTexObj(t->width(), t->height(), F, image); }

    void* image;
};

/* the texel data of a CI format F with its palette of format T (GXTlutFmt) */
template <GXTexFmt F, int T>
struct TexCIFormat {
    TexCIFormat(u8* i, u8* t) : image(i), tlut(t) {}
    template <class Texture>
    void load(const Texture* t) const { FL_LoadTexObjCI(t->width(), t->height(), F, image, T, tlut); }

    u8* image;
    u8* tlut;
};

template <class Base, class Format>
class FL_Texture;

/* the texture of a direct format */
template <class Base, GXTexFmt F>
class FL_Texture<Base, TexFormat<F> > : public Base {
public:
    FL_Texture(u16 width, u16 height, const TexFormat<F>& f) : Base(width, height), format(f) {}
    virtual void load() const;

    TexFormat<F> format;            /* 0x08 */
};
template <class Base, GXTexFmt F>
void FL_Texture<Base, TexFormat<F> >::load() const
{
    GXInvalidateTexAll();
    FL_SetupTexObjTev();
    FL_LoadTexObj(this->width(), this->height(), F, format.image);
}

/* the texture of a CI format */
template <class Base, GXTexFmt F, int T>
class FL_Texture<Base, TexCIFormat<F, T> > : public Base {
public:
    FL_Texture(u16 width, u16 height, const TexCIFormat<F, T>& f) : Base(width, height), format(f) {}
    virtual void load() const;

    TexCIFormat<F, T> format;       /* 0x08 */
};
template <class Base, GXTexFmt F, int T>
void FL_Texture<Base, TexCIFormat<F, T> >::load() const
{
    GXInvalidateTexAll();
    FL_SetupTexObjTev();
    FL_LoadTexObjCI(this->width(), this->height(), F, format.image, T, format.tlut);
}

/* The ".tm" scene image helpers of fl_scene.cpp (their callers: the screens that load a scene from a DVDData archive
 * entry, `FL_LoadSceneData(0x14, FL_ArchiveFindData(arc, "X.tm"))`, then `if (SkipAddress_56) FL_PrintSceneInfo(scene)`). */
extern "C" {
void FL_PrintSceneInfo(struct SceneDesc* obj);         /* OSReport dump of the scene's joints, camera and fog lists */
void* FL_LoadSceneData(u32 size, void* image);    /* relocates the image in place, returns its "scene_data" (a placement
                                              * operator new: size is the object size, unused) */
}

extern u8 SkipAddress_56; /* the scene loaders call FL_PrintSceneInfo when it is set */

#endif
