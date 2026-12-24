#ifndef _CELEMENTGEN
#define _CELEMENTGEN
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "Kyoto/CRandom16.hpp"
#include "Kyoto/Graphics/CColor.hpp"
#include "Kyoto/Graphics/CLight.hpp"
#include "Kyoto/Math/CAABox.hpp"

#include "Kyoto/Math/CMatrix3f.hpp"
#include "Kyoto/Math/CTransform4f.hpp"
#include "Kyoto/Math/CVector3f.hpp"
#include "Kyoto/Particles/CParticleGen.hpp"
#include "Kyoto/Particles/IElement.hpp"
#include "Kyoto/Particles/CGenDescription.hpp"

#include "Kyoto/TToken.hpp"

#if RSTL_PRIME1 && RSTL_VERSION >= RSTL_R3ME_00

namespace rstl {
RSTL_DECLARE_TRIVIALLY_DESTRUCTIBLE(CMatrix3f)
} // namespace rstl

#endif

class CGenDescription;
class CModVectorElement;

class CElementGen : public CParticleGen {
public:
  static FourCC ResType() { return 'PART'; }

  struct CParticleListItem {
    ushort mPartIdx;
    CVector3f mViewPoint;

    explicit CParticleListItem(short partIdx, const CVector3f& viewPoint)
    : mPartIdx(partIdx), mViewPoint(viewPoint) {}
  };

  struct CTexturedParticleListItem {
    ushort mTexMapIdx;
    ushort mPartIdx;
    CVector3f mViewPoint;

    explicit CTexturedParticleListItem(short texMapIdx, short partIdx, const CVector3f& viewPoint)
    : mTexMapIdx(texMapIdx), mPartIdx(partIdx), mViewPoint(viewPoint) {}
  };

  enum EModelOrientationType {
    kMOT_Normal,
    kMOT_One,
  };
  enum EOptionalSystemFlags {
    kOSF_None,
    kOSF_One,
    kOSF_Two,
    kOSF_DisableBounds = 4, // Guessed name.
  };
  enum LightType {
    kLT_None = 0,
    kLT_Custom = 1,
    kLT_Directional = 2,
    kLT_Spot = 3,
  };
  struct CParticle {
    int mEndFrame;
    CVector3f mPos;
    CVector3f mPrevPos;
    CVector3f mVel;
    int mStartFrame;
    union {
      float mLineLengthOrSize;
      uint mLineLengthOrSizeBits;
    };
    union {
      float mLineWidthOrRota;
      uint mLineWidthOrRotaBits;
    };

    CColor mColor;

    CParticle()
    : mPos(CVector3f::Zero())
    , mPrevPos(mPos)
    , mVel(mPrevPos)
#if RSTL_KYOTO_YELLOW_DEFAULT_COLOR
    , mColor(0xffff00ff){}
#else
    , mColor(static_cast< uchar >(255), 0, 255, 255) {}
#endif

  };
  // Guessed type name, based on Prime; Echoes adds ADV9 and VAV1/VAV2/VAV3.
  struct CAdvancedValues {
    float mValues[
#if RSTL_PRIME1
        8
#else
        9
#endif
    ];
  };

  CElementGen();
  // Guessed name for the model-render state.
#if RSTL_PARTICLE_MODEL_BLEND_MODE
  struct SModelRenderState {
    SUVElementSet mUV;
    SUVElementSet mIndirectUV;
    int mBlendMode; // Guessed name
    bool mConstantUV;
    bool mConstantIndirectUV;
  };
#else
  struct SModelRenderState {
    bool mModulateAlpha;
    bool mConstantUV;
    bool mConstantIndirectUV;
    SUVElementSet mUV;
    SUVElementSet mIndirectUV;

    SModelRenderState() : mConstantUV(true), mConstantIndirectUV(true) {
      mModulateAlpha = false;
      mUV.xMax = 1.f;
      mUV.yMax = 1.f;
      mUV.xMin = 0.f;
      mUV.yMin = 0.f;
      mIndirectUV.xMax = 1.f;
      mIndirectUV.yMax = 1.f;
      mIndirectUV.xMin = 0.f;
      mIndirectUV.yMin = 0.f;
    }
  };
#endif

  CElementGen(TToken< CGenDescription >, EModelOrientationType = kMOT_Normal,
              EOptionalSystemFlags = kOSF_One);
  // CParticleGen
  ~CElementGen() override;

