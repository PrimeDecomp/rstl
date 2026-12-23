#ifndef _CTRANSITION
#define _CTRANSITION
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/IMetaTrans.hpp"
#include "rstl/pair.hpp"

#include "Kyoto/SObjectTag.hpp"
#include "rstl/rc_ptr.hpp"

class CInputStream;
class IMetaTrans;

class CTransition {
public:
  explicit CTransition(CInputStream& in);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  // Guessed names. Emitted out of line in CTransition.cpp.
  const CAssetId& GetToAnimId() const;
  const CAssetId& GetFromAnimId() const;
  const rstl::rc_ptr< IMetaTrans >& GetMetaTrans() const; // Prime's name
#else
  uint GetFromAnimIndex() const { return mAnimPair.first; }
  uint GetToAnimIndex() const { return mAnimPair.second; }
  uint GetAnimA() const { return mAnimPair.first; }
  uint GetAnimB() const { return mAnimPair.second; }
  rstl::pair< uint, uint > GetAnimPair() const { return mAnimPair; }
  const rstl::rc_ptr< IMetaTrans >& GetMetaTrans() const { return mTrans; }
#endif

private:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uchar mVersion; // Guessed name: the first byte of the stream record
  CAssetId mFromAnim;
  CAssetId mToAnim;
#else
  uint mId;
  rstl::pair< uint, uint > mAnimPair;
#endif
  rstl::rc_ptr< IMetaTrans > mTrans;
};
CHECK_SIZEOF(CTransition, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x20 : RSTL_PRIME1 ? 0x10 : 0x14)

#endif // _CTRANSITION
