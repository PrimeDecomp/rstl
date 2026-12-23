#include "Kyoto/Animation/CParticleResData.hpp"
#include "Kyoto/Streams/CInputStream.hpp"

CParticleResData::CParticleResData(CInputStream& in, ushort tableCount)
: mPart(in), mSwhc(in), mElscA(in), mSpsc(in), mSrsc(in), mElscB(in) {}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CParticleResData::CParticleResData(const rstl::set< CAssetId >& part,
                                   const rstl::set< CAssetId >& swhc,
                                   const rstl::set< CAssetId >& elscA,
                                   const rstl::set< CAssetId >& spsc,
                                   const rstl::set< CAssetId >& srsc,
                                   const rstl::set< CAssetId >& elscB)
: mPart(part.begin(), part.end())
, mSwhc(swhc.begin(), swhc.end())
, mElscA(elscA.begin(), elscA.end())
, mSpsc(spsc.begin(), spsc.end())
, mSrsc(srsc.begin(), srsc.end())
, mElscB(elscB.begin(), elscB.end()) {}
#endif
