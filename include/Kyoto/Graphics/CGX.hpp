#ifndef _CGX
#define _CGX
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "limits.h"

#include "stddef.h"

#include "dolphin/gx.h"

#include "dolphin/mtx.h"

class CColor;

#if RSTL_CGX_STATE_POINTER
#define CGX_STATE (*CGX::gpGXState)
#else
#define CGX_STATE (CGX::sGXState)
#endif

class CGX {
public:
  struct STevState {
    uint mColorInArgs;
    uint mAlphaInArgs;
    uint mColorOps;
    uint mAlphaOps;
    uint mIndFlags;
    uint mTevOrderFlags;
    uchar mKColorSel;
    uchar mKAlphaSel;
    uchar mSwapMode; // Guessed name

    STevState();

  };

  struct STexState {
    uint mCoordGen;

    STexState();

  };

  struct SFogParams {
    float mFogStartZ;
    float mFogEndZ;
    float mFogNearZ;
    float mFogFarZ;
    GXColor mFogColor;

    SFogParams() : mFogStartZ(0.f), mFogEndZ(1.f), mFogNearZ(0.1f), mFogFarZ(1.f) {
      mFogColor.a = 0;
      mFogColor.b = 0;
      mFogColor.g = 0;
      mFogColor.r = 0;
    }
  };

  // Guessed names
  enum {
    kNumArrays = RSTL_KYOTO_CGX_CORRUPTION ? 17 : 12,
    kNumChanCtrls = RSTL_KYOTO_CGX_CORRUPTION ? 4 : 2,
  };

  struct SGXState {
    const void* mArrayPtrs[kNumArrays];
#if RSTL_KYOTO_CGX_CORRUPTION
    uchar mArrayStrides[kNumArrays]; // Guessed name
    uchar x55[3];
#endif
    ushort mPrevChanCtrls[kNumChanCtrls];
    ushort mChanCtrls[kNumChanCtrls];
    GXColor mChanAmbColors[2];
    GXColor mChanMatColors[2];
    uint mDescList;
    union {
      uchar mChanFlags;
      struct {
        uchar unused : 3;
        uchar chansDirty : 4;
        uchar numDirty : 1;
      } mFlags;
    };
    uchar mPrevNumChans;
    uchar mNumChans;
    uchar mNumTexGens;
    uchar mNumTevStages;
    uchar mNumIndStages;
    uchar mZmode;
    uchar mFogType;
    ushort mLineWidthAndOffset;
    ushort mBlendMode;
    GXColor mKColors[4];
    STevState mTevStates[16];
    STexState mTexStates[8];
    uint mAlphaCompare;
    SFogParams mFogParams;
#if RSTL_KYOTO_CGX_CORRUPTION
    uchar mTevSwapTables[4]; // Guessed name
#endif
#if !RSTL_PRIME1
    bool mDstAlphaEnabled;
    uchar mDstAlpha;
#endif
#if RSTL_KYOTO_CGX_CORRUPTION
    uint mVtxAttrSizes[8][GX_VA_MAX_ATTR]; // Guessed name
#endif

    SGXState();
  };

  enum EChannelId {
    Channel0, // GX_COLOR0
    Channel1, // GX_COLOR1
    Channel2, // GX_ALPHA0
    Channel3, // GX_ALPHA1
  };

  static void SetNumChans(uchar num);
  static void FlushState();

  static void SetNumTexGens(uchar num);
  static void SetNumTevStages(uchar num);
  static uchar GetNumTevStages();
  static uchar GetNumTexGens();

  static void SetNumIndStages(uchar num);
  static void SetChanAmbColor(EChannelId channel, const GXColor& color);
  static void SetChanMatColor(EChannelId channel, const GXColor& color);
  static void SetChanCtrl(EChannelId channel, GXBool enable, GXColorSrc ambSrc, GXColorSrc matSrc,
                          GXLightID lights, GXDiffuseFn diffFn, GXAttnFn attnFn);
  static void SetChanCtrl_Compressed(EChannelId channel, GXLightID lights, uint ctrl);
  static void SetTevKColor(GXTevKColorID id, const GXColor& color);
  static void SetTevKColor(GXTevKColorID id, const CColor& color);

