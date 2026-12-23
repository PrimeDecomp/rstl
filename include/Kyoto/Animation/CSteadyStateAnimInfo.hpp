#ifndef MP1_CSTEADYSTATEANIMINFO_HPP
#define MP1_CSTEADYSTATEANIMINFO_HPP

#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Math/CVector3f.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/vector.hpp"

class CSteadyStateAnimInfo {
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  CCharAnimTime mDuration;
  CVector3f mOffset;
  bool mLooping;
#endif

public:
  CSteadyStateAnimInfo(bool looping, const CCharAnimTime& duration, const CVector3f& offset)
  : mDuration(duration), mOffset(offset), mLooping(looping) {}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CSteadyStateAnimInfo(bool looping, const CVector3f& offset,
                       const rstl::vector< CCharAnimTime >& segmentDurations);
#endif

  CCharAnimTime GetDuration() const { return mDuration; }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CCharAnimTime GetDurationFromIndex(int index) const; // Guessed name
#endif
  CVector3f GetOffset() const { return mOffset; }
  const bool IsLooping() const { return mLooping; }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::vector< CCharAnimTime >& GetSegmentDurations() const { // Guessed name
    return mSegmentDurations;
  }

private:
  CCharAnimTime mDuration;
  rstl::vector< CCharAnimTime > mSegmentDurations; // Guessed name
  CVector3f mOffset;
  bool mLooping;
#endif
};
CHECK_SIZEOF(CSteadyStateAnimInfo, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x28 : 0x18)

#endif // MP1_CSTEADYSTATEANIMINFO_HPP
