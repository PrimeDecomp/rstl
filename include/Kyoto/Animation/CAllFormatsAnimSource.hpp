#ifndef _CALLFORMATSANIMSOURCE
#define _CALLFORMATSANIMSOURCE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/types.h"
#include "rstl/macros.hpp"

#include "Kyoto/Animation/CAnimSource.hpp"
#include "Kyoto/Animation/CFBStreamedCompression.hpp"
#include "Kyoto/Animation/IAnimReader.hpp"
#include "Kyoto/CFactoryMgr.hpp"
#include "Kyoto/TToken.hpp"
#include "Kyoto/SObjectTag.hpp"
#include "Kyoto/Animation/TSubAnimTypeToken.hpp"

#include "Kyoto/CFactoryFnReturn.hpp"

class CInputStream;

class IObjectStore;
class CAnimPOIData;

class CAnimFormatUnion {
public:
  // Format names reconstructed from the concrete classes selected by the target.
  enum EFormat { kF_AnimSource = 0, kF_FBStreamedCompression = 2 };

  CAnimFormatUnion(CInputStream& in, IObjectStore& store);
  ~CAnimFormatUnion();

  uint GetType() const { return mFormatType; }

  const CAnimSource& AsCAnimSource() const {
    return *reinterpret_cast< const CAnimSource* >(mFormatData);
  }
  const CFBStreamedCompression& AsCFBStreamedCompression() const {
    return *reinterpret_cast< const CFBStreamedCompression* >(mFormatData);
  }

  static void SubConstruct(uchar* ptr, const uint format, CInputStream& in, IObjectStore& store);

private:
  uint mFormatType;
  ALIGNAS(CAnimSource) ALIGNAS(CFBStreamedCompression)
  uchar mFormatData[sizeof(CAnimSource) > sizeof(CFBStreamedCompression)
                        ? sizeof(CAnimSource) : sizeof(CFBStreamedCompression)];
};
CHECK_SIZEOF(CAnimFormatUnion, RSTL_PRIME1 ? 0x68 : 0x88)

class CAllFormatsAnimSource {
public:
  CAllFormatsAnimSource(CInputStream& in, IObjectStore& store, const SObjectTag& tag);
  ~CAllFormatsAnimSource();

  uint GetType() const { return mFormatUnion.GetType(); }

  CCharAnimTime GetAnimationDuration() const {
    switch (GetType()) {
    case CAnimFormatUnion::kF_AnimSource:
      return AsCAnimSource().GetAnimationDuration();
    case CAnimFormatUnion::kF_FBStreamedCompression:
      return AsCFBStreamedCompression().GetAnimationDuration();
    default:
      return AsCAnimSource().GetAnimationDuration();
    }
  }
  float GetAverageVelocity() const {
    switch (GetType()) {
    case CAnimFormatUnion::kF_AnimSource:
      return AsCAnimSource().GetAverageVelocity();
    case CAnimFormatUnion::kF_FBStreamedCompression:
      return AsCFBStreamedCompression().GetAverageVelocity();
    default:
      return AsCAnimSource().GetAverageVelocity();
    }
  }
  const CAnimSource& AsCAnimSource() const { return mFormatUnion.AsCAnimSource(); }
  const CFBStreamedCompression& AsCFBStreamedCompression() const {
    return mFormatUnion.AsCFBStreamedCompression();
  }
  void GetFormatPointer(const CAnimSource*& ptr) const { ptr = &AsCAnimSource(); }
  void GetFormatPointer(const CFBStreamedCompression*& ptr) const {
    ptr = &AsCFBStreamedCompression();
  }

  static rstl::ownership_transfer< IAnimReader >
  GetNewReader(const TLockedToken< CAllFormatsAnimSource >& tok, const CCharAnimTime& time
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
               , const CAnimPOIData* poiData
#endif
               );

private:
  CAnimFormatUnion mFormatUnion;
  CVector3f mUnknownVector; // Guessed name

  SObjectTag mTag;
};
CHECK_SIZEOF(CAllFormatsAnimSource, RSTL_PRIME1 ? 0x7c : 0x9c)

template < typename T >
inline TSubAnimTypeToken< T >::TSubAnimTypeToken(const TLockedToken< CAllFormatsAnimSource >& token)
: mToken(token) {
  mToken->GetFormatPointer(mSource);
}

RSTL_PRIME1_CONST CFactoryFnReturn AnimSourceFactory(const SObjectTag& tag, CInputStream& in,
                                                     const CVParamTransfer& param);

#endif // _CALLFORMATSANIMSOURCE