  static void SetTevColorIn(GXTevStageID stageId, GXTevColorArg a, GXTevColorArg b, GXTevColorArg c,
                            GXTevColorArg d);
  static void SetTevColorIn_Compressed(GXTevStageID stageId, uint flags);
  static void SetTevAlphaIn(GXTevStageID stageId, GXTevAlphaArg a, GXTevAlphaArg b, GXTevAlphaArg c,
                            GXTevAlphaArg d);
  static void SetTevAlphaIn_Compressed(GXTevStageID stageId, uint flags);
  static void SetTevColorOp(GXTevStageID stageId, GXTevOp op, GXTevBias bias, GXTevScale scale,
                            GXBool clamp, GXTevRegID outReg);
  static void SetTevColorOp_Compressed(GXTevStageID stageId, uint flags);
  static void SetTevAlphaOp(GXTevStageID stageId, GXTevOp op, GXTevBias bias, GXTevScale scale,
                            GXBool clamp, GXTevRegID outReg);
  static void SetTevAlphaOp_Compressed(GXTevStageID stageId, uint flags);
  static void SetTevKColorSel(GXTevStageID stageId, GXTevKColorSel sel);
  static void SetTevKAlphaSel(GXTevStageID stageId, GXTevKAlphaSel sel);
  static void SetTevOrder(GXTevStageID stageId, GXTexCoordID texCoord, GXTexMapID texMap,
                          GXChannelID color);
  static void SetBlendMode(GXBlendMode mode, GXBlendFactor srcFac, GXBlendFactor dstFac,
                           GXLogicOp op);
  static void SetZMode(bool compareEnable, GXCompare func, bool updateEnable);

