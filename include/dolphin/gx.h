#ifndef _DOLPHIN_GX_H_
#define _DOLPHIN_GX_H_

/* Dolphin SDK GX API (the SDK's gx.h umbrella: GXGeometry/GXAttr, GXTransform, GXLighting, GXTev, GXPixel, GXTexture,
 * GXManage, GXFifo, GXCull, GXDispList prototypes). Parameter types are the definitions' (src/lib/GX*.c). GXAttr, GXAttrType
 * and GXTexFmt are the SDK's enums: with an integer parameter a field handed on is not read again (pobj.c, tobj.c). The other
 * SDK enum parameters are spelled int and GXBool is u8, so callers keep their plain integer constants; colours are GXColor
 * by value (gxcolor.h). */

#include "types.h"
#include "dolphin/gx/GXEnum.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

struct _GXTexObj;
struct _GXTlutObj;
struct GXFifoObj;

/* GXGeometry / GXAttr */
void GXBegin(int type, int vtxfmt, u16 nverts);
void GXClearVtxDesc(void);
void GXSetVtxDesc(GXAttr attr, GXAttrType type);
void GXGetVtxDesc(int attr, int* type);
struct _GXVtxDescList;
void GXGetVtxDescv(struct _GXVtxDescList* vcd);
void GXSetVtxDescv(const struct _GXVtxDescList* attrPtr);
struct _GXVtxAttrFmtList;
void GXGetVtxAttrFmtv(int fmt, struct _GXVtxAttrFmtList* vat);
void GXSetVtxAttrFmtv(int vtxfmt, const struct _GXVtxAttrFmtList* list);
void GXSetVtxAttrFmt(int vtxfmt, GXAttr attr, int cnt, int type, u8 frac);
void GXSetArray(GXAttr attr, const void* base_ptr, u8 stride);
void GXInvalidateVtxCache(void);
void GXSetTexCoordGen2(int dst_coord, int func, int src_param, u32 mtx, u8 normalize, u32 pt_texmtx);
void GXSetNumTexGens(u8 nTexGens);
void GXSetLineWidth(u8 width, int texOffsets);
void GXSetPointSize(u8 pointSize, int texOffsets);
void GXSetCullMode(int mode);

/* GXTransform */
void GXSetProjection(Mtx44 mtx, int type);
void GXLoadPosMtxImm(const Mtx mtx, u32 id);
void GXLoadNrmMtxImm(const Mtx mtx, u32 id);
void GXLoadTexMtxImm(const Mtx mtx, u32 id, int type);
void GXSetCurrentMtx(u32 id);
void GXSetViewport(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz);
void GXSetScissor(u32 left, u32 top, u32 wd, u32 ht);
void GXProject(f32 x, f32 y, f32 z, const Mtx mtx, const f32* pm, const f32* vp, f32* sx, f32* sy, f32* sz);

/* GXLighting */
void GXSetNumChans(u8 nChans);
void GXSetChanCtrl(int chan, u8 enable, int amb_src, int mat_src, u32 light_mask, int diff_fn, int attn_fn);
void GXSetChanAmbColor(int chan, GXColor color);
void GXSetChanMatColor(int chan, GXColor color);

/* GXTev */
void GXSetTevOp(int stage, int mode);
void GXSetTevClampMode(int stage, int mode);
void GXSetTevColorIn(int stage, int a, int b, int c, int d);
void GXSetTevAlphaIn(int stage, int a, int b, int c, int d);
void GXSetTevColorOp(int stage, int op, int bias, int scale, u8 clamp, int out_reg);
void GXSetTevAlphaOp(int stage, int op, int bias, int scale, u8 clamp, int out_reg);
void GXSetTevColor(u32 id, GXColor color);
void GXSetTevKColor(u32 id, GXColor color);
void GXSetTevKColorSel(int stage, u32 sel);
void GXSetTevKAlphaSel(int stage, u32 sel);
void GXSetTevSwapMode(u32 stage, u32 ras_sel, u32 tex_sel);
void GXSetTevSwapModeTable(u32 table, u32 red, u32 green, u32 blue, u32 alpha);
void GXSetAlphaCompare(int comp0, u8 ref0, int op, int comp1, u8 ref1);
void GXSetZTexture(u32 op, u32 fmt, u32 bias);
void GXSetTevOrder(int stage, int coord, int map, int color);
void GXSetNumTevStages(u8 nStages);

