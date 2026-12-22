#include "rstl/RstlVersions.h"
#include "Kyoto/Streams/CInputStream.hpp"

#include "Kyoto/Animation/CTransition.hpp"

#include "Kyoto/Animation/CMetaTransFactory.hpp"
#include "Kyoto/Animation/IMetaTrans.hpp"

CTransition::CTransition(CInputStream& in)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
: mVersion(in.Get< uchar >())
, mFromAnim(in.Get< CAssetId >())
, mToAnim(in.Get< CAssetId >())
#else
: mId(in.Get< uint >())
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
, mAnimA(in.Get< uint >())
, mAnimB(in.Get< uint >())
#else
, mAnimPair(in)
#endif
#endif
, mTrans(CMetaTransFactory::CreateMetaTrans(in)) {
}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

const rstl::rc_ptr< IMetaTrans >& CTransition::GetMetaTrans() const { return mTrans; }

const CAssetId& CTransition::GetFromAnimId() const { return mFromAnim; }

const CAssetId& CTransition::GetToAnimId() const { return mToAnim; }
#endif
