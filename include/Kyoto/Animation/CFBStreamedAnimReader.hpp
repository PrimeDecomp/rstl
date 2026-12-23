#ifndef _CFBSTREAMEDANIMREADER
#define _CFBSTREAMEDANIMREADER
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/TLoadedVal.hpp"

#include "Kyoto/Animation/CAnimSourceReaderBase.hpp"
#include "Kyoto/Animation/CCharAnimMemoryMetrics.hpp"

#include "Kyoto/Animation/CTimeRemainderAndFraction.hpp"
#include "Kyoto/Basics/CCast.hpp"
#include "Kyoto/Animation/TSubAnimTypeToken.hpp"

#include "rstl/math.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CFBStreamedCompression.hpp"
#include "Kyoto/Animation/TAnimSourceInfo.hpp"
#include "Kyoto/CAssetId.hpp"
#else
#include "Kyoto/Animation/TLoadedContainer.hpp"
#endif

class CFBStreamedCompression;
class CMemoryInputToBitLevelLoader;
template < typename T >
class CBitLevelLoader;
class CSegStatement;
class CFBKeyFrameReductionPerChannel_HeaderForAll;

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
extern CAssetId gCurrentModelId; // Guessed name
#else
template < typename T >
class TAnimSourceInfo : public IAnimSourceInfo {
public:
  explicit TAnimSourceInfo(const TSubAnimTypeToken< T >& source) : mSource(source) {}
#if RSTL_PRIME1
  bool HasPOIData() const override { return mSource->HasPOIData(); }
  CCharAnimTime GetAnimationDuration() const override { return mSource->GetAnimationDuration(); }
  const rstl::vector< CSoundPOINode >& GetSoundPOIStream() const override {
    return mSource->GetSoundPOIStream();
  }
  const rstl::vector< CParticlePOINode >& GetParticlePOIStream() const override {
    return mSource->GetParticlePOIStream();
  }
  const rstl::vector< CInt32POINode >& GetInt32POIStream() const override {
    return mSource->GetInt32POIStream();
  }
  const rstl::vector< CBoolPOINode >& GetBoolPOIStream() const override {
    return mSource->GetBoolPOIStream();
  }
#else
  CCharAnimTime GetAnimationDuration() const override { return mSource->GetAnimationDuration(); }
  bool HasScaleData() const override { return mSource->HasScaleData(); }
#endif

private:
  TSubAnimTypeToken< T > mSource;
};
#endif

class CFBStreamedAnimReaderTotals {
public:
  explicit CFBStreamedAnimReaderTotals(const CFBStreamedCompression& source);

  ~CFBStreamedAnimReaderTotals();
  void CalculateDown();
  void SetToReadStart(const CFBStreamedCompression& source);
  void IncrementInto(CBitLevelLoader< CMemoryInputToBitLevelLoader >& loader,
                     const CFBStreamedCompression& source, CFBStreamedAnimReaderTotals& out);
  uint GetFrameNumber() const { return mCurKey; }
  uint NumEntries() const { return mBoneChanCount; }
  uint GetSegId(uint index) const { return mSegIds[index]; }
  bool HasOffset(uint index) const { return mHasOffset[index]; }
#if RSTL_PRIME1
  // Prime stores a rotation and an offset for every channel, and no scale.
  bool HasRotation(uint index) const { return true; }
  bool HasScale(uint index) const { return false; }
  uint GetNumValuesPerChannel() const { return 8; } // Guessed name.
  static uint GetNumRotationValues() { return 4; }  // Guessed name.
  const bool HasOffsetData() const { return true; }
  const bool HasScaleData() const { return false; }
#else
  const bool* GetRotationFlags() const { return mHasRotation; } // Guessed name.
  const bool* GetOffsetFlags() const { return mHasOffset; }     // Guessed name.
  const bool* GetScaleFlags() const { return mHasScale; }       // Guessed name.
  bool HasRotation(uint index) const { return mHasRotation[index]; }
  bool HasScale(uint index) const { return mHasScale[index]; }
  uint GetNumValuesPerChannel() const { return mValuesPerChannel; }  // Guessed name.
  static uint GetNumRotationValues() { return kRotationValueCount; } // Guessed name.
  const bool HasOffsetData() const { return mHasOffsetData; }
  const bool HasScaleData() const { return mHasScaleData; }
  const CVector3f& GetScale(uint index) const {
    uint offset = mHasOffsetData ? kRotationValueCount + kOffsetValueCount : kRotationValueCount;
    return *reinterpret_cast< const CVector3f* >(mComputedFloats +
                                                 (offset + index * mValuesPerChannel));
  }
#endif

