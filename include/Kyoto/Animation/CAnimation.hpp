#ifndef _CANIMATION
#define _CANIMATION
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/IMetaAnim.hpp"
#endif

#include "rstl/rc_ptr.hpp"
#include "rstl/string.hpp"

class CInputStream;
class IMetaAnim;

class CAnimation {
public:
  CAnimation(CInputStream& in);
  const rstl::string& GetName() const { return mName; }
  const rstl::rc_ptr< IMetaAnim >& GetMetaAnim() const { return mAnim; }

private:
  rstl::string mName;
  rstl::rc_ptr< IMetaAnim > mAnim;
};
CHECK_SIZEOF(CAnimation, RSTL_PRIME1 ? 0x14 : 0x18)

#endif // _CANIMATION