  virtual const bool Update(double) override;
  virtual void Render() override;
  virtual void SetOrientation(const CTransform4f& orientation) override;
  virtual void SetTranslation(const CVector3f& translation) override;
  virtual void SetGlobalOrientation(const CTransform4f& orientation) override;
  virtual void SetGlobalTranslation(const CVector3f& translation) override;
  virtual void SetGlobalScale(const CVector3f& scale) override;
  virtual void SetLocalScale(const CVector3f& scale) override;
  virtual void SetParticleEmission(RSTL_PRIME1_CONST bool emission) override;

  virtual void SetModulationColor(const CColor& col) override;
  virtual void SetGeneratorRate(float rate) override;
  virtual const CVector3f& GetTranslation() const override { return mTranslation; }
  virtual const CVector3f& GetGlobalTranslation() const override;
  virtual const CTransform4f& GetOrientation() const override;
  virtual const CTransform4f& GetGlobalOrientation() const override;
  virtual const CVector3f& GetGlobalScale() const override;
  virtual bool GetParticleEmission() const override;

  virtual const CColor& GetModulationColor() const override;
  virtual float GetGeneratorRate() const override;
  int GetEmitterTime() const IF_NOT_RSTL_PRIME1(override);
  int GetSystemCount() RSTL_ECHOES_CONST IF_NOT_RSTL_PRIME1(override);

  virtual bool IsSystemDeletable() const override;
  virtual rstl::optional_object< CAABox > GetBounds() const override;
  virtual int GetParticleCount() const override { return mActiveParticleCount; }
  virtual bool SystemHasLight() const override;
  virtual CLight GetLight() const override;
  virtual void DestroyParticles() override;
  virtual uint Get4CharId() const override;
  void SetZTest(bool enabled) { mZTest = enabled; }
  rstl::vector< CParticle >& Particles() { return mParticles; }
  const rstl::vector< CParticle >& GetParticles() const { return mParticles; }

  void EndLifetime();
  void ForceParticleCreation(int count);

  bool InternalUpdate(double dt);
  void UpdateLightParameters();
  void UpdateAdvanceAccessParameters(int particleIndex, int particleFrame);
  bool UpdateVelocitySource(int sourceIndex, int particleFrame, CParticle& particle
#if RSTL_PARTICLE_VELOCITY_SCALED_TRANSLATION
                            ,
                            const CVector3f& scaledTranslation
#endif
  );
  void UpdateExistingParticles();
#if RSTL_PARTICLE_EMITTER_VELOCITY
  void CreateNewParticles(int count, const CVector3f& emitterVelocity);
#else
  void CreateNewParticles(int count);
#endif
  void SetEmitterVelocity(const CVector3f& velocity); // Guessed name
  static void SetParticleBlendMode(int mode); // Guessed name
  void UpdatePSTranslationAndOrientation();
  CElementGen* ConstructChildParticleSystem(TToken< CGenDescription >) const;
  CParticleGen* ConstructChildParticleSystem(const CToken& description, uint type,
                                             ushort seed) const;
  static CParticleGen*
  ConstructChildParticleSystem(const CToken& description, uint type, short seed,
#if RSTL_PARTICLE_BOUNDS_MODES
                               EOptionalSystemFlags flags,
#else
                               bool optsEnabled,
#endif
                               bool modelsUseLights, bool emission, const CVector3f& translation,
                               const CTransform4f& orientation, const CVector3f& globalTranslation,
                               const CTransform4f& globalOrientation, const CVector3f& globalScale,
                               const CColor& modulationColor, const CVector3f& localScale);
  void UpdateChildParticleSystems(double dt);
  void RenderModels();
  // Guessed names; Echoes separates model setup, drawing and cleanup.
  void BeginModelRender(SModelRenderState& state);
  void BeginIndirectModelRender(SModelRenderState& state);
  void RenderModelParticle(SModelRenderState& state, const CColor& color,
                           const CParticle& particle) const;
  void RenderIndirectModelParticle(SModelRenderState& state, const CColor& color,
                                   const CParticle& particle) const;
  void EndModelRender(const SModelRenderState& state) const;
  void EndIndirectModelRender(const SModelRenderState& state);
  void RenderLines();
  void RenderParticlesIndirectTexture();
  static void RenderParticlesFlameThrower(CElementGen* const* gens, int count);
  static void RenderParticlesFlameThrower(CElementGen* const* gens, int count,
                                          const CVector3f* globalTranslation,
                                          const CTransform4f* globalOrientation,
                                          const CVector3f* globalScale,
                                          const CTransform4f* localScale);
  void RenderParticles();
  void RenderBasicParticlesNoRotTS(const CTransform4f& xf) RSTL_ECHOES_CONST;
  void RenderBasicParticlesRotTS(const CTransform4f& xf) RSTL_ECHOES_CONST;
  void RenderBasicParticlesNoRotNoTS(const CTransform4f& xf) RSTL_ECHOES_CONST;
  void RenderBasicParticlesRotNoTS(const CTransform4f& xf) RSTL_ECHOES_CONST;
  // Guessed names, extending Prime's basic-render variants with modulation color.
  void RenderBasicParticlesNoRotTSModulated(const CTransform4f& xf) const;
  void RenderBasicParticlesRotTSModulated(const CTransform4f& xf) const;
  void RenderBasicParticlesNoRotNoTSModulated(const CTransform4f& xf) const;
  void RenderBasicParticlesRotNoTSModulated(const CTransform4f& xf) const;

