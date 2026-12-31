#ifndef _CANIMPOIDATA
#define _CANIMPOIDATA
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAssetPOINode.hpp"
#include "Kyoto/Animation/CAssetSoundPOINode.hpp"
#include "Kyoto/CFactoryFnReturn.hpp"
#include "rstl/optional_object.hpp"
#include "Kyoto/Animation/CBoolPOINode.hpp"
#include "Kyoto/Animation/CInt32POINode.hpp"
#include "Kyoto/Animation/CParticlePOINode.hpp"
#include "Kyoto/Animation/CSoundPOINode.hpp"

#include "rstl/vector.hpp"

class CInputStream;

class CInt32POINode;
class CBoolPOINode;
class CSoundPOINode;
class CParticlePOINode;

class CAnimPOIData {
public:
  explicit CAnimPOIData(CInputStream& in);

#if !RSTL_RETAIL_CORRUPTION
  const rstl::vector< CBoolPOINode >& GetBoolPOIStream() const { return mBoolNodes; }
  const rstl::vector< CInt32POINode >& GetInt32POIStream() const { return mInt32Nodes; }
#endif
  const rstl::vector< CParticlePOINode >& GetParticlePOIStream() const { return mParticleNodes; }
#if !RSTL_RETAIL_CORRUPTION
  const rstl::vector< CSoundPOINode >& GetSoundPOIStream() const { return mSoundNodes; }
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::vector< CAssetSoundPOINode >& GetAssetSoundPOIStream() const {
    return mAssetSoundNodes;
  }
  const rstl::vector< CAssetPOINode >& GetAssetPOIStream() const { return mAssetNodes; }
#endif
#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
  void AddInt32Node(const CInt32POINode& node); // Guessed name
#endif

private:
  uint mVersion;
#if !RSTL_RETAIL_CORRUPTION
  rstl::vector< CBoolPOINode > mBoolNodes;
  rstl::vector< CInt32POINode > mInt32Nodes;
#endif
  rstl::vector< CParticlePOINode > mParticleNodes;
#if !RSTL_RETAIL_CORRUPTION
  rstl::vector< CSoundPOINode > mSoundNodes;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< CAssetSoundPOINode > mAssetSoundNodes;
  rstl::vector< CAssetPOINode > mAssetNodes;
#endif
};
CHECK_SIZEOF(CAnimPOIData, RSTL_RETAIL_CORRUPTION ? 0x28
                           : RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x64
                           : RSTL_VERSION >= RSTL_R32J     ? 0x34
                                                           : 0x44)

#endif // _CANIMPOIDATA
