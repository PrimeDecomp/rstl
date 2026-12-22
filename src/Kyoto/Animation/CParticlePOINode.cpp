#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CParticlePOINode.hpp"
#if !RSTL_PRIME1
#include "float.h"
#endif
CParticlePOINode::CParticlePOINode(CInputStream& in)
: CPOINode(in)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
, mDuration(in.Get< int >())
, mParticleType(in.ReadInt32())
, mParticleId(in.Get< CAssetId >())
, mScale(in.ReadFloat())
, mParentMode(CParticleData::EParentedMode(in.Get< int >()))
#else
, mData(in)
#endif
{
}

CParticlePOINode CParticlePOINode::CopyNodeMinusStartTime(const CParticlePOINode& node,
                                                          const CCharAnimTime& startTime) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const SObjectTag tag = node.GetParticleAssetInfo();
#endif
  return CParticlePOINode(
#if RSTL_PRIME1
      node.GetString(),
#else
      node.GetNameHash(),
#endif
      node.GetPoiType(), node.GetTime() - startTime, node.GetIndex(), node.GetSaveState(),
      node.GetWeight(), node.GetCharacterIndex(), node.GetFlags(),
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      node.GetUnk2C(), node.GetSegId(),
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      node.GetDuration(), tag.GetType(), tag.GetId(), node.GetScale(), node.GetParentedMode()
#else
      node.GetParticleData()
#endif
  );
}

#if !RSTL_PRIME1
float CParticlePOINode::GetMaximumDistance() const {
  if (GetFlags() & 0x8000000) {
    return 60.f;
  }
  if (GetFlags() & 0x4000000) {
    return 40.f;
  }
  if (GetFlags() & 0x2000000) {
    return 20.f;
  }
  return 3.4028235e38f;
}
#endif

