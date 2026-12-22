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
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CAssetPOINode.hpp"
#include "Kyoto/Animation/CAssetSoundPOINode.hpp"
#endif

class CSequenceFundamentals {
public:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CSequenceFundamentals(const CSteadyStateAnimInfo& info,
                        const rstl::vector< CBoolPOINode >& boolNodes,
                        const rstl::vector< CInt32POINode >& int32Nodes,
                        const rstl::vector< CParticlePOINode >& particleNodes,
                        const rstl::vector< CSoundPOINode >& soundNodes,
                        const rstl::vector< CAssetSoundPOINode >& assetSoundNodes,
                        const rstl::vector< CAssetPOINode >& assetNodes)
#else
  CSequenceFundamentals(const CSteadyStateAnimInfo& info,
                        const rstl::vector< CBoolPOINode >& boolNodes,
                        const rstl::vector< CInt32POINode >& int32Nodes,
                        const rstl::vector< CParticlePOINode >& particleNodes,
                        const rstl::vector< CSoundPOINode >& soundNodes)
#endif
  : mSteadyStateAnimInfo(info)
  , mBoolPOINodes(boolNodes)
  , mInt32POINodes(int32Nodes)
  , mParticlePOINodes(particleNodes)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  , mSoundPOINodes(soundNodes)
  , mAssetSoundPOINodes(assetSoundNodes)
  , mAssetPOINodes(assetNodes){}
#else
  , mSoundPOINodes(soundNodes) {
  }
#endif

        const CSteadyStateAnimInfo
        & GetSteadyStateAnimInfo() const {
    return mSteadyStateAnimInfo;
  }
  const rstl::vector< CBoolPOINode >& GetBoolPointsOfInterest() const { return mBoolPOINodes; }
  const rstl::vector< CInt32POINode >& GetInt32PointsOfInterest() const { return mInt32POINodes; }

  const rstl::vector< CParticlePOINode >& GetParticlePointsOfInterest() const {
    return mParticlePOINodes;
  }
  const rstl::vector< CSoundPOINode >& GetSoundPointsOfInterest() const { return mSoundPOINodes; }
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
  rstl::vector< CBoolPOINode > mBoolPOINodes;
  rstl::vector< CInt32POINode > mInt32POINodes;
  rstl::vector< CParticlePOINode > mParticlePOINodes;
  rstl::vector< CSoundPOINode > mSoundPOINodes;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< CAssetSoundPOINode > mAssetSoundPOINodes; // Guessed name
  rstl::vector< CAssetPOINode > mAssetPOINodes;           // Guessed name
#endif
};
CHECK_SIZEOF(CSequenceFundamentals, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x88
                                    : RSTL_PRIME1 ? 0x58
                                                  : (RSTL_VERSION >= RSTL_R32J ? 0x48 : 0x58))

#endif // _CSEQUENCEFUNDAMENTALS
