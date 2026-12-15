#ifndef _CSWOOSHDESCRIPTION
#define _CSWOOSHDESCRIPTION
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

class CColorElement;
class CIntElement;
class CModVectorElement;
class CRealElement;
class CUVElement;
class CVectorElement;
class CSwooshDescription {
public:
  CSwooshDescription();
  ~CSwooshDescription();

  CIntElement* mPSLT;
  CRealElement* mTIME;
  CRealElement* mLRAD;
  CRealElement* mRRAD;
  CIntElement* mLENG;
  CColorElement* mCOLR;
  CIntElement* mSIDE;
#if RSTL_PARTICLE_CORRUPTION_ELEMENTS
  CRealElement* mZROT;
  CRealElement* mYROT;
  CRealElement* mXROT;
#endif
  CRealElement* mIROT;
  CRealElement* mROTM;
  CVectorElement* mPOFS;
  CVectorElement* mIVEL;
  CVectorElement* mNPOS;
  CModVectorElement* mVELM;
  CModVectorElement* mVLM2;
  CIntElement* mSPLN;
  CUVElement* mTEXR;
  CIntElement* mTSPN;
  bool mLLRD : 1;
  bool mCROS : 1;
  bool mVLS1 : 1;
  bool mVLS2 : 1;
  bool mSROT : 1;
  bool mWIRE : 1;
  bool mTEXW : 1;
#if !RSTL_PRIME1
  bool mCLTX : 1;
#endif

  bool mAALP : 1;
  bool mZBUF : 1;
  bool mORNT : 1;
  bool mCRND : 1;
#if !RSTL_PRIME1
  int mDFLG;
#endif

};
#if !RSTL_PRIME1
CHECK_SIZEOF(CSwooshDescription, RSTL_PARTICLE_CORRUPTION_ELEMENTS ? 0x58 : 0x4c)
#endif

#endif // _CSWOOSHDESCRIPTION
