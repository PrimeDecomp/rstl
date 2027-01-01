#ifndef _CGRAPHICS
#define _CGRAPHICS
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "Kyoto/CTimeProvider.hpp"
#include "Kyoto/Graphics/CColor.hpp"
#include "Kyoto/Graphics/CLight.hpp"
#include "Kyoto/Graphics/CTevCombiners.hpp"
#include "Kyoto/Graphics/CTexture.hpp"
#include "Kyoto/Math/CMatrix4f.hpp"
#include "Kyoto/Math/CTransform4f.hpp"
#include "Kyoto/Math/CVector2i.hpp"
#include "Kyoto/Math/CVector3f.hpp"
#include "rstl/auto_ptr.hpp"
#include "rstl/reserved_vector.hpp"

#include "dolphin/gx.h"
#include "dolphin/mtx.h"

#include "Kyoto/Graphics/ERglFogMode.hpp"

#if defined(TARGET_PC)
#include "Metaforce/Display.hpp"
#endif

class COsContext;
#if RSTL_PRIME1
extern bool sIs50Hz;
#endif
class IConnection;
class TFunctor0;

enum ERglTevStage {
  kTS_Stage0,
  kTS_Stage1,
  kTS_Stage2,
  kTS_Stage3,
  kTS_Stage4,
  kTS_Stage5,
  kTS_Stage6,
  kTS_Stage7,
  kTS_Stage8,
  kTS_Stage9,
  kTS_Stage10,
  kTS_Stage11,
  kTS_Stage12,
  kTS_Stage13,
  kTS_Stage14,
  kTS_Stage15,
  kTS_MaxStage,
};

enum ERglPrimitive {
  kP_Quads = GX_QUADS,
  kP_Triangles = GX_TRIANGLES,
  kP_TriangleStrip = GX_TRIANGLESTRIP,
  kP_TriangleFan = GX_TRIANGLEFAN,
  kP_Lines = GX_LINES,
  kP_LineStrip = GX_LINESTRIP,
  kP_Points = GX_POINTS,
};

enum ERglBlendMode {
  kBM_None = GX_BM_NONE,
  kBM_Blend = GX_BM_BLEND,
  kBM_Logic = GX_BM_LOGIC,
  kBM_Subtract = GX_BM_SUBTRACT,
  kBM_Max = GX_MAX_BLENDMODE,
};

enum ERglBlendFactor {
  kBF_Zero = GX_BL_ZERO,
  kBF_One = GX_BL_ONE,
  kBF_SrcColor = GX_BL_SRCCLR,
  kBF_InvSrcColor = GX_BL_INVSRCCLR,
  kBF_SrcAlpha = GX_BL_SRCALPHA,
  kBF_InvSrcAlpha = GX_BL_INVSRCALPHA,
  kBF_DstAlpha = GX_BL_DSTALPHA,
  kBF_InvDstAlpha = GX_BL_INVDSTALPHA,
  kBF_DstColor = GX_BL_DSTCLR,
  kBF_InvDstColor = GX_BL_INVDSTCLR,
};

enum ERglLogicOp {
  kLO_Clear = GX_LO_CLEAR,
  kLO_And = GX_LO_AND,
  kLO_RevAnd = GX_LO_REVAND,
  kLO_Copy = GX_LO_COPY,
  kLO_InvAnd = GX_LO_INVAND,
  kLO_NoOp = GX_LO_NOOP,
  kLO_Xor = GX_LO_XOR,
  kLO_Or = GX_LO_OR,
  kLO_Nor = GX_LO_NOR,
  kLO_Equiv = GX_LO_EQUIV,
  kLO_Inv = GX_LO_INV,
  kLO_RevOr = GX_LO_REVOR,
  kLO_InvCopy = GX_LO_INVCOPY,
  kLO_InvOr = GX_LO_INVOR,
  kLO_NAnd = GX_LO_NAND,
  kLO_Set = GX_LO_SET,
};

