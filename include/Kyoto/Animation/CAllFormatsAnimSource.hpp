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
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CCompressedAnimSource.hpp"
#endif

class CInputStream;

class IObjectStore;
class CAnimPOIData;

class CAnimFormatUnion {
public:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  enum EFormat {
    kF_AnimSource = 0,
    kF_CompressedAnimSource = 1, // Guessed name
    kF_FBStreamedCompression = 2
  };
#else
  // Format names reconstructed from the concrete classes selected by the target.
  enum EFormat { kF_AnimSource = 0, kF_FBStreamedCompression = 2 };
#endif

  CAnimFormatUnion(CInputStream& in, IObjectStore& store);
  ~CAnimFormatUnion();

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  int GetType() const { return mFormatType; }
#else
  uint GetType() const { return mFormatType; }
#endif

  const CAnimSource& AsCAnimSource() const {
    return *reinterpret_cast< const CAnimSource* >(mFormatData);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  }
  const CCompressedAnimSource& AsCCompressedAnimSource() const { // Guessed name
    return *reinterpret_cast< const CCompressedAnimSource* >(mFormatData);
#endif
  }
  const CFBStreamedCompression& AsCFBStreamedCompression() const {
    return *reinterpret_cast< const CFBStreamedCompression* >(mFormatData);
  }

  static void SubConstruct(uchar* ptr, const uint format, CInputStream& in, IObjectStore& store);

private:
  uint mFormatType;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  ALIGNAS(CAnimSource)
  ALIGNAS(CFBStreamedCompression)
#endif
      uchar mFormatData[sizeof(CAnimSource) > sizeof(CFBStreamedCompression)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                            ? sizeof(CAnimSource)
                            : sizeof(CFBStreamedCompression)] ATTRIBUTE_ALIGN(4);
#else
                        ? sizeof(CAnimSource)
                        : sizeof(CFBStreamedCompression)];
#endif
};
CHECK_SIZEOF(CAnimFormatUnion, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x9c : RSTL_PRIME1 ? 0x68 : 0x88)

class CAllFormatsAnimSource {
public:
  CAllFormatsAnimSource(CInputStream& in, IObjectStore& store, const SObjectTag& tag);
  ~CAllFormatsAnimSource();

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  int GetType() const { return mFormatUnion.GetType(); }
  CVector3f GetRootOffset() const { // Guessed name
    switch (GetType()) {
    case CAnimFormatUnion::kF_AnimSource:
      return AsCAnimSource().GetRootOffset();
    case CAnimFormatUnion::kF_CompressedAnimSource:
      return AsCCompressedAnimSource().GetRootOffset();
    case CAnimFormatUnion::kF_FBStreamedCompression:
      return CVector3f::Zero();
    default:
      return AsCAnimSource().GetRootOffset();
    }
  }
#else
  uint GetType() const { return mFormatUnion.GetType(); }
#endif

  CCharAnimTime GetAnimationDuration() const {
    switch (GetType()) {
    case CAnimFormatUnion::kF_AnimSource:
      return AsCAnimSource().GetAnimationDuration();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    case CAnimFormatUnion::kF_CompressedAnimSource:
      return AsCCompressedAnimSource().GetAnimationDuration();
#endif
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
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    case CAnimFormatUnion::kF_CompressedAnimSource:
      return AsCCompressedAnimSource().GetAverageVelocity();
#endif
    case CAnimFormatUnion::kF_FBStreamedCompression:
      return AsCFBStreamedCompression().GetAverageVelocity();
    default:
      return AsCAnimSource().GetAverageVelocity();
    }
  }
  const CAnimSource& AsCAnimSource() const { return mFormatUnion.AsCAnimSource(); }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CCompressedAnimSource& AsCCompressedAnimSource() const { // Guessed name
    return mFormatUnion.AsCCompressedAnimSource();
  }
#endif
  const CFBStreamedCompression& AsCFBStreamedCompression() const {
    return mFormatUnion.AsCFBStreamedCompression();
  }
  void GetFormatPointer(const CAnimSource*& ptr) const { ptr = &AsCAnimSource(); }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  void GetFormatPointer(const CCompressedAnimSource*& ptr) const {
    ptr = &AsCCompressedAnimSource();
  }
#endif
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
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CVector3f x9c_;
#else
  CVector3f mUnknownVector; // Guessed name
#endif

  SObjectTag mTag;
};
CHECK_SIZEOF(CAllFormatsAnimSource, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0xb8
                                    : RSTL_PRIME1                   ? 0x7c
                                                                    : 0x9c)

template < typename T >
inline TSubAnimTypeToken< T >::TSubAnimTypeToken(const TLockedToken< CAllFormatsAnimSource >& token)
: mToken(token) {
  mToken->GetFormatPointer(mSource);
}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CFactoryFnReturn AnimSourceFactory(const SObjectTag& tag, const rstl::auto_ptr< uchar >& buffer,
                                   int size, const CVParamTransfer& param);
#else
RSTL_PRIME1_CONST CFactoryFnReturn AnimSourceFactory(const SObjectTag& tag, CInputStream& in,
                                                     const CVParamTransfer& param);
#endif

#endif // _CALLFORMATSANIMSOURCE