  bool AmCalculatedDown() const { return mCalculated; }
  const CQuaternion& GetQuat(uint index) const {
    return *reinterpret_cast< const CQuaternion* >(mComputedFloats +
                                                   index * GetNumValuesPerChannel());
  }
  const CVector3f& GetVector(uint index) const {
    uint offset = index * GetNumValuesPerChannel() + GetNumRotationValues();
    return *reinterpret_cast< const CVector3f* >(mComputedFloats + offset);
  }

private:
  static const uchar kRotationValueCount; // Guessed name.
  static const uchar kOffsetValueCount;   // Guessed name.

  void Allocate(uint channelCount);
  uchar GetValuesPerChannel() const; // Guessed name.

  uchar* mBuffer;
#if !RSTL_PRIME1
  uint mBufferSize;
#endif

  short* mCumulativeInts;
#if !RSTL_PRIME1
  bool* mHasRotation;
#endif
  bool* mHasOffset;

#if !RSTL_PRIME1
  bool* mHasScale;
#endif

  short* mSegIds;
  float* mComputedFloats;
  uint mRotDiv;
  float mOffsetMult;
#if !RSTL_PRIME1
  float mScaleMult;
#endif

  uint mCurKey;
  bool mCalculated;
  uint mBoneChanCount;
#if !RSTL_PRIME1
  bool mHasOffsetData;
  bool mHasScaleData;
  uchar mValuesPerChannel;
#endif
};
CHECK_SIZEOF(CFBStreamedAnimReaderTotals, RSTL_PRIME1 ? 0x28 : 0x3c)

class CFBFullBodyAspectsForStream {
public:
  CFBFullBodyAspectsForStream(const CFBKeyFrameReductionPerChannel_HeaderForAll& header,
                              const CTimeRemainderAndFraction& time, const CCharAnimTime& duration);
  void SetTime(const CTimeRemainderAndFraction& time);
  uint GetPrevIndex() const { return mPriorKey; }
  float GetT() const { return mT; }

private:
  const CFBKeyFrameReductionPerChannel_HeaderForAll* mHeader;
  uint mPriorFrame;
  uint mNextFrame;
  uint mLastFrame;
  float mSampleTime;
  float mT;
  uint mPriorKey;
  uint mNextKey;
};
CHECK_SIZEOF(CFBFullBodyAspectsForStream, 0x20)

class CFBStreamedPairOfTotals {
public:
  explicit CFBStreamedPairOfTotals(const TSubAnimTypeToken< CFBStreamedCompression >& source);

  void SetTime(CMemoryInputToBitLevelLoader& input,
               CBitLevelLoader< CMemoryInputToBitLevelLoader >& loader, const CCharAnimTime& time);
  void DoIncrement(CBitLevelLoader< CMemoryInputToBitLevelLoader >& loader);
  float GetT() const;
  CFBStreamedAnimReaderTotals& Prior() { return mNextSel ? mA : mB; }
  CFBStreamedAnimReaderTotals& Next() { return mNextSel ? mB : mA; }

private:
  TSubAnimTypeToken< CFBStreamedCompression > mSource;
  bool mNextSel;
  CFBStreamedAnimReaderTotals mA;
  CFBStreamedAnimReaderTotals mB;
  CFBFullBodyAspectsForStream mAspects;
  uint mCurKey;
};
CHECK_SIZEOF(CFBStreamedPairOfTotals, RSTL_PRIME1 ? 0x88 : 0xb0)

class CMemoryInputToBitLevelLoader {
  friend class CBitLevelLoader< CMemoryInputToBitLevelLoader >;

public:
#if NONMATCHING
  CMemoryInputToBitLevelLoader(const uint* data) : mData(reinterpret_cast< const uchar* >(data)) {}
#else
  explicit CMemoryInputToBitLevelLoader(const uint* data)
  : mData(reinterpret_cast< const uchar* >(data) - sizeof(uint)) {}
#endif

private:
  const uchar* mData;
};
CHECK_SIZEOF(CMemoryInputToBitLevelLoader, 0x4)

template < typename T >
class CBitLevelLoader {
public:
  explicit CBitLevelLoader(T& input) : mInput(&input), mWord(Input(*mInput)), mBit(0) {}

  uint LoadUnsigned(uint bits);
  int LoadSigned(uint bits);

private:
  static uint Input(T& input);

  T* mInput;
  uint mWord;
  uint mBit;
};

template < typename T >
RSTL_KYOTO_ANIMATION_INLINE uint CBitLevelLoader< T >::LoadUnsigned(uint bits) {
  uint remaining = bits;
  uint result = 0;
  uint shift = 0;
  while (remaining != 0) {
#if NONMATCHING
    if (mBit == 32) {
      mBit = 0;
      mWord = Input(*mInput);
    }
#endif
    uint count = rstl::min_val(32 - mBit, remaining);
    uint highShift = 32 - count;
    result |= ((mWord >> mBit) << highShift) >> (highShift - shift);
    mBit += count;
    shift += count;
    remaining -= count;
#if !NONMATCHING
    if (mBit == 32) {
      mBit = 0;
      mWord = Input(*mInput);
    }
#endif
  }
  return result;
}