enum ERglAlphaFunc {
  kAF_Never = GX_NEVER,
  kAF_Less = GX_LESS,
  kAF_Equal = GX_EQUAL,
  kAF_LEqual = GX_LEQUAL,
  kAF_Greater = GX_GREATER,
  kAF_NEqual = GX_NEQUAL,
  kAF_GEqual = GX_GEQUAL,
  kAF_Always = GX_ALWAYS,
};

enum ERglAlphaOp {
  kAO_And = GX_AOP_AND,
  kAO_Or = GX_AOP_OR,
  kAO_Xor = GX_AOP_XOR,
  kAO_XNor = GX_AOP_XNOR,
  kAO_Max = GX_MAX_ALPHAOP,
};

enum ERglEnum {
  kE_Never = GX_NEVER,
  kE_Less = GX_LESS,
  kE_Equal = GX_EQUAL,
  kE_LEqual = GX_LEQUAL,
  kE_Greater = GX_GREATER,
  kE_NEqual = GX_NEQUAL,
  kE_GEqual = GX_GEQUAL,
  kE_Always = GX_ALWAYS,
};

enum ERglCullMode {
  kCM_None = GX_CULL_NONE,
  kCM_Front = GX_CULL_FRONT,
  kCM_Back = GX_CULL_BACK,
  kCM_All = GX_CULL_ALL,
};

enum ERglLight {
  kLight0,
  kLight1,
  kLight2,
  kLight3,
  kLight4,
  kLight5,
  kLight6,
  kLight7,
  kLightMax,
};

enum ERglTexOffset {
  kTO_Zero = GX_TO_ZERO,
  kTO_Sixteenth = GX_TO_SIXTEENTH,
  kTO_Eighth = GX_TO_EIGHTH,
  kTO_Fourth = GX_TO_FOURTH,
  kTO_Half = GX_TO_HALF,
  kTO_One = GX_TO_ONE,
};

struct CViewport {
  int mLeft;
  int mTop;
  int mWidth;
  int mHeight;
  float mHalfWidth;
  float mHalfHeight;
};

class CTexture;

struct STextureCoordinate {
  float x;
  float y;
};

#if RSTL_KYOTO_UCHAR_VIDEO_MODE_FLAG
typedef uchar TVideoModeFlag;
#else
typedef bool TVideoModeFlag;
#endif

#if RSTL_RETAIL_CORRUPTION
namespace NGraphics {
enum EAlphaBufferType {
  kABT_0 = 0, // Guessed name
  kABT_1 = 1, // Guessed name
  kABT_Count = 6 // Guessed name
};

class CCompleteAlphaBufferStateResetter;
} // namespace NGraphics
#endif

class CGraphics {
  friend class CCubeRenderer;

public:
  class CRenderState {
  public:
    CRenderState();

    void Flush();
    void ResetFlushAll();
#if !defined(TARGET_PC)
    int SetVtxState(const float* pos, const float* nrm, const uint* clr);
#endif // !defined(TARGET_PC)

    // In map this takes two args, but x4 is unused?
    void Set(int v0) { x0_ = v0; }

  private:
    int x0_;
    int x4_;
  };

  class CProjectionState {
  public:
    CProjectionState(bool persp, float left, float right, float top, float bottom, float near,
                     float far)
    : mPersp(persp)
    , mLeft(left)
    , mRight(right)
    , mTop(top)
    , mBottom(bottom)
    , mNear(near)
    , mFar(far) {}

    bool IsPerspective() const { return mPersp; }
    float GetLeft() const { return mLeft; }
    float GetRight() const { return mRight; }
    float GetTop() const { return mTop; }
    float GetBottom() const { return mBottom; }
    float GetNear() const { return mNear; }
    float GetFar() const { return mFar; }

  private:
    bool mPersp;
    float mLeft;
    float mRight;
    // TODO: I think top/bottom are flipped
    float mTop;
    float mBottom;
    float mNear;
    float mFar;
  };

