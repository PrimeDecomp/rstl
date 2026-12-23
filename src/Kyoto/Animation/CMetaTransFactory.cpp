#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CMetaTransFactory.hpp"
#include "Kyoto/Alloc/CMemory.hpp"

#include "Kyoto/Animation/CMetaTransMetaAnim.hpp"
#include "Kyoto/Animation/CMetaTransPhaseTrans.hpp"
#include "Kyoto/Animation/CMetaTransSnap.hpp"
#include "Kyoto/Animation/CMetaTransTrans.hpp"
#include "Kyoto/Animation/IMetaTrans.hpp"

#include "Kyoto/Streams/CInputStream.hpp"

rstl::rc_ptr< IMetaTrans > CMetaTransFactory::CreateMetaTrans(CInputStream& in) {
  EMetaTransType type = static_cast< EMetaTransType >(in.ReadLong());
  switch (type) {
  case kMTT_MetaAnim:
    return rs_new_line(19) CMetaTransMetaAnim(in);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  case 1:
#endif
  case kMTT_Trans:
    return rs_new_line(26) CMetaTransTrans(in
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                                           ,
                                           type
#endif
    );
  case kMTT_PhaseTrans:
    return rs_new_line(32) CMetaTransPhaseTrans(in);
  case kMTT_Snap:
    return rs_new_line(38) CMetaTransSnap;
  default:
    return rstl::rc_ptr< IMetaTrans >();
  }
}

