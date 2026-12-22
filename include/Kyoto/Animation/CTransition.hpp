#ifndef _CTRANSITION
#define _CTRANSITION
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/IMetaTrans.hpp"
#include "rstl/pair.hpp"

#include "rstl/rc_ptr.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/CAssetId.hpp"
#endif

class CInputStream;
class IMetaTrans;

class CTransition {
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint mId;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  uint mAnimA;
  uint mAnimB;
#else
  rstl::pair< uint, uint > mAnimPair;
#endif

  rstl::rc_ptr< IMetaTrans > mTrans;
#endif

public:
  explicit CTransition(CInputStream& in);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  // Guessed names. Emitted out of line in CTransition.cpp.
  const CAssetId& GetToAnimId() const;                    // 0x805608C0
  const CAssetId& GetFromAnimId() const;                  // 0x805608C8
  const rstl::rc_ptr< IMetaTrans >& GetMetaTrans() const; // 0x805608D0, Prime's name
private:
  uchar mVersion; // Guessed name: the first byte of the stream record
  CAssetId mFromAnim;
  CAssetId mToAnim;
  rstl::rc_ptr< IMetaTrans > mMetaTrans;
#else
  uint GetFromAnimIndex() const {
#if RSTL_PRIME1
    return mAnimA;
#else
    return mAnimPair.first;
#endif
  }
  uint GetToAnimIndex() const {
#if RSTL_PRIME1
    return mAnimB;
#else
    return mAnimPair.second;
#endif
  }
#if !RSTL_PRIME1
  uint GetAnimA() const { return mAnimPair.first; }
  uint GetAnimB() const { return mAnimPair.second; }
  rstl::pair< uint, uint > GetAnimPair() const { return mAnimPair; }
#endif

  const rstl::rc_ptr< IMetaTrans >& GetMetaTrans() const { return mTrans; }
#endif
};
CHECK_SIZEOF(CTransition, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x20 : RSTL_PRIME1 ? 0x10 : 0x14)

#endif // _CTRANSITION