  class CClippedScreenRect {
  public:
    CClippedScreenRect() : mValid(false) {}
    CClippedScreenRect(const int x, const int y, const int width, const int height,
                       const int texWidth, const float minU, const float maxU, const float minV,
                       const float maxV)
    : mValid(true)
    , mX(x)
    , mY(y)
    , mWidth(width)
    , mHeight(height)
    , mTexWidth(texWidth)
    , mMinU(minU)
    , mMaxU(maxU)
    , mMinV(minV)
    , mMaxV(maxV) {}

    bool IsValid() const { return mValid; }
    RSTL_PRIME1_CONST int GetX() const { return mX; }
    RSTL_PRIME1_CONST int GetY() const { return mY; }
    RSTL_PRIME1_CONST int GetWidth() const { return mWidth; }
    RSTL_PRIME1_CONST int GetHeight() const { return mHeight; }
    RSTL_PRIME1_CONST int GetTexWidth() const { return mTexWidth; }
    float GetMinU() const { return mMinU; }
    float GetMaxU() const { return mMaxU; }
    float GetMinV() const { return mMinV; }
    float GetMaxV() const { return mMaxV; }

  private:
    bool mValid;
    int mX;
    int mY;
    int mWidth;
    int mHeight;
    int mTexWidth;
    float mMinU;
    float mMaxU;
    float mMinV;
    float mMaxV;
  };

  // Guessed name; clipped screen bounds and texture coordinates for four corners.
  class CClippedScreenQuad {
  public:
    CClippedScreenQuad() : mValid(false) {}
    CClippedScreenQuad(int x, int y, int width, int texWidth, int height,
                       rstl::reserved_vector< CVector2f, 4 > texCoords)
    : mValid(true)
    , mX(x)
    , mY(y)
    , mWidth(width)
    , mHeight(height)
    , mTexWidth(texWidth)
    , mTexCoords(texCoords) {}

    bool IsValid() const { return mValid; }
    RSTL_PRIME1_CONST int GetX() const { return mX; }
    RSTL_PRIME1_CONST int GetY() const { return mY; }
    RSTL_PRIME1_CONST int GetWidth() const { return mWidth; }
    RSTL_PRIME1_CONST int GetHeight() const { return mHeight; }
    RSTL_PRIME1_CONST int GetTexWidth() const { return mTexWidth; }
    const CVector2f& GetTexCoord(int index) const { return mTexCoords[index]; }

  private:
    bool mValid;
    int mX;
    int mY;
    int mWidth;
    int mHeight;
    int mTexWidth;
    rstl::reserved_vector< CVector2f, 4 > mTexCoords;
  };

  // Guessed name
  struct SAlphaContextState {
    SAlphaContextState() : mAlphaUpdate(false), mDstAlphaEnable(false), mDstAlpha(0) {}

    bool mAlphaUpdate;
    bool mDstAlphaEnable;
    uchar mDstAlpha;
  };

#if RSTL_RETAIL_CORRUPTION
  typedef NGraphics::CCompleteAlphaBufferStateResetter CAlphaContextsGuard;
#else
  // Guessed name
  class CAlphaContextGuard {
  public:
    CAlphaContextGuard(int context);
    ~CAlphaContextGuard();

  private:
    SAlphaContextState mState;
    int mContext;
  };

  // Guessed name
  class CAlphaContextsGuard {
  public:
    CAlphaContextsGuard();
    ~CAlphaContextsGuard();

  private:
    rstl::reserved_vector< SAlphaContextState, 3 > mStates;
    int mPreviousContext;
  };
#endif

  // Guessed name
  struct SDrawSyncState {
    SDrawSyncState() : mBase(0), mIssued(1), mGotten(0), mWrapped(false) {}

    bool IsTokenComplete(u64 token);
    u64 IssueToken();
    void Poll();

    u64 mBase;
    volatile ushort mIssued;
    volatile ushort mGotten;
    volatile bool mWrapped;
  };

  // Guessed name
  struct SLightingState {
    SLightingState(int mode, const CColor& color, uchar lights)
    : mMode(mode), mColor(color), mLights(lights) {}

    int mMode;
    CColor mColor;
    uchar mLights;
  };