  int GetParticleCountAll() const;
  int GetParticleCountAllInternal() const;
  void AccumulateBounds(const CVector3f& position, float size);
  void BuildParticleSystemBounds();

  int GetNumActiveChildParticles() const;
  CParticleGen* GetActiveChildParticle(int index) const;

  int GetCumulativeParticleCount() const { return mCumulativeParticles; }
  int GetMaxParticles() const { return mMAXP; }
  double GetCurrentTime() const { return mCurSeconds; } // Guessed name
  float GetTimeDeltaScale() const { return mTimeDeltaScale; } // Guessed name
  bool IsIndirectTextured() const;
  void SetExternalVar(int index, float val);

  float GetExternalVar(int index) const;
  void SetExternalParam(uint index, float value);
  float GetGenerationRate();
  int GetNumSpawnedParticleSystems() const;
  CParticleGen* SpawnedParticleSystem(int index);
  const CGenDescription* GetDescription() const { return mLoadedGenDesc; } // Guessed name
  float* ParticleAdditionalData(uint index);
  const CAdvancedValues* GetParticleAdditionalData(uint index) const;

  static void Initialize();
  static void ShutDown();
  static int GetParticleAliveCount() { return mParticleAliveCount; }

  void SetGlobalOrientAndTrans(const CTransform4f& xf);
  void SetLeaveLightsEnabledForModelRender(bool b) { mModelsUseLights = b; }

  static void SetSubtractBlend(bool subtract) { sSubtractBlend = subtract; }
  static void SetMoveRedToAlphaBuffer(const bool move) { sMoveRedToAlphaBuffer = move; }

  static void SetGlobalSeed(const ushort seed) { sSeed = seed; }

  TLockedToken< CGenDescription > mGenDesc;
  CGenDescription* mLoadedGenDesc;
  EModelOrientationType mOrientType;
  rstl::vector< CParticle > mParticles;
#if RSTL_PRIME1 && RSTL_VERSION != RSTL_GM8EAB_00
  rstl::vector< CVector3f > x40;
#endif

  rstl::vector< CMatrix3f > mParentMatrices;
#if !(RSTL_PRIME1 && RSTL_VERSION == RSTL_GM8EAB_00)
  rstl::vector< CAdvancedValues > mAdvValues;
#endif
  int mInternalStartFrame;
  int mCurFrame;
  double mCurSeconds;
  float mTimeDeltaScale;
  int mPrevFrame;
  bool mParticleEmission;
  float mGeneratorRemainder;
  int mMAXP;
  short mRandomSeed;
  float mGeneratorRate;
#if !(RSTL_PRIME1 && RSTL_VERSION == RSTL_GM8EAB_00)
  float mExternalVars[16];
#endif
#if RSTL_PARTICLE_EMITTER_VELOCITY
  rstl::optional_object< CVector3f > mPreviousTranslation; // Guessed name
#endif
  CVector3f mTranslation;
#if RSTL_PARTICLE_EMITTER_VELOCITY
  CVector3f mTranslationVelocity; // Guessed name; displacement per 60 Hz frame
#endif
  CVector3f mGlobalTranslation;
  CVector3f mPOFS;
  CVector3f mGlobalScale;
  CTransform4f mGlobalScaleTransform;
  CTransform4f mGlobalScaleTransformInverse;
  CVector3f mLocalScale;
  CTransform4f mLocalScaleTransform;
  CTransform4f mLocalScaleTransformInverse;
  CTransform4f mOrientation;
#if RSTL_PRIME1 && RSTL_VERSION == RSTL_GM8EAB_00
  CTransform4f mOrientationInverse;
#else
  CMatrix3f mOrientationInverse;
#endif
  CTransform4f mGlobalOrientation;
  uint mActiveParticleCount;
  uint mCumulativeParticles;
  uint mRecursiveParticleCount;
  int mPSLT;
#if RSTL_PRIME1 && RSTL_VERSION == RSTL_GM8EAB_00
  float mUnk218[3];
#endif
  bool mTranslationDirty : 1;
  bool mLIT_ : 1;
#if RSTL_PARTICLE_AAPH
  bool mAAPH : 1;
#endif
  bool mZBUF : 1;
  bool mZTest : 1;
  bool mORNT : 1;
  bool mMBLR : 1;
  bool mLINE : 1;
  bool mFXLL : 1;
  bool mWarmedUp : 1;
  bool mModelsUseLights : 1;
  bool mEnableOPTS : 1;
#if RSTL_PARTICLE_BOUNDS_MODES
  // Guessed names, based on the bounds consumers and FXBR/FXBO properties.
  bool mEnableDynamicBounds : 1;
  bool mEnableFixedBounds : 1;
#endif

