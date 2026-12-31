#include "Kyoto/Graphics/CGraphics.hpp"
#include "rstl/macros.hpp"

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Alloc/LockedCache.hpp"
#if RSTL_PRIME1
#include "Kyoto/Animation/CSkinnedModel.hpp"
#endif
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/Basics/COsContext.hpp"
#include "Kyoto/Basics/CStopwatch.hpp"
#include "Kyoto/Basics/RAssertDolphin.hpp"
#include "Kyoto/CFrameDelayedKiller.hpp"
#include "Kyoto/Graphics/CGX.hpp"
#include "Kyoto/Graphics/CTexture.hpp"
#include "Kyoto/Graphics/CGraphicsSys.hpp"
#include "Kyoto/Graphics/DolphinGPUMemory.hpp"
#include "Kyoto/Math/CRelAngle.hpp"
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
#include "Kyoto/CSignal0.hpp"
#include "Kyoto/Basics/CInterruptGuard.hpp"
#include "rstl/optional_object.hpp"
#endif
#include "Kyoto/Platform.h"
#include "rstl/RstlVersions.h"
#include "rstl/math.hpp"

#include "dolphin/gx.h"
#include "dolphin/types.h"
#include "dolphin/vi.h"

#include "string.h"

#if IS_TARGET_PC
#include "Metaforce/Display.hpp"
#endif

#if !RSTL_PRIME1
static bool sGXAborted;
#endif

bool CGraphicsSys::mGraphicsInitialized;
#if !RSTL_KYOTO_GRAPHICS_CORRUPTION
static CStopwatch sFPSTimer;
#endif
#if RSTL_PRIME1
bool sIs50Hz = RSTL_VERSION == RSTL_GM8P_00;
#endif
#if RSTL_KYOTO_GRAPHICS_ARENA
#if RSTL_PRIME1
static uchar* sGraphicsArena;
static int sTotalSize;
static uint sAlloced;
static void* sSpareFrameBuffer;
static int sSpareFrameBufferSize;
#elif !RSTL_KYOTO_GRAPHICS_CORRUPTION
static int sSpareFrameBufferSize;
static void* sSpareFrameBuffer;
#endif
#else
ATTRIBUTE_ALIGN_DECL(32, static uchar sSpareFrameBuffer[640 * 448]);
#endif

// clang-format off
CTevCombiners::CTevPass CGraphics::kEnvModulateConstColor(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_RasterColor,
    CTevCombiners::kCS_RegisterC0,
    CTevCombiners::kCS_Zero
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_RasterAlpha,
    CTevCombiners::kAS_RegisterA0,
    CTevCombiners::kAS_Zero
  )
);
CTevCombiners::CTevPass CGraphics::kEnvConstColor(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_RegisterC0
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_RegisterA0
  )
);
CTevCombiners::CTevPass CGraphics::kEnvModulate(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_RasterColor,
    CTevCombiners::kCS_TextureColor,
    CTevCombiners::kCS_Zero
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_RasterAlpha,
    CTevCombiners::kAS_TextureAlpha,
    CTevCombiners::kAS_Zero
  )
);
CTevCombiners::CTevPass CGraphics::kEnvDecal(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_RasterColor,
    CTevCombiners::kCS_TextureColor,
    CTevCombiners::kCS_TextureAlpha,
    CTevCombiners::kCS_Zero
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_RasterAlpha
  )
);
CTevCombiners::CTevPass CGraphics::kEnvBlend(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_RasterColor,
    CTevCombiners::kCS_One,
    CTevCombiners::kCS_TextureColor,
    CTevCombiners::kCS_Zero
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_TextureAlpha,
    CTevCombiners::kAS_RasterAlpha,
    CTevCombiners::kAS_Zero
  )
);
CTevCombiners::CTevPass CGraphics::kEnvReplace(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_TextureColor
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_TextureAlpha
  )
);
static CTevCombiners::CTevPass kEnvBlendCTandCConCF(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_RegisterC0,
    CTevCombiners::kCS_TextureColor,
    CTevCombiners::kCS_RasterColor,
    CTevCombiners::kCS_Zero
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_RasterAlpha
  )
);
CTevCombiners::CTevPass CGraphics::kEnvModulateAlpha(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_RasterColor
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_TextureAlpha,
    CTevCombiners::kAS_RasterAlpha,
    CTevCombiners::kAS_Zero
  )
);
CTevCombiners::CTevPass CGraphics::kEnvModulateColor(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_TextureColor,
    CTevCombiners::kCS_RasterColor,
    CTevCombiners::kCS_Zero
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Konst,
    CTevCombiners::kAS_RasterAlpha,
    CTevCombiners::kAS_Zero
  )
);
CTevCombiners::CTevPass CGraphics::kEnvModulateColorByAlpha(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_PreviousColor,
    CTevCombiners::kCS_PreviousAlpha,
    CTevCombiners::kCS_Zero
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_PreviousAlpha
  )
);
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
// Guessed name
CTevCombiners::CTevPass CGraphics::kEnvAddPrevious(
  CTevCombiners::ColorPass(
    CTevCombiners::kCS_Zero,
    CTevCombiners::kCS_PreviousColor,
    CTevCombiners::kCS_One,
    CTevCombiners::kCS_TextureColor
  ),
  CTevCombiners::AlphaPass(
    CTevCombiners::kAS_PreviousAlpha,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_Zero,
    CTevCombiners::kAS_TextureAlpha
  )
);
#endif
// clang-format on

#if !RSTL_KYOTO_GRAPHICS_CORRUPTION
CGraphics::CRenderState CGraphics::sRenderState;
#endif
struct SVtxDescr {
  Vec mPosition;
  Vec mNormal;
  STextureCoordinate mTexCoord0;
  STextureCoordinate mTexCoord1;
  uint mColor;
  ushort mTextureUsed;
  uchar mStreamFlags;
};

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
static CStopwatch sFPSTimer;
static int sSpareFrameBufferSize;
static void* sSpareFrameBuffer;
#endif
VecPtr CGraphics::vtxBuffer;
VecPtr CGraphics::nrmBuffer;
STextureCoordinate* CGraphics::txtBuffer0;
STextureCoordinate* CGraphics::txtBuffer1;
uint* CGraphics::clrBuffer;
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
static SVtxDescr vtxDescr;
static rstl::optional_object< CGraphics::SDrawSyncState > sDrawSyncState;
static TSignal0 sDrawDoneSignal;
#if RSTL_RETAIL_CORRUPTION
static CGraphics::SAlphaContextState sAlphaContexts[NGraphics::kABT_Count];
#else
static CGraphics::SAlphaContextState sAlphaContexts[3];
#endif
CGraphics::CRenderState CGraphics::sRenderState;
#endif

bool CGraphics::mJustReset;
ERglCullMode CGraphics::mCullMode;
#if !RSTL_KYOTO_GRAPHICS_CORRUPTION
int CGraphics::mNumLightsActive;
#endif
float CGraphics::mDepthNear;
VecPtr CGraphics::mpVtxBuffer;
VecPtr CGraphics::mpNrmBuffer;
STextureCoordinate* CGraphics::mpTxtBuffer0;
STextureCoordinate* CGraphics::mpTxtBuffer1;
uint* CGraphics::mpClrBuffer;

#if !RSTL_KYOTO_GRAPHICS_CORRUPTION
// Guessed name inherited from Prime; these unused fields are not yet identified.
struct CGXLightParams {
  int x0_;
  int x4_;
  int x8_;
  int xc_;
  int x10_;

  CGXLightParams() : x0_(4), x4_(0), x8_(0), xc_(2), x10_(2) {}
};
CGXLightParams mLightParams[8];
#endif

#if !RSTL_KYOTO_GRAPHICS_CORRUPTION
SVtxDescr vtxDescr;
#endif

CVector3f CGraphics::kDefaultPositionVector(0.f, 0.f, 0.f);
CVector3f CGraphics::kDefaultDirectionVector(0.f, 1.f, 0.f);
CGraphics::CProjectionState CGraphics::mProj(true, -1.f, 1.f, 1.f, -1.f, 1.f, 100.f);
CTransform4f CGraphics::mViewMatrix = CTransform4f::Identity();
CTransform4f CGraphics::mModelMatrix = CTransform4f::Identity();
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
CColor CGraphics::mClearColor = CColor::Blue();
#else
CColor CGraphics::mClearColor = CColor::Black();
#endif
#if RSTL_PRIME1
CVector3f CGraphics::mViewPoint(0.f, 0.f, 0.f);
#endif

GXLightObj CGraphics::mLightObj[8];
GXTexRegion CGraphics::mTexRegions[GX_MAX_TEXMAP];
GXTexRegion CGraphics::mTexRegionsCI[GX_MAX_TEXMAP / 2];
#if !defined(TARGET_PC)
GXRenderModeObj CGraphics::mRenderModeObj;
#endif
Mtx CGraphics::mGXViewPointMatrix;
#if RSTL_PRIME1
Mtx CGraphics::mGXModelMatrix;
#endif

Mtx CGraphics::mGxModelView;
#if !RSTL_PRIME1
Mtx CGraphics::mGxModelViewInvXpose;
#endif

Mtx CGraphics::mCameraMtx;

int CGraphics::mNumPrimitives;
int CGraphics::mFrameCounter;
float CGraphics::mFramesPerSecond;
float CGraphics::mLastFramesPerSecond;
#if !RSTL_PRIME1
static float sFrameWaitFraction;
static float sPreviousFrameWaitFraction;
#endif

int CGraphics::mNumBreakpointsWaiting;
int CGraphics::mFlippingState;
bool CGraphics::mLastFrameUsedAbove;
bool CGraphics::mInterruptLastFrameUsedAbove;
uchar CGraphics::mLightActive;
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
uchar CGraphics::mAlphaLightMask;
int CGraphics::mLightingMode;
CColor CGraphics::mLightingColor = CColor::Black();
#else
uchar CGraphics::mLightsWereOn;
#endif
void* CGraphics::mpFrameBuf1;
void* CGraphics::mpFrameBuf2;
void* CGraphics::mpCurrenFrameBuf;
int CGraphics::mSpareBufferSize;
void* CGraphics::mpSpareBuffer;
int CGraphics::mSpareBufferTexCacheSize;
GXTexRegionCallback CGraphics::mGXDefaultTexRegionCallback;
void* CGraphics::mpFifo;
#if !RSTL_PRIME1
uint CGraphics::mFifoSize = 0;
#if RSTL_VERSION != RSTL_G2MP
bool CGraphics::sIs50Hz;
#endif
#endif

GXFifoObj* CGraphics::mpFifoObj;
#if RSTL_PRIME1
#if RSTL_VERSION >= RSTL_GM8J_00
uint CGraphics::mFifoSize = 0;
#endif
#endif

uint CGraphics::mRenderTimings;
float CGraphics::mSecondsMod900;
CTimeProvider* CGraphics::mpExternalTimeProvider;
int CGraphics::mScreenStretch;
int CGraphics::mScreenPositionX;
int CGraphics::mScreenPositionY;
#if !RSTL_PRIME1
#if RSTL_KYOTO_GRAPHICS_STREAM_VERTEX_DELAY
static bool sUseStreamVertexDelay;
#endif
static int sTotalSize;
static int sAlloced;
static uchar* sGraphicsArena;
#endif

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
CViewport CGraphics::mViewport = {0, 0, 640, 448, 320.f, 224.f};
#else
CViewport CGraphics::mViewport = {0, 0, 640, 480, 320.f, 240.f};
#endif
ELightType CGraphics::mLightTypes[8] = {
    kLT_Directional, kLT_Directional, kLT_Directional, kLT_Directional,
    kLT_Directional, kLT_Directional, kLT_Directional, kLT_Directional,
};

const CTevCombiners::CTevPass& CGraphics::kEnvPassthru = CTevCombiners::kEnvPassthru;
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
int CGraphics::mCurrentAlphaContext = 1;
#endif
bool CGraphics::mIsBeginSceneClearFb = true;
ERglEnum CGraphics::mDepthFunc = kE_LEqual;
ERglPrimitive CGraphics::mCurrentPrimitive = kP_Points;
float CGraphics::mDepthFar = 1.f;
u32 CGraphics::mClearDepthValue = GX_MAX_Z24;
#if RSTL_PRIME1
#if RSTL_VERSION >= RSTL_GM8E_02
float CGraphics::mPixelAspectRatio = 1.f;
#endif
#else
#if RSTL_VERSION == RSTL_G2MP
bool CGraphics::sIs50Hz = true;
#endif
float CGraphics::mPixelAspectRatio = 1.f;
bool CGraphics::mUseNormalMatrix = true;
#endif

bool CGraphics::mIsGXModelMatrixIdentity = true;
bool CGraphics::mFirstFrame = true;
bool CGraphics::mUseVideoFilter = true;
float CGraphics::mBrightness = 1.f;
bool CGraphics::sIsPAL; // Guessed name; PAL TV format.

const GXTexMapID CGraphics::kSpareBufferTexMapID = GX_TEXMAP7;

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
// Guessed name
static void DispatchDrawSyncCallbacks(u16) { sDrawDoneSignal.Emit(); }
#endif

#if RSTL_VERSION >= RSTL_GM8J_00
void CGraphics::InitGraphicsFifo(GXFifoObj* obj, void* fifo, uint fifoSize) {
  GXFifoObj fifoObj;
  CGX::InitFifoBase(&fifoObj, fifo, fifoSize);
  CGX::SetCPUFifo(&fifoObj);
  CGX::SetGPFifo(&fifoObj);
#if RSTL_KYOTO_GRAPHICS_FIFO_REBASE
  CGX::InitFifoBase(obj, fifo, fifoSize);
#endif
  CGX::InitFifoLimits(obj, fifoSize - 0x4000, fifoSize - 0x10000);
  CGX::SetCPUFifo(obj);
  CGX::SetGPFifo(obj);
}
#endif

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
// Guessed name.
static void SetProgressiveFilter(GXRenderModeObj& mode) {
  const u8 filter[7] = {4, 4, 16, 16, 16, 4, 4};
  memcpy(mode.vfilter, filter, sizeof(filter));
}
#endif

#if RSTL_KYOTO_GRAPHICS_ARENA
static RSTL_PRIME1_INLINE void InitializeGraphicsArena(void* base, int size) {
  sGraphicsArena = static_cast< uchar* >(base);
  sTotalSize = size;
  sAlloced = 0;
}

static void* AllocateGraphicsArena(int size) {
  RS_VERIFY_THROW_DIRECT(570, size == OSRoundUp32B( size ), false, "size is not 32B aligned");
  RS_VERIFY_THROW_DIRECT(571, size + sAlloced <= sTotalSize, false,
                         CBasics::Stringize("too much graphics zone memory alloced - total: %d, "
                                            "size: %d, alloced: %d",
                                            sTotalSize, size, sAlloced));
  void* ret = sGraphicsArena + sAlloced;
  sAlloced += size;
  return ret;
}

static RSTL_PRIME1_INLINE void ResetGraphicsArena() { sAlloced = 0; }

static inline void SetGraphicsBuffer(void* buffer, int size) {
#if RSTL_PRIME1
  CSkinnedModel::SetSkinningBuffer(buffer, size);
#else
  GPUMemory::SetBuffer(buffer, size);
#endif
}
#endif

