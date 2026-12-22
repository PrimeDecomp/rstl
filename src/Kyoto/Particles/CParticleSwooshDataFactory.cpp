#include "rstl/RstlVersions.h"
#include "Kyoto/Particles/CParticleSwooshDataFactory.hpp"

#include "Kyoto/CRandom16.hpp"
#include "Kyoto/CVParamTransfer.hpp"

#include "Kyoto/Particles/CParticleDataFactory.hpp"
#include "Kyoto/Particles/CSwooshDescription.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"

#if RSTL_KYOTO_BUFFER_FACTORIES
CFactoryFnReturn FParticleSwooshDataFactory(const SObjectTag& tag,
                                            const rstl::auto_ptr< uchar >& buffer, int size,
                                            const CVParamTransfer& transfer) {
  CMemoryInStream in(buffer.get(), size);
  rstl::rc_ptr< IVParamObj > obj = transfer.GetObj();
  CSimplePool* pool = static_cast< TObjOwnerParam< CSimplePool* >* >(obj.GetPtr())->GetData();
  CSwooshDescription* desc = CParticleSwooshDataFactory::GetGeneratorDesc(in, pool);
  return desc;
}
#else
RSTL_PRIME1_CONST CFactoryFnReturn
FParticleSwooshDataFactory(const SObjectTag& tag, CInputStream& in,
                           const CVParamTransfer& transfer) {
  rstl::rc_ptr< IVParamObj > obj = transfer.GetObj();

  CSimplePool* pool = static_cast< TObjOwnerParam< CSimplePool* >* >(obj.GetPtr())->GetData();
  CSwooshDescription* desc = CParticleSwooshDataFactory::GetGeneratorDesc(in, pool);
  return desc;
}
#endif

rstl::optional_object< TToken< CSwooshDescription > >
CParticleSwooshDataFactory::GetGeneratorDescToken(CInputStream& in, CSimplePool* pool) {
  CSwooshDescription* desc = GetGeneratorDesc(in, pool);
  if (desc == nullptr) {
    return rstl::optional_object_null();
  }
  return TToken< CSwooshDescription >(desc);
}

CSwooshDescription* CParticleSwooshDataFactory::GetGeneratorDesc(CInputStream& in,
                                                                 CSimplePool* pool) {
  rstl::vector< uint > ids;
  return CreateGeneratorDescription(in, pool);
}

CSwooshDescription* CParticleSwooshDataFactory::CreateGeneratorDescription(CInputStream& in,
                                                                           CSimplePool* pool) {
  const FourCC classId = CParticleDataFactory::GetClassID(in);
  if (classId != 'SWSH') {
    return nullptr;
  }
  CSwooshDescription* desc = rs_new_line(86) CSwooshDescription();

  CreateWPSM(desc, in, pool);

  return desc;
}

bool CParticleSwooshDataFactory::CreateWPSM(CSwooshDescription* desc, CInputStream& in,
                                            CSimplePool* pool) {
  bool done = false;
  CRandom16 random(99);
  CGlobalRandom globalRandom(random);

  while (!done) {
    const FourCC classId = CParticleDataFactory::GetClassID(in);
    switch (classId) {
    case 'PSLT':
      desc->mPSLT = CParticleDataFactory::GetIntElement(in);
      break;
    case 'TIME':
      desc->mTIME = CParticleDataFactory::GetRealElement(in);
      break;
    case 'LRAD':
      desc->mLRAD = CParticleDataFactory::GetRealElement(in);
      break;
    case 'RRAD':
      desc->mRRAD = CParticleDataFactory::GetRealElement(in);
      break;
    case 'LLRD':
      desc->mLLRD = CParticleDataFactory::GetBool(in);
      break;
    case 'LENG':
      desc->mLENG = CParticleDataFactory::GetIntElement(in);
      break;
    case 'COLR':
      desc->mCOLR = CParticleDataFactory::GetColorElement(in);
      break;
    case 'SIDE':
      desc->mSIDE = CParticleDataFactory::GetIntElement(in);
      break;
    case 'CROS':
      desc->mCROS = CParticleDataFactory::GetBool(in);
      break;
    case 'SROT':
      desc->mSROT = CParticleDataFactory::GetBool(in);
      break;
#if RSTL_PARTICLE_CORRUPTION_ELEMENTS
    case 'XROT':
      desc->mXROT = CParticleDataFactory::GetRealElement(in);
      break;
    case 'YROT':
      desc->mYROT = CParticleDataFactory::GetRealElement(in);
      break;
    case 'ZROT':
      desc->mZROT = CParticleDataFactory::GetRealElement(in);
      break;
#endif
    case 'IROT':
      desc->mIROT = CParticleDataFactory::GetRealElement(in);
      break;
    case 'ROTM':
      desc->mROTM = CParticleDataFactory::GetRealElement(in);
      break;
    case 'POFS':
      desc->mPOFS = CParticleDataFactory::GetVectorElement(in);
      break;
    case 'IVEL':
      desc->mIVEL = CParticleDataFactory::GetVectorElement(in);
      break;
    case 'NPOS':
      desc->mNPOS = CParticleDataFactory::GetVectorElement(in);
      break;
    case 'VELM':
      desc->mVELM = CParticleDataFactory::GetModVectorElement(in);
      break;
    case 'VLS1':
      desc->mVLS1 = CParticleDataFactory::GetBool(in);
      break;
    case 'VLM2':
      desc->mVLM2 = CParticleDataFactory::GetModVectorElement(in);
      break;
    case 'VLS2':
      desc->mVLS2 = CParticleDataFactory::GetBool(in);
      break;
    case 'SPLN':
      desc->mSPLN = CParticleDataFactory::GetIntElement(in);
      break;
    case 'WIRE':
      desc->mWIRE = CParticleDataFactory::GetBool(in);
      break;
    case 'TEXR':
      desc->mTEXR = CParticleDataFactory::GetTextureElement(in, pool);
      break;
    case 'TSPN':
      desc->mTSPN = CParticleDataFactory::GetIntElement(in);
      break;
    case 'AALP':
      desc->mAALP = CParticleDataFactory::GetBool(in);
      break;
    case 'ZBUF':
      desc->mZBUF = CParticleDataFactory::GetBool(in);
      break;
    case 'ORNT':
      desc->mORNT = CParticleDataFactory::GetBool(in);
      break;
    case 'TEXW':
      desc->mTEXW = CParticleDataFactory::GetBool(in);
      break;
#if !RSTL_PRIME1
    case 'CLTX':
      desc->mCLTX = CParticleDataFactory::GetBool(in);
      break;
#endif
    case 'CRND':
      desc->mCRND = CParticleDataFactory::GetBool(in);
      break;
#if !RSTL_PRIME1
    case 'DFLG':
      desc->mDFLG = CParticleDataFactory::GetBitflag(in);
      break;
#endif
    case '_END':
      done = true;
      break;
    default:
      return false;
    }
  }

  return true;
}

