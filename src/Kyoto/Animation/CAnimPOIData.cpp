#define RS_TTOKEN_FILE "TToken.H"

#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimPOIData.hpp"

#include "Kyoto/Animation/CBoolPOINode.hpp"
#include "Kyoto/Animation/CInt32POINode.hpp"
#include "Kyoto/Animation/CParticlePOINode.hpp"
#include "Kyoto/Animation/CSoundPOINode.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "rstl/vector.hpp"
#include "Kyoto/CFactoryMgr.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"

CAnimPOIData::CAnimPOIData(CInputStream& in)
#if RSTL_RETAIL_CORRUPTION
: mVersion(in.Get< uint >()), mParticleNodes(in), mAssetSoundNodes(in), mAssetNodes(in) {}
#else
: mVersion(in.Get< uint >()), mBoolNodes(in), mInt32Nodes(in), mParticleNodes(in) {
  if (mVersion > 1) {
    mSoundNodes = rstl::vector< CSoundPOINode >(in);
  }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  if (mVersion > 2) {
    mAssetSoundNodes = rstl::vector< CAssetSoundPOINode >(in);
  }
  if (mVersion > 3) {
    mAssetNodes = rstl::vector< CAssetPOINode >(in);
  }
#endif
}
#endif

#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
// Guessed name; stripped from the link.
void CAnimPOIData::AddInt32Node(const CInt32POINode& node) { mInt32Nodes.push_back_unsafe(node); }
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
// Guessed name
static CFactoryFnReturn AnimPOIDataFactory(const SObjectTag& tag,
                                           const rstl::auto_ptr< uchar >& buffer, int size,
                                           const CVParamTransfer& xfer) {
  CMemoryInStream in(buffer.get(), size);
  return rs_new_line(238) CAnimPOIData(in);
}
#elif RSTL_PRIME1
const CFactoryFnReturn AnimPOIDataFactory(const SObjectTag& tag, CInputStream& in,
                                          const CVParamTransfer& xfer) {
  return rs_new CAnimPOIData(in);
}
#endif
