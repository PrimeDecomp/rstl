#include "rstl/RstlVersions.h"

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CNamedAnimPOIData.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
#include "Kyoto/Basics/CBasics.hpp"
#endif

CNamedAnimPOIData::SParticleEntry::SParticleEntry(CInputStream& in)
: mName(in), mNameHash(CPOINode::GetHashForString(mName.c_str())), mNode(in) {}

CNamedAnimPOIData::SAssetSoundEntry::SAssetSoundEntry(CInputStream& in)
: mName(in), mNameHash(CPOINode::GetHashForString(mName.c_str())), mNode(in) {}

#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
// Guessed signature; stripped from the link.
CNamedAnimPOIData::SAssetSoundEntry::SAssetSoundEntry(const rstl::string& prefix,
                                                      const rstl::string& suffix)
: mName(rstl::string(CBasics::Stringize("%s_%s", prefix.data(), suffix.data())))
, mNameHash(CPOINode::GetHashForString(mName.c_str())) {}
#endif

CNamedAnimPOIData::CNamedAnimPOIData(CInputStream& in)
: mType(in.Get< int >()), mName(in), mParticleEntries(in), mAssetSoundEntries(in) {}

bool CNamedAnimPOIData::operator<(const CNamedAnimPOIData& other) const {
  if (mType == other.mType) {
    return mName < other.mName;
  }
  return mType < other.mType;
}

inline CNamedAnimPOIData::CNamedAnimPOIData(int type, const rstl::string& name,
                                            const rstl::vector< SParticleEntry >& particles,
                                            const rstl::vector< SAssetSoundEntry >& assetSounds)
: mType(type), mName(name), mParticleEntries(particles), mAssetSoundEntries(assetSounds) {}

CNamedAnimPOIData CNamedAnimPOIData::MakeKey(int type, const rstl::string& name) {
  return CNamedAnimPOIData(type, name, rstl::vector< SParticleEntry >(),
                           rstl::vector< SAssetSoundEntry >());
}
#endif