  bool mEnableADV : 1;
  int mMBSP;
  uchar mBackupLightActive;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1 && RSTL_VERSION == RSTL_GM8EAB_00
  // The demo has no VMD state here.
#elif RSTL_PRIME1 && RSTL_VERSION >= RSTL_R3IJ
  bool mHasVMD[4];
#else
  union {
    bool mHasVMD[4];
    uint mVmdStates;
  };
#endif

  CRandom16 mRandState;
  CModVectorElement* mVELSources[4];
#if RSTL_PRIME1 && RSTL_VERSION == RSTL_GM8EAB_00
  int mUnk244;
#endif
  rstl::vector< CParticleGen* > mActivePartChildren;
#if RSTL_PRIME1 && RSTL_VERSION == RSTL_GM8EAB_00
  // The demo keeps an offset with each spawned child system, plus one more child slot.
  int mSISY;
  int mPISY;
  int mCSSD;
  CVector3f mCSPO;
  int mSSSD;
  CVector3f mSSPO;
  int mUnk280;
  CVector3f mUnk284;
  int mSESD;
  CVector3f mSEPO;
#else
  int mCSSD;
  int mSISY;
  int mPISY;
  int mSSSD;
  CVector3f mSSPO;
  int mSESD;
  CVector3f mSEPO;
#endif
  float mUpdateTime; // Guessed name; elapsed update time measured by CStopwatch.
  float mRenderTime; // Guessed name; elapsed render time measured by CStopwatch.
  CVector3f mAabbMin;
  CVector3f mAabbMax;
  float mMaxSize;
  CAABox mSystemBounds;
  LightType mLightType;
  CColor mLCLR;
  float mLINT;
  CVector3f mLOFF;
  CVector3f mLDIR;
  EFalloffType mFalloffType;
  float mLFOR;
  float mLSLA;
  CColor mModuColor;

  static double kTickTime;
  static bool sSubtractBlend;

  static ushort sSeed;
  static int mParticleAliveCount;
  static int mParticleSystemAliveCount;
  static bool sMoveRedToAlphaBuffer;
  static bool sEnableAlphaModulation; // Guessed name; distinct from sMoveRedToAlphaBuffer.
  static bool sDisableRendering;      // Guessed name
  static bool sLogSlowWarmup;         // Guessed name
};
CHECK_SIZEOF(CElementGen, RSTL_PRIME1 ? (RSTL_VERSION >= RSTL_R3IJ ? 0x328 : RSTL_VERSION == RSTL_GM8EAB_00 ? 0x310 : 0x340)
                          : RSTL_PARTICLE_EMITTER_VELOCITY ? 0x350
                                                           : 0x338)

#if !RSTL_PARTICLE_GEN_OUT_OF_LINE_ACCESSORS
inline const CTransform4f& CElementGen::GetOrientation() const { return mOrientation; }
inline const CVector3f& CElementGen::GetGlobalScale() const { return mGlobalScale; }
#endif
#if !RSTL_PRIME1
inline const CVector3f& CElementGen::GetGlobalTranslation() const { return mGlobalTranslation; }
inline const CTransform4f& CElementGen::GetGlobalOrientation() const { return mGlobalOrientation; }
inline bool CElementGen::GetParticleEmission() const { return mParticleEmission; }
#endif
#if !RSTL_PRIME1 && !RSTL_PARTICLE_GEN_OUT_OF_LINE_ACCESSORS
inline int CElementGen::GetEmitterTime() const { return mCurFrame; }
inline uint CElementGen::Get4CharId() const { return 'PART'; }
#endif
#endif // _CELEMENTGEN
