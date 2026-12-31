#ifndef _CSEQUENCEFUNDAMENTALS
#define _CSEQUENCEFUNDAMENTALS
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CBoolPOINode.hpp"
#include "Kyoto/Animation/CInt32POINode.hpp"
#include "Kyoto/Animation/CParticlePOINode.hpp"
#include "Kyoto/Animation/CSoundPOINode.hpp"
#include "Kyoto/Animation/CSteadyStateAnimInfo.hpp"
#include "Kyoto/Animation/IAnimReader.hpp"
#include "rstl/vector.hpp"

class CSequenceFundamentals {
public:
  CSequenceFundamentals(const CSteadyStateAnimInfo& info,
#if !RSTL_RETAIL_CORRUPTION
                        const rstl::vector< CBoolPOINode >& boolNodes,
                        const rstl::vector< CInt32POINode >& int32Nodes,
#endif
                        const rstl::vector< CParticlePOINode >& particleNodes
#if !RSTL_RETAIL_CORRUPTION
                        ,
                        const rstl::vector< CSoundPOINode >& soundNodes
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                        ,
                        const rstl::vector< CAssetSoundPOINode >& assetSoundNodes,
                        const rstl::vector< CAssetPOINode >& assetNodes
#endif
                        )
  : mSteadyStateAnimInfo(info)
#if !RSTL_RETAIL_CORRUPTION
  , mBoolPOINodes(boolNodes)
  , mInt32POINodes(int32Nodes)
#endif
  , mParticlePOINodes(particleNodes)
#if !RSTL_RETAIL_CORRUPTION
  , mSoundPOINodes(soundNodes)
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  , mAssetSoundPOINodes(assetSoundNodes)
  , mAssetPOINodes(assetNodes)
#endif
  {
  }

  const CSteadyStateAnimInfo& GetSteadyStateAnimInfo() const { return mSteadyStateAnimInfo; }
#if !RSTL_RETAIL_CORRUPTION
  const rstl::vector< CBoolPOINode >& GetBoolPointsOfInterest() const { return mBoolPOINodes; }
  const rstl::vector< CInt32POINode >& GetInt32PointsOfInterest() const { return mInt32POINodes; }
#endif

  const rstl::vector< CParticlePOINode >& GetParticlePointsOfInterest() const {
    return mParticlePOINodes;
  }
#if !RSTL_RETAIL_CORRUPTION
  const rstl::vector< CSoundPOINode >& GetSoundPointsOfInterest() const { return mSoundPOINodes; }
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::vector< CAssetSoundPOINode >& GetAssetSoundPointsOfInterest() const { // Guessed name
    return mAssetSoundPOINodes;
  }
  const rstl::vector< CAssetPOINode >& GetAssetPointsOfInterest() const { // Guessed name
    return mAssetPOINodes;
  }
#endif

private:
  CSteadyStateAnimInfo mSteadyStateAnimInfo;
#if !RSTL_RETAIL_CORRUPTION
  rstl::vector< CBoolPOINode > mBoolPOINodes;
  rstl::vector< CInt32POINode > mInt32POINodes;
#endif
  rstl::vector< CParticlePOINode > mParticlePOINodes;
#if !RSTL_RETAIL_CORRUPTION
  rstl::vector< CSoundPOINode > mSoundPOINodes;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< CAssetSoundPOINode > mAssetSoundPOINodes; // Guessed name
  rstl::vector< CAssetPOINode > mAssetPOINodes;           // Guessed name
#endif
};
CHECK_SIZEOF(CSequenceFundamentals, RSTL_RETAIL_CORRUPTION ? 0x48
                                    : RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x88
                                    : RSTL_PRIME1 ? 0x58
                                                  : (RSTL_VERSION >= RSTL_R32J ? 0x48 : 0x58))

#endif // _CSEQUENCEFUNDAMENTALS
