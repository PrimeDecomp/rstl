#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CHalfTransition.hpp"

#include "Kyoto/Animation/CMetaTransFactory.hpp"
#include "Kyoto/Animation/IMetaTrans.hpp"

#include "Kyoto/Streams/CInputStream.hpp"

CHalfTransition::CHalfTransition(CInputStream& in)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
: mVersion(in.Get< uchar >())
, mToAnim(in.Get< CAssetId >())
#else
: mId(in.Get< uint >())
#endif
, mTrans(CMetaTransFactory::CreateMetaTrans(in)) {
}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

const CAssetId& CHalfTransition::GetToAnimId() const { return mToAnim; }

const rstl::rc_ptr< IMetaTrans >& CHalfTransition::GetMetaTrans() const { return mTrans; }
#endif
