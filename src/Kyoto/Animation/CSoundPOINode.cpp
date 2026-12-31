#include "Kyoto/Animation/CSoundPOINode.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
CSoundPOINode::CSoundPOINode(uint nameHash, EPOIType type, const CCharAnimTime& time, int index,
                             const bool unique, float weight, int charIdx, int flags,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                             int unk2C, const CSegId& segId,
#endif
                             int sfxId, float fallOff, float maxDist,
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
                             const CSegId& segId,
#endif
                             ushort pitchStart, ushort pitchEnd, float pitchDuration)
: CPOINode(nameHash, type, time,
#if RSTL_RETAIL_CORRUPTION
           0,
#endif
           index, unique, weight, charIdx, flags
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
           ,
           unk2C, segId
#endif
           )
, mSfxId(sfxId)
, mFalloff(fallOff)
, mMaxDist(maxDist)
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
, mSegId(segId)
#endif
, mPitchStart(pitchStart)
, mPitchEnd(pitchEnd)
, mPitchDuration(pitchDuration) {
}

CSoundPOINode::CSoundPOINode(CInputStream& in)
: CPOINode(in)
, mSfxId(in.Get< int >())
, mFalloff(in.Get< float >())
, mMaxDist(in.Get< float >())
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
, mPitchStart(in.Get< ushort >())
, mPitchEnd(in.Get< ushort >())
, mPitchDuration(in.Get< float >()){}
#else
, mSegId(static_cast< uchar >(0))
, mPitchStart(0)
, mPitchEnd(0)
, mPitchDuration(0.f) {
  if (mVersion > skExtendedVersion) {
    mSegId = CSegId(in);
    mPitchStart = in.Get< ushort >();
    mPitchEnd = in.Get< ushort >();
    mPitchDuration = in.Get< float >();
  }
}
#endif

CSoundPOINode::~CSoundPOINode() {
}

CSoundPOINode CSoundPOINode::CopyNodeMinusStartTime(const CSoundPOINode& node,
                                                    const CCharAnimTime& startTime) {
  return CSoundPOINode(node.GetNameHash(), node.GetPoiType(), node.GetTime() - startTime,
                       node.GetIndex(), node.GetSaveState(), node.GetWeight(),
                       node.GetCharacterIndex(), node.GetFlags(),
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                       node.GetUnk2C(), node.GetSegId(),
#endif
                       node.GetSoundId(), node.GetFallOff(), node.GetMaxDistance(),
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
                       node.GetLocator(),
#endif
                       node.GetPitchStart(), node.GetPitchEnd(), node.GetPitchDuration());
}

