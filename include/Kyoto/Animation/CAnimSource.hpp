#ifndef _CANIMSOURCE
#define _CANIMSOURCE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimPOIData.hpp"
#include "Kyoto/Animation/CAnimMemoryAllocator.hpp"

#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Animation/CSteadyStateAnimInfo.hpp"
#include "Kyoto/Animation/IAnimReader.hpp"

#include "Kyoto/Math/CQuaternion.hpp"
#include "Kyoto/SObjectTag.hpp"

#include "rstl/auto_ptr.hpp"
#include "rstl/pair.hpp"
#include "rstl/set.hpp"
#include "rstl/string.hpp"
#include "rstl/math.hpp"

#include "rstl/vector.hpp"
#include "Kyoto/Animation/CVisibilityAnimationDataList.hpp"

class CInputStream;

class IObjectStore;
class CCharLayoutInfo;
class CJointData_LinearStorage;

class CSegIdList;
class CSegStatement;

class CSegStatementSet;

class RotationAndOffsetStorage {
public:
  struct CRotationAndOffsetVectors {
    explicit CRotationAndOffsetVectors(CInputStream& in);

    rstl::vector< CQuaternion > mRotations;
    rstl::vector< CVector3f > mOffsets;
  };

  RotationAndOffsetStorage(const CRotationAndOffsetVectors& vectors, uint numFrames);
  static uint DataSizeInBytes(uint rotationsPerFrame, uint offsetsPerFrame, uint numFrames);

  rstl::auto_ptr< uint > GetRotationsAndOffsets(const rstl::vector< CQuaternion >& rotations,
                                                const rstl::vector< CVector3f >& offsets,
                                                uint numFrames);
  static void CopyRotationsAndOffsets(const rstl::vector< CQuaternion >& rotations,
                                      const rstl::vector< CVector3f >& offsets, uint numFrames,
                                      float* buffer);

  uint GetFrameSizeInBytes() const;

  const uint* StartForFrame(uint frame) const {
#if RSTL_PRIME1
    return mStorage.get() + frame * (mRotationsPerFrame * 4 + mOffsetsPerFrame * 3);
#else
    return mStorage.get() +
           (mRotationsPerFrame * 4 + mOffsetsPerFrame * 3) * rstl::min_val(frame, mNumFrames - 1);
#endif
  }

  const CQuaternion& GetRotation(uint channel, uint frame) const {
    const uint* start = StartForFrame(frame);
    return *reinterpret_cast< const CQuaternion* >(start + channel * 4);
  }

  const CVector3f& GetOffset(uint channel, uint frame) const {
    const uint* start = StartForFrame(frame);
    const uint offset = mRotationsPerFrame * 4 + channel * 3;
    return *reinterpret_cast< const CVector3f* >(start + offset);
  }

  uint GetRotationCount() const { return mRotationsPerFrame; } // Guessed name
  const CVector3f* GetOffsetsForFrame(uint frame) const {
    const uint offset = GetFrameWordOffset(frame) + mRotationsPerFrame * 4;
    return reinterpret_cast< const CVector3f* >(mStorage.get() + offset);
  }
  uint GetOffsetCount() const { return mOffsetsPerFrame; }

private:
  uint GetFrameWordOffset(uint frame) const {
    frame = rstl::min_val(frame, mNumFrames - 1);
    const uint wordsPerFrame = mRotationsPerFrame * 4 + mOffsetsPerFrame * 3;
    return wordsPerFrame * frame;
  }

  rstl::auto_ptr< uint > mStorage;
  uint mNumFrames;
  uint mRotationsPerFrame;
  uint mOffsetsPerFrame;
};
CHECK_SIZEOF(RotationAndOffsetStorage, 0x14)

class CAnimSource {
public:
#if RSTL_PRIME1
  CAnimSource(CInputStream& in, IObjectStore& store);
#else
  explicit CAnimSource(CInputStream& in);
#endif

  ~CAnimSource();

  bool HasRotation(const CSegId& seg) const;