/* GXBump */
void GXSetNumIndStages(u8 nIndStages);
void GXSetIndTexOrder(int ind_stage, int tex_coord, int tex_map);
void GXSetIndTexCoordScale(int ind_state, int scale_s, int scale_t);
void GXSetIndTexMtx(int mtx_id, const f32 offset[2][3], s8 scale_exp);
void GXSetTevDirect(int tev_stage);
void GXSetTevIndirect(int tev_stage, int ind_stage, int format, int bias_sel, int matrix_sel, int wrap_s, int wrap_t,
                      u8 add_prev, u8 utc_lod, int alpha_sel);

/* GXPixel */
void GXSetBlendMode(int type, int src_factor, int dst_factor, int op);
void GXSetColorUpdate(u8 update_enable);
void GXSetAlphaUpdate(u8 update_enable);
void GXSetZMode(u8 compare_enable, int func, u8 update_enable);
void GXSetZCompLoc(u8 before_tex);
void GXSetDither(u8 dither);
void GXPixModeSync(void);
struct _GXFogAdjTable;
void GXInitFogAdjTable(struct _GXFogAdjTable* table, u16 width, f32 projmtx[4][4]);
void GXSetFogRangeAdj(u8 enable, u16 center, struct _GXFogAdjTable* table);
void GXSetCopyFilter(u8 aa, const u8 sample_pattern[12][2], u8 vf, const u8 vfilter[7]);

/* GXTexture */
void GXInitTexObj(struct _GXTexObj* obj, void* image_ptr, u16 width, u16 height, GXTexFmt format, int wrap_s, int wrap_t,
                  u8 mipmap);
void GXInitTexObjCI(struct _GXTexObj* obj, void* image_ptr, u16 width, u16 height, GXTexFmt format, int wrap_s, int wrap_t,
                    u8 mipmap, u32 tlut_name);
void GXInitTexObjLOD(struct _GXTexObj* obj, int min_filt, int mag_filt, f32 min_lod, f32 max_lod, f32 lod_bias,
                     u8 bias_clamp, u8 do_edge_lod, int max_aniso);
void GXLoadTexObj(struct _GXTexObj* obj, int id);
u32 GXGetTexBufferSize(u16 width, u16 height, u32 format, u8 mipmap, u8 max_lod);
void GXInitTlutObj(struct _GXTlutObj* tlut_obj, void* lut, int fmt, u16 n_entries);
void GXLoadTlut(struct _GXTlutObj* tlut_obj, u32 tlut_name);
void GXInvalidateTexAll(void);

/* GXFrameBuf */
void GXSetTexCopySrc(u16 left, u16 top, u16 wd, u16 ht);
void GXSetTexCopyDst(u16 wd, u16 ht, int fmt, u8 mipmap);
void GXCopyTex(void* dest, u8 clear);

/* GXFifo / GXDispList */
struct GXFifoObj* GXGetGPFifo(void);
void GXSetCPUFifo(struct GXFifoObj* fifo);
void GXSetGPFifo(struct GXFifoObj* fifo);
void GXCallDisplayList(void* list, u32 nbytes);

#ifdef __cplusplus
}
#endif

