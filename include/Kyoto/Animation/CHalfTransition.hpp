#ifndef _CHALFTRANSITION
#define _CHALFTRANSITION
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/IMetaTrans.hpp"

#include "Kyoto/SObjectTag.hpp"
#include "rstl/rc_ptr.hpp"

class CInputStream;
class IMetaTrans;

class CHalfTransition {
public:
  explicit CHalfTransition(CInputStream& in);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  // Emitted out of line in CHalfTransition.cpp.
  const rstl::rc_ptr< IMetaTrans >& GetMetaTrans() const; // Prime's name
  const CAssetId& GetToAnimId() const;                    // Guessed name
#else
  ~CHalfTransition() {}

  uint GetPrimitiveIndex() const { return mId; }
  const rstl::rc_ptr< IMetaTrans >& GetMetaTrans() const { return mTrans; }
#endif

private:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uchar mVersion; // Guessed name: the first byte of the stream record
  CAssetId mToAnim;
#else
  uint mId;
#endif
  rstl::rc_ptr< IMetaTrans > mTrans;
};
CHECK_SIZEOF(CHalfTransition, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x18 : RSTL_PRIME1 ? 0x8 : 0xc)

#endif // _CHALFTRANSITION