  bool HasOffset(const CSegId& seg) const;
  bool HasScale(const CSegId& seg) const;
  CVector3f GetOffset(const CSegId& seg, const CCharAnimTime& time) const;
  CQuaternion GetRotation(const CSegId& seg, const CCharAnimTime& time) const;
#if RSTL_PRIME1
  bool HasPOIData() const { return !mEventData.null(); }
  const rstl::vector< CBoolPOINode >& GetBoolPOIStream() const;
  const rstl::vector< CInt32POINode >& GetInt32POIStream() const;
  const rstl::vector< CParticlePOINode >& GetParticlePOIStream() const;
  const rstl::vector< CSoundPOINode >& GetSoundPOIStream() const;
  rstl::set< rstl::pair< rstl::string, int > > GetUniqueBoolPOIs() const;
#endif

  CVector3f GetOverallOffset(const CCharAnimTime& time) const {
    CSegId root = GetPrimaryOffsetChannel();
    return GetOffset(root, time);
  }
  CSteadyStateAnimInfo GetSteadyStateAnimInfo(const CCharAnimTime& time) const {
    return CSteadyStateAnimInfo(false, GetAnimationDuration(), GetOverallOffset(time));
  }
  void CalcAverageVelocity();
  void GetSegStatementSet(const CSegIdList& list, CSegStatementSet& set,
                          const CCharAnimTime& time) const;
  // Guessed name.
  void GetJointData_Linear(const CCharLayoutInfo& layout, CJointData_LinearStorage& storage,
                           const CCharAnimTime& time) const;
  const CVisibilityAnimationDataReader* GetVisibilityDataAtTime(const CCharAnimTime& time) const;

  const CCharAnimTime& GetAnimationDuration() const { return mDuration; }
  const CCharAnimTime& GetTimePerFrame() const { return mInterval; }
  CSegId GetPrimaryOffsetChannel() const { return mRoot; }

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CVector3f& GetRootOffset() const { return mRootDisplacement; } // Guessed name
  float GetAverageVelocity() const;
#else
  float GetAverageVelocity() const { return mAverageVelocity; }
#endif
#if !RSTL_PRIME1
  // Guessed name.
  bool HasScaleData() const { return !mScales.empty(); }
#endif

  // Guessed name; the channel of a segment, negative when it has none.
  const schar& GetSegmentChannel(const CSegId& seg) const {
#if RSTL_PRIME1
    return mRotationChannels[seg.val()];
#else
    return mSegmentChannels[seg.val()];
#endif
  }

private:
  // Guessed names.
  void GetSegStatement(const CSegId& seg, uint frame, uint nextFrame, float weight,
                       CSegStatement& statement) const;
  uint GetSize() const;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  ushort mVersion; // Guessed name
#endif

  CCharAnimTime mDuration;
  CCharAnimTime mInterval;
  uint mFrameCount;
#if RSTL_PRIME1
  uint x14_;
  uint x18_;
#endif

  CSegId mRoot;
#if !RSTL_PRIME1
  rstl::vector< schar, CAnimMemoryAllocator > mSegmentChannels;
#endif
  rstl::vector< schar, CAnimMemoryAllocator > mRotationChannels;
  rstl::vector< schar, CAnimMemoryAllocator > mOffsetChannels;
#if !RSTL_PRIME1
  rstl::vector< schar, CAnimMemoryAllocator > mScaleChannels;
  rstl::vector< CVector3f, CAnimMemoryAllocator > mScales;
  uint mScalesPerFrame;
#endif

  RotationAndOffsetStorage mStorage;
#if RSTL_PRIME1
  CAssetId mEventId;
  rstl::auto_ptr< TLockedToken< CAnimPOIData > > mEventData;
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CVector3f mRootDisplacement;                  // Guessed name
  CVisibilityAnimationDataList mVisibilityData; // Guessed name
#else
  float mAverageVelocity;
#endif
};
CHECK_SIZEOF(CAnimSource, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x98 : RSTL_PRIME1 ? 0x64 : 0x84)

#endif // _CANIMSOURCE