/* more functions of this library */
#ifdef __cplusplus
extern "C" {
#endif

struct GXFifoObj;
struct _GXLightObj;
struct _GXTexObj;
struct _GXTexRegion;
struct _GXTlutRegion;

void GXAbortFrame(void);
void GXClearGPMetric(void);
struct GXFifoObj* GXGetCPUFifo(void);
void GXGetProjectionv(f32* ptr);
int GXGetTexObjFmt(const struct _GXTexObj* to);
u16 GXGetTexObjHeight(const struct _GXTexObj* to);
u16 GXGetTexObjWidth(const struct _GXTexObj* to);
void GXGetViewportv(f32* vp);
void GXGetVtxAttrFmt(int fmt, int attr, int* cnt, int* type, u8* frac);
struct GXFifoObj* GXInit(void* base, u32 size);
void GXInitFifoBase(struct GXFifoObj* fifo, void* base, u32 size);
void GXInitFifoLimits(struct GXFifoObj* fifo, u32 hiWatermark, u32 loWatermark);
void GXInitFifoPtrs(struct GXFifoObj* fifo, void* readPtr, void* writePtr);
void GXInitLightAttn(struct _GXLightObj* lt_obj, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2);
void GXInitLightColor(struct _GXLightObj* lt_obj, GXColor color);
void GXInitLightDir(struct _GXLightObj* lt_obj, f32 nx, f32 ny, f32 nz);
void GXInitLightDistAttn(struct _GXLightObj* lt_obj, f32 ref_dist, f32 ref_br, int dist_func);
void GXInitLightPos(struct _GXLightObj* lt_obj, f32 x, f32 y, f32 z);
void GXInitLightSpot(struct _GXLightObj* lt_obj, f32 cutoff, int spot_func);
void GXLoadLightObjImm(struct _GXLightObj* lt_obj, u32 light);
void GXLoadTexObjPreLoaded(struct _GXTexObj* obj, struct _GXTexRegion* region, int id);
void GXSetCopyClear(GXColor clear_clr, u32 clear_z);
void GXSetDispCopyDst(u16 wd, u16 ht);
void GXCopyDisp(void* dest, u8 clear);
void GXSetDispCopySrc(u16 left, u16 top, u16 wd, u16 ht);
u32 GXSetDispCopyYScale(f32 vscale);
void GXSetDrawDone(void);
void GXSetScissorBoxOffset(s32 x_off, s32 y_off);
void GXSetTevColorS10(u32 id, GXColorS10 color);
void GXSetViewportJitter(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz, u32 field);
void GXWaitDrawDone(void);
void __GXAbort(void);
void __GXCalculateVLim(void);
void __GXFifoInit(void);
void __GXFifoLink(u8 en);
void __GXFifoReadDisable(void);
void __GXFifoReadEnable(void);
void __GXFlushTextureState(void);
void __GXInitGX(void);
void __GXPEInit(void);
void __GXSendFlushPrim(void);
void __GXSetDirtyState(void);
void __GXSetGenMode(void);
void __GXSetMatrixIndex(int matIdxAttr);
void __GXSetRange(f32 nearz, f32 fgSideX);
void __GXSetSUTexRegs(void);
void __GXSetTmemConfig(u32 arg0);
void __GXSetVAT(void);
void __GXSetVCD(void);
void __GXUpdateBPMask(void);
void __GXWriteFifoIntEnable(u8 hiWatermarkEn, u8 loWatermarkEn);
void __GXWriteFifoIntReset(u8 hiWatermarkClr, u8 loWatermarkClr);

/* GXInit.c (__GXInitGX) prototypes */
struct _GXTlutRegion;
void GXEnableTexOffsets(int coord, u8 line_enable, u8 point_enable);
void GXInitTexCacheRegion(struct _GXTexRegion* region, u8 is_32b_mipmap, u32 tmem_even, int size_even, u32 tmem_odd,
                          int size_odd);
void GXInitTlutRegion(struct _GXTlutRegion* region, u32 tmem_addr, int tlut_size);
void GXPokeAlphaMode(int func, u8 threshold);
void GXPokeAlphaRead(int mode);
void GXPokeAlphaUpdate(u8 update_enable);
void GXPokeBlendMode(int type, int src_factor, int dst_factor, int op);
void GXPokeColorUpdate(u8 update_enable);
void GXPokeDither(u8 dither);
void GXPokeDstAlpha(u8 enable, u8 alpha);
void GXPokeZMode(u8 compare_enable, int func, u8 update_enable);
void GXSetClipMode(int mode);
void GXSetCoPlanar(u8 enable);
void GXSetCopyClamp(int clamp);
void GXSetDispCopyFrame2Field(int mode);
void GXSetDstAlpha(u8 enable, u8 alpha);
void GXSetFieldMask(u8 odd_mask, u8 even_mask);
void GXSetFieldMode(u8 field_mode, u8 half_aspect_ratio);
void GXSetMisc(int token, u32 val);
void GXSetProjectionv(f32* ptr);
void GXDrawSphere(u8 numMajor, u8 numMinor);
void GXDrawSphere1(u8 depth);
void GXSetDispCopyGamma(int gamma);
void GXSetPixelFmt(int pix_fmt, int z_fmt);
void GXSetFog(int type, f32 startz, f32 endz, f32 nearz, f32 farz, GXColor color);
void __GXCleanGPFifo(void);
void __GetImageTileCount(int fmt, u16 wd, u16 ht, u32* rowTiles, u32* colTiles, u32* cmpTiles);
void GXClearBoundingBox(void);

#ifdef __cplusplus
}
#endif

#endif