#if !RSTL_PRIME1
bool CGraphics::Startup(const COsContext& osContext IF_NOT_TARGET_PC(, bool progressive)) {
  IF_TARGET_PC(bool progressive = true);
#if RSTL_KYOTO_DEBUG_BUILD
  OSReport("Initializing Graphics System\n");
#endif
  InitializeGraphicsArena(osContext.GetArenaBlock(), osContext.GetArenaBlockSize());
  VIInit();
  VISetBlack(TRUE);
  ConfigureVideoMode(true, progressive);

  CGX::ResetGXStates();
  InitGraphicsVariables();
  ConfigureFrameBuffer();
#if RSTL_RETAIL_CORRUPTION
  AlphaSetCurrentAlphaBufferType(NGraphics::kABT_1);
#elif RSTL_KYOTO_GRAPHICS_CORRUPTION
  SelectAlphaContext(1);
#endif
  for (int i = 0; i < ARRAY_SIZE(mTexRegions); ++i) {
    CGX::InitTexCacheRegion(&mTexRegions[i], false, 0x8000 * i, GX_TEXCACHE_32K, 0x80000 + 0x8000 * i,
                         GX_TEXCACHE_32K);
  }
  for (int i = 0; i < ARRAY_SIZE(mTexRegionsCI); ++i) {
    CGX::InitTexCacheRegion(&mTexRegionsCI[i], false, (8 + 2 * i) << 15, GX_TEXCACHE_32K,
                         (9 + 2 * i) << 15, GX_TEXCACHE_32K);
  }
  mGXDefaultTexRegionCallback = CGX::SetTexRegionCallback(TexRegionCallback);
  mSpareBufferSize = sSpareFrameBufferSize;
  mpSpareBuffer = sSpareFrameBuffer;

  mSpareBufferTexCacheSize = 0x10000;
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  const SDrawSyncState syncState;
  CGX::DrawDone();
  CGX::SetDrawSync(1);
  sDrawSyncState = syncState;
  CGX::SetDrawSyncCallback(DispatchDrawSyncCallbacks);
#endif
  return true;
}
#endif

#if RSTL_KYOTO_ECHOES_JAPAN
extern const uint kJapanGraphicsReduction; // Guessed name.
#endif

#if RSTL_KYOTO_GRAPHICS_ARENA
#if !RSTL_PRIME1 && !RSTL_KYOTO_GRAPHICS_CORRUPTION && RSTL_VERSION != RSTL_G2MP
// Guessed name.
static void SetProgressiveFilter(GXRenderModeObj& mode) {
  const u8 filter[7] = {4, 4, 16, 16, 16, 4, 4};
  memcpy(mode.vfilter, filter, sizeof(filter));
}
#endif

void CGraphics::ConfigureVideoMode(bool initial, TVideoModeFlag progressive) {
  IF_TARGET_PC(auto& mRenderModeObj = metaforce::GetRenderMode());
  if (!initial) {
    CFrameDelayedKiller::StallAndFlushAllAllocations();
  }
#if RSTL_KYOTO_PAL_VIDEO
  bool is60Hz = true;
  GXRenderModeObj* mode = nullptr;
  switch (VIGetTvFormat()) {
#if RSTL_PRIME1
  case VI_NTSC:
  case VI_MPAL:
    *static_cast< int* >(nullptr) = 0;
    break;
#else
  case VI_MPAL:
    rs_reallyfatal_printf("MPAL TV Format not compatible with PAL build");
    break;
  case VI_NTSC:
    rs_reallyfatal_printf("NTSC TV Format not compatible with PAL build");
    break;
#endif
  case VI_PAL:
  case VI_EURGB60:
#if RSTL_PRIME1
    if (progressive) {
      mode = &GXEurgb60Hz480IntDf;
    } else {
      mode = &GXPal528IntDf;
      is60Hz = false;
    }
#else
    if (!progressive) {
      is60Hz = false;
      mode = &GXPal528IntDf;
    } else {
      mode = &GXEurgb60Hz480IntDf;
    }
#endif
    break;
  }
  CGX::AdjustForOverscan(mode, &mRenderModeObj, 0, is60Hz ? 16 : 0);
  mPixelAspectRatio = is60Hz ? 1.f : 1.1785715f;
  sIs50Hz = !is60Hz;
  const u16 width = mRenderModeObj.viWidth + 20;
  mRenderModeObj.viWidth = width;
  mRenderModeObj.viXOrigin -= 10;
#else
  GXRenderModeObj* mode = nullptr;
#if IS_TARGET_PC
  mode = metaforce::GetGXNtsc480IntDf();
#else
  switch (VIGetTvFormat()) {
  case VI_MPAL:
    if (!progressive) {
      mode = &GXMpal480IntDf;
    } else {
      mode = &GXNtsc480Prog;
    }
    break;
  case VI_NTSC:
    if (!progressive) {
      mode = &GXNtsc480IntDf;
    } else {
      mode = &GXNtsc480Prog;
    }
    break;
  case VI_PAL:
  case VI_EURGB60:
    rs_reallyfatal_printf("PAL TV Format not compatible with NTSC build");
    break;
  }
#endif
  CGX::AdjustForOverscan(mode, &mRenderModeObj, 0, 16);
#if !RSTL_KYOTO_GRAPHICS_CORRUPTION
  mPixelAspectRatio = 1.f;
#endif
  sIs50Hz = false;
  mRenderModeObj.viWidth += 20;
  mRenderModeObj.viXOrigin -= 10;
  if (progressive) {
    SetProgressiveFilter(mRenderModeObj);
  }
#endif
  mpFrameBuf1 = nullptr;
  mpFrameBuf2 = nullptr;
  mpFifo = nullptr;
  sSpareFrameBuffer = nullptr;
  SetGraphicsBuffer(nullptr, 0);
  ResetGraphicsArena();
  int frameBufferSize = ((mRenderModeObj.fbWidth + 15) & 0xfff0) * mRenderModeObj.xfbHeight * 2;
  mpFrameBuf1 = AllocateGraphicsArena(frameBufferSize);
  mpFrameBuf2 = AllocateGraphicsArena(frameBufferSize);
#if RSTL_PRIME1
  sSpareFrameBufferSize = is60Hz ? 0x46000 : 0x52800;
  uint fifoSize = is60Hz ? 0x60000 : 0x3d800;
  int skinningSize = is60Hz ? 0x80000 : 0x64000;
  mpFifo = AllocateGraphicsArena(fifoSize);
  sSpareFrameBuffer = AllocateGraphicsArena(sSpareFrameBufferSize);
  SetGraphicsBuffer(AllocateGraphicsArena(skinningSize), skinningSize);
#elif RSTL_VERSION == RSTL_G2MP
  sSpareFrameBufferSize = is60Hz ? 0x46000 : 0x52800;
  mFifoSize = is60Hz ? 0x60000 : 0x3D800;
  const int gpuBufferSize = is60Hz ? 0x40000 : 0x24000;
  mpFifo = AllocateGraphicsArena(mFifoSize);
  sSpareFrameBuffer = AllocateGraphicsArena(sSpareFrameBufferSize);
  SetGraphicsBuffer(AllocateGraphicsArena(gpuBufferSize), gpuBufferSize);
#else
  sSpareFrameBufferSize = 0x46000;
  mFifoSize = 0x60000;
#if RSTL_KYOTO_ECHOES_JAPAN
  mFifoSize -= kJapanGraphicsReduction;
#endif
  mpFifo = AllocateGraphicsArena(mFifoSize);
  sSpareFrameBuffer = AllocateGraphicsArena(sSpareFrameBufferSize);
  SetGraphicsBuffer(AllocateGraphicsArena(0x40000), 0x40000);
#endif
  mSpareBufferSize = sSpareFrameBufferSize;
  mpSpareBuffer = sSpareFrameBuffer;
  if (!initial) {
    mRenderModeObj.viWidth += mScreenStretch * 2;
    mRenderModeObj.viXOrigin += mScreenPositionX - mScreenStretch;
    mRenderModeObj.viYOrigin += mScreenPositionY;
#if RSTL_PRIME1
    VIWaitForRetrace();
    VIWaitForRetrace();
#endif
  }
#if !RSTL_PRIME1
  if (!initial) {
    VIWaitForRetrace();
    VIWaitForRetrace();
  }
#endif
  VIConfigure(&mRenderModeObj);
  VIFlush();
#if RSTL_PRIME1
  if (initial) {
    mpFifoObj = CGX::Init(mpFifo, fifoSize);
  }
  GXFifoObj fifoObj;
  CGX::InitFifoBase(&fifoObj, mpFifo, fifoSize);
  CGX::SetCPUFifo(&fifoObj);
  CGX::SetGPFifo(&fifoObj);
  CGX::InitFifoBase(mpFifoObj, mpFifo, fifoSize);
  CGX::InitFifoLimits(mpFifoObj, fifoSize - 0x4000, fifoSize - 0x10000);
  CGX::SetCPUFifo(mpFifoObj);
  CGX::SetGPFifo(mpFifoObj);
#else
  if (initial) {
    mpFifoObj = CGX::Init(mpFifo, mFifoSize);
  }
  InitGraphicsFifo(mpFifoObj, mpFifo, mFifoSize);
#endif
  CGX::SetCopyFilter(mRenderModeObj.aa, mRenderModeObj.sample_pattern, GX_TRUE,
                  mRenderModeObj.vfilter);
}
#endif

