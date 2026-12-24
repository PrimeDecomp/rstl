#include "rstl/RstlVersions.h"
#include "Kyoto/Particles/CSpawnSystemKeyframeData.hpp"
#include "Kyoto/CSimplePool.hpp"
#include "Kyoto/SObjectTag.hpp"
#include "Kyoto/Streams/CInputStream.hpp"

#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
// Guessed signature; stripped from the link.
CSpawnSystemKeyframeData::CSpawnSystemKeyframeData(const CSpawnSystemKeyframeData& other)
: x0_(other.x0_)
, x4_(other.x4_)
, mEndFrame(other.mEndFrame)
, xc_(other.xc_)
, mFrames(other.mFrames) {}
#endif

#if RSTL_PRIME1
inline CSpawnSystemKeyframeData::CSpawnSystemKeyframeInfo::CSpawnSystemKeyframeInfo(
    CInputStream& in)
: mId(in.Get< CAssetId >())
, mType(in.Get< uint >())
, x8_(in.Get< uint >())
, xc_(in.Get< uint >())
, mToken() {}
#endif

CSpawnSystemKeyframeData::CSpawnSystemKeyframeData(CInputStream& in)
: x0_(in.Get< int >())
, x4_(in.Get< int >())
, mEndFrame(in.Get< int >())
, xc_(in.Get< int >())
, mFrames(in) {}

void CSpawnSystemKeyframeData::LoadAllSpawnedSystemTokens(CSimplePool* pool) {
  for (int i = 0; i < mFrames.size(); ++i) {
    rstl::pair< uint, rstl::vector< CSpawnSystemKeyframeInfo > >& frame = mFrames[i];
    for (int j = 0; j < frame.second.size(); ++j) {
      frame.second[j].LoadToken(pool);
    }
  }
}

#if !RSTL_PRIME1
CSpawnSystemKeyframeData::CSpawnSystemKeyframeInfo::CSpawnSystemKeyframeInfo(CInputStream& in)
#if RSTL_KYOTO_ASSET_ID_CLASS
: mId(in)
#else
: mId(in.Get< CAssetId >())
#endif
, mType(in.Get< uint >())
, x8_(in.Get< uint >())
, xc_(in.Get< uint >())
, mToken() {
  if (mType == 0) {
    mType = 'PART';
  }
}
#endif

rstl::vector< CSpawnSystemKeyframeData::CSpawnSystemKeyframeInfo >&
CSpawnSystemKeyframeData::GetSpawnedSystemsAtFrame(uint frame) {
#if RSTL_PARTICLE_DEFAULT_EMPTY_SPAWNS
  static rstl::vector< CSpawnSystemKeyframeInfo > emptyList;
#else
  static rstl::vector< CSpawnSystemKeyframeInfo > emptyList =
      rstl::vector< CSpawnSystemKeyframeInfo >();
#endif
  if (frame >= mEndFrame) {
    return emptyList;
  }
  for (int i = 0; i < mFrames.size(); ++i) {
    rstl::pair< uint, rstl::vector< CSpawnSystemKeyframeInfo > >& keyframe = mFrames[i];
    if (keyframe.first == frame) {
      return keyframe.second;
    }
  }
  return emptyList;
}

void CSpawnSystemKeyframeData::CSpawnSystemKeyframeInfo::LoadToken(CSimplePool* pool) {
  mToken = pool->GetObj(SObjectTag(
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
      'PART',
#else
      mType,
#endif
      mId));
  mToken->Lock();
}

