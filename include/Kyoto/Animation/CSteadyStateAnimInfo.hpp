#ifndef MP1_CSTEADYSTATEANIMINFO_HPP
#define MP1_CSTEADYSTATEANIMINFO_HPP

#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Math/CVector3f.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/vector.hpp"

class CSteadyStateAnimInfo {
public:
  CSteadyStateAnimInfo(bool looping, const CCharAnimTime& duration, const CVector3f& offset)
  : mDuration(duration), mOffset(offset), mLooping(looping) {}
  CSteadyStateAnimInfo(bool looping, const CVector3f& offset,
                       const rstl::vector< CCharAnimTime >& segmentDurations);

  CCharAnimTime GetDuration() const { return mDuration; }
  CCharAnimTime GetDurationFromIndex(int index) const; // Guessed name
  CVector3f GetOffset() const { return mOffset; }
  const bool IsLooping() const { return mLooping; }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::vector< CCharAnimTime >& GetSegmentDurations() const { // Guessed name
    return mSegmentDurations;
  }
#endif

private:
  CCharAnimTime mDuration;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< CCharAnimTime > mSegmentDurations; // Guessed name
#endif
  CVector3f mOffset;
  bool mLooping;
};
CHECK_SIZEOF(CSteadyStateAnimInfo, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x28 : 0x18)

#endif // MP1_CSTEADYSTATEANIMINFO_HPP
