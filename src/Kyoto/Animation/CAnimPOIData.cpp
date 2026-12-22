#define RS_TTOKEN_FILE "TToken.H"

#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimPOIData.hpp"

#include "Kyoto/Animation/CBoolPOINode.hpp"
#include "Kyoto/Animation/CInt32POINode.hpp"
#include "Kyoto/Animation/CParticlePOINode.hpp"
#include "Kyoto/Animation/CSoundPOINode.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "rstl/vector.hpp"
#if RSTL_PRIME1
#include "dolphin/types.h"
#endif
#include "Kyoto/CFactoryMgr.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#define RS_TTOKEN_FILE "TToken.H"

CAnimPOIData::CAnimPOIData(CInputStream& in)
: mVersion(in.Get< uint >()), mBoolNodes(in), mInt32Nodes(in), mParticleNodes(in) {
  if (mVersion > 1) {
    mSoundNodes = rstl::vector< CSoundPOINode >(in);
  }
  if (mVersion > 2) {
    mAssetSoundNodes = rstl::vector< CAssetSoundPOINode >(in);
  }
  if (mVersion > 3) {
    mAssetNodes = rstl::vector< CAssetPOINode >(in);
  }
}

// Guessed name
static CFactoryFnReturn AnimPOIDataFactory(const SObjectTag& tag,
                                           const rstl::auto_ptr< uchar >& buffer, int size,
                                           const CVParamTransfer& xfer) {
  CMemoryInStream in(buffer.get(), size);
  return rs_new_line(238) CAnimPOIData(in);
}
#else

CAnimPOIData::CAnimPOIData(CInputStream& in)
: mVersion(in.Get< uint >()), mBoolNodes(in), mInt32Nodes(in), mParticleNodes(in) {
  if (mVersion > 1) {
    mSoundNodes = in;
  }
}
#endif

#if RSTL_PRIME1
const CFactoryFnReturn AnimPOIDataFactory(const SObjectTag& tag, CInputStream& in,
                                    const CVParamTransfer& xfer) {
  return rs_new CAnimPOIData(in);
}
#endif