  static bool Startup(const COsContext& osContext); // PC-specific startup
  static bool Startup(const COsContext& osContext, uint fifoSize, void* fifoBase);
  static bool Startup(const COsContext& osContext, bool progressive);
  static void InitGraphicsFifo(GXFifoObj* obj, void* base, uint fifoSize);

  static GXTexRegion* TexRegionCallback(const GXTexObj* obj, GXTexMapID id);
  static void InitGraphicsVariables();
  static void Shutdown();
  static void InitGraphicsDefaults();
  static void ConfigureFrameBuffer(const COsContext& osContext);

  static void ConfigureFrameBuffer();
  static void ConfigureVideoMode(bool initial, TVideoModeFlag progressive); // Guessed name

  static void EnableLight(ERglLight light);
  static void LoadLight(ERglLight light, const CLight& info);
  static void SetLightState(uchar lights);

  static void SetViewMatrix();
  static void SetScissor(int left, int bottom, int width, int height);
  static void SetLineWidth(float w, ERglTexOffset offs);
  static void ClearBackAndDepthBuffers();

  static void SetIdentityViewPointMatrix();
  static void SetIdentityModelMatrix();
  static void SetViewport(int left, int bottom, int width, int height);
  static void SetPerspective(float fovy, float aspect, float znear, float zfar);
  static void SetCopyClear(const CColor& color, float depth);
  static void SetClearColor(const CColor& color);
  static CColor GetClearColor();         // Guessed name.
  static int GetViewportTop(int bottom); // Guessed name.
  static int GetViewportTopFromBottomAndHeight(int bottom, int height); // Guessed name

  static void SetDepthRange(float near, float far);
  static void FlushProjection();
  static void SetDefaultVtxAttrFmt();
  static CMatrix4f GetPerspectiveProjectionMatrix();
  static CMatrix4f CalculatePerspectiveMatrix(float fovy, float aspect, float znear, float zfar);
  static CMatrix4f CalculateCenteredOrthographicMatrix(float width, float height, float znear,
                                                       float zfar); // Guessed name
  static void ResetGfxStates();
  static void LoadDolphinSpareTexture(int width, int height, GXTexFmt fmt,
                                      RSTL_ECHOES_CONST void* data, GXTexMapID texId
#if RSTL_KYOTO_SPARE_TEXTURE_FILTER
                                      ,
                                      GXTexFilter filter = GX_NEAR
#endif
  );
  static void LoadDolphinSpareTexture(int width, int height, GXCITexFmt fmt, GXTlut tlut,
                                      void* data, GXTexMapID texId
#if RSTL_KYOTO_SPARE_CI_TEXTURE_FILTER
                                      , GXTexFilter filter = GX_NEAR
#endif
  );
  static void TickRenderTimings();
  static const CProjectionState& GetProjectionState();
  static void SetProjectionState(const CProjectionState& proj);
  static CClippedScreenRect ClipScreenRectFromVS(const CVector3f& p1, const CVector3f& p2,
                                                 ETexelFormat fmt);
  static CClippedScreenRect ClipScreenRectFromMS(const CVector3f& p1, const CVector3f& p2,
                                                 ETexelFormat fmt);
  // Guessed name; projects all four model-space corners independently.
  static CClippedScreenQuad ClipScreenQuadFromMS(const CVector3f& p1, const CVector3f& p2,
                                                 const CVector3f& p3, const CVector3f& p4,
                                                 ETexelFormat fmt);
  // Guessed name; the view-space counterpart of ClipScreenQuadFromMS.
  static CClippedScreenQuad ClipScreenQuadFromVS(const CVector3f& p1, const CVector3f& p2,
                                                 const CVector3f& p3, const CVector3f& p4,
                                                 ETexelFormat fmt);
  static CVector2i ProjectPoint(const CVector3f& point);

  static const GXRenderModeObj& GetRenderMode() {
    #if defined(TARGET_PC)
    return metaforce::GetRenderMode();
    #else
    return mRenderModeObj;
    #endif
  }

  static float GetDepthNear() { return mDepthNear; }
  static float GetDepthFar() { return mDepthFar; }

