#ifndef _CGENDESCRIPTION
#define _CGENDESCRIPTION

#include "Kyoto/CToken.hpp"
#include "Kyoto/Graphics/CModel.hpp"
#include "Kyoto/Particles/CSpawnSystemKeyframeData.hpp"
#include "Kyoto/Particles/CSwooshDescription.hpp"
#include "Kyoto/Particles/IElement.hpp"
#include "Kyoto/TToken.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/optional_object.hpp"
#include "rstl/single_ptr.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/types.h"

class CElectricDescription;
class CModel;
class CSpawnSystemKeyframeData;

class CGenDescription {
public:
  typedef rstl::optional_object< TCachedToken< CModel > > TParticleModel;
  typedef rstl::optional_object< TCachedToken< CGenDescription > > TChildGeneratorDesc;
  typedef rstl::optional_object< TCachedToken< CSwooshDescription > > TSwooshGeneratorDesc;
  typedef rstl::optional_object< CToken > TElectricGeneratorDesc;

  CGenDescription();
  ~CGenDescription();

  CIntElement* mPSLT;
  CIntElement* mPSWT;
  CRealElement* mPSTS;
  CVectorElement* mPOFS;
  CIntElement* mSEED;
  CRealElement* mLENG;
  CRealElement* mWIDT;
  CIntElement* mMAXP;
  CRealElement* mGRTE;
  CColorElement* mCOLR;
  CIntElement* mLTME;
  CEmitterElement* mEMTR;
  bool mLINE : 1;
  bool mFXLL : 1;
#if RSTL_PARTICLE_AAPH
  bool mAAPH : 1;
#endif
  bool mZBUF : 1;
  bool mSORT : 1;
  bool mLIT_ : 1;
  bool mORNT : 1;
  bool mRSOP : 1;
  bool mMBLR : 1;
  bool mPMAB : 1;
  bool mPMUS : 1;
  bool mPMOO : 1;
  bool mVMD1 : 1;
  bool mVMD2 : 1;
  bool mVMD3 : 1;
  bool mVMD4 : 1;
  bool mCIND : 1;
#if !RSTL_PRIME1
  bool mINDM : 1;
#endif

  bool mOPTS : 1;
#if RSTL_PARTICLE_RDOP
  bool mRDOP : 1;
#endif
#if !RSTL_PRIME1
  bool mVMPC : 1;
#endif

  CIntElement* mMBSP;
  CRealElement* mSIZE;
#if RSTL_PARTICLE_CORRUPTION_ELEMENTS
  CRealElement* mISVF;
  CRealElement* mSVEO;
#endif
  CRealElement* mROTA;
  CUVElement* mTEXR;
  CUVElement* mTIND;
#if RSTL_PARTICLE_CORRUPTION_ELEMENTS
  CIntElement* mPBDM;
#endif
#if !RSTL_PRIME1
  CIntElement* mXTAD;
#endif
#if RSTL_PARTICLE_BOUNDS_MODES
  CRealElement* mFXBR;
  CVectorElement* mFXBO;
#endif
  TParticleModel mPMDL;

  CVectorElement* mPMOP;
  CVectorElement* mPMRT;
  CVectorElement* mPMSC;
  CColorElement* mPMCL;
#if !RSTL_PRIME1
  CVectorElement* mPMOV;
#endif

  CModVectorElement* mVEL1;
  CModVectorElement* mVEL2;
  CModVectorElement* mVEL3;
  CModVectorElement* mVEL4;
  TChildGeneratorDesc mICTS;

  CIntElement* mNCSY;
  CIntElement* mCSSD;
  TChildGeneratorDesc mIDTS;

  CIntElement* mNDSY;
  TChildGeneratorDesc mIITS;

  CIntElement* mPISY;
  CIntElement* mSISY;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  rstl::single_ptr< CSpawnSystemKeyframeData > mKSSM;
#else
  CSpawnSystemKeyframeData* mKSSM;
#endif
  TSwooshGeneratorDesc mSSWH;

  CIntElement* mSSSD;
  CVectorElement* mSSPO;
  TElectricGeneratorDesc mSELC;

  CIntElement* mSESD;
  CVectorElement* mSEPO;
  CIntElement* mLTYP;
  CColorElement* mLCLR;
  CRealElement* mLINT;
  CVectorElement* mLOFF;
  CVectorElement* mLDIR;
  CIntElement* mLFOT;
  CRealElement* mLFOR;
  CRealElement* mLSLA;
  CRealElement* mADV1;
  CRealElement* mADV2;
  CRealElement* mADV3;
  CRealElement* mADV4;
  CRealElement* mADV5;
  CRealElement* mADV6;
  CRealElement* mADV7;
  CRealElement* mADV8;
#if !RSTL_PRIME1
  CRealElement* mADV9;
  CVectorElement* mVAV1;
  CVectorElement* mVAV2;
  CVectorElement* mVAV3;
  int mDFLG;
#endif
};
CHECK_SIZEOF(CGenDescription, RSTL_PRIME1                          ? 0x12c
                               : RSTL_PARTICLE_CORRUPTION_ELEMENTS ? 0x15c
                               : RSTL_PARTICLE_BOUNDS_MODES        ? 0x150
                                                                   : 0x148)

#endif // _CGENDESCRIPTION
