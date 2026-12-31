#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CParticlePOINode.hpp"
CParticlePOINode::CParticlePOINode(CInputStream& in)
: CPOINode(in)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#if !RSTL_RETAIL_CORRUPTION
, mDuration(in.Get< int >())
#endif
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
  return CParticlePOINode(
      node.GetStoredName(), node.GetPoiType(), node.GetTime() - startTime,
      node.GetIndex(),
      node.GetSaveState(), node.GetWeight(), node.GetCharacterIndex(), node.GetFlags(),
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      node.GetUnk2C(), node.GetSegId(),
#if RSTL_RETAIL_CORRUPTION
      node.GetOffset(),
#endif
      node.GetDuration(),
      node.GetParticleAssetInfo().GetType(),
      node.GetParticleAssetInfo().GetId(), node.GetScale(), node.GetParentedMode()
#else
      node.GetParticleData()
#endif
  );
}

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