  static bool IsBeginSceneClearFb() { return mIsBeginSceneClearFb; }
  static void SetIsBeginSceneClearFb(bool);
  static void BeginScene();
  static void EndScene();
  static void SwapBuffers();
  static void SetTevOp(ERglTevStage stage, const CTevCombiners::CTevPass& pass);
  static void SetTevRegisterColor(int index, const CColor& color); // Guessed name

  static void StreamBegin(ERglPrimitive primitive);
  static void StreamColor(uint color);
  static void StreamColor(float r, float g, float b, float a);
  static void StreamColor(const CColor& color);
  static void StreamTexcoord(float u, float v);
  static void StreamTexcoord(const CVector2f& uv);
  static void StreamVertex(float x, float y, float z);
  static void StreamVertex(const CVector3f& vtx);
  static void StreamVertex(const float* vtx);
  // Guessed name. Delay each streamed vertex by eight instructions.
  static void DelayStreamVertex() {
    #ifdef __MWERKS__
    asm {
      nop
      nop
      nop
      nop
      nop
      nop
      nop
      nop
    }
    #endif
  }

  static void StreamNormal(const float* nrm);
  static void StreamEnd();
  static void Render2D(const CTexture& tex, int x, int y, int w, int h, const CColor& col);
  static void Render2D(const CTexture* tex, int x, int y, int w, int h, const CColor& col);

  static bool BeginRender2D(const CTexture& tex);
  static void DoRender2D(const CTexture& tex, int x, int y, int texX, int texY, int texW, int texH,
                         int w, int h, const CColor& col);
  static void EndRender2D(bool restoreLights);

  static void DrawPrimitive(ERglPrimitive primitive, const float* pos, const CVector3f& normal,
                            const CColor& col, int numVerts);

  static void VideoPreCallback(u32 retraceCount);
  static void VideoPostCallback(u32 retraceCount);

  static const CViewport& GetViewport() { return mViewport; }
  static float GetPixelAspectRatio() { return mPixelAspectRatio; }
  static int GetViewportWidth() { return mViewport.mWidth; }
  static int GetViewportHeight() { return mViewport.mHeight; }

  static void GetViewport(int& left, int& top, int& width, int& height) {
    left = mViewport.mLeft;
    top = mViewport.mTop;
    width = mViewport.mWidth;
    height = mViewport.mHeight;
  }
  static int GetScreenBottomMargin(); // Guessed name.
  static bool Is50Hz() { return sIs50Hz; } // Guessed name.
#if RSTL_PRIME1
  static const CVector3f& GetViewPoint() { return mViewPoint; }
#else
  static CVector3f GetViewPoint() { return mViewMatrix.GetTranslation(); }
#endif

  static bool IsPAL() { return sIsPAL; } // Guessed name; PAL TV format.

  static CTransform4f& GetViewMatrix() { return mViewMatrix; }
  static const Mtx& GetCameraMtx() { return mCameraMtx; }
  // Guessed name
  static const CTransform4f& GetCameraTransform() {
    return *reinterpret_cast< const CTransform4f* >(mCameraMtx);
  }

  static const CTransform4f& GetModelMatrix() { return mModelMatrix; }
  static uint GetLightMask() { return mLightActive; }

  static void SetViewPointMatrix(const CTransform4f&);
  static void SetBrightness(float b) { mBrightness = b; }
  static float GetBrightness() { return mBrightness; }

  static void SetOrtho(float left, float right, float top, float bottom, float znear, float zfar);

  static float GetSecondsMod900();
  static float GetFPS();
  static void SetExternalTimeProvider(CTimeProvider* provider);
  static void DisableAllLights();

  static void SetAmbientColor(const CColor&);
  static void SetFog(ERglFogMode mode, float startz, float endz, const CColor& color);

  static void SetModelMatrix(const CTransform4f& xf);
  static void SetLightingMode(int mode);
  static void SetLightingModeAndColor(int mode, CColor color);
  static void SetUseNormalMatrix(bool enabled);      // Guessed name
  static void SetUseStreamVertexDelay(bool enabled); // Guessed name