#if RSTL_PRIME1
#if RSTL_KYOTO_GRAPHICS_ARENA
bool CGraphics::Startup(const COsContext& osContext, bool progressive) {
  sGraphicsArena = static_cast< uchar* >(osContext.GetArenaBlock());
  sTotalSize = osContext.GetArenaBlockSize();
  sAlloced = 0;
  VIInit();
  VISetBlack(TRUE);
  ConfigureVideoMode(true, progressive);
  CGX::SetMisc(GX_MT_XF_FLUSH, 8);
  CGX::SetDither(GX_FALSE);
#else
bool CGraphics::Startup(const COsContext& osContext, uint fifoSize, void* fifoBase) {
  mpFifo = fifoBase;
  mpFifoObj = CGX::Init(fifoBase, fifoSize);
#if RSTL_VERSION >= RSTL_GM8J_00
  mFifoSize = fifoSize;
  InitGraphicsFifo(mpFifoObj, mpFifo, fifoSize);
#else
  GXFifoObj fifoObj;
  CGX::InitFifoBase(&fifoObj, mpFifo, fifoSize);
  CGX::SetCPUFifo(&fifoObj);
  CGX::SetGPFifo(&fifoObj);
  CGX::InitFifoLimits(mpFifoObj, fifoSize - 0x4000, fifoSize - 0x10000);
  CGX::SetCPUFifo(mpFifoObj);
  CGX::SetGPFifo(mpFifoObj);
  CGX::SetMisc(GX_MT_XF_FLUSH, 8);
  CGX::SetDither(GX_FALSE);
#endif
#endif

  CGX::ResetGXStates();
  InitGraphicsVariables();
#if RSTL_KYOTO_GRAPHICS_ARENA
  ConfigureFrameBuffer();
#else
  ConfigureFrameBuffer(osContext);
#endif
  for (int i = 0; i < ARRAY_SIZE(mTexRegions); ++i) {
    CGX::InitTexCacheRegion(&mTexRegions[i], false, 0x8000 * i, GX_TEXCACHE_32K, 0x80000 + 0x8000 * i,
                         GX_TEXCACHE_32K);
  }
  for (int i = 0; i < ARRAY_SIZE(mTexRegionsCI); ++i) {
    CGX::InitTexCacheRegion(&mTexRegionsCI[i], false, (8 + 2 * i) << 15, GX_TEXCACHE_32K,
                         (9 + 2 * i) << 15, GX_TEXCACHE_32K);
  }
  mGXDefaultTexRegionCallback = CGX::SetTexRegionCallback(TexRegionCallback);
#if RSTL_KYOTO_GRAPHICS_ARENA
  mSpareBufferSize = sSpareFrameBufferSize;
#else
  mSpareBufferSize = ARRAY_SIZE(sSpareFrameBuffer);
#endif
  mpSpareBuffer = sSpareFrameBuffer;

  mSpareBufferTexCacheSize = 0x10000;
  return true;
}
#endif

GXTexRegion* CGraphics::TexRegionCallback(const GXTexObj* obj, GXTexMapID id) {
#if RSTL_PRIME1
  static int nextTexRgn = 0;
  static int nextTexRgnCI = 0;
#else
  static signed char nextTexRgn = 0;
  static signed char nextTexRgnCI = 0;
  const GXTexFmt fmt = CGX::GetTexObjFmt(obj);
#endif
#if RSTL_PRIME1
  if (id == GX_TEXMAP7) {
    return &mTexRegions[0];
  } else {
    GXTexFmt fmt = CGX::GetTexObjFmt(obj);
    if (fmt != GX_TF_C4 && fmt != GX_TF_C8 && fmt != GX_TF_C14X2) {
      if (nextTexRgn == 0) {
        ++nextTexRgn;
      }
      return &mTexRegions[nextTexRgn++ & 7];
    } else {
      return &mTexRegionsCI[nextTexRgnCI++ & 3];
    }
  }
#else
  if (id == GX_TEXMAP7) {
    if (fmt != GX_TF_C4 && fmt != GX_TF_C8 && fmt != GX_TF_C14X2) {
      return &mTexRegions[0];
    }
    return &mTexRegionsCI[0];
  }
  if (fmt != GX_TF_C4 && fmt != GX_TF_C8 && fmt != GX_TF_C14X2) {
    do {
      nextTexRgn = (nextTexRgn + 1) & 7;
    } while (nextTexRgn == 0);
    return &mTexRegions[nextTexRgn];
  }
  do {
    nextTexRgnCI = (nextTexRgnCI + 1) & 3;
  } while (nextTexRgnCI == 0);
  return &mTexRegionsCI[nextTexRgnCI];
#endif
}

void CGraphics::InitGraphicsVariables() {
  for (int i = 0; i < ARRAY_SIZE(mLightTypes); ++i) {
    mLightTypes[i] = kLT_Directional;
  }
  mLightActive = 0;
  SetDepthWriteMode(false, mDepthFunc, false);
  SetCullMode(kCM_None);
#if !RSTL_KYOTO_GRAPHICS_CORRUPTION
  SetAmbientColor(CColor(0.2f, 0.2f, 0.2f, 1.f));
#endif
  mIsGXModelMatrixIdentity = false;
  SetIdentityViewPointMatrix();
  SetIdentityModelMatrix();
  SetViewport(0, 0, mViewport.mWidth, mViewport.mHeight);
  SetPerspective(60.f,
                 static_cast< float >(mViewport.mWidth) / static_cast< float >(mViewport.mHeight),
                 mProj.GetNear(), mProj.GetFar());
  SetCopyClear(mClearColor, 1.f);
  const GXColor white = {0xFF, 0xFF, 0xFF, 0xFF};
  CGX::SetChanMatColor(CGX::Channel0, white);
  sRenderState.ResetFlushAll();
}

void CGraphics::Shutdown() {
  CGX::SetTexRegionCallback(mGXDefaultTexRegionCallback);
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  CGX::SetDrawSyncCallback(nullptr);
#endif
#if RSTL_KYOTO_GRAPHICS_ARENA
  CFrameDelayedKiller::StallAndFlushAllAllocations();
  mpFrameBuf1 = nullptr;
  mpFrameBuf2 = nullptr;
  mpFifo = nullptr;
  sSpareFrameBuffer = nullptr;
  SetGraphicsBuffer(nullptr, 0);
  ResetGraphicsArena();
#endif
}

void CGraphics::InitGraphicsDefaults() {
  SetDepthRange(0.f, 1.f);
  mIsGXModelMatrixIdentity = false;
  SetModelMatrix(mModelMatrix);
  SetViewPointMatrix(mViewMatrix);
  SetDepthWriteMode(false, mDepthFunc, false);
  SetCullMode(mCullMode);
  SetViewport(mViewport.mLeft, mViewport.mTop, mViewport.mWidth, mViewport.mHeight);
  FlushProjection();
  CTevCombiners::Init();
  DisableAllLights();
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  SetLightingMode(0);
  UpdateLightChannels();
#endif
  SetDefaultVtxAttrFmt();
}

#if RSTL_KYOTO_GRAPHICS_ARENA
void CGraphics::ConfigureFrameBuffer() {
  IF_TARGET_PC(const auto& mRenderModeObj = metaforce::GetRenderMode());
#else
void CGraphics::ConfigureFrameBuffer(const COsContext& osContext) {
#if !defined(TARGET_PC)
  mRenderModeObj = osContext.GetRenderModeObj();
#else
  metaforce::SetRenderMode(osContext.GetRenderModeObj());
  const auto& mRenderModeObj = metaforce::GetRenderMode();
#endif
  mpFrameBuf1 = osContext.GetFramebuf1();
  mpFrameBuf2 = osContext.GetFramebuf2();
#endif

  VIConfigure(&mRenderModeObj);
  VISetNextFrameBuffer(mpFrameBuf1);
  mpCurrenFrameBuf = mpFrameBuf2;
  GXSetViewport(0.f, 0.f, static_cast< float >(mRenderModeObj.fbWidth),
                static_cast< float >(mRenderModeObj.efbHeight), 0.f, 1.f);
  CGX::SetScissor(0, 0, mRenderModeObj.fbWidth, mRenderModeObj.efbHeight);
  CGX::SetDispCopySrc(0, 0, mRenderModeObj.fbWidth, mRenderModeObj.efbHeight);
  CGX::SetDispCopyDst(mRenderModeObj.fbWidth, mRenderModeObj.efbHeight);
  CGX::SetDispCopyYScale(static_cast< float >(mRenderModeObj.xfbHeight) / mRenderModeObj.efbHeight);

  CGX::SetCopyFilter(mRenderModeObj.aa, mRenderModeObj.sample_pattern, GX_ENABLE,
                  mRenderModeObj.vfilter);
  if (mRenderModeObj.aa) {
    CGX::SetPixelFmt(GX_PF_RGB565_Z16, GX_ZC_LINEAR);
  } else {
    CGX::SetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
  }
  CGX::SetDispCopyGamma(GX_GM_1_0);
  CGX::CopyDisp(mpCurrenFrameBuf, true);
  VIFlush();
  VIWaitForRetrace();
  VIWaitForRetrace();
  mViewport.mWidth = mRenderModeObj.fbWidth;
  mViewport.mHeight = mRenderModeObj.efbHeight;
  InitGraphicsDefaults();
}

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
void CGraphics::SetLightingMode(int mode) {
  if (mode == 1) {
    SetLightingModeAndColor(1, CColor(0u));
  } else {
    SetLightingModeAndColor(mode, CColor::Black());
  }
}

void CGraphics::SetLightingModeAndColor(int mode, CColor color) {
  if (mLightingMode == mode && color == mLightingColor) {
    return;
  }
  mLightingMode = mode;
  mLightingColor = color;
  UpdateLightChannels();
}

void CGraphics::UpdateLightChannels() {
  switch (mLightingMode) {
  case 0: {
    static const GXColor kColor = {0xFF, 0xFF, 0xFF, 0x00};
    CGX::SetNumChans(1);
    CGX::SetChanCtrl(CGX::Channel0, false, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                     GX_AF_NONE);
    CGX::SetChanCtrl(CGX::Channel2, false, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                     GX_AF_NONE);
    CGX::SetChanMatColor(CGX::Channel0, kColor);
    break;
  }
  case 3:
    CGX::SetNumChans(1);
    CGX::SetChanCtrl(CGX::Channel0, false, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE,
                     GX_AF_NONE);
    CGX::SetChanCtrl(CGX::Channel2, false, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE,
                     GX_AF_NONE);
    break;
  case 1: {
    CGX::SetNumChans(1);
    uint lights = mLightActive;
    GXAttnFn attnFn = lights != 0 ? GX_AF_SPOT : GX_AF_NONE;
    GXDiffuseFn diffFn = lights != 0 ? GX_DF_CLAMP : GX_DF_NONE;
    CGX::SetChanCtrl(CGX::Channel0, lights != 0, GX_SRC_REG, GX_SRC_REG,
                     static_cast< GXLightID >(lights), diffFn, attnFn);
    uchar alphaLights = mLightActive & mAlphaLightMask;
    attnFn = alphaLights != 0 ? GX_AF_SPOT : GX_AF_NONE;
    diffFn = alphaLights != 0 ? GX_DF_CLAMP : GX_DF_NONE;
    CGX::SetChanCtrl(CGX::Channel2, alphaLights != 0, GX_SRC_REG, GX_SRC_REG,
                     static_cast< GXLightID >(alphaLights), diffFn, attnFn);
    if (mLightActive != 0) {
      CGX::SetChanAmbColor(CGX::Channel0, mLightingColor.GetGXColor());
      GXColor color = CColor::White().GetGXColor();
      if (alphaLights == 0) {
        color.a = mLightingColor.GetAlphau8();
      }
      CGX::SetChanMatColor(CGX::Channel0, color);
    } else {
      CGX::SetChanMatColor(CGX::Channel0, mLightingColor.GetGXColor());
    }
    break;
  }
  case 2: {
    CGX::SetNumChans(1);
    uint lights = mLightActive;
    if (lights != 0) {
      CGX::SetChanCtrl(CGX::Channel0, true, GX_SRC_REG, GX_SRC_VTX,
                       static_cast< GXLightID >(lights), GX_DF_CLAMP, GX_AF_SPOT);
      CGX::SetChanAmbColor(CGX::Channel0, mLightingColor.GetGXColor());
      CGX::SetChanMatColor(CGX::Channel0, CColor::White().GetGXColor());
    } else {
      CGX::SetChanCtrl(CGX::Channel0, true, GX_SRC_REG, GX_SRC_VTX,
                       static_cast< GXLightID >(lights), GX_DF_NONE, GX_AF_NONE);
      CGX::SetChanAmbColor(CGX::Channel0, mLightingColor.GetGXColor());
    }
    CGX::SetChanCtrl(CGX::Channel2, false, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE,
                     GX_AF_NONE);
    break;
  }
  case 4:
    CGX::SetNumChans(1);
    CGX::SetChanCtrl(CGX::Channel0, false, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                     GX_AF_NONE);
    CGX::SetChanCtrl(CGX::Channel2, false, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                     GX_AF_NONE);
    CGX::SetChanMatColor(CGX::Channel0, mLightingColor.GetGXColor());
    break;
  }
}

void CGraphics::EnableLight(ERglLight light) {
  int lightId = 1 << light;
  if ((lightId & mLightActive) == 0) {
    mLightActive |= lightId;
    UpdateLightChannels();
  }
}
#else
void CGraphics::EnableLight(ERglLight light) {
  CGX::SetNumChans(1);
  int lightsWereOn = mLightActive;
  GXLightID lightId = static_cast< GXLightID >(1 << light);
  if ((lightsWereOn & lightId) == GX_LIGHT_NULL) {
    mLightActive |= lightId;
    CGX::SetChanCtrl(CGX::Channel0, true, GX_SRC_REG, GX_SRC_REG,
                     static_cast< GXLightID >((lightsWereOn | lightId) & (GX_MAX_LIGHT - 1)),
                     GX_DF_CLAMP, GX_AF_SPOT);
    ++mNumLightsActive;
  }
  mLightsWereOn = mLightActive;
}
#endif

static inline GXLightID get_hw_light_index(ERglLight light) {
#if RSTL_PRIME1
#if NONMATCHING
  // one instruction, no branches
  return static_cast< GXLightID >((1u << light) & (GX_MAX_LIGHT - 1));
#else
  if (light == kLight0) {
    return GX_LIGHT0;
  } else if (light == kLight1) {
    return GX_LIGHT1;
  } else if (light == kLight2) {
    return GX_LIGHT2;
  } else if (light == kLight3) {
    return GX_LIGHT3;
  } else if (light == kLight4) {
    return GX_LIGHT4;
  } else if (light == kLight5) {
    return GX_LIGHT5;
  } else if (light == kLight6) {
    return GX_LIGHT6;
  }
  // wtf?
  return static_cast< GXLightID >(light == kLight7 ? GX_LIGHT7 : 0);
#endif
#else
  return static_cast< GXLightID >(1u << light);
#endif
}

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
// Guessed name.
static void UnsupportedMethod() {
  RS_VERIFY_THROW(1005, false, 0, "Method not supported on the Dolphin.");
}
#endif

void CGraphics::LoadLight(ERglLight light, const CLight& info) {
  GXLightID lightId = get_hw_light_index(light);
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  uchar previousAlphaMask = mAlphaLightMask;
#endif

  CVector3f pos = info.GetPosition();
  CVector3f dir = info.GetDirection();

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  bool affectsAlpha = false;
  if (info.IsColorProcessing() && info.GetProcessedColor().GetAlphau8() != 0) {
    affectsAlpha = true;
  }
  if (affectsAlpha) {
    mAlphaLightMask |= lightId;
  } else {
    mAlphaLightMask &= ~lightId;
  }
#endif

  switch (info.GetType()) {

  case kLT_Spot: {
    MTXMultVec(mCameraMtx, reinterpret_cast< VecPtr >(&pos), reinterpret_cast< VecPtr >(&pos));
    GXLightObj* obj = &mLightObj[light];
    CGX::InitLightPos(obj, pos.GetX(), pos.GetY(), pos.GetZ());
    MTXMultVecSR(mCameraMtx, reinterpret_cast< VecPtr >(&dir), reinterpret_cast< VecPtr >(&dir));
    CGX::InitLightDir(obj, dir.GetX(), dir.GetY(), dir.GetZ());
    CGX::InitLightAttn(obj, 1.f, 0.f, 0.f, info.GetAttenuationConstant(), info.GetAttenuationLinear(),
                    info.GetAttenuationQuadratic());
    CGX::InitLightSpot(obj, info.GetSpotCutoff(), GX_SP_COS2);
    break;
  }
  case kLT_Point:
  case kLT_LocalAmbient: {
    MTXMultVec(mCameraMtx, reinterpret_cast< VecPtr >(&pos), reinterpret_cast< VecPtr >(&pos));
    CGX::InitLightPos(&mLightObj[light], pos.GetX(), pos.GetY(), pos.GetZ());
    CGX::InitLightAttn(&mLightObj[light], 1.f, 0.f, 0.f, info.GetAttenuationConstant(),
                    info.GetAttenuationLinear(), info.GetAttenuationQuadratic());
    break;
  }
  case kLT_Directional: {
    MTXMultVecSR(mCameraMtx, reinterpret_cast< VecPtr >(&dir), reinterpret_cast< VecPtr >(&dir));
    dir = -dir;
    GXInitLightPos(&mLightObj[light], dir.GetX() * 1048576.f, dir.GetY() * 1048576.f,
                   dir.GetZ() * 1048576.f);
    CGX::InitLightAttn(&mLightObj[light], 1.f, 0.f, 0.f, 1.f, 0.f, 0.f);
    break;
  }
  case kLT_Custom:
#if !RSTL_PRIME1 && !RSTL_KYOTO_LIGHT_CORRUPTION
  case kLT_Hard:
#endif
  {
    MTXMultVec(mCameraMtx, reinterpret_cast< VecPtr >(&pos), reinterpret_cast< VecPtr >(&pos));
    GXLightObj* obj = &mLightObj[light];
    CGX::InitLightPos(obj, pos.GetX(), pos.GetY(), pos.GetZ());
    MTXMultVecSR(mCameraMtx, reinterpret_cast< VecPtr >(&dir), reinterpret_cast< VecPtr >(&dir));
    CGX::InitLightDir(obj, dir.GetX(), dir.GetY(), dir.GetZ());
    CGX::InitLightAttn(obj, info.GetAngleAttenuationConstant(), info.GetAngleAttenuationLinear(),
                    info.GetAngleAttenuationQuadratic(), info.GetAttenuationConstant(),
                    info.GetAttenuationLinear(), info.GetAttenuationQuadratic());
    break;
  }
  default:
    break;
  }

#if RSTL_KYOTO_LIGHT_CORRUPTION
  GXInitLightColor(&mLightObj[light], CColor(info.GetProcessedColor()).GetGXColor());
#else
  CGX::InitLightColor(&mLightObj[light], info.GetColor().GetGXColor());
#endif
  CGX::LoadLightObjImm(&mLightObj[light], lightId);
  mLightTypes[light] = info.GetType();
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  if (previousAlphaMask != mAlphaLightMask) {
    UpdateLightChannels();
  }
#endif
}

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
void CGraphics::DisableAllLights() {
  if (mLightActive != 0) {
    mLightActive = 0;
    UpdateLightChannels();
  }
}

void CGraphics::SetLightState(uchar lights) {
  if (mLightActive != lights) {
    mLightActive = lights;
    UpdateLightChannels();
  }
}
#else
void CGraphics::DisableAllLights() {
  mNumLightsActive = 0;
  mLightActive = 0;
  CGX::SetChanCtrl(CGX::Channel0, false, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                   GX_AF_NONE);
#if !RSTL_PRIME1
  CGX::SetChanCtrl(CGX::Channel1, false, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                   GX_AF_NONE);
#endif
}

// https://en.wikipedia.org/wiki/Hamming_weight
static inline uint popcount8(uint b) {
  b = (b & 0x55) + ((b & 0xAA) >> 1);
  b = (b & 0x33) + ((b & 0xCC) >> 2);
  return (static_cast< uchar >(b) & 0xF) + (static_cast< uchar >(b) >> 4);
}

void CGraphics::SetLightState(uchar lights) {
  GXAttnFn attnFn = GX_AF_NONE;
  if (lights != 0) {
    attnFn = GX_AF_SPOT;
  }
  GXDiffuseFn diffFn = GX_DF_NONE;
  if (lights != 0) {
    diffFn = GX_DF_CLAMP;
  }
  CGX::SetChanCtrl(CGX::Channel0, lights != 0 ? GX_ENABLE : GX_DISABLE, GX_SRC_REG,
                   (vtxDescr.mStreamFlags & 2) != 0 ? GX_SRC_VTX : GX_SRC_REG,

                   static_cast< GXLightID >(lights), diffFn, attnFn);
  mLightActive = lights;
  mNumLightsActive = popcount8(lights);
}
#endif

void CGraphics::SetViewMatrix() {
#if RSTL_PRIME1
  Mtx mtx;
  MTXTrans(mtx, -mViewPoint.GetX(), -mViewPoint.GetY(), -mViewPoint.GetZ());
  MTXConcat(mGXViewPointMatrix, mtx, mCameraMtx);
#endif

  if (mIsGXModelMatrixIdentity) {
    MTXCopy(mCameraMtx, mGxModelView);
  } else {
#if RSTL_PRIME1
    MTXConcat(mCameraMtx, mGXModelMatrix, mGxModelView);
#else
    MTXConcat(mCameraMtx, mModelMatrix.GetCStyleMatrix(), mGxModelView);
#endif
  }
  CGX::LoadPosMtxImm(mGxModelView, GX_PNMTX0);
#if RSTL_PRIME1
  Mtx nrmMtx;
  MTXInvXpose(mGxModelView, nrmMtx);
  CGX::LoadNrmMtxImmUncached(nrmMtx, GX_PNMTX0);
#else
  if (mUseNormalMatrix) {
    MTXInvXpose(mGxModelView, mGxModelViewInvXpose);
    CGX::LoadNrmMtxImm(mGxModelViewInvXpose, GX_PNMTX0);
  }
#endif
}

void CGraphics::SetViewPointMatrix(const CTransform4f& xf) {
  mViewMatrix = xf;
  mGXViewPointMatrix[0][0] = xf.Get00();
  mGXViewPointMatrix[0][1] = xf.Get10();
  mGXViewPointMatrix[0][2] = xf.Get20();
  mGXViewPointMatrix[0][3] = 0.f;
  mGXViewPointMatrix[1][0] = xf.Get02();
  mGXViewPointMatrix[1][1] = xf.Get12();
  mGXViewPointMatrix[1][2] = xf.Get22();
  mGXViewPointMatrix[1][3] = 0.f;
  mGXViewPointMatrix[2][0] = -xf.Get01();
  mGXViewPointMatrix[2][1] = -xf.Get11();
  mGXViewPointMatrix[2][2] = -xf.Get21();
  mGXViewPointMatrix[2][3] = 0.f;
#if RSTL_PRIME1
  mViewPoint = xf.GetTranslation();
#else
  Mtx translation;
  const CVector3f viewPoint = xf.GetTranslation();
  MTXTrans(translation, -viewPoint.GetX(), -viewPoint.GetY(), -viewPoint.GetZ());
  MTXConcat(mGXViewPointMatrix, translation, mCameraMtx);
#endif

  SetViewMatrix();
}

void CGraphics::SetIdentityViewPointMatrix() {
#if RSTL_PRIME1
  mViewMatrix = CTransform4f::Identity();
  MTXIdentity(mGXViewPointMatrix);
  mGXViewPointMatrix[2][2] = 0.f;
  mGXViewPointMatrix[1][1] = 0.f;
  mGXViewPointMatrix[1][2] = 1.f;
  mGXViewPointMatrix[2][1] = -1.f;
  mViewPoint = CVector3f::Zero();
  SetViewMatrix();
#else
  SetViewPointMatrix(CTransform4f::Identity());
#endif
}

void CGraphics::SetModelMatrix(const CTransform4f& xf) {
#if RSTL_PRIME1
  if (&xf == &CTransform4f::Identity()) {
    if (!mIsGXModelMatrixIdentity) {
      mModelMatrix = xf;
      mIsGXModelMatrixIdentity = true;
      SetViewMatrix();
    }
    return;
  }
#else
  if (&xf == &CTransform4f::Identity()) {
    if (mIsGXModelMatrixIdentity) {
      return;
    }
    mIsGXModelMatrixIdentity = true;
  } else {
    mIsGXModelMatrixIdentity = false;
  }
#endif

  mModelMatrix = xf;
#if RSTL_PRIME1
  mIsGXModelMatrixIdentity = false;
  mGXModelMatrix[0][0] = xf.Get00();
  mGXModelMatrix[0][1] = xf.Get01();
  mGXModelMatrix[0][2] = xf.Get02();
  mGXModelMatrix[0][3] = xf.Get03();
  mGXModelMatrix[1][0] = xf.Get10();
  mGXModelMatrix[1][1] = xf.Get11();
  mGXModelMatrix[1][2] = xf.Get12();
  mGXModelMatrix[1][3] = xf.Get13();
  mGXModelMatrix[2][0] = xf.Get20();
  mGXModelMatrix[2][1] = xf.Get21();
  mGXModelMatrix[2][2] = xf.Get22();
  mGXModelMatrix[2][3] = xf.Get23();
#endif

  SetViewMatrix();
}

void CGraphics::SetIdentityModelMatrix() {
  if (!mIsGXModelMatrixIdentity) {
    mModelMatrix = CTransform4f::Identity();
    mIsGXModelMatrixIdentity = true;
    SetViewMatrix();
  }
}

void CGraphics::SetOrtho(float left, float right, float top, float bottom, float znear,
                         float zfar) {
  mProj = CProjectionState(false, left, right, top, bottom, znear, zfar);
  FlushProjection();
}

void CGraphics::SetPerspective(float fovy, float aspect, float znear, float zfar) {
  float t = tan(CRelAngle::FromDegrees(fovy).AsRadians() / 2.f);
  mProj = CProjectionState(true,                               // Is Projection
                           -(aspect * 2.f * znear * t * 0.5f), // Left
                           (aspect * 2.f * znear * t * 0.5f),  // Right
                           (znear * 2.f * t * 0.5f),           // Top
                           -(znear * 2.f * t * 0.5f),          // Bottom
                           znear, zfar);
  FlushProjection();
}

CMatrix4f CGraphics::GetPerspectiveProjectionMatrix() {
#if RSTL_PRIME1 && !NONMATCHING
  CMatrix4f mtx(
#else
  // construct in place
  return CMatrix4f(
#endif
      // clang-format off
    (mProj.GetNear() * 2.f) / (mProj.GetRight() - mProj.GetLeft()),
    -(mProj.GetRight() + mProj.GetLeft()) / (mProj.GetRight() - mProj.GetLeft()),
    0.f,
    0.f,
    0.f,
    -(mProj.GetTop() + mProj.GetBottom()) / (mProj.GetTop() - mProj.GetBottom()),
    (mProj.GetNear() * 2.f) / (mProj.GetTop() - mProj.GetBottom()),
    0.f,
    0.f,
    (mProj.GetFar() + mProj.GetNear()) / (mProj.GetFar() - mProj.GetNear()),
    0.f,
    -(mProj.GetFar() * 2.f * mProj.GetNear()) / (mProj.GetFar() - mProj.GetNear()),
    0.f,
    1.f,
    0.f,
    0.f
      // clang-format on
  );
#if RSTL_PRIME1 && !NONMATCHING
  return mtx;
#endif
}

CMatrix4f CGraphics::CalculatePerspectiveMatrix(float fovy, float aspect, float znear, float zfar) {
  float t = tan(CRelAngle::FromDegrees(fovy).AsRadians() / 2.f);
#if !RSTL_PRIME1
  float depth = zfar - znear;
  float twoNear = 2.f * znear;
#endif

  float right = aspect * 2.f * znear * t * 0.5f;
#if !RSTL_PRIME1
  float top = twoNear * t * 0.5f;
#endif

  float left = -right;
#if RSTL_PRIME1
  float top = znear * 2.f * t * 0.5f;
#endif

  float bottom = -top;
#if RSTL_PRIME1
#if NONMATCHING
  // construct in place
  return CMatrix4f(
#else
  CMatrix4f mtx(
#endif
      // clang-format off
    (2.f * znear) / (right - left),
    -(right + left) / (right - left),
    0.f,
    0.f,
    0.f,
    -(top + bottom) / (top - bottom),
    (2.f * znear) / (top - bottom),
    0.f,
    0.f,
    (zfar + znear) / (zfar - znear),
    0.f,
    -(2.f * zfar * znear) / (zfar - znear),
    0.f,
    1.f,
    0.f,
    0.f
      // clang-format on
  );
#else
  // construct in place
  return CMatrix4f(
      // clang-format off
    twoNear / (right - left),
    -(right + left) / (right - left),
    0.f,
    0.f,
    0.f,
    -(top + bottom) / (top - bottom),
    twoNear / (top - bottom),
    0.f,
    0.f,
    (zfar + znear) / depth,
    0.f,
    -(2.f * zfar * znear) / depth,
    0.f,
    1.f,
    0.f,
    0.f
      // clang-format on
  );
#endif
#if RSTL_PRIME1
#if !NONMATCHING
  return mtx;
#endif
#endif
}

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
// Guessed name.
CMatrix4f CGraphics::CalculateCenteredOrthographicMatrix(float width, float height, float znear,
                                                         float zfar) {
  float right = width * 0.5f;
  float left = -right;
  float top = height * 0.5f;
  float bottom = -top;
  return CMatrix4f(
      // clang-format off
    2.f / (right - left),
    0.f,
    0.f,
    -(right + left) / (right - left),
    0.f,
    0.f,
    2.f / (top - bottom),
    -(top + bottom) / (top - bottom),
    0.f,
    2.f / (zfar - znear),
    0.f,
    -(zfar + znear) / (zfar - znear),
    0.f,
    0.f,
    0.f,
    1.f
      // clang-format on
  );
}
#endif

void CGraphics::SetViewport(int left, int bottom, int width, int height) {
  IF_TARGET_PC(const auto& mRenderModeObj = metaforce::GetRenderMode());
  mViewport.mLeft = left;
  mViewport.mTop = mRenderModeObj.efbHeight - (bottom + height);
  mViewport.mWidth = width;
  mViewport.mHeight = height;
  mViewport.mHalfWidth = static_cast< float >(width / 2);
  mViewport.mHalfHeight = static_cast< float >(height / 2);
  GXSetViewport(static_cast< float >(mViewport.mLeft), static_cast< float >(mViewport.mTop),
                static_cast< float >(mViewport.mWidth), static_cast< float >(mViewport.mHeight),
                mDepthNear, mDepthFar);
}

#if !RSTL_PRIME1
int CGraphics::GetViewportTop(int bottom) {
  IF_TARGET_PC(const auto& mRenderModeObj = metaforce::GetRenderMode());
  return mRenderModeObj.efbHeight - (bottom + mViewport.mHeight);
}
#endif

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
int CGraphics::GetViewportTopFromBottomAndHeight(int bottom, int height) {
  return mRenderModeObj.efbHeight - (bottom + height);
}
#endif

void CGraphics::SetScissor(int left, int bottom, int width, int height) {
  IF_TARGET_PC(const auto& mRenderModeObj = metaforce::GetRenderMode());
  CGX::SetScissor(left, mRenderModeObj.efbHeight - (bottom + height), width, height);
}

void CGraphics::SetAmbientColor(const CColor& color) {
  CGX::SetChanAmbColor(CGX::Channel0, color.GetGXColor());
  CGX::SetChanAmbColor(CGX::Channel1, color.GetGXColor());
}

void CGraphics::SetCopyClear(const CColor& color, float depth) {
  mClearColor = color;
  mClearDepthValue = static_cast< u32 >(depth * GX_MAX_Z24);
  CGX::SetCopyClear(color.GetGXColor(), mClearDepthValue);
}

void CGraphics::SetClearColor(const CColor& color) {
  mClearColor = color;
  CGX::SetCopyClear(mClearColor.GetGXColor(), mClearDepthValue);
}

CColor CGraphics::GetClearColor() { return mClearColor; }

void CGraphics::ClearBackAndDepthBuffers() {
  IF_TARGET_PC(const auto& mRenderModeObj = metaforce::GetRenderMode());
  CGX::InvalidateTexAll();
  if (mRenderModeObj.field_rendering) {
    GXSetViewportJitter(0.f, 0.f, static_cast< float >(mRenderModeObj.fbWidth),
                        static_cast< float >(mRenderModeObj.xfbHeight), 0.f, 1.f, VIGetNextField());
  } else {
    GXSetViewport(0.f, 0.f, static_cast< float >(mRenderModeObj.fbWidth),
                  static_cast< float >(mRenderModeObj.xfbHeight), 0.f, 1.f);
  }
  CGX::InvalidateVtxCache();
}

static const GXVtxDescList skPosColorTexDirect[] = {
    {GX_VA_POS, GX_DIRECT},
    {GX_VA_CLR0, GX_DIRECT},
    {GX_VA_TEX0, GX_DIRECT},
    {GX_VA_NULL, GX_NONE},
};

void CGraphics::BeginScene() {
#if IS_TARGET_PC
// TODO begin frame
#endif
  ClearBackAndDepthBuffers();
}

void CGraphics::SwapBuffers() {
  if (IS_TARGET_PC) {
    mFlippingState = 0;
  } else {
    CGX::DisableBreakPt();
    mFlippingState = 1;
  }
}

void CGraphics::VideoPreCallback(u32 retraceCount) {
  if (mNumBreakpointsWaiting != 0 && mFlippingState == 1) {
    if (mFirstFrame) {
      VISetBlack(FALSE);

      mFirstFrame = false;
    }
    VISetNextFrameBuffer(mpCurrenFrameBuf);
    VIFlush();
#if RSTL_PRIME1
    void* frameBuf = mpCurrenFrameBuf == mpFrameBuf1 ? mpFrameBuf2 : mpFrameBuf1;
#else
    mpCurrenFrameBuf = mpCurrenFrameBuf == mpFrameBuf1 ? mpFrameBuf2 : mpFrameBuf1;
#endif

    mFlippingState = 2;
#if RSTL_PRIME1
    mpCurrenFrameBuf = frameBuf;
#endif
  }
#if !RSTL_PRIME1 && !IS_TARGET_PC
  static int stalledRetraces = 0;
  static u32 lastOverflowCount = 0;
  GXBool overHighWaterMark;
  GXBool ignored;
  CGX::GetGPStatus(&overHighWaterMark, &ignored, &ignored, &ignored, &ignored);
  const u32 overflowCount = CGX::GetOverflowCount();
  if (overHighWaterMark && lastOverflowCount == overflowCount) {
    if (++stalledRetraces >= RSTL_KYOTO_GRAPHICS_STALLED_RETRACE_LIMIT) {
      CGX::AbortFrame();
      OSResumeThread(CGX::GetCurrentGXThread());
      GXFifoObj fifo;
      CGX::InitFifoBase(&fifo, mpFifo, mFifoSize);
      CGX::SetCPUFifo(&fifo);
      CGX::SetGPFifo(&fifo);
      CGX::SetCPUFifo(mpFifoObj);
      CGX::SetGPFifo(mpFifoObj);
#if RSTL_KYOTO_DEBUG_BUILD
      rs_debugger_printf("** GFX HANG ** Aborted frame in retrace interrupt\n");
#endif
      sGXAborted = true;
      stalledRetraces = 0;
    }
  } else {
    stalledRetraces = 0;
    lastOverflowCount = overflowCount;
  }
#endif
}

void CGraphics::VideoPostCallback(u32 retraceCount) {
  if (mNumBreakpointsWaiting != 0) {
    if (mFlippingState == 2) {
      --mNumBreakpointsWaiting;
      mFlippingState = 0;
      CStopwatch& timer = sFPSTimer;
      float elapsed = timer.GetElapsedTime();
      mLastFramesPerSecond = mFramesPerSecond;
      mFramesPerSecond = 1.f / elapsed;
      timer.Reset();
      mInterruptLastFrameUsedAbove = VIGetNextField() == 1;
    }
  }
}

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
// Guessed name
static void DrawEndSceneTriangles(const CViewport& viewport) {
  Mtx projection;
  MTXOrtho(projection, viewport.mHeight / 2, -viewport.mHeight / 2, -viewport.mWidth / 2,
           viewport.mWidth / 2, -1.f, -10.f);
  CGX::SetProjection(projection, GX_ORTHOGRAPHIC);
  Mtx model;
  MTXIdentity(model);
  CGX::LoadPosMtxImm(model, GX_PNMTX0);
  CGX::SetZMode(true, GX_LEQUAL, false);
  CGX::SetVtxDescv(skPosColorTexDirect);
  CGX::Begin(GX_TRIANGLES, GX_VTXFMT0, 288);
  for (int i = 96; i != 0; --i) {
    CGX::Position3f32(0.f, 1.f, 1.f);
    CGX::Color1u32(0);
    CGX::TexCoord2f32(0.f, 0.f);
    CGX::Position3f32(0.f, 0.f, 1.f);
    CGX::Color1u32(0);
    CGX::TexCoord2f32(0.f, 0.f);
    CGX::Position3f32(1.f, 0.f, 1.f);
    CGX::Color1u32(0);
    CGX::TexCoord2f32(0.f, 0.f);
  }
  CGX::End();
}
#endif

void CGraphics::EndScene() {
#if IS_TARGET_PC
  CGX::SetZMode(true, GX_LEQUAL, RSTL_PRIME1);
  CGX::CopyDisp(mpCurrenFrameBuf, mIsBeginSceneClearFb ? GX_TRUE : GX_FALSE);

  const float elapsed = sFPSTimer.GetElapsedTime();
  mLastFramesPerSecond = mFramesPerSecond;
  mFramesPerSecond = elapsed > 0.f ? 1.f / elapsed : 0.f;
  sFPSTimer.Reset();
  mInterruptLastFrameUsedAbove = false;

#else
#if RSTL_PRIME1
  CGX::SetZMode(true, GX_LEQUAL, true);
#endif

  volatile int& numBreakPt = const_cast< volatile int& >(mNumBreakpointsWaiting);
#if RSTL_PRIME1
  while (numBreakPt > 0) {
    OSYieldThread();
  }
  ++mNumBreakpointsWaiting;
#else
  volatile bool& aborted = const_cast< volatile bool& >(sGXAborted);
  const OSTime start = OSGetTime();
  if (sGXAborted) {
    CGX::AbortFrame();
    RS_DEBUGGER_PRINT("*** GFX HANG *** Hang outside of EndScene\n");
  } else {
    CStopwatch waitTimer;
    while (numBreakPt > 0 && !aborted) {
      OSYieldThread();
      if (OSTicksToMilliseconds(OSGetTime() - start) > 250) {
        const bool interrupts = OSDisableInterrupts();
        CGX::AbortFrame();
        aborted = true;
        RS_DEBUGGER_PRINT("*** GFX HANG *** Hang inside EndScene\n");
        OSRestoreInterrupts(interrupts);
      }
    }
    const float elapsedMs = static_cast< float >(waitTimer.GetElapsedMicros() / 1000);
    const float framePeriod = sIs50Hz ? 20.f : (50.f / 3.f);
    sPreviousFrameWaitFraction = sFrameWaitFraction;
    sFrameWaitFraction = (framePeriod - elapsedMs) / framePeriod;
  }
  if (aborted) {
    RS_DEBUGGER_PRINT("*** GFX HANG *** Hang working around!\n");
    mNumBreakpointsWaiting = 0;
    aborted = false;
    mpFifoObj = CGX::Init(mpFifo, mFifoSize);
    InitGraphicsFifo(mpFifoObj, mpFifo, mFifoSize);
    SetDefaultVtxAttrFmt();
    CGX::ResetGXStatesFull();
    InitGraphicsVariables();
    RS_DEBUGGER_PRINT("*** GFX HANG *** Hang worked around!\n");
  }
  ++mNumBreakpointsWaiting;
#endif
#if !RSTL_PRIME1
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  DrawEndSceneTriangles(mViewport);
#else
  // The original declares a 3x4 matrix here; MTXOrtho writes all four rows past its end.
  Mtx projection;
  MTXOrtho(projection, mViewport.mHeight / 2, -mViewport.mHeight / 2, -mViewport.mWidth / 2,
           mViewport.mWidth / 2, -1.f, -10.f);
  CGX::SetProjection(projection, GX_ORTHOGRAPHIC);
  Mtx model;
  MTXIdentity(model);
  CGX::LoadPosMtxImmUncached(model, GX_PNMTX0);
  CGX::SetZMode(true, GX_LEQUAL, false);
  CGX::SetVtxDescv(skPosColorTexDirect);
  CGX::Begin(GX_TRIANGLES, GX_VTXFMT0, 288);
  for (int i = 96; i != 0; --i) {
    CGX::Position3f32(0.f, 1.f, 1.f);
    CGX::Color1u32(0);
    CGX::TexCoord2f32(0.f, 0.f);
    CGX::Position3f32(0.f, 0.f, 1.f);
    CGX::Color1u32(0);
    CGX::TexCoord2f32(0.f, 0.f);
    CGX::Position3f32(1.f, 0.f, 1.f);
    CGX::Color1u32(0);
    CGX::TexCoord2f32(0.f, 0.f);
  }
  CGX::End();
#endif
  CGX::SetZMode(true, GX_LEQUAL, true);
#endif

  void*& frameBuf = mpCurrenFrameBuf;
#if RSTL_PRIME1
  float brightness = CMath::Clamp(0.f, mBrightness, 2.f);
  static const u8 copyFilter[7] = {0x00, 0x00, 0x15, 0x16, 0x15, 0x00, 0x00};
  const u8* inFilter = mUseVideoFilter ? mRenderModeObj.vfilter : copyFilter;
  u8 vfilter[7];
  for (int i = 0; i < 7; i++) {
    vfilter[i] = static_cast< u8 >(static_cast< float >(inFilter[i]) * brightness);
  }
#else
  const float brightness = CMath::Clamp(0.f, mBrightness, 2.f);
  static const u8 unfiltered[7] = {0, 0, 21, 22, 21, 0, 0};
  const u8* filter = mUseVideoFilter ? mRenderModeObj.vfilter : unfiltered;
  u8 adjustedFilter[7];
  for (int i = 0; i < 7; ++i) {
    adjustedFilter[i] = static_cast< u8 >(brightness * filter[i]);
  }
#endif
#if RSTL_PRIME1
  CGX::SetCopyFilter(mRenderModeObj.aa, mRenderModeObj.sample_pattern, true, vfilter);
#else
  CGX::SetCopyFilter(mRenderModeObj.aa, mRenderModeObj.sample_pattern, GX_TRUE, adjustedFilter);
#endif

  CGX::CopyDisp(frameBuf, mIsBeginSceneClearFb ? GX_TRUE : GX_FALSE);
  CGX::SetCopyFilter(mRenderModeObj.aa, mRenderModeObj.sample_pattern,
                  mUseVideoFilter ? GX_ENABLE : GX_DISABLE, mRenderModeObj.vfilter);
  CGX::SetBreakPtCallback(SwapBuffers);
  VISetPreRetraceCallback(VideoPreCallback);
  VISetPostRetraceCallback(VideoPostCallback);
  CGX::Flush();
  void* readPtr;
  void* writePtr;
#if RSTL_KYOTO_FIFO_COPY
  GXFifoObj gpFifo;
  CGX::GetGPFifo(&gpFifo);
  CGX::GetFifoPtrs(&gpFifo, &readPtr, &writePtr);
#else
  GXFifoObj* fifo = CGX::GetGPFifo();
  CGX::GetFifoPtrs(fifo, &readPtr, &writePtr);
#endif
  CGX::EnableBreakPt(writePtr);
#endif
  mLastFrameUsedAbove = mInterruptLastFrameUsedAbove;
  ++mFrameCounter;
  CFrameDelayedKiller::FlushAllocationsForFrame();
}

void CGraphics::SetDepthWriteMode(RSTL_KYOTO_SCALAR_PARAM_CONST bool test, ERglEnum comp,
                                  RSTL_KYOTO_SCALAR_PARAM_CONST bool write) {
  mDepthFunc = comp;
  CGX::SetZMode(test, static_cast< GXCompare >(comp), write);
}

void CGraphics::SetCullMode(ERglCullMode cullMode) {
  mCullMode = cullMode;
  CGX::SetCullMode(static_cast< GXCullMode >(cullMode));
}

void CGraphics::SetBlendMode(ERglBlendMode mode, ERglBlendFactor src, ERglBlendFactor dst,
                             ERglLogicOp op) {
  CGX::SetBlendMode(static_cast< GXBlendMode >(mode), static_cast< GXBlendFactor >(src),
                    static_cast< GXBlendFactor >(dst), static_cast< GXLogicOp >(op));
}

void CGraphics::SetAlphaCompare(ERglAlphaFunc comp0, uchar ref0, ERglAlphaOp op,
                                ERglAlphaFunc comp1, uchar ref1) {
#if RSTL_CORRUPTION
  CGX::SetAlphaCompare(static_cast< GXCompare >(comp0), ref0, static_cast< GXAlphaOp >(op),
                       static_cast< GXCompare >(comp1), ref1);
#else
  CGX::SetAlphaCompare(static_cast< GXCompare >(comp0), static_cast< uchar >(ref0),
                       static_cast< GXAlphaOp >(op), static_cast< GXCompare >(comp1),
                       static_cast< uchar >(ref1));
#endif
}

void CGraphics::Render2D(const CTexture& tex, int x, int y, int w, int h, const CColor& col) {
#if RSTL_PRIME1
  Mtx44 proj;
  MTXOrtho(proj, mViewport.mHeight / 2, -mViewport.mHeight / 2, -mViewport.mWidth / 2,
           mViewport.mWidth / 2, -1.f, -10.f);
  CGX::SetProjection(proj, GX_ORTHOGRAPHIC);
  uint c = col.GetColor_u32();
  Mtx mtx;
  MTXIdentity(mtx);
  CGX::LoadPosMtxImmUncached(mtx, GX_PNMTX0);
  float x2, y2, x1, y1;
  x1 = x - mViewport.mWidth / 2;
  y1 = y - mViewport.mHeight / 2;
  x2 = x1 + w;
  y2 = y1 + h;
  // Save state + setup
  CGX::SetVtxDescv(skPosColorTexDirect);
  SetTevStates(6);
  mLightsWereOn = mLightActive;
  if (mLightActive != 0) {
    DisableAllLights();
  }
  ERglCullMode cullMode = mCullMode;
  SetCullMode(kCM_None);
  tex.Load(GX_TEXMAP0, CTexture::kCM_Repeat);
  // Draw
  CGX::Begin(GX_TRIANGLESTRIP, GX_VTXFMT0, 4);
  CGX::Position3f32(x1, y1, 1.f);
  CGX::Color1u32(c);
  CGX::TexCoord2f32(0.f, 0.f);
  CGX::Position3f32(x2, y1, 1.f);
  CGX::Color1u32(c);
  CGX::TexCoord2f32(1.f, 0.f);
  CGX::Position3f32(x1, y2, 1.f);
  CGX::Color1u32(c);
  CGX::TexCoord2f32(0.f, 1.f);
  CGX::Position3f32(x2, y2, 1.f);
  CGX::Color1u32(c);
  CGX::TexCoord2f32(1.f, 1.f);
  CGX::End();
  // Restore state
  if (mLightsWereOn != 0) {
    SetLightState(mLightsWereOn);
  }
  FlushProjection();
  mIsGXModelMatrixIdentity = false;
  SetModelMatrix(mModelMatrix);
  SetCullMode(cullMode);
#else
  Render2D(&tex, x, y, w, h, col);
#endif
}

#if !RSTL_PRIME1
void CGraphics::Render2D(const CTexture* tex, int x, int y, int w, int h, const CColor& col) {

  Mtx44 proj;
  MTXOrtho(proj, mViewport.mHeight / 2, -mViewport.mHeight / 2, -mViewport.mWidth / 2,
           mViewport.mWidth / 2, -1.f, -10.f);
  CGX::SetProjection(proj, GX_ORTHOGRAPHIC);
  uint c = col.GetColor_u32();

  Mtx mtx;
  MTXIdentity(mtx);
  CGX::LoadPosMtxImm(mtx, GX_PNMTX0);

  float x2, y2, x1, y1;
  x1 = x - mViewport.mWidth / 2;
  y1 = y - mViewport.mHeight / 2;
  x2 = x1 + w;
  y2 = y1 + h;

  // Save state + setup
  CGX::SetVtxDescv(skPosColorTexDirect);

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  SLightingState lightingState = CaptureLightingState();
  SetLightingMode(0);
#else
  mLightsWereOn = mLightActive;
  if (mLightActive != 0) {
    DisableAllLights();
  }
#endif
  ERglCullMode cullMode = mCullMode;
  SetCullMode(kCM_None);
  if (tex != nullptr) {
    SetTevStates(6);
    tex->Load(GX_TEXMAP0, CTexture::kCM_Repeat);
  } else {
    SetTevStates(2);
    SetTevOp(kTS_Stage0, kEnvPassthru);
  }

  // Draw
  CGX::Begin(GX_TRIANGLESTRIP, GX_VTXFMT0, 4);
  float depth = 1.f;
  CGX::Position3f32(x1, y1, depth);
  CGX::Color1u32(c);
  CGX::TexCoord2f32(0.f, 0.f);
  CGX::Position3f32(x2, y1, depth);
  CGX::Color1u32(c);
  CGX::TexCoord2f32(1.f, 0.f);
  CGX::Position3f32(x1, y2, depth);
  CGX::Color1u32(c);
  CGX::TexCoord2f32(0.f, 1.f);
  CGX::Position3f32(x2, y2, depth);
  CGX::Color1u32(c);
  CGX::TexCoord2f32(1.f, 1.f);
  CGX::End();

  // Restore state
#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  RestoreLightingState(lightingState);
#else
  if (mLightsWereOn != 0) {
    SetLightState(mLightsWereOn);
  }
#endif
  FlushProjection();
  mIsGXModelMatrixIdentity = false;
  SetModelMatrix(mModelMatrix);
  SetCullMode(cullMode);
}
#endif

#if !RSTL_ECHOES || RSTL_ECHOES_GC || RSTL_KYOTO_GRAPHICS_CORRUPTION || IS_TARGET_PC
#include "DolphinCGraphics2D.cpp"
#endif

#if !RSTL_KYOTO_GRAPHICS_CORRUPTION

#if RSTL_PRIME1
static CVector2f GetRender2DPosition(int x, int y);

void CGraphics::DoRender2D(const CTexture& tex, int x, int y, int srcX, int srcY, int srcW,
                           int srcH, int w, int h, const CColor& col) {
  const float u0 = float(srcX) / tex.GetWidth();
  const float u1 = float(srcX + srcW) / tex.GetWidth();
  const float v0 = float(srcY) / tex.GetHeight();
  const float v1 = float(srcY + srcH) / tex.GetHeight();
  const CVector2f pos = GetRender2DPosition(x, y);
  const float x0 = pos.GetX();
  const float y0 = pos.GetY();
  const ERglCullMode cullMode = mCullMode;
  SetCullMode(kCM_None);
  CGX::Begin(GX_TRIANGLESTRIP, GX_VTXFMT0, 4);
  CGX::Position3f32(x0, y0, 1.f);
  CGX::Color1u32(col.GetColor_u32());
  CGX::TexCoord2f32(u0, v1);
  CGX::Position3f32(x0 + w, y0, 1.f);
  CGX::Color1u32(col.GetColor_u32());
  CGX::TexCoord2f32(u1, v1);
  CGX::Position3f32(x0, y0 + h, 1.f);
  CGX::Color1u32(col.GetColor_u32());
  CGX::TexCoord2f32(u0, v0);
  CGX::Position3f32(x0 + w, y0 + h, 1.f);
  CGX::Color1u32(col.GetColor_u32());
  CGX::TexCoord2f32(u1, v0);
  CGX::End();
  SetCullMode(cullMode);
}
#endif

void CGraphics::EndRender2D(bool restoreLights) {
  if (restoreLights) {
    SetLightState(mLightsWereOn);
  }
  FlushProjection();
  mIsGXModelMatrixIdentity = false;
  SetModelMatrix(mModelMatrix);
}
#endif

void CGraphics::DrawPrimitive(ERglPrimitive primitive, const float* pos, const CVector3f& normal,
                              const CColor& col, int numVerts) {
  StreamBegin(primitive);
  StreamNormal(reinterpret_cast< const float* >(&normal));
  StreamColor(col);
  for (int i = 0; i < numVerts; ++i) {
    StreamVertex(pos + i * 3);
  }
  StreamEnd();
}

#define STREAM_PRIM_BUFFER_SIZE 240

#if NONMATCHING
// Bug fix: these should be 3 times larger to avoid overflow
// Likely the result of bad pointer arithmetic
#define NRM_BUFFER_ADDR(base) ((base) + ((STREAM_PRIM_BUFFER_SIZE + 1) * sizeof(Vec)))
#define TXT0_BUFFER_ADDR(base)                                                                     \
  (NRM_BUFFER_ADDR(base) + ((STREAM_PRIM_BUFFER_SIZE + 1) * sizeof(Vec)))
#else
#define NRM_BUFFER_ADDR(base) ((base) + ((STREAM_PRIM_BUFFER_SIZE + 1) * sizeof(float)))
#define TXT0_BUFFER_ADDR(base)                                                                     \
  (NRM_BUFFER_ADDR(base) + ((STREAM_PRIM_BUFFER_SIZE + 1) * sizeof(float)))
#endif
#define TXT1_BUFFER_ADDR(base)                                                                     \
  (TXT0_BUFFER_ADDR(base) + ((STREAM_PRIM_BUFFER_SIZE + 1) * sizeof(STextureCoordinate)))
#define CLR_BUFFER_ADDR(base)                                                                      \
  (TXT1_BUFFER_ADDR(base) + ((STREAM_PRIM_BUFFER_SIZE + 1) * sizeof(STextureCoordinate)))

static const uchar kHasNormals = 1;
static const uchar kHasColor = 2;
static const uchar kHasTexture = 4;

void CGraphics::StreamBegin(ERglPrimitive primitive) {
#if RSTL_PRIME1
  uchar* base = static_cast< uchar* >(LCGetBase());
#else
  uchar* base = static_cast< uchar* >(GetLockedCacheAllocationBase());
#endif
  vtxBuffer = reinterpret_cast< VecPtr >(base);
  nrmBuffer = reinterpret_cast< VecPtr >(NRM_BUFFER_ADDR(base));
  txtBuffer0 = reinterpret_cast< STextureCoordinate* >(TXT0_BUFFER_ADDR(base));
  txtBuffer1 = reinterpret_cast< STextureCoordinate* >(TXT1_BUFFER_ADDR(base));
  clrBuffer = reinterpret_cast< uint* >(CLR_BUFFER_ADDR(base));

  ResetVertexDataStream(true);
  mCurrentPrimitive = primitive;
  vtxDescr.mStreamFlags = kHasColor;
}

void CGraphics::StreamVertex(float x, float y, float z) {
  vtxDescr.mPosition.x = x;
  vtxDescr.mPosition.y = y;
  vtxDescr.mPosition.z = z;

  UpdateVertexDataStream();
}

void CGraphics::StreamVertex(const float* vtx) {
  vtxDescr.mPosition.x = vtx[0];
  vtxDescr.mPosition.y = vtx[1];
  vtxDescr.mPosition.z = vtx[2];

  UpdateVertexDataStream();
}

void CGraphics::StreamVertex(const CVector3f& vtx) {
  vtxDescr.mPosition.x = vtx.GetX();
  vtxDescr.mPosition.y = vtx.GetY();
  vtxDescr.mPosition.z = vtx.GetZ();

  UpdateVertexDataStream();
}

void CGraphics::StreamNormal(const float* nrm) {
  vtxDescr.mNormal.x = nrm[0];
  vtxDescr.mNormal.y = nrm[1];
  vtxDescr.mNormal.z = nrm[2];
  vtxDescr.mStreamFlags |= kHasNormals;
}

void CGraphics::StreamColor(uint color) {
  vtxDescr.mColor = color;
  vtxDescr.mStreamFlags |= kHasColor;
}

void CGraphics::StreamColor(const CColor& color) {
  vtxDescr.mColor = color.GetColor_u32();
  vtxDescr.mStreamFlags |= kHasColor;
}

void CGraphics::StreamColor(float r, float g, float b, float a) {
  // clang-format off
  vtxDescr.mColor = (static_cast< uchar >(r * 255.f) << 24) |

                   (static_cast< uchar >(g * 255.f) << 16) |
                   (static_cast< uchar >(b * 255.f) << 8) |
                   static_cast< uchar >(a * 255.f);
  // clang-format on
  vtxDescr.mStreamFlags |= kHasColor;
}

void CGraphics::StreamTexcoord(const CVector2f& uv) {
  vtxDescr.mTexCoord0.x = uv.GetX();
  vtxDescr.mTexCoord0.y = uv.GetY();
  vtxDescr.mStreamFlags |= kHasTexture;
  vtxDescr.mTextureUsed |= 1;
}

void CGraphics::StreamTexcoord(float u, float v) {
  vtxDescr.mTexCoord0.x = u;
  vtxDescr.mTexCoord0.y = v;
  vtxDescr.mStreamFlags |= kHasTexture;
  vtxDescr.mTextureUsed |= 1;
}

void CGraphics::StreamEnd() {
  if (mNumPrimitives != 0) {
    FlushStream();
  }
  vtxBuffer = nullptr;
  vtxDescr.mStreamFlags = 0;
  vtxDescr.mTextureUsed = 0;
  nrmBuffer = nullptr;
  txtBuffer0 = nullptr;
  txtBuffer1 = nullptr;
  clrBuffer = nullptr;
}

void CGraphics::SetLineWidth(float w, ERglTexOffset offs) {
  CGX::SetLineWidth(static_cast< uchar >(w * 6.f), static_cast< GXTexOffset >(offs));
}

void CGraphics::UpdateVertexDataStream() {
  ++mNumPrimitives;
  mpVtxBuffer->x = vtxDescr.mPosition.x;
  mpVtxBuffer->y = vtxDescr.mPosition.y;
  mpVtxBuffer->z = vtxDescr.mPosition.z;

  ++mpVtxBuffer;
  if ((vtxDescr.mStreamFlags & kHasNormals) != 0) {
    mpNrmBuffer->x = vtxDescr.mNormal.x;
    mpNrmBuffer->y = vtxDescr.mNormal.y;
    mpNrmBuffer->z = vtxDescr.mNormal.z;

    ++mpNrmBuffer;
  }
  if ((vtxDescr.mStreamFlags & kHasTexture) != 0) {
    mpTxtBuffer0->x = vtxDescr.mTexCoord0.x;
    mpTxtBuffer0->y = vtxDescr.mTexCoord0.y;

    ++mpTxtBuffer0;

    mpTxtBuffer1->x = vtxDescr.mTexCoord1.x;
    mpTxtBuffer1->y = vtxDescr.mTexCoord1.y;

    ++mpTxtBuffer1;
  }
  if ((vtxDescr.mStreamFlags & kHasColor) != 0) {
    *mpClrBuffer = vtxDescr.mColor;

    ++mpClrBuffer;
  }
  mJustReset = 0;
  if (mNumPrimitives == STREAM_PRIM_BUFFER_SIZE) {
    FlushStream();
    ResetVertexDataStream(false);
  }
}

void CGraphics::ResetVertexDataStream(bool initial) {
  mpVtxBuffer = vtxBuffer;
  mpNrmBuffer = nrmBuffer;
  mpTxtBuffer0 = txtBuffer0;
  mpTxtBuffer1 = txtBuffer1;
  mpClrBuffer = clrBuffer;

  mNumPrimitives = 0;

  if (initial) {
    return;
  }

  switch (mCurrentPrimitive) {
  case kP_TriangleFan:
    mpVtxBuffer = vtxBuffer + 1;
    memcpy(mpVtxBuffer, &vtxDescr.mPosition, sizeof(Vec));

    ++mpVtxBuffer;

    if ((vtxDescr.mStreamFlags & kHasNormals) != 0) {

      ++mpNrmBuffer;
      memcpy(mpNrmBuffer, &vtxDescr.mNormal, sizeof(Vec));

      ++mpNrmBuffer;
    }

    if ((vtxDescr.mStreamFlags & kHasTexture) != 0) {

      ++mpTxtBuffer0;
      memcpy(mpTxtBuffer0, &vtxDescr.mTexCoord0, sizeof(STextureCoordinate));

      ++mpTxtBuffer0;

      ++mpTxtBuffer1;
      memcpy(mpTxtBuffer1, &vtxDescr.mTexCoord1, sizeof(STextureCoordinate));

      ++mpTxtBuffer1;
    }

    if ((vtxDescr.mStreamFlags & kHasColor) != 0) {

      ++mpClrBuffer;
      *mpClrBuffer = vtxDescr.mColor;

      ++mpClrBuffer;
    }

    mNumPrimitives += 2;
    break;

  default:
    break;
  }

  mJustReset = 1;
}

void CGraphics::FlushStream() {
  GXVtxDescList descriptors[10];
  GXVtxDescList* next = descriptors;
  const GXVtxDescList position = {GX_VA_POS, GX_DIRECT};
  *next++ = position;
  if ((vtxDescr.mStreamFlags & kHasNormals) != 0) {
    const GXVtxDescList normal = {GX_VA_NRM, GX_DIRECT};
    *next++ = normal;
  }
  if ((vtxDescr.mStreamFlags & kHasColor) != 0) {
    const GXVtxDescList color = {GX_VA_CLR0, GX_DIRECT};
    *next++ = color;
  }
  if ((vtxDescr.mStreamFlags & kHasTexture) != 0) {
    const GXVtxDescList texture = {GX_VA_TEX0, GX_DIRECT};
    *next++ = texture;
  }
  const GXVtxDescList end = {GX_VA_NULL, GX_NONE};
  *next = end;
  CGX::SetVtxDescv(descriptors);
  SetTevStates(vtxDescr.mStreamFlags);
#if !RSTL_KYOTO_GRAPHICS_STREAM_VERTEX_DELAY
  FullRender();
#else
  if (sUseStreamVertexDelay) {
    FullRenderWithVertexDelay();
  } else {
    FullRender();
  }
#endif
}

void CGraphics::SetTevStates(uchar flags) {
  switch (flags) {
  case 0:
  case kHasNormals:
  case kHasColor:
  case kHasNormals | kHasColor:
    CGX::SetNumChans(1);
    CGX::SetNumTexGens(0);
    CGX::SetNumTevStages(1);
    CGX::SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    CGX::SetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    break;
  case kHasTexture:
  case kHasNormals | kHasTexture:
  case kHasColor | kHasTexture:
  case kHasNormals | kHasColor | kHasTexture:
    CGX::SetNumChans(1);
    if ((vtxDescr.mTextureUsed & 3) != 0) {

      CGX::SetNumTexGens(2);
    } else {
      CGX::SetNumTexGens(1);
    }
    CGX::SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    CGX::SetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
    break;
  }
  CGX::SetNumIndStages(0);
  CGX::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, false, GX_PTIDENTITY);
  CGX::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, false, GX_PTIDENTITY);

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
  switch (mLightingMode) {
  case 0:
    if ((flags & kHasColor) != 0) {
      SetLightingModeAndColor(3, CColor::White());
    }
    break;
  case 4:
    if ((flags & kHasColor) != 0) {
      SetLightingModeAndColor(3, mLightingColor);
    }
    break;
  case 1:
    if ((flags & kHasColor) != 0) {
      SetLightingModeAndColor(2, mLightingColor);
    }
    break;
  case 2:
    if ((flags & kHasColor) == 0) {
      SetLightingModeAndColor(1, mLightingColor);
    }
    break;
  case 3:
    if ((flags & kHasColor) == 0) {
      SetLightingModeAndColor(4, mLightingColor);
    }
    break;
  }
#else
  uint light = mLightActive;
  GXAttnFn attnFn = GX_AF_NONE;
  if (light != 0) {
    attnFn = GX_AF_SPOT;
  }
  GXDiffuseFn diffFn = GX_DF_NONE;
  if (light != 0) {
    diffFn = GX_DF_CLAMP;
  }
  CGX::SetChanCtrl(CGX::Channel0, light ? GX_ENABLE : GX_DISABLE, GX_SRC_REG,
                   (flags & kHasColor) ? GX_SRC_VTX : GX_SRC_REG, static_cast< GXLightID >(light),
                   diffFn, attnFn);
#endif
}

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
CGraphics::SLightingState CGraphics::CaptureLightingState() {
  SLightingState state(mLightingMode, mLightingColor, mLightActive);
  return state;
}

void CGraphics::RestoreLightingState(const SLightingState& state) {
  SetLightingModeAndColor(state.mMode, state.mColor);
  SetLightState(state.mLights);
}
#endif

#if RSTL_KYOTO_GRAPHICS_STREAM_VERTEX_DELAY
void CGraphics::FullRenderWithVertexDelay() {
  CGX::Begin(static_cast< GXPrimitive >(mCurrentPrimitive), GX_VTXFMT0, mNumPrimitives);
  switch (vtxDescr.mStreamFlags) {
  case 0:
    for (int i = 0; i < mNumPrimitives; i++) {
      CGX::Position3f32(vtxBuffer[i].x, vtxBuffer[i].y, vtxBuffer[i].z);
      DelayStreamVertex();
    }
    break;
  case kHasNormals:
    for (int i = 0; i < mNumPrimitives; i++) {
      CGX::Position3f32(vtxBuffer[i].x, vtxBuffer[i].y, vtxBuffer[i].z);
      CGX::Normal3f32(nrmBuffer[i].x, nrmBuffer[i].y, nrmBuffer[i].z);
      DelayStreamVertex();
    }
    break;
  case kHasColor:
    for (int i = 0; i < mNumPrimitives; i++) {
      CGX::Position3f32(vtxBuffer[i].x, vtxBuffer[i].y, vtxBuffer[i].z);
      CGX::Color1u32(clrBuffer[i]);
      DelayStreamVertex();
    }
    break;
  case kHasTexture:
    for (int i = 0; i < mNumPrimitives; i++) {
      CGX::Position3f32(vtxBuffer[i].x, vtxBuffer[i].y, vtxBuffer[i].z);
      CGX::TexCoord2f32(txtBuffer0[i].x, txtBuffer0[i].y);
      DelayStreamVertex();
    }
    break;
  case kHasNormals | kHasTexture:
    for (int i = 0; i < mNumPrimitives; i++) {
      CGX::Position3f32(vtxBuffer[i].x, vtxBuffer[i].y, vtxBuffer[i].z);
      CGX::Normal3f32(nrmBuffer[i].x, nrmBuffer[i].y, nrmBuffer[i].z);
      CGX::TexCoord2f32(txtBuffer0[i].x, txtBuffer0[i].y);
      DelayStreamVertex();
    }
    break;
  case kHasNormals | kHasColor:
    for (int i = 0; i < mNumPrimitives; i++) {
      CGX::Position3f32(vtxBuffer[i].x, vtxBuffer[i].y, vtxBuffer[i].z);
      CGX::Normal3f32(nrmBuffer[i].x, nrmBuffer[i].y, nrmBuffer[i].z);
      CGX::Color1u32(clrBuffer[i]);
      DelayStreamVertex();
    }
    break;
  case kHasColor | kHasTexture:
    for (int i = 0; i < mNumPrimitives; i++) {
      CGX::Position3f32(vtxBuffer[i].x, vtxBuffer[i].y, vtxBuffer[i].z);
      CGX::Color1u32(clrBuffer[i]);
      CGX::TexCoord2f32(txtBuffer0[i].x, txtBuffer0[i].y);
      DelayStreamVertex();
    }
    break;
  case kHasNormals | kHasColor | kHasTexture:
    for (int i = 0; i < mNumPrimitives; i++) {
      CGX::Position3f32(vtxBuffer[i].x, vtxBuffer[i].y, vtxBuffer[i].z);
      CGX::Normal3f32(nrmBuffer[i].x, nrmBuffer[i].y, nrmBuffer[i].z);
      CGX::Color1u32(clrBuffer[i]);
      CGX::TexCoord2f32(txtBuffer0[i].x, txtBuffer0[i].y);
      DelayStreamVertex();
    }
    break;
  }
  CGX::End();
}
#endif

void CGraphics::FullRender() {
  CGX::Begin(static_cast< GXPrimitive >(mCurrentPrimitive), GX_VTXFMT0, mNumPrimitives);
  switch (vtxDescr.mStreamFlags) {

  case 0:
    for (int i = 0; i < mNumPrimitives; i++) {
      const Vec& vtx = vtxBuffer[i];

      CGX::Position3f32(vtx.x, vtx.y, vtx.z);
    }
    break;
  case kHasNormals:
    for (int i = 0; i < mNumPrimitives; i++) {
      const Vec& vtx = vtxBuffer[i];

      CGX::Position3f32(vtx.x, vtx.y, vtx.z);
      const Vec& nrm = nrmBuffer[i];

      CGX::Normal3f32(nrm.x, nrm.y, nrm.z);
    }
    break;
  case kHasColor:
    for (int i = 0; i < mNumPrimitives; i++) {
      const Vec& vtx = vtxBuffer[i];

      CGX::Position3f32(vtx.x, vtx.y, vtx.z);
      CGX::Color1u32(clrBuffer[i]);
    }
    break;
  case kHasTexture:
    for (int i = 0; i < mNumPrimitives; i++) {
      const Vec& vtx = vtxBuffer[i];

      CGX::Position3f32(vtx.x, vtx.y, vtx.z);
      const STextureCoordinate& uv = txtBuffer0[i];

      CGX::TexCoord2f32(uv.x, uv.y);
    }
    break;
  case kHasNormals | kHasTexture:
    for (int i = 0; i < mNumPrimitives; i++) {
      const Vec& vtx = vtxBuffer[i];

      CGX::Position3f32(vtx.x, vtx.y, vtx.z);
      const Vec& nrm = nrmBuffer[i];

      CGX::Normal3f32(nrm.x, nrm.y, nrm.z);
      const STextureCoordinate& uv = txtBuffer0[i];

      CGX::TexCoord2f32(uv.x, uv.y);
    }
    break;
  case kHasNormals | kHasColor:
    for (int i = 0; i < mNumPrimitives; i++) {
      const Vec& vtx = vtxBuffer[i];

      CGX::Position3f32(vtx.x, vtx.y, vtx.z);
      const Vec& nrm = nrmBuffer[i];

      CGX::Normal3f32(nrm.x, nrm.y, nrm.z);
      CGX::Color1u32(clrBuffer[i]);
    }
    break;
  case kHasColor | kHasTexture:
    for (int i = 0; i < mNumPrimitives; i++) {
      const Vec& vtx = vtxBuffer[i];

      CGX::Position3f32(vtx.x, vtx.y, vtx.z);
      CGX::Color1u32(clrBuffer[i]);
      const STextureCoordinate& uv = txtBuffer0[i];

      CGX::TexCoord2f32(uv.x, uv.y);
    }
    break;
  case kHasNormals | kHasColor | kHasTexture:
    for (int i = 0; i < mNumPrimitives; i++) {
      const Vec& vtx = vtxBuffer[i];

      CGX::Position3f32(vtx.x, vtx.y, vtx.z);
      const Vec& nrm = nrmBuffer[i];

      CGX::Normal3f32(nrm.x, nrm.y, nrm.z);
      CGX::Color1u32(clrBuffer[i]);
      const STextureCoordinate& uv = txtBuffer0[i];

      CGX::TexCoord2f32(uv.x, uv.y);
    }
    break;
  default:
    RS_VERIFY_THROW(3370, false, false, "Invalid flags passed in vtxDesc");
    break;
  }
  CGX::End();
}

void CGraphics::SetDepthRange(float near, float far) {
  mDepthNear = near;
  mDepthFar = far;
  GXSetViewport(static_cast< float >(mViewport.mLeft), static_cast< float >(mViewport.mTop),
                static_cast< float >(mViewport.mWidth), static_cast< float >(mViewport.mHeight),
                mDepthNear, mDepthFar);
}

static inline GXTevStageID get_texture_unit(const ERglTevStage stage) {
#if RSTL_PRIME1 && RSTL_VERSION < RSTL_GM8P_00
  if (stage == kTS_Stage0) {
    return GX_TEVSTAGE0;
  } else if (stage == kTS_Stage1) {
    return GX_TEVSTAGE1;
  } else if (stage == kTS_Stage2) {
    return GX_TEVSTAGE2;
  } else if (stage == kTS_Stage3) {
    return GX_TEVSTAGE3;
  } else if (stage == kTS_Stage4) {
    return GX_TEVSTAGE4;
  } else if (stage == kTS_Stage5) {
    return GX_TEVSTAGE5;
  } else if (stage == kTS_Stage6) {
    return GX_TEVSTAGE6;
  } else if (stage == kTS_Stage7) {
    return GX_TEVSTAGE7;
  } else if (stage == kTS_Stage8) {
    return GX_TEVSTAGE8;
  } else if (stage == kTS_Stage9) {
    return GX_TEVSTAGE9;
  } else if (stage == kTS_Stage10) {
    return GX_TEVSTAGE10;
  } else if (stage == kTS_Stage11) {
    return GX_TEVSTAGE11;
  } else if (stage == kTS_Stage12) {
    return GX_TEVSTAGE12;
  } else if (stage == kTS_Stage13) {
    return GX_TEVSTAGE13;
  } else if (stage == kTS_Stage14) {
    return GX_TEVSTAGE14;
  }
  // wtf?
  return static_cast< GXTevStageID >(stage == kTS_Stage15 ? GX_TEVSTAGE15 : 0);
#else
  return static_cast< GXTevStageID >(stage);
#endif
}

void CGraphics::SetTevOp(ERglTevStage stage, const CTevCombiners::CTevPass& pass) {
  CTevCombiners::SetupPass(get_texture_unit(stage), pass);
}

#if !RSTL_PRIME1
void CGraphics::SetTevRegisterColor(int index, const CColor& color) {
  CTevCombiners::SetTevRegisterColor(index, color);
}
#endif

void CGraphics::SetFog(ERglFogMode mode, float startz, float endz, const CColor& color) {
  CGX::SetFog(static_cast< GXFogType >(mode), startz, endz, mProj.GetNear(), mProj.GetFar(),
              color.GetGXColor());
}

void CGraphics::ResetGfxStates() { sRenderState.Set(0); }

void CGraphics::SetDefaultVtxAttrFmt() {
  CGX::SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
  CGX::SetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
  CGX::SetVtxAttrFmt(GX_VTXFMT2, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
  CGX::SetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
  CGX::SetVtxAttrFmt(GX_VTXFMT1, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 14);
  CGX::SetVtxAttrFmt(GX_VTXFMT2, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 14);
  CGX::SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
  CGX::SetVtxAttrFmt(GX_VTXFMT1, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
  CGX::SetVtxAttrFmt(GX_VTXFMT2, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
  CGX::SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
  CGX::SetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
  CGX::SetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX0, GX_TEX_ST, GX_U16, 15);
  for (int i = 1; i <= 7; ++i) {
    GXAttr attr = static_cast< GXAttr >(GX_VA_TEX0 + i);
    CGX::SetVtxAttrFmt(GX_VTXFMT0, attr, GX_TEX_ST, GX_F32, 0);
    CGX::SetVtxAttrFmt(GX_VTXFMT1, attr, GX_TEX_ST, GX_F32, 0);
    CGX::SetVtxAttrFmt(GX_VTXFMT2, attr, GX_TEX_ST, GX_F32, 0);
  }
}

void CGraphics::LoadDolphinSpareTexture(int width, int height, GXTexFmt fmt,
                                        RSTL_ECHOES_CONST void* data,

                                        GXTexMapID texId
#if RSTL_KYOTO_SPARE_TEXTURE_FILTER
                                        ,
                                        GXTexFilter filter
#endif
) {
#if !RSTL_KYOTO_SPARE_TEXTURE_FILTER
  GXTexFilter filter = GX_NEAR;
#endif
  GXTexObj texObj;
  GXInitTexObj(&texObj, data != nullptr ? data : mpSpareBuffer, width, height, fmt, GX_CLAMP,
               GX_CLAMP, GX_DISABLE);
  CGX::InitTexObjLOD(&texObj, filter, filter, 0.f, 0.f, 0.f, GX_DISABLE, GX_DISABLE, GX_ANISO_1);
  CGX::LoadTexObj(&texObj, texId);
  IF_TARGET_PC(CGX::DestroyTexObj(&texObj));
  CTexture::InvalidateTexmap(texId);
  if (texId == GX_TEXMAP7) {
    CGX::InvalidateTexRegion(&mTexRegions[0]);
  }
}

void CGraphics::LoadDolphinSpareTexture(int width, int height, GXCITexFmt fmt, GXTlut tlut,
                                        void* data, GXTexMapID texId
#if RSTL_KYOTO_SPARE_CI_TEXTURE_FILTER
                                        ,
                                        GXTexFilter filter
#endif
) {
#if !RSTL_KYOTO_SPARE_CI_TEXTURE_FILTER
  GXTexFilter filter = GX_NEAR;
#endif
  GXTexObj texObj;
  GXInitTexObjCI(&texObj, data != nullptr ? data : mpSpareBuffer, width, height, fmt, GX_CLAMP,
                 GX_CLAMP, GX_DISABLE, tlut);
  CGX::InitTexObjLOD(&texObj, filter, filter, 0.f, 0.f, 0.f, GX_DISABLE, GX_DISABLE, GX_ANISO_1);
  CGX::LoadTexObj(&texObj, texId);
  IF_TARGET_PC(CGX::DestroyTexObj(&texObj));
  CTexture::InvalidateTexmap(texId);
  if (texId == GX_TEXMAP7) {
#if RSTL_PRIME1
    CGX::InvalidateTexRegion(&mTexRegions[0]);
#else
    CGX::InvalidateTexRegion(&mTexRegionsCI[0]);
#endif
  }
}

void CGraphics::TickRenderTimings() {
  mRenderTimings = (mRenderTimings + 1) % (900 * 60);
  mSecondsMod900 = static_cast< float >(mRenderTimings) / 60.f;
}

float CGraphics::GetSecondsMod900() {
  if (mpExternalTimeProvider != nullptr) {
    return mpExternalTimeProvider->GetSecondsMod900();
  }
  return mSecondsMod900;
}

void CGraphics::SetExternalTimeProvider(CTimeProvider* timeProvider) {
  mpExternalTimeProvider = timeProvider;
}

void CGraphics::FlushProjection() {
  float right = mProj.GetRight();
  float left = mProj.GetLeft();
  float top = mProj.GetTop();
  float bottom = mProj.GetBottom();
  float near = mProj.GetNear();
  float far = mProj.GetFar();
  if (mProj.IsPerspective()) {
    Mtx44 mtx;
    MTXFrustum(mtx, top, bottom, left, right, near, far);
    CGX::SetProjection(mtx, GX_PERSPECTIVE);
  } else {
    Mtx44 mtx;
    MTXOrtho(mtx, top, bottom, left, right, near, far);
    CGX::SetProjection(mtx, GX_ORTHOGRAPHIC);
  }
}

const CGraphics::CProjectionState& CGraphics::GetProjectionState() { return mProj; }

void CGraphics::SetProjectionState(const CProjectionState& proj) {
  mProj = proj;
  FlushProjection();
}

#if RSTL_PRIME1
CGraphics::CClippedScreenRect
CGraphics::ClipScreenRectFromVS(const CVector3f& p1, const CVector3f& p2, ETexelFormat fmt) {
  if (!p1.IsNonZero() || !p2.IsNonZero()) {
    return CClippedScreenRect();
  }
  if (p1.GetY() < GetProjectionState().GetNear() || p2.GetY() < GetProjectionState().GetNear()) {
    return CClippedScreenRect();
  }
  if (p1.GetY() > GetProjectionState().GetFar() || p2.GetY() > GetProjectionState().GetFar()) {
    return CClippedScreenRect();
  }

  CVector2i p1p = ProjectPoint(p1);
  CVector2i p2p = ProjectPoint(p2);

  int minX = rstl::min_val(p1p.GetX(), p2p.GetX());
  int minY = rstl::min_val(p1p.GetY(), p2p.GetY());

  int maxX = p1p.GetX() - p2p.GetX();
  int maxY = p1p.GetY() - p2p.GetY();
  if (maxX < 0) {
    maxX = -maxX;
  }
  if (maxY < 0) {
    maxY = -maxY;
  }

  int left = minX & ~1;
  if (left >= mViewport.mLeft + mViewport.mWidth) {
    return CClippedScreenRect();
  }
  int right = minX + maxX + 2 & ~1;
  if (right <= mViewport.mLeft) {
    return CClippedScreenRect();
  }
  left = rstl::max_val(left, mViewport.mLeft) & ~1;
  right = rstl::min_val(right, mViewport.mLeft + mViewport.mWidth) + 1 & ~1;

  int top = minY & ~1;
  if (top >= mViewport.mTop + mViewport.mHeight) {
    return CClippedScreenRect();
  }
  int bottom = minY + maxY + 2 & ~1;
  if (bottom <= mViewport.mTop) {
    return CClippedScreenRect();
  }
  top = rstl::max_val(top, mViewport.mTop) & ~1;
  bottom = rstl::min_val(bottom, mViewport.mTop + mViewport.mHeight) + 1 & ~1;

  float minV = CCast::LtoF(minY - top) / CCast::LtoF(bottom - top);
  float maxV = CCast::LtoF(maxY + (minY - top) + 1) / CCast::LtoF(bottom - top);

  int texAlign = 4;
  switch (fmt) {
  case kTexelFormat_I8:
    texAlign = 8;
    break;
  case kTexelFormat_IA8:
  case kTexelFormat_RGB565:
  case kTexelFormat_RGB5A3:
    texAlign = 4;
    break;
  case kTexelFormat_RGBA8:
    texAlign = 2;
    break;
  }
  int texWidth = texAlign + (right - left) - 1 & ~(texAlign - 1);
  float minU = CCast::LtoF(minX - left) / CCast::LtoF(texWidth);
  float maxU = CCast::LtoF(maxX + (minX - left) + 1) / CCast::LtoF(texWidth);
  return CClippedScreenRect(left, top, right - left, bottom - top, texWidth, minU, maxU, minV,
                            maxV);
}

CGraphics::CClippedScreenRect
CGraphics::ClipScreenRectFromMS(const CVector3f& p1, const CVector3f& p2, ETexelFormat fmt) {
  return ClipScreenRectFromVS(mViewMatrix.TransposeMultiply(mModelMatrix * p1),
                              mViewMatrix.TransposeMultiply(mModelMatrix * p2), fmt);
}
#endif

#if !RSTL_PRIME1
CGraphics::CClippedScreenQuad
CGraphics::ClipScreenQuadFromVS(const CVector3f& p1, const CVector3f& p2, const CVector3f& p3,
                                const CVector3f& p4, ETexelFormat fmt) {
  if (p1.GetY() < GetProjectionState().GetNear() || p2.GetY() < GetProjectionState().GetNear() ||
      p3.GetY() < GetProjectionState().GetNear() || p4.GetY() < GetProjectionState().GetNear()) {
    return CClippedScreenQuad();
  }
  if (p1.GetY() > GetProjectionState().GetFar() || p2.GetY() > GetProjectionState().GetFar() ||
      p3.GetY() > GetProjectionState().GetFar() || p4.GetY() > GetProjectionState().GetFar()) {
    return CClippedScreenQuad();
  }

  rstl::reserved_vector< CVector2f, 4 > texCoords;
  rstl::reserved_vector< CVector2i, 4 > points;
  points.push_back(ProjectPoint(p1));
  points.push_back(ProjectPoint(p2));
  points.push_back(ProjectPoint(p3));
  points.push_back(ProjectPoint(p4));
  int minX = rstl::min_val(rstl::min_val(points[0].GetX(), points[1].GetX()),
                           rstl::min_val(points[2].GetX(), points[3].GetX()));
  int minY = rstl::min_val(rstl::min_val(points[0].GetY(), points[1].GetY()),
                           rstl::min_val(points[2].GetY(), points[3].GetY()));
  int maxX = rstl::max_val(rstl::max_val(points[0].GetX(), points[1].GetX()),
                           rstl::max_val(points[2].GetX(), points[3].GetX()));
  int maxY = rstl::max_val(rstl::max_val(points[0].GetY(), points[1].GetY()),
                           rstl::max_val(points[2].GetY(), points[3].GetY()));
  const CViewport& vp = mViewport;
  const int width = maxX - minX;
  const int height2 = maxY - minY;
  const int vpLeft = vp.mLeft;
  const int vpWidth = vp.mWidth;
  const int vpTop = vp.mTop;
  const int vpHeight = vp.mHeight;

  int left = minX & ~1;
  if (left >= vpLeft + vpWidth) {
    return CClippedScreenQuad();
  }
  int right = (minX + width + 2) & ~1;
  if (right <= vpLeft) {
    return CClippedScreenQuad();
  }
  left = rstl::max_val(left, vpLeft) & ~1;
  right = (rstl::min_val(right, vpLeft + vpWidth) + 1) & ~1;

  int top = minY & ~1;
  if (top >= vpTop + vpHeight) {
    return CClippedScreenQuad();
  }
  int bottom = (minY + height2 + 2) & ~1;
  if (bottom <= vpTop) {
    return CClippedScreenQuad();
  }
  top = rstl::max_val(top, vpTop) & ~1;
  bottom = (rstl::min_val(bottom, vpTop + vpHeight) + 1) & ~1;

  int texAlign = 4;
  switch (fmt) {
  case kTexelFormat_I8:
    texAlign = 8;
    break;
  case kTexelFormat_IA8:
  case kTexelFormat_RGB565:
  case kTexelFormat_RGB5A3:
    texAlign = 4;
    break;
  case kTexelFormat_RGBA8:
    texAlign = 2;
    break;
  }
  const int texWidth = (right - left + texAlign - 1) & ~(texAlign - 1);
  if (left + texWidth > mViewport.mWidth) {
    left = mViewport.mWidth - texWidth;
  }
  for (int i = 0; i < 4; ++i) {
    texCoords.push_back(CVector2f(float(points[i].GetX() - left) / float(texWidth - 1),
                                  float(points[i].GetY() - top) / float(bottom - top - 1)));
  }
  return CClippedScreenQuad(left, top, right - left, texWidth, bottom - top, texCoords);
}

CGraphics::CClippedScreenQuad
CGraphics::ClipScreenQuadFromMS(const CVector3f& p1, const CVector3f& p2, const CVector3f& p3,
                                const CVector3f& p4, ETexelFormat fmt) {
  return ClipScreenQuadFromVS(mViewMatrix.TransposeMultiply(mModelMatrix * p1),
                              mViewMatrix.TransposeMultiply(mModelMatrix * p2),
                              mViewMatrix.TransposeMultiply(mModelMatrix * p3),
                              mViewMatrix.TransposeMultiply(mModelMatrix * p4), fmt);
}
#endif

float CGraphics::GetFPS() {
  BOOL level = OSDisableInterrupts();
  float value = rstl::min_val(mFramesPerSecond, mLastFramesPerSecond);
  OSRestoreInterrupts(level);
  return value;
}

void CGraphics::SetUseVideoFilter(RSTL_KYOTO_SCALAR_PARAM_CONST bool b) {
  IF_TARGET_PC(const auto& mRenderModeObj = metaforce::GetRenderMode());
  mUseVideoFilter = b;
  CGX::SetCopyFilter(mRenderModeObj.aa, mRenderModeObj.sample_pattern, static_cast< GXBool >(b ? GX_ENABLE : GX_DISABLE),
                  mRenderModeObj.vfilter);
}

bool CGraphics::GetUseVideoFilter() { return mUseVideoFilter; }

int CGraphics::GetFrameCounter() { return mFrameCounter; }

CVector2i CGraphics::ProjectPoint(const CVector3f& point) {
  CVector3f vec = GetPerspectiveProjectionMatrix().MultiplyOneOverW(point);
  vec.SetX(vec.GetX() * GetViewport().mHalfWidth + GetViewport().mHalfWidth);
  vec.SetY(-vec.GetY() * GetViewport().mHalfHeight + GetViewport().mHalfHeight);
  return CVector2i(CCast::FtoL(vec.GetX()), CCast::FtoL(vec.GetY()));
}

void CGraphics::SetProgressiveMode(bool progressive) {
  IF_TARGET_PC(auto& mRenderModeObj = metaforce::GetRenderMode());
  const bool wasProgressive = GetProgressiveMode();
#if RSTL_KYOTO_PAL_VIDEO
  OSSetEuRgb60Mode(progressive);
#else
  OSSetProgressiveMode(progressive ? OS_PROGRESSIVE_MODE_ON : OS_PROGRESSIVE_MODE_OFF);
#endif
  if (progressive == wasProgressive) {
    return;
  }

  VISetBlack(TRUE);
  VIFlush();
#if !RSTL_KYOTO_PAL_VIDEO
  VIWaitForRetrace();
#endif
#if !RSTL_KYOTO_GRAPHICS_CORRUPTION
  for (int i = 0; i < 10; ++i) {
    VIWaitForRetrace();
  }
#endif
#if RSTL_KYOTO_PAL_VIDEO
  ConfigureVideoMode(false, progressive);
  ConfigureFrameBuffer();
  for (int i = 0; i < 10; ++i) {
    VIWaitForRetrace();
  }
  VISetBlack(FALSE);
  VIFlush();
  VIWaitForRetrace();
#else
  if (progressive) {
    mRenderModeObj.viTVmode = VI_TVMODE_NTSC_PROG;
    mRenderModeObj.xFBmode = VI_XFBMODE_SF;
#if RSTL_PRIME1
    const u8 vfilter[7] = {0x04, 0x04, 0x10, 0x10, 0x10, 0x04, 0x04};
    memcpy(mRenderModeObj.vfilter, vfilter, 7);
#else
    SetProgressiveFilter(mRenderModeObj);
#endif
  } else {
    mRenderModeObj.viTVmode = VI_TVMODE_NTSC_INT;
    mRenderModeObj.xFBmode = VI_XFBMODE_DF;
    memcpy(mRenderModeObj.vfilter, IF_TARGET_PC_OR(metaforce::GetGXNtsc480IntDf()->vfilter, GXNtsc480IntDf.vfilter), 7);
  }
  CGX::SetCopyFilter(mRenderModeObj.aa, mRenderModeObj.sample_pattern, GX_ENABLE,
                  mRenderModeObj.vfilter);

  VIConfigure(&mRenderModeObj);
  VISetBlack(TRUE);
  VIFlush();
#if !RSTL_KYOTO_GRAPHICS_CORRUPTION
  for (int i = 0; i < 100; ++i) {
    VIWaitForRetrace();
  }
#endif
  VISetBlack(FALSE);
  VIFlush();
  for (int i = 0; i < 2; ++i) {
    VIWaitForRetrace();
  }
#endif
}

#if !RSTL_PRIME1
int CGraphics::GetScreenBottomMargin() { return Is50Hz() ? 50 : 44; }
#endif

void CGraphics::BlankScreen() {
  mFirstFrame = false;
  VISetBlack(TRUE);
  VIFlush();
  VIWaitForRetrace();
}

bool CGraphics::GetProgressiveMode() {
#if RSTL_KYOTO_PAL_VIDEO
  return VIGetTvFormat() == VI_EURGB60;
#else
  IF_TARGET_PC(const auto& mRenderModeObj = metaforce::GetRenderMode());
  return mRenderModeObj.viTVmode == VI_TVMODE_NTSC_PROG;
#endif
}

#if RSTL_PRIME1 || RSTL_VERSION != RSTL_G2MP
bool CGraphics::CanSetProgressiveMode() {
#if RSTL_KYOTO_PAL_VIDEO
  return true;
#else
  return VIGetDTVStatus() != 0;
#endif
}

bool CGraphics::GetProgressiveDefault() {
#if RSTL_KYOTO_PAL_VIDEO
  return OSGetEuRgb60Mode() == 1;
#else
  return OSGetProgressiveMode() == OS_PROGRESSIVE_MODE_ON;
#endif
}
#endif

void CGraphics::GetScreenPosition(int* stretch, int* xOffset, int* yOffset) {
  if (stretch != nullptr) {
    *stretch = mScreenStretch;
  }
  if (xOffset != nullptr) {
    *xOffset = mScreenPositionX;
  }
  if (yOffset != nullptr) {
    *yOffset = mScreenPositionY;
  }
}

void CGraphics::SetScreenPosition(int stretch, int xOffset, int yOffset) {
  IF_TARGET_PC(auto& mRenderModeObj = metaforce::GetRenderMode());
  int stretchChange = stretch - mScreenStretch;
  int xChange = xOffset - mScreenPositionX;
  int yChange = yOffset - mScreenPositionY;
  if (stretchChange == 0 && xChange == 0 && yChange == 0) {
    return;
  }
  mRenderModeObj.viWidth += stretchChange * 2;
  mRenderModeObj.viXOrigin += xChange - stretchChange;
  mRenderModeObj.viYOrigin += yChange;
  VIConfigure(&mRenderModeObj);
  VIFlush();
  mScreenStretch = stretch;
  mScreenPositionX = xOffset;
  mScreenPositionY = yOffset;
}

void CGraphics::SetIsBeginSceneClearFb(bool b) { mIsBeginSceneClearFb = b; }

#if !RSTL_PRIME1
void CGraphics::SetUseNormalMatrix(bool enabled) {
  if (mUseNormalMatrix != enabled) {
    mUseNormalMatrix = enabled;
    if (enabled) {
      SetViewMatrix();
    }
  }
}
#endif

#if RSTL_KYOTO_GRAPHICS_STREAM_VERTEX_DELAY
void CGraphics::SetUseStreamVertexDelay(bool enabled) { sUseStreamVertexDelay = enabled; }
#endif

#if !RSTL_PRIME1 && IS_TARGET_PC
CGraphicsSys::CGraphicsSys(const COsContext& osContext MEMORY_SYS_ARGUMENT_CONST_DECL) {
  if (mGraphicsInitialized != true) {
    mGraphicsInitialized = CGraphics::Startup(osContext);
  }
}
#endif

#if RSTL_KYOTO_GRAPHICS_ARENA && !IS_TARGET_PC
CGraphicsSys::CGraphicsSys(const COsContext& osContext MEMORY_SYS_ARGUMENT_CONST_DECL, bool progressive){
  if (mGraphicsInitialized != true) {
    mGraphicsInitialized = CGraphics::Startup(osContext, progressive);
  }
}
#endif

#if !RSTL_KYOTO_GRAPHICS_ARENA
CGraphicsSys::CGraphicsSys(const COsContext& osContext MEMORY_SYS_ARGUMENT_CONST_DECL, uint fifoSize, void* fifoBase) {
  if (mGraphicsInitialized != true) {
    mGraphicsInitialized = CGraphics::Startup(osContext, fifoSize, fifoBase);
  }
}
#endif

CGraphicsSys::~CGraphicsSys() {
  if (mGraphicsInitialized == true) {
    CGraphics::Shutdown();
    mGraphicsInitialized = false;
  }
}

#if RSTL_KYOTO_GRAPHICS_CORRUPTION
void CGraphics::SDrawSyncState::Poll() {
  ushort gotten = CGX::ReadDrawSync();
  if (gotten < mGotten) {
    mWrapped = false;
  }
  mGotten = gotten;
}

u64 CGraphics::SDrawSyncState::IssueToken() {
  uint start = OSGetTime();
  for (;;) {
    uint now = OSGetTime();
    if (static_cast< ushort >(mIssued + 1) != mGotten) {
      break;
    }
    if (OSTicksToMilliseconds(now - start) > 500) {
      CInterruptGuard guard;
      ushort gotten = CGX::ReadDrawSync();
      RS_DEBUGGER_PRINT("******************************\n");
      RS_DEBUGGER_PRINT("** HACKED BREAK At token: %u, Last gotten: %u last issued: %u\n", gotten,
                        mGotten, mIssued);
      RS_DEBUGGER_PRINT("******************************\n");
      mBase += 0x10000;
      start = now;
      mWrapped = false;
      mIssued = gotten;
      mGotten = gotten;
    }
    Poll();
  }
  CInterruptGuard guard;
  ushort next = mIssued + 1;
  if (next < mIssued) {
    mWrapped = true;
    mBase += 0x10000;
  }
  mIssued = next;
  CGX::SetDrawSync(next);
  return mBase + static_cast< uint >(mIssued);
}

bool CGraphics::SDrawSyncState::IsTokenComplete(u64 token) {
  CInterruptGuard guard;
  Poll();
  u64 current = mBase + mGotten;
  if (mWrapped) {
    current -= 0x10000;
  }
  return current >= token;
}

u64 CGraphics::IssueCurrentDrawSyncToken() { return sDrawSyncState.data().IssueToken(); }

bool CGraphics::QueryCurrentDrawSyncToken(u64 token) {
  return sDrawSyncState.data().IsTokenComplete(token);
}

rstl::auto_ptr< IConnection > CGraphics::ConnectDrawDoneCallback(TFunctor0 callback) {
  return sDrawDoneSignal.Connect(callback);
}

#if RSTL_RETAIL_CORRUPTION
void CGraphics::AlphaSetCurrentAlphaBufferType(NGraphics::EAlphaBufferType context)
#else
void CGraphics::SelectAlphaContext(int context)
#endif
{
  if (sAlphaContexts[context].mAlphaUpdate != sAlphaContexts[mCurrentAlphaContext].mAlphaUpdate) {
    CGX::SetAlphaUpdate(sAlphaContexts[context].mAlphaUpdate);
  }
#if RSTL_RETAIL_CORRUPTION
  CGX::SetDstAlpha(sAlphaContexts[context].mDstAlphaEnable, sAlphaContexts[context].mDstAlpha);
#else
  CGX::SetDstAlpha(sAlphaContexts[context].mDstAlphaEnable,
                   sAlphaContexts[context].mDstAlphaEnable);
#endif
  mCurrentAlphaContext = context;
}

int CGraphics::GetAlphaContext() { return mCurrentAlphaContext; }

void CGraphics::DisableDestinationAlpha(int context) {
  sAlphaContexts[context].mDstAlphaEnable = false;
  if (mCurrentAlphaContext == context) {
    CGX::SetDstAlpha(false, 0);
    if (!sAlphaContexts[context].mAlphaUpdate) {
      CGX::SetAlphaUpdate(true);
      sAlphaContexts[context].mAlphaUpdate = true;
    }
  }
}

void CGraphics::EnableDestinationAlpha(int context, uchar alpha) {
  sAlphaContexts[context].mDstAlphaEnable = true;
  sAlphaContexts[context].mDstAlpha = alpha;
  if (mCurrentAlphaContext == context) {
    CGX::SetDstAlpha(true, alpha);
    if (!sAlphaContexts[context].mAlphaUpdate) {
      CGX::SetAlphaUpdate(true);
      sAlphaContexts[context].mAlphaUpdate = true;
    }
  }
}

void CGraphics::DisableAlphaUpdate(int context) {
  if (sAlphaContexts[context].mAlphaUpdate) {
    sAlphaContexts[context].mAlphaUpdate = false;
    if (mCurrentAlphaContext == context) {
      CGX::SetAlphaUpdate(false);
    }
  }
}

CGraphics::SAlphaContextState& CGraphics::GetAlphaContextState(int context) {
  return sAlphaContexts[context];
}

void CGraphics::RestoreAlphaContextState(int context, const SAlphaContextState& state) {
  if (context == mCurrentAlphaContext) {
    if (state.mAlphaUpdate != sAlphaContexts[context].mAlphaUpdate) {
      CGX::SetAlphaUpdate(state.mAlphaUpdate);
    }
#if RSTL_RETAIL_CORRUPTION
    CGX::SetDstAlpha(state.mDstAlphaEnable, state.mDstAlpha);
#else
    CGX::SetDstAlpha(state.mDstAlphaEnable, state.mDstAlphaEnable);
#endif
  }
  sAlphaContexts[context] = state;
}

#if !RSTL_RETAIL_CORRUPTION
CGraphics::CAlphaContextGuard::CAlphaContextGuard(int context)
: mState(GetAlphaContextState(context)), mContext(context) {}

CGraphics::CAlphaContextGuard::~CAlphaContextGuard() { RestoreAlphaContextState(mContext, mState); }

CGraphics::CAlphaContextsGuard::CAlphaContextsGuard() : mPreviousContext(GetAlphaContext()) {
  for (int i = 0; i < 3; ++i) {
    mStates.push_back(GetAlphaContextState(i));
  }
}

CGraphics::CAlphaContextsGuard::~CAlphaContextsGuard() {
  for (int i = 0; i < 3; ++i) {
    RestoreAlphaContextState(i, mStates[i]);
  }
  const int& previousContext = mPreviousContext;
  if (mPreviousContext != GetAlphaContext()) {
    SelectAlphaContext(previousContext);
  }
}
#endif
#endif

CGraphics::CRenderState::CRenderState() {
  x0_ = 0;
  x4_ = 0;
}

void CGraphics::CRenderState::Flush() {}

#if !IS_TARGET_PC
int CGraphics::CRenderState::SetVtxState(const float* pos, const float* nrm, const uint* clr) {
  CGX::SetArray(GX_VA_POS, pos, 12);
  CGX::SetArray(GX_VA_NRM, nrm, 12);
  CGX::SetArray(GX_VA_CLR0, clr, 4);
  int result = 1;
  if (nrm != nullptr) {
    result |= 2;
  }
  if (clr != nullptr) {
    result |= 16;
  }
  return result;
}
#endif

void CGraphics::CRenderState::ResetFlushAll() {
  x0_ = 0;
#if IS_TARGET_PC
  CGX::SetArray(GX_VA_POS, nullptr, 12, 0, false);
  CGX::SetArray(GX_VA_NRM, nullptr, 12, 0, false);
  CGX::SetArray(GX_VA_CLR0, nullptr, 4, 0, false);
  for (int i = 0; i < 8; i++) {
    CGX::SetArray(static_cast< GXAttr >(GX_VA_TEX0 + i), nullptr, 8, 0, false);
  }
#else
  SetVtxState(nullptr, nullptr, nullptr);
  for (int i = 0; i < 8; i++) {
    CGX::SetArray(static_cast< GXAttr >(GX_VA_TEX0 + i), nullptr, 8);
  }
#endif
  Flush();
}

#if RSTL_PRIME1
static CVector2f GetRender2DPosition(int x, int y) {
  const CViewport& viewport = CGraphics::GetViewport();
  return CVector2f(x - viewport.mWidth / 2, y - viewport.mHeight / 2);
}
#endif