template < typename T >
RSTL_KYOTO_ANIMATION_INLINE int CBitLevelLoader< T >::LoadSigned(uint bits) {
  if (bits == 0) {
    return 0;
  }
  uint value = LoadUnsigned(bits);
#if NONMATCHING
  if (bits < 32 && (value & (1u << (bits - 1)))) {
#else
  if (value & (1 << (bits - 1))) {
#endif
    value |= ~0u << bits;
  }
  return value;
}

template <>
inline uint
CBitLevelLoader< CMemoryInputToBitLevelLoader >::Input(CMemoryInputToBitLevelLoader& input) {
#if NONMATCHING
  uint value = TLoadedVal< uint >::Read(input.mData);
  input.mData += sizeof(uint);
  return value;
#else
  input.mData += sizeof(uint);
  return TLoadedVal< uint >::Read(input.mData);
#endif
}

class CSegIdToIndexConverter {
public:
  explicit CSegIdToIndexConverter(const CFBStreamedAnimReaderTotals& totals);
#if !RSTL_PRIME1
  ~CSegIdToIndexConverter();
#endif

  uint SegIdToIndex(uint seg) const { return mIndices[seg]; }

private:
  uint mIndices[RSTL_KYOTO_SEGMENT_COUNT];
};
CHECK_SIZEOF(CSegIdToIndexConverter, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x258 : 0x190)

#if RSTL_PRIME1
inline CSegIdToIndexConverter::CSegIdToIndexConverter(const CFBStreamedAnimReaderTotals& totals) {
  for (uint i = 0; i < RSTL_KYOTO_SEGMENT_COUNT; ++i) {
    mIndices[i] = ~0u;
  }
  uint count = totals.NumEntries();
  for (uint i = 0; i < count; ++i) {
    mIndices[totals.GetSegId(i)] = i;
  }
}
#endif

class CFBStreamedAnimReader : public CAnimSourceReaderBase {
public:
  CFBStreamedAnimReader(const TSubAnimTypeToken< CFBStreamedCompression >& source,
                        CCharAnimTime time, const CAnimPOIData* poiData);

  // IAnimReader
  ~CFBStreamedAnimReader() override;
  SAdvancementResults VAdvanceView(const CCharAnimTime& time) override;

  CCharAnimTime VGetTimeRemaining() const override;
  CSteadyStateAnimInfo VGetSteadyStateAnimInfo() const override;
  bool VHasOffset(const CSegId& seg) const override;
  CVector3f VGetOffset(const CSegId& seg) const override;
  CQuaternion VGetRotation(const CSegId& seg) const override;
  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut) const override;
  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                           const CCharAnimTime& time) const override;
#if !RSTL_PRIME1
  void VGetJointData_Linear(const CCharLayoutInfo& layout, CJointData_LinearStorage& data,
                            const CCharAnimTime& time) const override;
  void VGetJointData_Linear(const CCharLayoutInfo& layout,
                            CJointData_LinearStorage& data) const override;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CVisibilityAnimationDataReader* VGetVisibilityDataAtCurrentTime() const override;
  const CVisibilityAnimationDataReader*
  VGetVisibilityDataAtTime(const CCharAnimTime& time) const override;
#endif
#endif

  rstl::ownership_transfer< IAnimReader > VClone() const override;
  void VSetPhase(float phase) override;
  SAdvancementResults VGetAdvancementResults(const CCharAnimTime& time,
                                             const CCharAnimTime& startOffset) const override;

  virtual bool VSupportsReverseView() const;
  virtual SAdvancementResults VReverseView(const CCharAnimTime& time);
  CFBStreamedAnimReader(const TSubAnimTypeToken< CFBStreamedCompression >& source,
                        CCharAnimTime time);

private:
  void SetReadTime(const CCharAnimTime& time) const;
  void GetSegStatement(CSegStatement& statement, const CSegId& seg) const;

  TSubAnimTypeToken< CFBStreamedCompression > mSource;
  CSteadyStateAnimInfo mSteadyStateInfo;
  mutable CFBStreamedPairOfTotals mTotals;
  mutable CMemoryInputToBitLevelLoader mInput;
  mutable CBitLevelLoader< CMemoryInputToBitLevelLoader > mBitLoader;
  CSegIdToIndexConverter mSegIdToIndex;
};
CHECK_CHILD_SIZEOF(CFBStreamedAnimReader, CAnimSourceReaderBase,
                   RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x350
                   : RSTL_PRIME1                   ? 0x250
                                                   : 0x278)

#endif // _CFBSTREAMEDANIMREADER