  static void SetAlphaCompare(ERglAlphaFunc comp0, uchar ref0, ERglAlphaOp op, ERglAlphaFunc comp1,
                              uchar ref1);
  static void SetDepthWriteMode(RSTL_PRIME1_CONST bool test, ERglEnum comp, RSTL_PRIME1_CONST bool write);

  static void SetBlendMode(ERglBlendMode mode, ERglBlendFactor src, ERglBlendFactor dst,
                           ERglLogicOp op);
  static ERglCullMode GetCullMode() { return mCullMode; }

  static void SetCullMode(ERglCullMode cullMode);
  static void SetTevStates(uchar);

  // Guessed name
  static int GetAlphaContext();
  static SAlphaContextState& GetAlphaContextState(int context);
#if RSTL_RETAIL_CORRUPTION
  static void AlphaSetCurrentAlphaBufferType(NGraphics::EAlphaBufferType context);
#else
  static void SelectAlphaContext(int context);
#endif
  static void RestoreAlphaContextState(int context, const SAlphaContextState& state);
  static void DisableAlphaUpdate(int context);
  static void EnableDestinationAlpha(int context, uchar alpha);
  static void DisableDestinationAlpha(int context);
  static rstl::auto_ptr< IConnection > ConnectDrawDoneCallback(TFunctor0 callback);
  static bool QueryCurrentDrawSyncToken(u64 token);
  static u64 IssueCurrentDrawSyncToken();
  static SLightingState CaptureLightingState();
  static void RestoreLightingState(const SLightingState& state);

  static void SetUseVideoFilter(RSTL_PRIME1_CONST bool b);

  static bool GetDolphinLastFrameAbove() { return mLastFrameUsedAbove; }
  static bool GetUseVideoFilter();
  static int GetFrameCounter();
  static const CTransform4f& GetGXModelView() {
    return *reinterpret_cast< const CTransform4f* >(mGxModelView);
  }
  static const Mtx& GetGXModelViewInvXpose() { return mGxModelViewInvXpose; }
  static void* GetDolphinSpareBuffer() { return mpSpareBuffer; }
  static int GetSpareBufferSize() { return mSpareBufferSize; }
  static GXTexRegion* GetSpareTextureRegion() { return &mTexRegions[0]; }
#if RSTL_VERSION >= RSTL_RM3E
  static void InvalidateSpareTexture();
#else
  static void InvalidateSpareTexture() { GXInvalidateTexRegion(GetSpareTextureRegion()); }
#endif

  static void SetProgressiveMode(bool b);

  static bool GetProgressiveMode();
  static void BlankScreen(); // Guessed name.
  static bool CanSetProgressiveMode();
  static bool GetProgressiveDefault();

  // Screen Position
  static void GetScreenPosition(int* stretch, int* xOffset, int* yOffset);
  static void SetScreenPosition(int stretch, int xOffset, int yOffset);

  static const CTevCombiners::CTevPass& kEnvPassthru;
  static CTevCombiners::CTevPass kEnvModulateConstColor;
  static CTevCombiners::CTevPass kEnvConstColor;
  static CTevCombiners::CTevPass kEnvModulate;
  static CTevCombiners::CTevPass kEnvDecal;
  static CTevCombiners::CTevPass kEnvBlend;
  static CTevCombiners::CTevPass kEnvReplace;
  static CTevCombiners::CTevPass kEnvModulateAlpha;
  static CTevCombiners::CTevPass kEnvModulateColor;
  static CTevCombiners::CTevPass kEnvModulateColorByAlpha;
  static CTevCombiners::CTevPass kEnvAddPrevious; // Guessed name
  static CRenderState sRenderState;

  static const GXTexMapID kSpareBufferTexMapID;

private:
  static void UpdateVertexDataStream();
  static void ResetVertexDataStream(bool initial);
  static void FlushStream();
  static void FullRender();
  static void FullRenderWithVertexDelay(); // Guessed name
  static void UpdateLightChannels();

  static VecPtr vtxBuffer;
  static VecPtr nrmBuffer;
  static STextureCoordinate* txtBuffer0;
  static STextureCoordinate* txtBuffer1;
  static uint* clrBuffer;

