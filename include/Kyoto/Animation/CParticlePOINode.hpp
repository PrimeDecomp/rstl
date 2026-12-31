#ifndef _CPARTICLEPOINODE
#define _CPARTICLEPOINODE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CPOINode.hpp"
#include "Kyoto/Particles/CParticleData.hpp"

class CParticlePOINode : public CPOINode {
public:
  CParticlePOINode(
#if RSTL_PRIME1
      const rstl::string name = rstl::string_l(""),
#else
      const uint name = -1,
#endif
      const EPOIType type = kPT_Particle, const CCharAnimTime& time = CCharAnimTime(),
      const int index = -1, const bool unique = false, const float weight = 1.f,
      const int charIdx = -1, const int flags = 0,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      int unk2C = CPOINode::skDefaultUnk2C, const CSegId& segId = CSegId(),
#if RSTL_RETAIL_CORRUPTION
      const CVector3f& offset = CVector3f::Zero(),
#endif
      int duration = 0, FourCC particleType = -1, const CAssetId& particleId = kInvalidAssetId,
      float scale = 0.f,
      CParticleData::EParentedMode mode = CParticleData::kPM_Invalid)
#else
      const CParticleData& data = CParticleData())
#endif
  : CPOINode(name, type, time,
#if RSTL_RETAIL_CORRUPTION
             duration,
#endif
             index, unique, weight, charIdx, flags
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
             ,
             unk2C, segId
#if RSTL_RETAIL_CORRUPTION
             , offset)
#else
             )
  , mDuration(duration)
#endif
  , mParticleType(particleType)
  , mParticleId(particleId)
  , mScale(scale)
  , mParentMode(mode)
#else
             )
  , mData(data)
#endif
  {
  }

  explicit CParticlePOINode(CInputStream& in);

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#if !RSTL_RETAIL_CORRUPTION
  int GetDuration() const { return mDuration; }
#endif
  SObjectTag GetParticleAssetInfo() const { // Guessed name
    return SObjectTag(mParticleType, mParticleId);
  }
  float GetScale() const { return mScale; }                                    // Guessed name
  CParticleData::EParentedMode GetParentedMode() const { return mParentMode; } // Guessed name
  int GetAnimMask() const { return GetUnk2C(); }                               // Guessed name
#else
  const CParticleData& GetParticleData() const { return mData; }
  CParticleData::EParentedMode GetParentedMode() const { return mData.GetParentedMode(); }
#endif
  float GetMaximumDistance() const; // Guessed name

  static CParticlePOINode CopyNodeMinusStartTime(const CParticlePOINode& node,
                                                 const CCharAnimTime& startTime);

private:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#if !RSTL_RETAIL_CORRUPTION
  int mDuration;                            // Guessed name
#endif
  FourCC mParticleType;                     // Guessed name
  CAssetId mParticleId;                     // Guessed name
  float mScale;                             // Guessed name
  CParticleData::EParentedMode mParentMode; // Guessed name
#else
  CParticleData mData;
#endif
};
CHECK_CHILD_SIZEOF(CParticlePOINode, CPOINode,
                   RSTL_RETAIL_CORRUPTION          ? 0x18
                   : RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x1c
                   : RSTL_PRIME1                   ? 0x24
                                                   : 0x18)

#endif // _CPARTICLEPOINODE