  static void SetAlphaCompare(GXCompare comp0, uchar ref0, GXAlphaOp op, GXCompare comp1,
                              uchar ref1);
  static void SetTevIndirect(RSTL_PRIME1_CONST GXTevStageID stageId,
                             RSTL_PRIME1_CONST GXIndTexStageID indStage,
                             RSTL_PRIME1_CONST GXIndTexFormat fmt,
                             RSTL_PRIME1_CONST GXIndTexBiasSel biasSel,
                             RSTL_PRIME1_CONST GXIndTexMtxID mtxSel,
                             RSTL_PRIME1_CONST GXIndTexWrap wrapS,
                             RSTL_PRIME1_CONST GXIndTexWrap wrapT, GXBool addPrev,
                             RSTL_PRIME1_CONST GXBool indLod,
                             RSTL_PRIME1_CONST GXIndTexAlphaSel alphaSel);
  static void SetTevIndWarp(RSTL_PRIME1_CONST GXTevStageID stageId,
                            RSTL_PRIME1_CONST GXIndTexStageID indStage,
                            RSTL_PRIME1_CONST uchar signedOffset,
                            RSTL_PRIME1_CONST uchar replaceMode,
                            RSTL_PRIME1_CONST GXIndTexMtxID mtxSel) {
    const GXIndTexWrap wrap = replaceMode != 0 ? GX_ITW_0 : GX_ITW_OFF;
    SetTevIndirect(stageId, indStage, GX_ITF_8, signedOffset != 0 ? GX_ITB_STU : GX_ITB_NONE,
                   mtxSel, wrap, wrap, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
  }
  static void SetTevDirect(GXTevStageID stageId);
  static void SetTexCoordGen(GXTexCoordID dstCoord, GXTexGenType fn, GXTexGenSrc src, GXTexMtx mtx,
                             GXBool normalize, GXPTTexMtx postMtx);
  static void SetTexCoordGen_Compressed(GXTexCoordID dstCoord, uint flags);

#if defined(TARGET_PC)
#define CGX_SET_ARRAY(attr, data, stride, size, le) CGX::SetArray(attr, data, stride, size, le)
  static void SetArray(GXAttr attr, const void* data, uchar stride, size_t size, bool le);
#else
#define CGX_SET_ARRAY(attr, data, stride, size, le) CGX::SetArray(attr, data, stride)
  static void SetArray(GXAttr attr, const void* data, uchar stride);
#if RSTL_KYOTO_CGX_CORRUPTION
  // Guessed name
  static void SetArray(int attr, const void* data, uchar stride);
#endif
#endif
#if RSTL_KYOTO_CGX_CORRUPTION && !defined(TARGET_PC)
#define CGX_ARRAY_ATTR(attr) (attr)
#else
#define CGX_ARRAY_ATTR(attr) static_cast< GXAttr >(attr)
#endif
  static void LoadNrmMtxIndx3x3(int index, int slot);

  static void SetFog(GXFogType type, float startZ, float endZ, float nearZ, float farZ,
                     const GXColor& color);
  static void SetLineWidth(uchar width, GXTexOffset offset);
  static void SetIndTexMtxSTPointFive(GXIndTexMtxID id, s8 scaleExp);
  static void SetVtxDescv_Compressed(uint flags);
  static void SetVtxDesc(GXAttr attr, GXAttrType type); // name?
  static void ResetVtxDescv();                          // name?
  static void SetVtxDescv(const GXVtxDescList* list);
  static void SetStandardDirectTev_Compressed(GXTevStageID stageId, uint colorArgs, uint alphaArgs,
                                              uint colorOps, uint alphaOps);
  static void SetStandardTevColorAlphaOp(GXTevStageID stageId);

  static void CallDisplayList(const void* ptr, size_t size);
  static void Begin(GXPrimitive prim, GXVtxFmt fmt, ushort numVtx);
  static void End();
  static void ResetGXStates();
  static void ResetGXStatesFull(); // name?
  static void SetDstAlpha(bool enable, uchar alpha);

  static inline void LoadTexMtxImm(const float mtx[][4], unsigned long id, GXTexMtxType type) {
    GXLoadTexMtxImm(const_cast< MtxPtr >(mtx), id, type);
  }
  static void LoadNrmMtxImm(const float mtx[][4], unsigned long id);
  static void LoadPosMtxImm(const float mtx[][4], unsigned long id); // Guessed name
  // Guessed name
  static void SetVtxAttrFmt(GXVtxFmt fmt, GXAttr attr, GXCompCnt count, GXCompType type, uchar frac);
  // Guessed name
  static void GetTexCoordGen(GXTexCoordID coord, GXTexGenType* type, GXTexGenSrc* source,
                             int* matrixIndex, GXBool* normalize, GXPTTexMtx* postMatrix);

  static GXColor GetChanAmbColor(EChannelId channel);
  static const GXColor& GetTevKColor(GXTevKColorID id) { return CGX_STATE.mKColors[id]; }
  static const STevState& GetTevState(GXTevStageID stageId) {
    return CGX_STATE.mTevStates[stageId];
  }

  static void GetFog(GXFogType* fogType, float* fogStartZ, float* fogEndZ, float* fogNearZ,
                     float* fogFarZ, GXColor* fogColor);

  static inline bool CompareGXColors(const GXColor& lhs, const GXColor& rhs) {
#if RSTL_KYOTO_CGX_CORRUPTION
    return *(uint*)&lhs == *(uint*)&rhs;
#else
    return *reinterpret_cast< const uint* >(&lhs) == *reinterpret_cast< const uint* >(&rhs);
#endif
  }
  static inline void CopyGXColor(GXColor& dst, const GXColor& src) {
    *reinterpret_cast< uint* >(&dst) = *reinterpret_cast< const uint* >(&src);
  }
  static inline uint MaskAndShiftLeft(uint v, uint m, uint s) {
#if RSTL_PRIME1
    return (v << s) & (m << s);
#else
    return (v & m) << s;
#endif
  }

  static inline uint ShiftRightAndMask(uint v, uint m, uint s) { return (v >> s) & m; }

  static inline void SetColorUpdate(const bool update) { GXSetColorUpdate(update); }

  static inline void SetAlphaUpdate(const bool update) { GXSetAlphaUpdate(update); }

  static void SetTevSwapMode(GXTevStageID stage, GXTevSwapSel rasSel, GXTevSwapSel texSel);
  // Guessed name
  static void SetTevSwapModeTable(GXTevSwapSel table, GXTevColorChan red, GXTevColorChan green,
                                  GXTevColorChan blue, GXTevColorChan alpha);
#if RSTL_KYOTO_CGX_CORRUPTION
  // Guessed name
  static inline void SetDefaultTevSwapModeTable(GXTevSwapSel table, GXTevColorChan alpha) {
    const uchar flags = GX_CH_RED | (GX_CH_GREEN << 2) | (GX_CH_BLUE << 4) | (alpha << 6);
    uchar* tables = CGX_STATE.mTevSwapTables;
    uchar& cached = tables[table];
    if (flags != cached) {
      GXSetTevSwapModeTable(table, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, alpha);
      cached = flags;
    }
  }
#endif

  // Pass-through operations. Uncached setters must reach GX even when the tracked state agrees.
  static inline void AbortFrame() { GXAbortFrame(); }
  static inline void AdjustForOverscan(GXRenderModeObj* rmin, GXRenderModeObj* rmout, u16 hor,
                                       u16 ver) {
    GXAdjustForOverscan(rmin, rmout, hor, ver);
  }
  static inline void BeginUncached(GXPrimitive type, GXVtxFmt vtxfmt, u16 nverts) {
    GXBegin(type, vtxfmt, nverts);
  }
  static inline void ClearVtxDesc() { GXClearVtxDesc(); }
  static inline void Color1u32(u32 x) { GXColor1u32(x); }
  static inline void Color4u8(u8 x, u8 y, u8 z, u8 w) {
#ifdef TARGET_PC
    GXColor4u8(x, y, z, w);
#else
    GXWGFifo.u8 = x;
    GXWGFifo.u8 = y;
    GXWGFifo.u8 = z;
    GXWGFifo.u8 = w;
#endif
  }
  static inline void CopyDisp(void* dest, GXBool clear) { GXCopyDisp(dest, clear); }
  static inline void CopyTex(void* dest, GXBool clear) { GXCopyTex(dest, clear); }
  static inline void DisableBreakPt() { GXDisableBreakPt(); }
  static inline void DrawDone() { GXDrawDone(); }
  static inline void EnableBreakPt(void* breakPt) { GXEnableBreakPt(breakPt); }
  static inline void EndUncached() { GXEnd(); }
  static inline void Flush() { GXFlush(); }
  static inline void GetFifoPtrs(GXFifoObj* fifo, void** readPtr, void** writePtr) {
    GXGetFifoPtrs(fifo, readPtr, writePtr);
  }
  static inline void GetGPStatus(GXBool* overhi, GXBool* underlow, GXBool* readIdle,
                                 GXBool* cmdIdle, GXBool* brkpt) {
    GXGetGPStatus(overhi, underlow, readIdle, cmdIdle, brkpt);
  }
  static inline void GetProjectionv(f32* p) { GXGetProjectionv(p); }
  static inline u32 GetTexBufferSize(u16 width, u16 height, u32 format, GXBool mipmap, u8 max_lod) {
    return GXGetTexBufferSize(width, height, format, mipmap, max_lod);
  }
  static inline GXTexFmt GetTexObjFmt(const GXTexObj* obj) { return GXGetTexObjFmt(obj); }
  static inline GXFifoObj* Init(void* base, u32 size) { return GXInit(base, size); }
  static inline void InitFifoBase(GXFifoObj* fifo, void* base, u32 size) {
    GXInitFifoBase(fifo, base, size);
  }
  static inline void InitFifoLimits(GXFifoObj* fifo, u32 hiWaterMark, u32 loWaterMark) {
    GXInitFifoLimits(fifo, hiWaterMark, loWaterMark);
  }
  static inline void InitLightAttn(GXLightObj* lt_obj, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1,
                                   f32 k2) {
    GXInitLightAttn(lt_obj, a0, a1, a2, k0, k1, k2);
  }
  static inline void InitLightColor(GXLightObj* lt_obj, const GXColor& color) {
    GXInitLightColor(lt_obj, color);
  }
  static inline void InitLightDir(GXLightObj* lt_obj, f32 nx, f32 ny, f32 nz) {
    GXInitLightDir(lt_obj, nx, ny, nz);
  }
  static inline void InitLightPos(GXLightObj* lt_obj, f32 x, f32 y, f32 z) {
    GXInitLightPos(lt_obj, x, y, z);
  }
  static inline void InitLightSpot(GXLightObj* lt_obj, f32 cutoff, GXSpotFn spot_func) {
    GXInitLightSpot(lt_obj, cutoff, spot_func);
  }
  static inline void InitTexCacheRegion(GXTexRegion* region, GXBool is_32b_mipmap, u32 tmem_even,
                                        GXTexCacheSize size_even, u32 tmem_odd,
                                        GXTexCacheSize size_odd) {
    GXInitTexCacheRegion(region, is_32b_mipmap, tmem_even, size_even, tmem_odd, size_odd);
  }
  static inline void InitTexObjCI(GXTexObj* obj, const void* data, u16 width, u16 height,
                                  GXCITexFmt format, GXTexWrapMode wrapS, GXTexWrapMode wrapT,
                                  GXBool mipmap, u32 tlut) {
    GXInitTexObjCI(obj, data, width, height, format, wrapS, wrapT, mipmap, tlut);
  }
  static inline void InitTexObjData(GXTexObj* obj, const void* data) {
    GXInitTexObjData(obj, data);
  }
  static inline void InitTexObjLOD(GXTexObj* obj, GXTexFilter min_filt, GXTexFilter mag_filt,
                                   f32 min_lod, f32 max_lod, f32 lod_bias, GXBool bias_clamp,
                                   GXBool do_edge_lod, GXAnisotropy max_aniso) {
    GXInitTexObjLOD(obj, min_filt, mag_filt, min_lod, max_lod, lod_bias, bias_clamp, do_edge_lod,
                    max_aniso);
  }
  static inline void InitTexObjWrapMode(GXTexObj* obj, GXTexWrapMode s, GXTexWrapMode t) {
    GXInitTexObjWrapMode(obj, s, t);
  }
  static inline void InvalidateTexAll() { GXInvalidateTexAll(); }
  static inline void InvalidateTexRegion(const GXTexRegion* region) {
    GXInvalidateTexRegion(region);
  }
  static inline void InvalidateVtxCache() { GXInvalidateVtxCache(); }
  static inline void LoadNrmMtxImmUncached(const f32 mtx[3][4], u32 id) {
    GXLoadNrmMtxImm(mtx, id);
  }
  static inline void LoadPosMtxImmUncached(const f32 mtx[3][4], u32 id) {
    GXLoadPosMtxImm(mtx, id);
  }
  static inline void LoadPosMtxIndx(int mtx_indx, int id) { GXLoadPosMtxIndx(mtx_indx, id); }
  static inline void LoadTexObj(GXTexObj* obj, GXTexMapID id) { GXLoadTexObj(obj, id); }
  static inline void Normal3f32(f32 x, f32 y, f32 z) {
#ifdef TARGET_PC
    GXNormal3f32(x, y, z);
#else
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
#endif
  }
  static inline void Normal3s8(s8 x, s8 y, s8 z) {
#ifdef TARGET_PC
    GXNormal3s8(x, y, z);
#else
    GXWGFifo.s8 = x;
    GXWGFifo.s8 = y;
    GXWGFifo.s8 = z;
#endif
  }
  static inline void PixModeSync() { GXPixModeSync(); }
  static inline void Position1x16(const u16 x) { GXPosition1x16(x); }
  static inline void Position1x8(const u8 x) { GXPosition1x8(x); }
  static inline void Position2s16(s16 x, s16 y) { GXPosition2s16(x, y); }
  static inline void Position3f32(f32 x, f32 y, f32 z) {
#ifdef TARGET_PC
    GXPosition3f32(x, y, z);
#else
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
#endif
  }
  static inline void Position3s16(s16 x, s16 y, s16 z) {
#ifdef TARGET_PC
    GXPosition3s16(x, y, z);
#else
    GXWGFifo.s16 = x;
    GXWGFifo.s16 = y;
    GXWGFifo.s16 = z;
#endif
  }
  static inline u16 ReadDrawSync() { return GXReadDrawSync(); }
  static inline void SetAlphaCompareUncached(GXCompare comp0, u8 ref0, GXAlphaOp op,
                                             GXCompare comp1, u8 ref1) {
    GXSetAlphaCompare(comp0, ref0, op, comp1, ref1);
  }
  static inline void SetBlendModeUncached(GXBlendMode type, GXBlendFactor src_factor,
                                          GXBlendFactor dst_factor, GXLogicOp op) {
    GXSetBlendMode(type, src_factor, dst_factor, op);
  }
  static inline void SetCPUFifo(GXFifoObj* fifo) { GXSetCPUFifo(fifo); }
  static inline void SetChanCtrlUncached(GXChannelID chan, GXBool enable, GXColorSrc amb_src,
                                         GXColorSrc mat_src, u32 light_mask, GXDiffuseFn diff_fn,
                                         GXAttnFn attn_fn) {
    GXSetChanCtrl(chan, enable, amb_src, mat_src, light_mask, diff_fn, attn_fn);
  }
  static inline void SetClipMode(GXClipMode mode) { GXSetClipMode(mode); }
  static inline void SetCopyClear(GXColor clear_clr, u32 clear_z) {
    GXSetCopyClear(clear_clr, clear_z);
  }
  static inline void SetCopyFilter(GXBool aa, const u8 sample_pattern[12][2], GXBool vf,
                                   const u8 vfilter[7]) {
    GXSetCopyFilter(aa, sample_pattern, vf, vfilter);
  }
  static inline void SetCullMode(GXCullMode mode) { GXSetCullMode(mode); }
  static inline void SetCurrentMtx(u32 id) { GXSetCurrentMtx(id); }
  static inline void SetDispCopyDst(u16 wd, u16 ht) { GXSetDispCopyDst(wd, ht); }
  static inline void SetDispCopyGamma(GXGamma gamma) { GXSetDispCopyGamma(gamma); }
  static inline void SetDispCopySrc(u16 left, u16 top, u16 wd, u16 ht) {
    GXSetDispCopySrc(left, top, wd, ht);
  }
  static inline u32 SetDispCopyYScale(f32 vscale) { return GXSetDispCopyYScale(vscale); }
  static inline void SetDither(GXBool dither) { GXSetDither(dither); }
  static inline void SetDrawSync(u16 token) { GXSetDrawSync(token); }
  static inline GXDrawSyncCallback SetDrawSyncCallback(GXDrawSyncCallback cb) {
    return GXSetDrawSyncCallback(cb);
  }
  static inline void SetDstAlphaUncached(GXBool enable, u8 alpha) { GXSetDstAlpha(enable, alpha); }
  static inline void SetFogColor(const GXColor& color) { GXSetFogColor(color); }
  static inline void SetGPFifo(GXFifoObj* fifo) { GXSetGPFifo(fifo); }
  static inline void SetIndTexCoordScale(GXIndTexStageID ind_state, GXIndTexScale scale_s,
                                         GXIndTexScale scale_t) {
    GXSetIndTexCoordScale(ind_state, scale_s, scale_t);
  }
  static inline void SetIndTexOrder(GXIndTexStageID ind_stage, GXTexCoordID tex_coord,
                                    GXTexMapID tex_map) {
    GXSetIndTexOrder(ind_stage, tex_coord, tex_map);
  }
  static inline void SetLineWidthUncached(u8 width, GXTexOffset texOffsets) {
    GXSetLineWidth(width, texOffsets);
  }
  static inline void SetMisc(GXMiscToken token, u32 val) { GXSetMisc(token, val); }
  static inline void SetNumChansUncached(u8 nChans) { GXSetNumChans(nChans); }
  static inline void SetNumIndStagesUncached(u8 nIndStages) { GXSetNumIndStages(nIndStages); }
  static inline void SetNumTevStagesUncached(u8 nStages) { GXSetNumTevStages(nStages); }
  static inline void SetNumTexGensUncached(u8 nTexGens) { GXSetNumTexGens(nTexGens); }
  static inline void SetPixelFmt(GXPixelFmt pix_fmt, GXZFmt16 z_fmt) {
    GXSetPixelFmt(pix_fmt, z_fmt);
  }
  static inline void SetProjection(const f32 mtx[4][4], GXProjectionType type) {
    GXSetProjection(mtx, type);
  }
  static inline void SetScissor(u32 left, u32 top, u32 wd, u32 ht) {
    GXSetScissor(left, top, wd, ht);
  }
  static inline void SetTevAlphaInUncached(GXTevStageID stage, GXTevAlphaArg a, GXTevAlphaArg b,
                                           GXTevAlphaArg c, GXTevAlphaArg d) {
    GXSetTevAlphaIn(stage, a, b, c, d);
  }
  static inline void SetTevAlphaOpUncached(GXTevStageID stage, GXTevOp op, GXTevBias bias,
                                           GXTevScale scale, GXBool clamp, GXTevRegID out_reg) {
    GXSetTevAlphaOp(stage, op, bias, scale, clamp, out_reg);
  }
  static inline void SetTevColor(GXTevRegID id, const GXColor& color) { GXSetTevColor(id, color); }
  static inline void SetTevColorInUncached(GXTevStageID stage, GXTevColorArg a, GXTevColorArg b,
                                           GXTevColorArg c, GXTevColorArg d) {
    GXSetTevColorIn(stage, a, b, c, d);
  }
  static inline void SetTevColorOpUncached(GXTevStageID stage, GXTevOp op, GXTevBias bias,
                                           GXTevScale scale, GXBool clamp, GXTevRegID out_reg) {
    GXSetTevColorOp(stage, op, bias, scale, clamp, out_reg);
  }
  static inline void SetTevColorS10(GXTevRegID id, const GXColorS10& color) {
    GXSetTevColorS10(id, color);
  }
  static inline void SetTevDirectUncached(GXTevStageID tev_stage) { GXSetTevDirect(tev_stage); }
  static inline void SetTevIndirectUncached(GXTevStageID tev_stage, GXIndTexStageID ind_stage,
                                            GXIndTexFormat format, GXIndTexBiasSel bias_sel,
                                            GXIndTexMtxID matrix_sel, GXIndTexWrap wrap_s,
                                            GXIndTexWrap wrap_t, GXBool add_prev, GXBool ind_lod,
                                            GXIndTexAlphaSel alpha_sel) {
    GXSetTevIndirect(tev_stage, ind_stage, format, bias_sel, matrix_sel, wrap_s, wrap_t, add_prev,
                     ind_lod, alpha_sel);
  }
  static inline void SetTevOp(GXTevStageID id, GXTevMode mode) { GXSetTevOp(id, mode); }
  static inline void SetTevOrderUncached(GXTevStageID stage, GXTexCoordID coord, GXTexMapID map,
                                         GXChannelID color) {
    GXSetTevOrder(stage, coord, map, color);
  }
  static inline void SetTevSwapModeTableUncached(GXTevSwapSel table, GXTevColorChan red,
                                                 GXTevColorChan green, GXTevColorChan blue,
                                                 GXTevColorChan alpha) {
    GXSetTevSwapModeTable(table, red, green, blue, alpha);
  }
  static inline void SetTexCoordGenUncached(GXTexCoordID dst_coord, GXTexGenType func,
                                            GXTexGenSrc src_param, u32 mtx) {
    GXSetTexCoordGen(dst_coord, func, src_param, mtx);
  }
  static inline void SetTexCoordGen2(GXTexCoordID dst_coord, GXTexGenType func,
                                     GXTexGenSrc src_param, u32 mtx, GXBool normalize,
                                     u32 postmtx) {
    GXSetTexCoordGen2(dst_coord, func, src_param, mtx, normalize, postmtx);
  }
  static inline void SetTexCoordScaleManually(GXTexCoordID coord, GXBool enable, u16 ss, u16 ts) {
    GXSetTexCoordScaleManually(coord, enable, ss, ts);
  }
  static inline void SetTexCopyDst(u16 wd, u16 ht, GXTexFmt fmt, GXBool mipmap) {
    GXSetTexCopyDst(wd, ht, fmt, mipmap);
  }
  static inline void SetTexCopySrc(u16 left, u16 top, u16 wd, u16 ht) {
    GXSetTexCopySrc(left, top, wd, ht);
  }
  static inline GXTexRegionCallback SetTexRegionCallback(GXTexRegionCallback callback) {
    return GXSetTexRegionCallback(callback);
  }
  static inline void SetViewport(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz) {
    GXSetViewport(left, top, wd, ht, nearz, farz);
  }
  static inline void SetVtxDescUncached(GXAttr attr, GXAttrType type) { GXSetVtxDesc(attr, type); }
  static inline void SetZCompLoc(GXBool before_tex) { GXSetZCompLoc(before_tex); }
  static inline void SetZModeUncached(GXBool compare_enable, GXCompare func, GXBool update_enable) {
    GXSetZMode(compare_enable, func, update_enable);
  }
  static inline void SetZTexture(GXZTexOp op, GXTexFmt fmt, u32 bias) {
    GXSetZTexture(op, fmt, bias);
  }
  static inline void TexCoord1s16(s16 x) { GXTexCoord1s16(x); }
  static inline void TexCoord2f32(f32 x, f32 y) {
#ifdef TARGET_PC
    GXTexCoord2f32(x, y);
#else
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
#endif
  }
  static inline void TexCoord2u16(u16 s, u16 t) {
#ifdef TARGET_PC
    GXTexCoord2u16(s, t);
#else
    GXWGFifo.u16 = s;
    GXWGFifo.u16 = t;
#endif
  }
  static inline void TexCoord2u8(u8 x, u8 y) {
#ifdef TARGET_PC
    GXTexCoord2u8(x, y);
#else
    GXWGFifo.u8 = x;
    GXWGFifo.u8 = y;
#endif
  }

#if !defined(TARGET_PC)
  static inline void ClearGPMetric() { GXClearGPMetric(); }
  static inline void ClearVCacheMetric() { GXClearVCacheMetric(); }
  static inline void MatrixIndex1u8(u8 x) { GXMatrixIndex1u8(x); }
  static inline void PeekARGB(u16 x, u16 y, u32* color) { GXPeekARGB(x, y, color); }
  static inline void ReadGPMetric(u32* count0, u32* count1) { GXReadGPMetric(count0, count1); }
  static inline void ReadVCacheMetric(u32* check, u32* miss, u32* stall) {
    GXReadVCacheMetric(check, miss, stall);
  }
  static inline void RestoreWriteGatherPipe() { GXRestoreWriteGatherPipe(); }
  static inline GXBreakPtCallback SetBreakPtCallback(GXBreakPtCallback cb) {
    return GXSetBreakPtCallback(cb);
  }
  static inline void SetGPMetric(GXPerf0 perf0, GXPerf1 perf1) { GXSetGPMetric(perf0, perf1); }
  static inline void SetVCacheMetric(GXVCachePerf attr) { GXSetVCacheMetric(attr); }
#endif

#if defined(TARGET_PC)
  static inline void DestroyCopyTex(void* dest) { GXDestroyCopyTex(dest); }
  static inline void DestroyTexObj(GXTexObj* obj) { GXDestroyTexObj(obj); }
  static inline void DestroyTlutObj(GXTlutObj* obj) { GXDestroyTlutObj(obj); }
  static inline void InitTlutObjData(GXTlutObj* obj, const void* data) {
    GXInitTlutObjData(obj, data);
  }
#endif

#if !defined(TARGET_PC)
  static inline struct OSThread* GetCurrentGXThread() { return GXGetCurrentGXThread(); }
  static inline u32 GetOverflowCount() { return GXGetOverflowCount(); }
#endif

#if RSTL_KYOTO_FIFO_COPY && !defined(TARGET_PC)
  static inline BOOL GetGPFifo(GXFifoObj* fifo) { return GXGetGPFifo(fifo); }
#else
  static inline GXFifoObj* GetGPFifo() { return GXGetGPFifo(); }
#endif

#if !defined(TARGET_PC) && SDK_VERSION <= SDK_VERSION_DOLPHIN_2003_02
  static inline void InitTexObj(GXTexObj* obj, const void* data, u16 width, u16 height, u32 format,
                                GXTexWrapMode wrapS, GXTexWrapMode wrapT, GXBool mipmap) {
    GXInitTexObj(obj, data, width, height, format, wrapS, wrapT, mipmap);
  }
#else
  static inline void InitTexObj(GXTexObj* obj, const void* data, u16 width, u16 height,
                                GXTexFmt format, GXTexWrapMode wrapS, GXTexWrapMode wrapT,
                                GXBool mipmap) {
    GXInitTexObj(obj, data, width, height, format, wrapS, wrapT, mipmap);
  }
#endif
#if !defined(TARGET_PC) && SDK_VERSION <= SDK_VERSION_DOLPHIN_2003_02
  static inline void InitTlutObj(GXTlutObj* obj, void* data, GXTlutFmt format, u16 entries) {
    GXInitTlutObj(obj, data, format, entries);
  }
#else
  static inline void InitTlutObj(GXTlutObj* obj, const void* data, GXTlutFmt format, u16 entries) {
    GXInitTlutObj(obj, data, format, entries);
  }
#endif
#if defined(TARGET_PC) || SDK_VERSION <= SDK_VERSION_DOLPHIN_2003_02
  static inline void LoadLightObjImm(GXLightObj* lt_obj, GXLightID light) {
    GXLoadLightObjImm(lt_obj, light);
  }
#else
  static inline void LoadLightObjImm(const GXLightObj* lt_obj, GXLightID light) {
    GXLoadLightObjImm(lt_obj, light);
  }
#endif
#if !defined(TARGET_PC) && SDK_VERSION <= SDK_VERSION_DOLPHIN_2003_02
  static inline void LoadTlut(const GXTlutObj* obj, GXTlut idx) { GXLoadTlut(obj, idx); }
#else
  static inline void LoadTlut(const GXTlutObj* obj, u32 idx) { GXLoadTlut(obj, idx); }
#endif
#if defined(TARGET_PC)
  static inline void SetIndTexMtx(const GXIndTexMtxID mtx_sel, const f32 offset[2][3], const s8 scale_exp) {
    GXSetIndTexMtx(mtx_sel, offset, scale_exp);
  }
#elif SDK_VERSION <= SDK_VERSION_DOLPHIN_2003_02
  static inline void SetIndTexMtx(GXIndTexMtxID mtx_sel, f32 offset[2][3], s8 scale_exp) {
    GXSetIndTexMtx(mtx_sel, offset, scale_exp);
  }
#else
  static inline void SetIndTexMtx(GXIndTexMtxID mtx_sel, const f32 offset[2][3], s8 scale_exp) {
    GXSetIndTexMtx(mtx_sel, offset, scale_exp);
  }
#endif

#if defined(TARGET_PC) || SDK_VERSION <= SDK_VERSION_DOLPHIN_2003_02
  static inline void SetTexCoordBias(GXTexCoordID coord, GXBool s_enable, GXBool t_enable) {
    GXSetTexCoordBias(coord, s_enable, t_enable);
  }
#endif

  // These streams write directly to the write-gather pipe on console.
  static inline void Position3f32Fifo(const volatile f32& x, f32 y, f32 z) {
#ifdef TARGET_PC
    Position3f32(x, y, z);
#else
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
#endif
  }
  static inline void PositionXZ(const f32* position) {
#ifdef TARGET_PC
    Position3f32(position[0], 0.f, position[1]);
#else
    GXWGFifo.f32 = position[0];
    GXWGFifo.f32 = 0.f;
    GXWGFifo.f32 = position[1];
#endif
  }
  // Guessed name.
  static inline void TexCoord2f32(const f32* texCoord) {
#ifdef TARGET_PC
    TexCoord2f32(texCoord[0], texCoord[1]);
#else
    GXWGFifo.f32 = texCoord[0];
    GXWGFifo.f32 = texCoord[1];
#endif
  }
  static inline void TexCoord2f32Fifo(f32 s, f32 t) {
#ifdef TARGET_PC
    TexCoord2f32(s, t);
#else
    WriteFifo(s);
    WriteFifo(t);
#endif
  }

private:
#ifndef TARGET_PC
  static inline void WriteFifo(f32 value) {
    *reinterpret_cast< volatile f32* >(GXFIFO_ADDR) = value;
  }
#endif

  static void FlushChanCtrl(GXChannelID chan, ushort flags);

  static void update_fog(uint flags);
  static RSTL_PRIME1_INLINE void apply_fog();

#if RSTL_CGX_STATE_POINTER
  static SGXState* gpGXState;
#else
  static SGXState sGXState;
#endif
};

inline void CGX::LoadNrmMtxIndx3x3(int index, int slot) {
  GXLoadNrmMtxIndx3x3(index, slot);
}

#if !RSTL_KYOTO_CGX_CORRUPTION
inline void CGX::SetVtxAttrFmt(GXVtxFmt fmt, GXAttr attr, GXCompCnt count,
                                GXCompType type, uchar frac) {
  GXSetVtxAttrFmt(fmt, attr, count, type, frac);
}

inline void CGX::LoadNrmMtxImm(const float mtx[][4], unsigned long id) {
  GXLoadNrmMtxImm(const_cast< MtxPtr >(mtx), id);
}

inline void CGX::LoadPosMtxImm(const float mtx[][4], unsigned long id) {
  GXLoadPosMtxImm(const_cast< MtxPtr >(mtx), id);
}

inline void CGX::SetTevSwapMode(GXTevStageID stage, GXTevSwapSel rasSel, GXTevSwapSel texSel) {
  GXSetTevSwapMode(stage, rasSel, texSel);
}
#endif

#if RSTL_PRIME1
inline CGX::STevState::STevState()
: mColorInArgs(0)
, mAlphaInArgs(0)
, mColorOps(0)
, mAlphaOps(0)
, mIndFlags(0)
, mTevOrderFlags(UINT_MAX)
, mKColorSel(UCHAR_MAX)
, mKAlphaSel(UCHAR_MAX) {}

inline CGX::STexState::STexState() : mCoordGen(0) {}
#endif

NESTED_CHECK_SIZEOF(CGX, SGXState, RSTL_KYOTO_CGX_CORRUPTION ? 0x5d8 : RSTL_PRIME1 ? 0x260 : 0x264)

#endif // _CGX