  static bool mJustReset;
  static ERglCullMode mCullMode;
  static int mNumLightsActive;
  static float mDepthNear;
  static VecPtr mpVtxBuffer;
  static VecPtr mpNrmBuffer;
  static STextureCoordinate* mpTxtBuffer0;
  static STextureCoordinate* mpTxtBuffer1;
  static uint* mpClrBuffer;
  static int mNumPrimitives;
  static int mFrameCounter;
  static float mFramesPerSecond;
  static float mLastFramesPerSecond;
  static int mNumBreakpointsWaiting;
  static int mFlippingState;
  static bool mLastFrameUsedAbove;
  static bool mInterruptLastFrameUsedAbove;
  static uchar mLightActive;
  static uchar mLightsWereOn;
  static uchar mAlphaLightMask; // Guessed name
  static int mLightingMode;
  static CColor mLightingColor;
  static int mCurrentAlphaContext; // Guessed name
  static void* mpFrameBuf1;
  static void* mpFrameBuf2;
  static void* mpCurrenFrameBuf;
  static int mSpareBufferSize;
  static void* mpSpareBuffer;
  static int mSpareBufferTexCacheSize;
  static GXTexRegionCallback mGXDefaultTexRegionCallback;
  static void* mpFifo;
  static GXFifoObj* mpFifoObj;
  static uint mFifoSize;

  static uint mRenderTimings;
  static float mSecondsMod900;
  static CTimeProvider* mpExternalTimeProvider;
  static int mScreenStretch;
  static int mScreenPositionX;
  static int mScreenPositionY;

  static CVector3f kDefaultPositionVector;
  static CVector3f kDefaultDirectionVector;
  static CProjectionState mProj;
  static CTransform4f mViewMatrix;
  static CTransform4f mModelMatrix;
  static CColor mClearColor;
  static CVector3f mViewPoint;

  static CViewport mViewport;
  static ELightType mLightTypes[8];
  static GXLightObj mLightObj[8];
  static GXTexRegion mTexRegions[GX_MAX_TEXMAP];
  static GXTexRegion mTexRegionsCI[GX_MAX_TEXMAP / 2];
#if !defined(TARGET_PC)
  static GXRenderModeObj mRenderModeObj;
#endif
  static bool sIsPAL; // Guessed name.
#if !RSTL_PRIME1
  static bool sIs50Hz; // Guessed name; shared video timing and splash-coordinate flag.
#endif

  static Mtx mGXViewPointMatrix;
  static Mtx mGXModelMatrix;

  static Mtx mGxModelView;
  static Mtx mGxModelViewInvXpose;

  static Mtx mCameraMtx;

  // .sdata
  static bool mIsBeginSceneClearFb;
  static ERglEnum mDepthFunc;
  static ERglPrimitive mCurrentPrimitive;
  static float mDepthFar;
  static u32 mClearDepthValue; // = GX_MAX_Z24
  static float mPixelAspectRatio;
  static bool mUseNormalMatrix;

  static bool mIsGXModelMatrixIdentity;
  static bool mFirstFrame;
  static bool mUseVideoFilter;
  static float mBrightness;
};

NESTED_CHECK_SIZEOF(CGraphics, CClippedScreenQuad, 0x3c)

#if RSTL_RETAIL_CORRUPTION
namespace NGraphics {
class CAlphaBufferStateResetter {
public:
  explicit CAlphaBufferStateResetter(EAlphaBufferType context);
  ~CAlphaBufferStateResetter();

private:
  CGraphics::SAlphaContextState mState;
  EAlphaBufferType mContext;
};

class CCompleteAlphaBufferStateResetter {
public:
  CCompleteAlphaBufferStateResetter();
  ~CCompleteAlphaBufferStateResetter();

private:
  rstl::reserved_vector< CGraphics::SAlphaContextState, kABT_Count > mStates;
  EAlphaBufferType mPreviousContext;
};
} // namespace NGraphics
#endif

#endif // _CGRAPHICS
