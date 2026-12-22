#include "Kyoto/Animation/CFBStreamedAnimReader.hpp"
#include "Kyoto/Animation/CFBStreamedCompression.hpp"
#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Platform.h"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAllFormatsAnimSource.hpp"
#include "Kyoto/Animation/CAnimMathUtils.hpp"
#include "Kyoto/Animation/CCharAnimMemoryMetrics.hpp"
#include "Kyoto/Animation/CCharLayoutInfo.hpp"
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
#include "Kyoto/Animation/CJointData_LinearStorage.hpp"
#endif

#include "Kyoto/Animation/CSegIdList.hpp"
#include "Kyoto/Animation/CSegStatementSet.hpp"
#include "Kyoto/Math/CMath.hpp"

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/Basics/CCast.hpp"
#include "Kyoto/Math/CloseEnough.hpp"
#include "rstl/types.h"
#include "stddef.h"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CAssetId gCurrentModelId = kInvalidAssetId;
#else

#endif
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
const uchar CFBStreamedAnimReaderTotals::kRotationValueCount = 4;
const uchar CFBStreamedAnimReaderTotals::kOffsetValueCount = 4;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

bool CFBStreamedCompression::HasScaleData() const {
  return GetPerChannelHeaderList(TimeHeader(MainHeader())).HasScaleData();
}
#endif

bool CFBStreamedPerChannelHeaderList::HasOffsetData() const {
  for (const_iterator it = begin(); it != end(); ++it) {
    if (it->GetOffsetBitStorage().GetWidth() != 0) {
      return true;
    }
  }
  return false;
}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

bool CFBStreamedPerChannelHeaderList::HasScaleData() const {
  for (const_iterator it = begin(); it != end(); ++it) {
    if (it->GetScaleBitStorage().GetWidth() != 0) {
      return true;
    }
  }
  return false;
}
#endif
#endif

CFBStreamedAnimReaderTotals::CFBStreamedAnimReaderTotals(const CFBStreamedCompression& source)
: mBuffer(nullptr)
, mCumulativeInts(nullptr) IF_NOT_RSTL_PRIME1(, mHasRotation(nullptr))
, mHasOffset(nullptr) IF_NOT_RSTL_PRIME1(, mHasScale(nullptr))
, mSegIds(nullptr)
, mComputedFloats(nullptr)
, mRotDiv(source.MainHeader().GetRotationValueForOne())
, mOffsetMult(source.MainHeader().GetOffsetResolution())
      IF_NOT_RSTL_PRIME1(, mScaleMult(source.MainHeader().GetScaleResolution()))
, mCurKey(0)
, mCalculated(false)
, mBoneChanCount(source.GetPerChannelHeaderList(source.TimeHeader(source.MainHeader())).size())
#if !RSTL_PRIME1
, mHasOffsetData(
      source.GetPerChannelHeaderList(source.TimeHeader(source.MainHeader())).HasOffsetData())
, mHasScaleData(
      source.GetPerChannelHeaderList(source.TimeHeader(source.MainHeader())).HasScaleData())
, mValuesPerChannel(GetValuesPerChannel())
#endif
{
  Allocate(mBoneChanCount);
  SetToReadStart(source);
}

// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
uchar CFBStreamedAnimReaderTotals::GetValuesPerChannel() const {
  uchar values = 4;
  if (mHasOffsetData) {
    values = 8;
  }
  if (mHasScaleData) {
    values += 4;
  }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return values;
#else
  return static_cast< uchar >(values);
#endif
}
#endif

void CFBStreamedAnimReaderTotals::Allocate(uint channelCount) {
#if RSTL_PRIME1
  const uint shortsSize = channelCount * 16 + (4 - (channelCount * 16) % 4);
  const uint flagsSize = channelCount + (4 - channelCount % 4);
#else
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const uint shortsBytes = channelCount * sizeof(short) * mValuesPerChannel;
#else
  const uint shortsBytes = (channelCount << 1) * mValuesPerChannel;
#endif
  const uint shortsSize = shortsBytes + (4 - shortsBytes % 4);
  const uint rotationFlagsSize =
      channelCount * sizeof(bool) + (4 - (channelCount * sizeof(bool)) % 4);
  const uint offsetFlagsSize = channelCount + (4 - channelCount % 4);
  const uint scaleFlagsSize = channelCount + (4 - channelCount % 4);
#endif

  const uint idsSize = channelCount * 2 + (4 - (channelCount * 2) % 4);
#if RSTL_PRIME1
  const uint floatsSize = channelCount * 32 + (4 - (channelCount * 32) % 4);
  const uint size = shortsSize + flagsSize + idsSize + floatsSize;
  mBuffer = rs_new uchar[size + (4 - size % 4)];
#else
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const uint floatsBytes = channelCount * sizeof(float) * mValuesPerChannel;
#else
  const uint floatsBytes = (channelCount << 2) * mValuesPerChannel;
#endif
  const uint floatsSize = floatsBytes + (4 - floatsBytes % 4);
  const uint size =
      shortsSize + rotationFlagsSize + offsetFlagsSize + scaleFlagsSize + idsSize + floatsSize;
  const uint bufferSize = size + (4 - size % 4);
  mBuffer = rs_new_line(111) uchar[bufferSize];
  mBufferSize = bufferSize;
  CCharAnimMemoryMetrics::AddToTotalSize(mBufferSize, CCharAnimMemoryMetrics::kASS_Two);
#endif
  uint offset = 0;
  mCumulativeInts = reinterpret_cast< short* >(mBuffer + offset);
  offset += shortsSize;
#if !RSTL_PRIME1
  mHasRotation = reinterpret_cast< bool* >(mBuffer + offset);
  offset += rotationFlagsSize;
#endif
  mHasOffset = reinterpret_cast< bool* >(mBuffer + offset);
#if RSTL_PRIME1
  offset += flagsSize;
#else
  offset += offsetFlagsSize;
  mHasScale = reinterpret_cast< bool* >(mBuffer + offset);
  offset += scaleFlagsSize;
#endif
  mSegIds = reinterpret_cast< short* >(mBuffer + offset);
  offset += idsSize;
  mComputedFloats = reinterpret_cast< float* >(mBuffer + offset);
}

CFBStreamedAnimReaderTotals::~CFBStreamedAnimReaderTotals() {
  if (mBuffer != nullptr) {
    delete[] mBuffer;
  }
#if !RSTL_PRIME1
  CCharAnimMemoryMetrics::SubtractFromTotalSize(mBufferSize, CCharAnimMemoryMetrics::kASS_Two);
#endif
}

void CFBStreamedAnimReaderTotals::SetToReadStart(const CFBStreamedCompression& source) {
  mCurKey = 0;
  mCalculated = false;
  const CFBStreamedPerChannelHeaderList& channels =
      source.GetPerChannelHeaderList(source.TimeHeader(source.MainHeader()));
  mBoneChanCount = channels.size();
  short* values = mCumulativeInts;
  uint channel = 0;
  for (CFBStreamedPerChannelHeaderList::const_iterator it = channels.begin(); it != channels.end();
       ++it, ++channel) {
    const CFBStreamedPerChannelHeader& header = *it;
    mSegIds[channel] = header.GetSegId().val();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    const CFBStreamedPerChannelHeader::RotationHeader& rotation = header.GetRotationBitStorage();
#else
    const CFBStreamedPerChannelHeader::RotationHeader* const rotation =
        &header.GetRotationBitStorage();
#endif
    for (uint i = 0; i < 4; ++i) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      *values++ = rotation.GetInitialValue(i);
#else
      *values++ = rotation->GetInitialValue(i);
#endif
    }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    mHasRotation[channel] = rotation.GetWidth() != 0;
    const CFBStreamedPerChannelHeader::OffsetHeader& offset = header.GetOffsetBitStorage();
#else
#if !RSTL_PRIME1
    mHasRotation[channel] = rotation->GetWidth() != 0;
#endif
    const CFBStreamedPerChannelHeader::OffsetHeader& offset = it->GetOffsetBitStorage();
#endif
    for (uint i = 0; i < 3; ++i) {
      *values++ = offset.GetInitialValue(i);
    }
    ++values;
    mHasOffset[channel] = offset.GetWidth() != 0;

#if !RSTL_PRIME1
    if (mHasScaleData) {
      const CFBStreamedPerChannelHeader::ScaleHeader& scale = header.GetScaleBitStorage();
      for (uint i = 0; i < 3; ++i) {
        *values++ = scale.GetInitialValue(i);
      }
      ++values;
      mHasScale[channel] = scale.GetWidth() != 0;
    } else {
      mHasScale[channel] = false;
    }
#endif
  }
}

void CFBStreamedAnimReaderTotals::CalculateDown() {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const float rotationScale = (M_PIF / 2.f) / mRotDiv;
#else
  float scale = (M_PIF / 2.f) / mRotDiv;
#endif
  const short* values = mCumulativeInts;
  float* computed = mComputedFloats;
  for (uint i = 0; i < mBoneChanCount; ++i) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    if (mHasRotation[i]) {
      computed[1] = CMath::FastSinR(rotationScale * CCast::StoF(values[1]));
      computed[2] = CMath::FastSinR(rotationScale * CCast::StoF(values[2]));
      computed[3] = CMath::FastSinR(rotationScale * CCast::StoF(values[3]));
      const float sum =
          computed[1] * computed[1] + computed[2] * computed[2] + computed[3] * computed[3];
      float w = CMath::SqrtF(rstl::max_val(1.f - sum, 0.f));
      if (values[0] != 0) {
        computed[0] = -w;
      } else {
        computed[0] = w;
      }
    }
#else
    if (IF_RSTL_PRIME1_ELSE(true, mHasRotation[i])) {
      computed[1] = CMath::FastSinR(scale * CCast::StoF(values[1]));
      computed[2] = CMath::FastSinR(scale * CCast::StoF(values[2]));
      computed[3] = CMath::FastSinR(scale * CCast::StoF(values[3]));
      const float sum =
          computed[1] * computed[1] + computed[2] * computed[2] + computed[3] * computed[3];
      float w = CMath::SqrtF(CMath::Max(0.f, 1.f - sum));
      if (values[0] != 0) {
        computed[0] = -w;
      } else {
        computed[0] = w;
      }
    }
#endif
    if (mHasOffset[i]) {
      computed[4] = values[4] * mOffsetMult;
      computed[5] = values[5] * mOffsetMult;
      computed[6] = values[6] * mOffsetMult;
    }
    values += 8;
    computed += 8;
#if !RSTL_PRIME1
    if (mHasScaleData) {
      if (mHasScale[i]) {
        computed[0] = values[0] * mScaleMult;
        computed[1] = values[1] * mScaleMult;
        computed[2] = values[2] * mScaleMult;
      }
      values += 4;
      computed += 4;
    }
#endif
  }
  mCalculated = true;
}

CFBStreamedPairOfTotals::CFBStreamedPairOfTotals(
    const TSubAnimTypeToken< CFBStreamedCompression >& source)
: mSource(source)
, mNextSel(true)
, mA(*source)
, mB(*source)
, mAspects(source->TimeHeader(source->MainHeader()),
           CTimeRemainderAndFraction(CCharAnimTime::ZeroFlat(), source->FinestSample()),
           source->GetAnimationDuration())
, mCurKey(0) {}

void CFBStreamedPairOfTotals::SetTime(CMemoryInputToBitLevelLoader& input,
                                      CBitLevelLoader< CMemoryInputToBitLevelLoader >& loader,
                                      const CCharAnimTime& time) {
  mAspects.SetTime(CTimeRemainderAndFraction(time, mSource->FinestSample()));
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const uint prevIndex = mAspects.GetPrevIndex();
  const CFBStreamedCompression& source = *mSource;
#else
  unsigned long prevIndex = mAspects.GetPrevIndex();
  const CFBStreamedCompression* const source = mSource.GetSource();
#endif
  const CFBStreamedPerChannelHeaderList& channels =
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      source.GetPerChannelHeaderList(source.TimeHeader(source.MainHeader()));
#else
      source->GetPerChannelHeaderList(source->TimeHeader(source->MainHeader()));
#endif
  if (Prior().GetFrameNumber() > prevIndex) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    input = CMemoryInputToBitLevelLoader(source.GetBytes(channels));
#else
    input = CMemoryInputToBitLevelLoader(source->GetBytes(channels));
#endif
    loader = CBitLevelLoader< CMemoryInputToBitLevelLoader >(input);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    Prior().SetToReadStart(source);
#else
    Prior().SetToReadStart(*source);
#endif
    mCurKey = 0;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    Prior().IncrementInto(loader, source, Next());
#else
    Prior().IncrementInto(loader, *source, Next());
#endif
    ++mCurKey;
#if !RSTL_PRIME1
    while (Prior().GetFrameNumber() < prevIndex) {
      mNextSel = !mNextSel;
      DoIncrement(loader);
    }
#endif
  } else {
    if (Next().GetFrameNumber() != Prior().GetFrameNumber() + 1) {
      DoIncrement(loader);
    }
    while (Prior().GetFrameNumber() < prevIndex) {
      mNextSel = !mNextSel;
      DoIncrement(loader);
    }
  }
}

void CFBStreamedPairOfTotals::DoIncrement(CBitLevelLoader< CMemoryInputToBitLevelLoader >& loader) {
  const CFBStreamedCompression& source = *mSource;
  ++mCurKey;
  Prior().IncrementInto(loader, source, Next());
}

float CFBStreamedPairOfTotals::GetT() const { return mAspects.GetT(); }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

void CFBStreamedAnimReaderTotals::IncrementInto(
    CBitLevelLoader< CMemoryInputToBitLevelLoader >& loader, const CFBStreamedCompression& source,
    CFBStreamedAnimReaderTotals& out) {
  out.mCalculated = false;
  const CFBStreamedPerChannelHeaderList& channels =
      source.GetPerChannelHeaderList(source.TimeHeader(source.MainHeader()));
  const short* input = mCumulativeInts;
  short* output = out.mCumulativeInts;
  uint channel = 0;
  for (CFBStreamedPerChannelHeaderList::const_iterator it = channels.begin(); it != channels.end();
       ++it, ++channel) {
    if (mHasRotation[channel]) {
      const CFBStreamedPerChannelHeader::RotationHeader& rotation = it->GetRotationBitStorage();
      output[0] = loader.LoadUnsigned(1);
      output[1] = input[1] + loader.LoadSigned(rotation.GetBitCount(1));
      output[2] = input[2] + loader.LoadSigned(rotation.GetBitCount(2));
      output[3] = input[3] + loader.LoadSigned(rotation.GetBitCount(3));
    }
    if (mHasOffset[channel]) {
      const CFBStreamedPerChannelHeader::OffsetHeader& offset = it->GetOffsetBitStorage();
      output[4] = input[4] + loader.LoadSigned(offset.GetBitCount(0));
      output[5] = input[5] + loader.LoadSigned(offset.GetBitCount(1));
      output[6] = input[6] + loader.LoadSigned(offset.GetBitCount(2));
    }
    output += 8;
    input += 8;
    if (mHasScaleData) {
      if (mHasScale[channel]) {
        const CFBStreamedPerChannelHeader::ScaleHeader& scale = it->GetScaleBitStorage();
        output[0] = input[0] + loader.LoadSigned(scale.GetBitCount(0));
        output[1] = input[1] + loader.LoadSigned(scale.GetBitCount(1));
        output[2] = input[2] + loader.LoadSigned(scale.GetBitCount(2));
      }
      output += 4;
      input += 4;
    }
  }
  out.mCurKey = mCurKey + 1;
}
#endif

#if !RSTL_PRIME1
CSegIdToIndexConverter::CSegIdToIndexConverter(const CFBStreamedAnimReaderTotals& totals) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  for (uint i = 0; i < 150; ++i) {
    mIndices[i] = ~0u;
  }
#else
  for (uint i = 0; i < 100; ++i) {
    mIndices[i] = ~0u;
  }
#endif
  uint count = totals.NumEntries();
  for (uint i = 0; i < count; ++i) {
    const uint segId = totals.GetSegId(i);
    mIndices[segId] = i;
  }
  CCharAnimMemoryMetrics::AddToTotalSize(sizeof(mIndices), CCharAnimMemoryMetrics::kASS_Two);
}

CSegIdToIndexConverter::~CSegIdToIndexConverter() {
  CCharAnimMemoryMetrics::SubtractFromTotalSize(sizeof(mIndices), CCharAnimMemoryMetrics::kASS_Two);
}
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS

void CFBStreamedAnimReaderTotals::IncrementInto(
    CBitLevelLoader< CMemoryInputToBitLevelLoader >& loader, const CFBStreamedCompression& source,
    CFBStreamedAnimReaderTotals& out) {
  out.mCalculated = false;
  const CFBStreamedPerChannelHeaderList& channels =
      source.GetPerChannelHeaderList(source.TimeHeader(source.MainHeader()));
  const short* input = mCumulativeInts;
  short* output = out.mCumulativeInts;
  uint channel = 0;
  for (CFBStreamedPerChannelHeaderList::const_iterator it = channels.begin(); it != channels.end();
       ++it, ++channel) {
    if (IF_RSTL_PRIME1_ELSE(true, mHasRotation[channel])) {
      const CFBStreamedPerChannelHeader::RotationHeader& rotation = it->GetRotationBitStorage();
      output[0] = loader.LoadUnsigned(1);
      output[1] = input[1] + loader.LoadSigned(rotation.GetBitCount(1));
      output[2] = input[2] + loader.LoadSigned(rotation.GetBitCount(2));
      output[3] = input[3] + loader.LoadSigned(rotation.GetBitCount(3));
    }
    if (mHasOffset[channel]) {
      const CFBStreamedPerChannelHeader::OffsetHeader& offset = it->GetOffsetBitStorage();
      output[4] = input[4] + loader.LoadSigned(offset.GetBitCount(0));
      output[5] = input[5] + loader.LoadSigned(offset.GetBitCount(1));
      output[6] = input[6] + loader.LoadSigned(offset.GetBitCount(2));
    }
    output += 8;
    input += 8;
#if !RSTL_PRIME1
    if (mHasScaleData) {
      if (mHasScale[channel]) {
        const CFBStreamedPerChannelHeader::ScaleHeader& scale = it->GetScaleBitStorage();
        output[0] = input[0] + loader.LoadSigned(scale.GetBitCount(0));
        output[1] = input[1] + loader.LoadSigned(scale.GetBitCount(1));
        output[2] = input[2] + loader.LoadSigned(scale.GetBitCount(2));
      }
      output += 4;
      input += 4;
    }
#endif
  }
  out.mCurKey = mCurKey + 1;
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CFBStreamedAnimReader::CFBStreamedAnimReader(
    const TSubAnimTypeToken< CFBStreamedCompression >& source, CCharAnimTime time,
    const CAnimPOIData* poiData)
: CAnimSourceReaderBase(rs_new_line(484) TAnimSourceInfo< CFBStreamedCompression >(source), poiData)
#else
CFBStreamedAnimReader::CFBStreamedAnimReader(
    const TSubAnimTypeToken< CFBStreamedCompression >& source,
    CCharAnimTime time IF_NOT_RSTL_PRIME1(, const CAnimPOIData* poiData))
: CAnimSourceReaderBase(rs_new TAnimSourceInfo< CFBStreamedCompression >(source)
                            IF_NOT_RSTL_PRIME1(, poiData))
#endif
, mSource(source)
, mSteadyStateInfo(mSource->GetSteadyStateAnimInfo())
, mTotals(source)
, mInput(
      source->GetBytes(source->GetPerChannelHeaderList(source->TimeHeader(source->MainHeader()))))
, mBitLoader(mInput)
, mSegIdToIndex(mTotals.Prior()) {
  PostConstruct(time);
#if RSTL_PRIME1
  CCharAnimMemoryMetrics::AddToTotalSize(sizeof(CFBStreamedAnimReader),
                                         CCharAnimMemoryMetrics::kASS_Two);
#endif
}

CFBStreamedAnimReader::~CFBStreamedAnimReader() {
#if RSTL_PRIME1
  CCharAnimMemoryMetrics::SubtractFromTotalSize(sizeof(CFBStreamedAnimReader),
                                                CCharAnimMemoryMetrics::kASS_Two);
#endif
}

rstl::ownership_transfer< IAnimReader > CFBStreamedAnimReader::VClone() const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return rstl::ownership_transfer< IAnimReader >(
      rs_new_line(519) CFBStreamedAnimReader(mSource, mCurTime, mPOIData));
#else
  return rstl::ownership_transfer< IAnimReader >(
      rs_new CFBStreamedAnimReader(mSource, mCurTime IF_NOT_RSTL_PRIME1(, mPOIData)));
#endif
}

CCharAnimTime CFBStreamedAnimReader::VGetTimeRemaining() const {
  return mSource->GetAnimationDuration() - mCurTime;
}

CSteadyStateAnimInfo CFBStreamedAnimReader::VGetSteadyStateAnimInfo() const {
  return mSteadyStateInfo;
}

bool CFBStreamedAnimReader::VHasOffset(const CSegId& seg) const {
  const uint index = mSegIdToIndex.SegIdToIndex(seg.val());
  if (index == ~0u) {
    return false;
  }
  return mTotals.Next().HasOffset(index);
}

CVector3f CFBStreamedAnimReader::VGetOffset(const CSegId& seg) const {
  SetReadTime(mCurTime);
  const uint index = mSegIdToIndex.SegIdToIndex(seg.val());
  if (index == ~0u) {
    return CVector3f::Zero();
  }
  return CVector3f::Lerp(mTotals.Prior().GetVector(index), mTotals.Next().GetVector(index),
                         mTotals.GetT());
}

CQuaternion CFBStreamedAnimReader::VGetRotation(const CSegId& seg) const {
  SetReadTime(mCurTime);
  const uint index = mSegIdToIndex.SegIdToIndex(seg.val());
  if (mSegIdToIndex.SegIdToIndex(index) == ~0u) {
    return CQuaternion::NoRotation();
  }
  return CQuaternion::Slerp(mTotals.Prior().GetQuat(index), mTotals.Next().GetQuat(index),
                            mTotals.GetT());
}

bool CFBStreamedAnimReader::VSupportsReverseView() const { return false; }

SAdvancementResults CFBStreamedAnimReader::VReverseView(const CCharAnimTime&) {
  return SAdvancementResults(CCharAnimTime::ZeroFlat(), CAdvancementDeltas());
}

SAdvancementResults CFBStreamedAnimReader::VAdvanceView(const CCharAnimTime& time) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CCharAnimTime curTime = mCurTime;
  const CCharAnimTime& duration = mSource->GetAnimationDuration();
  if (curTime == duration) {
    mCurTime = CCharAnimTime::ZeroFlat();
    SetReadTime(mCurTime);
    mPassedBoolCount = 0;
    mPassedParticleCount = 0;
    mPassedSoundCount = 0;
    mPassedAssetSoundCount = 0;
    mPassedAssetCount = 0;
    return SAdvancementResults(time,
                               CAdvancementDeltas(CVector3f::Zero(), CQuaternion::NoRotation()));
  }
  if (time.EqualsZero()) {
    return SAdvancementResults(CCharAnimTime::ZeroFlat(),
                               CAdvancementDeltas(CVector3f::Zero(), CQuaternion::NoRotation()));
  }
  CSegStatement prior;
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  GetSegStatement(prior, CSegId(0));
  mCurTime += time;
  CCharAnimTime remainder = CCharAnimTime::ZeroFlat();
  if (mCurTime > duration) {
    remainder = mCurTime - duration;
    mCurTime = duration;
  }
  if (close_enough(mCurTime.GetSeconds(), duration.GetSeconds())) {
    mCurTime = duration;
  }
  SetReadTime(mCurTime);
  UpdatePOIStates();
  const CCharAnimTime interval = mSource->FinestSample();
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  CSegStatement next;
  GetSegStatement(next, CSegId(0));
  const CQuaternion priorRotation = prior.Orientation();
  const CQuaternion nextRotation = next.Orientation();
  const CQuaternion priorInverse = priorRotation.BuildInverted();
  CVector3f offset(0.f, 0.f, 0.f);
  if (VHasOffset(CSegId(0))) {
    offset = next.Offset() - prior.Offset();
    const CQuaternion nextInverse = nextRotation.BuildInverted();
    offset = nextInverse.Transform(offset);
  }
  return SAdvancementResults(remainder, CAdvancementDeltas(offset, nextRotation * priorInverse));
#else
  const CCharAnimTime curTime = mCurTime;
  const CCharAnimTime& duration = mSource->GetAnimationDuration();
  if (curTime == duration) {
    mCurTime = CCharAnimTime::ZeroFlat();
    SetReadTime(mCurTime);
    mPassedBoolCount = 0;
    mPassedIntCount = 0;
    mPassedParticleCount = 0;
    mPassedSoundCount = 0;
    return SAdvancementResults(time, CAdvancementDeltas());
  }
  if (time.EqualsZero()) {
    return SAdvancementResults(CCharAnimTime::ZeroFlat(), CAdvancementDeltas());
  }

  CSegStatement prior;
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  GetSegStatement(prior, CSegId::Root());
  mCurTime += time;
  CCharAnimTime remainder = CCharAnimTime::ZeroFlat();
  if (mCurTime > duration) {
    remainder = mCurTime - duration;
    mCurTime = duration;
  }
  SetReadTime(mCurTime);
  if (IF_RSTL_PRIME1_ELSE(mSource->HasPOIData(), true)) {
    UpdatePOIStates();
  }
  const CCharAnimTime interval = mSource->FinestSample();
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  CSegStatement next;
  GetSegStatement(next, CSegId::Root());
  const CQuaternion priorRotation = prior.GetOrientation();
  const CQuaternion nextRotation = next.GetOrientation();
  const CQuaternion priorInverse = priorRotation.BuildInverted();
  CVector3f offset(0.f, 0.f, 0.f);
  if (VHasOffset(CSegId::Root())) {
    offset = next.Offset() - prior.Offset();
    const CQuaternion nextInverse = nextRotation.BuildInverted();
    offset = nextInverse.Transform(offset);
  }
  return SAdvancementResults(remainder, CAdvancementDeltas(offset, nextRotation * priorInverse));
#endif
}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
void CFBStreamedAnimReader::VSetPhase(float phase) {
  mCurTime = CCharAnimTime(phase * mSteadyStateInfo.GetDuration().GetSeconds());
  SetReadTime(mCurTime);
  UpdatePOIStates();
  if (!mCurTime.GreaterThanZero()) {
    mPassedBoolCount = 0;
    mPassedParticleCount = 0;
    mPassedSoundCount = 0;
    mPassedAssetSoundCount = 0;
    mPassedAssetCount = 0;
  }
}
#else
void CFBStreamedAnimReader::VSetPhase(float phase) {
  mCurTime = CCharAnimTime(phase * mSteadyStateInfo.GetDuration().GetSeconds());
  SetReadTime(mCurTime);
  if (IF_RSTL_PRIME1_ELSE(mSource->HasPOIData(), true)) {
    UpdatePOIStates();
    if (!mCurTime.GreaterThanZero()) {
      mPassedBoolCount = 0;
      mPassedIntCount = 0;
      mPassedParticleCount = 0;
      mPassedSoundCount = 0;
    }
  }
}
#endif

void CFBStreamedAnimReader::VGetSegStatementSet(const CSegIdList& list,
                                                CSegStatementSet& setOut) const {
#if RSTL_PRIME1
  SetReadTime(mCurTime);
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  const CSegIdList::const_iterator end = list.end();
  for (CSegIdList::const_iterator it = list.begin(); it != end; ++it) {
    GetSegStatement(setOut[*it], *it);
  }
#else
  VGetSegStatementSet(list, setOut, mCurTime);
#endif
}

void CFBStreamedAnimReader::VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                                                const CCharAnimTime& time) const {
  SetReadTime(time);
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  const CSegIdList::const_iterator end = list.end();
  for (CSegIdList::const_iterator it = list.begin(); it != end; ++it) {
    GetSegStatement(setOut[*it], *it);
  }
}

void CFBStreamedAnimReader::SetReadTime(const CCharAnimTime& time) const {
  mTotals.SetTime(mInput, mBitLoader,
#if RSTL_PRIME1
                  time
#else
                  CCharAnimTime(
                      rstl::min_val(time.GetSeconds(), mSteadyStateInfo.GetDuration().GetSeconds()))
#endif
  );
}

CFBFullBodyAspectsForStream::CFBFullBodyAspectsForStream(
    const CFBKeyFrameReductionPerChannel_HeaderForAll& header,
    const CTimeRemainderAndFraction& time, const CCharAnimTime& duration)
: mHeader(&header), mSampleTime(time.FinestSample()) {
  mLastFrame = CCast::ToUint32(0.5f + duration.GetSeconds() / time.FinestSample());
  mPriorFrame = 0;
  mNextFrame = mHeader->FrameAfter(0);
  mPriorKey = 0;
  mNextKey = 1;
  SetTime(time);
}

void CFBFullBodyAspectsForStream::SetTime(const CTimeRemainderAndFraction& time) {
  const float realTime = time.RealTime();
  uint frame = rstl::min_val(time.IntegerTime(), mLastFrame);
  if (frame < mPriorFrame) {
    mPriorFrame = 0;
    mNextFrame = mHeader->FrameAfter(0);
    mPriorKey = 0;
    mNextKey = 1;
  }
  while (realTime > mNextFrame * mSampleTime && mNextFrame < mLastFrame) {
    uint nextFrame = mHeader->FrameAfter(mNextFrame);
    mPriorFrame = mNextFrame;
    mNextFrame = nextFrame;
    ++mPriorKey;
    ++mNextKey;
  }
  if (mNextFrame == mLastFrame) {
    mT = (realTime / mSampleTime - CCast::ToReal32(mPriorFrame)) /
         CCast::ToReal32(mNextFrame - mPriorFrame);
  } else {
    mT = (realTime / mSampleTime - CCast::ToReal32(mPriorFrame)) /
         CCast::ToReal32(mNextFrame - mPriorFrame);
  }
  mT = rstl::min_val(mT, 1.f);
}

// Prime's Wii advancement routine inlines this helper; Echoes keeps the call.
#if RSTL_PRIME1
inline void CFBStreamedAnimReader::GetSegStatement(CSegStatement& statement,
                                                   const CSegId& seg) const {
  const unsigned long index = mSegIdToIndex.SegIdToIndex(seg.val());
  if (index == ~0u) {
    statement.Set(CQuaternion::NoRotation());
  } else {
    statement.Set(CAnimMathUtils::Slerp(mTotals.Prior().GetQuat(index),
                                        mTotals.Next().GetQuat(index), mTotals.GetT()));
    if (mTotals.Next().HasOffset(index)) {
      const CVector3f prior = mTotals.Prior().GetVector(index);
      const CVector3f next = mTotals.Next().GetVector(index);
      statement.Set(CVector3f::Lerp(prior, next, mTotals.GetT()));
    }
  }
}
#endif

SAdvancementResults
CFBStreamedAnimReader::VGetAdvancementResults(const CCharAnimTime& time,
                                              const CCharAnimTime& startOffset) const {
  const CCharAnimTime startTime = mCurTime + startOffset;
  CCharAnimTime curTime = mCurTime + startOffset;
  const CCharAnimTime& duration = mSource->GetAnimationDuration();
  if (startTime >= duration) {
    return SAdvancementResults(time, CAdvancementDeltas());
  }
  if (time.EqualsZero()) {
    return SAdvancementResults(CCharAnimTime::ZeroFlat(), CAdvancementDeltas());
  }
  SetReadTime(startTime);
  CSegStatement prior;
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  GetSegStatement(prior, CSegId::Root());
  curTime += time;
  CCharAnimTime remainder = CCharAnimTime::ZeroFlat();
  if (curTime > duration) {
    remainder = curTime - duration;
    curTime = duration;
  }
  SetReadTime(curTime);
  const CCharAnimTime interval = mSource->FinestSample();
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  CSegStatement next;
  GetSegStatement(next, CSegId::Root());
  const CQuaternion priorRotation = prior.GetOrientation();
  const CQuaternion nextRotation = next.GetOrientation();
  const CQuaternion priorInverse = priorRotation.BuildInverted();
  CVector3f offset(0.f, 0.f, 0.f);
  if (VHasOffset(CSegId::Root())) {
    offset = next.Offset() - prior.Offset();
    const CQuaternion nextInverse = nextRotation.BuildInverted();
    offset = nextInverse.Transform(offset);
  }
  SetReadTime(mCurTime);
  return SAdvancementResults(remainder, CAdvancementDeltas(offset, nextRotation * priorInverse));
}

#if !RSTL_PRIME1
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
inline void CFBStreamedAnimReader::GetSegStatement(CSegStatement& statement,
                                                   const CSegId& seg) const {
  const unsigned long index = mSegIdToIndex.SegIdToIndex(seg.val());
  if (index == ~0u) {
    statement.Set(CQuaternion::NoRotation());
  } else {
    if (mTotals.Next().HasRotation(index)) {
      statement.Set(CAnimMathUtils::Slerp(mTotals.Prior().GetQuat(index),
                                          mTotals.Next().GetQuat(index), mTotals.GetT()));
    } else {
      statement.Set(CQuaternion::NoRotation());
    }
    if (mTotals.Next().HasOffset(index)) {
      const CVector3f& prior = mTotals.Prior().GetVector(index);
      const CVector3f& next = mTotals.Next().GetVector(index);
      statement.Set(CVector3f::Lerp(prior, next, mTotals.GetT()));
    }
    if (mTotals.Next().HasScale(index)) {
      const CVector3f& prior = mTotals.Prior().GetScale(index);
      const CVector3f& next = mTotals.Next().GetScale(index);
      statement.SetScale(CVector3f::Lerp(prior, next, mTotals.GetT()));
    }
  }
}
#else
void CFBStreamedAnimReader::GetSegStatement(CSegStatement& statement, const CSegId& seg) const {
  const unsigned long index = mSegIdToIndex.SegIdToIndex(seg.val());
  if (index == ~0u) {
    statement.Set(CQuaternion::NoRotation());
  } else {
    if (mTotals.Next().HasRotation(index)) {
      statement.Set(CAnimMathUtils::Slerp(mTotals.Prior().GetQuat(index),
                                          mTotals.Next().GetQuat(index), mTotals.GetT()));
    } else {
      statement.Set(CQuaternion::NoRotation());
    }
    if (mTotals.Next().HasOffset(index)) {
      const CVector3f& prior = mTotals.Prior().GetVector(index);
      const CVector3f& next = mTotals.Next().GetVector(index);
      statement.Set(CVector3f::Lerp(prior, next, mTotals.GetT()));
    }
    if (mTotals.Next().HasScale(index)) {
      const CVector3f& prior = mTotals.Prior().GetScale(index);
      const CVector3f& next = mTotals.Next().GetScale(index);
      statement.SetScale(CVector3f::Lerp(prior, next, mTotals.GetT()));
    }
  }
}

// Guessed name.
static inline CQuaternion SlerpRotation(const CQuaternion& a, const CQuaternion& b, float t) {
  return CAnimMathUtils::Slerp(a, b, t);
}
#endif

void CFBStreamedAnimReader::VGetJointData_Linear(const CCharLayoutInfo& layout,
                                                 CJointData_LinearStorage& data,
                                                 const CCharAnimTime& time) const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  SetReadTime(time);
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  const CFBStreamedAnimReaderTotals& next = mTotals.Next();
  const CFBStreamedAnimReaderTotals& prior = mTotals.Prior();
  const bool hasOffset = next.HasOffsetData();
  const bool hasScale = next.HasScaleData();
  const uint numJoints = next.NumEntries();
  UJointCursor rotations = data.GetRotations();
  UJointCursor translations = data.GetTranslations();
  UJointCursor scales = data.GetScales();
  const ptrdiff_t stride = data.GetStride();
  // clang-format off
  RS_VERIFY_THROW(1048, numJoints == (uint32) layout.GetBodyPartSegIds().size(), false,
                  CBasics::Stringize("Number of seg id's doesn't match in "
                                     "CFBStreamedAnimReader::VGetJointData_Linear for CMDL %s, ANIM %s",
                                     gCurrentModelId.ToHexString().data(),
                                     TToken< CAllFormatsAnimSource >(mSource).GetTag().GetId().ToHexString().data()));
  RS_VERIFY_THROW(1051, next.NumEntries() == prior.NumEntries(), false,
                  CBasics::Stringize("Number of seg id's doesn't match in "
                                     "CFBStreamedAnimReader::VGetJointData_Linear for CMDL %s, ANIM %s",
                                     gCurrentModelId.ToHexString().data(),
                                     TToken< CAllFormatsAnimSource >(mSource).GetTag().GetId().ToHexString().data()));
  // clang-format on
  if (!hasScale && data.HasScales()) {
    data.ResetScales();
  }
  const float t = mTotals.GetT();
  const bool* rotationFlags = next.GetRotationFlags();
  if (!hasScale && !hasOffset) {
    for (uint i = 0; i < numJoints; ++i, ++rotationFlags) {
      if (*rotationFlags) {
        *rotations.mRotation = CAnimMathUtils::Slerp(prior.GetQuat(i), next.GetQuat(i), t);
      } else {
        *rotations.mRotation = CQuaternion::NoRotation();
      }
      rotations.mBytes += stride;
    }
  } else if (!hasScale && hasOffset) {
    data.SetHasOffsets(true);
    const bool* offsetFlags = next.GetOffsetFlags();
    if (data.UsesZeroOffsets()) {
      for (uint i = 0; i < numJoints; ++i) {
        if (*rotationFlags) {
          *rotations.mRotation = CAnimMathUtils::Slerp(prior.GetQuat(i), next.GetQuat(i), t);
        } else {
          *rotations.mRotation = CQuaternion::NoRotation();
        }
        rotations.mBytes += stride;
        ++rotationFlags;
        if (*offsetFlags) {
          *translations.mVector = CVector3f::Lerp(prior.GetVector(i), next.GetVector(i), t);
        } else {
          *translations.mVector = CVector3f::Zero();
        }
        ++offsetFlags;
        translations.mBytes += stride;
      }
    } else {
      const CVector3f* referenceOffsets = layout.GetLinearParentOffsets().data();
      for (uint i = 0; i < numJoints; ++i) {
        if (*rotationFlags) {
          *rotations.mRotation = CAnimMathUtils::Slerp(prior.GetQuat(i), next.GetQuat(i), t);
        } else {
          *rotations.mRotation = CQuaternion::NoRotation();
        }
        rotations.mBytes += stride;
        ++rotationFlags;
        if (*offsetFlags) {
          *translations.mVector = CVector3f::Lerp(prior.GetVector(i), next.GetVector(i), t);
        } else {
          *translations.mVector = *referenceOffsets;
        }
        ++referenceOffsets;
        ++offsetFlags;
        translations.mBytes += stride;
      }
    }
  } else {
    data.SetHasOffsets(true);
    data.SetHasScales(true);
    const bool* offsetFlags = next.GetOffsetFlags();
    const bool* scaleFlags = next.GetScaleFlags();
    if (data.UsesZeroOffsets()) {
      for (uint i = 0; i < numJoints; ++i) {
        if (*rotationFlags) {
          *rotations.mRotation = CAnimMathUtils::Slerp(prior.GetQuat(i), next.GetQuat(i), t);
        } else {
          *rotations.mRotation = CQuaternion::NoRotation();
        }
        rotations.mBytes += stride;
        ++rotationFlags;
        if (*offsetFlags) {
          *translations.mVector = CVector3f::Lerp(prior.GetVector(i), next.GetVector(i), t);
        } else {
          *translations.mVector = CVector3f::Zero();
        }
        ++offsetFlags;
        translations.mBytes += stride;
        if (*scaleFlags) {
          *scales.mVector = CVector3f::Lerp(prior.GetScale(i), next.GetScale(i), t);
        } else {
          *scales.mVector = CVector3f::One();
        }
        ++scaleFlags;
        scales.mBytes += stride;
      }
    } else {
      const CVector3f* referenceOffsets = layout.GetLinearParentOffsets().data();
      for (uint i = 0; i < numJoints; ++i) {
        if (*rotationFlags) {
          *rotations.mRotation = CAnimMathUtils::Slerp(prior.GetQuat(i), next.GetQuat(i), t);
        } else {
          *rotations.mRotation = CQuaternion::NoRotation();
        }
        rotations.mBytes += stride;
        ++rotationFlags;
        if (*offsetFlags) {
          *translations.mVector = CVector3f::Lerp(prior.GetVector(i), next.GetVector(i), t);
        } else {
          *translations.mVector = *referenceOffsets;
        }
        translations.mBytes += stride;
        ++referenceOffsets;
        ++offsetFlags;
        if (*scaleFlags) {
          *scales.mVector = CVector3f::Lerp(prior.GetScale(i), next.GetScale(i), t);
        } else {
          *scales.mVector = CVector3f::One();
        }
        ++scaleFlags;
        scales.mBytes += stride;
      }
    }
  }
  if (time != mCurTime) {
    SetReadTime(mCurTime);
  }
#else
  SetReadTime(time);
  if (!mTotals.Prior().AmCalculatedDown()) {
    mTotals.Prior().CalculateDown();
  }
  if (!mTotals.Next().AmCalculatedDown()) {
    mTotals.Next().CalculateDown();
  }
  const CFBStreamedAnimReaderTotals& next = mTotals.Next();
  const CFBStreamedAnimReaderTotals& prior = mTotals.Prior();
  const bool hasOffset = next.HasOffsetData();
  const bool hasScale = next.HasScaleData();
  UJointCursor rotations = data.GetRotations();
  UJointCursor translations = data.GetTranslations();
  UJointCursor scales = data.GetScales();
  const uint stride = data.GetStride();
  const uint count = next.NumEntries();
  if (!hasScale && data.HasScales()) {
    data.ResetScales();
  }
  const float t = mTotals.GetT();
  const bool* rotationFlags = next.GetRotationFlags();
  if (!hasScale && !hasOffset) {
    for (unsigned long i = 0; i < count; ++i, ++rotationFlags) {
      if (*rotationFlags) {
        *rotations.mRotation = SlerpRotation(prior.GetQuat(i), next.GetQuat(i), t);
      } else {
        *rotations.mRotation = CQuaternion::NoRotation();
      }
      rotations.mBytes += stride;
    }
  } else if (!hasScale && hasOffset) {
    data.SetHasOffsets(true);
    const bool* offsetFlags = next.GetOffsetFlags();
    if (data.UsesZeroOffsets()) {
      for (unsigned long i = 0; i < count; ++i) {
        if (*rotationFlags) {
          *rotations.mRotation = SlerpRotation(prior.GetQuat(i), next.GetQuat(i), t);
        } else {
          *rotations.mRotation = CQuaternion::NoRotation();
        }
        rotations.mBytes += stride;
        ++rotationFlags;
        if (*offsetFlags) {
          *translations.mVector = CVector3f::Lerp(prior.GetVector(i), next.GetVector(i), t);
        } else {
          *translations.mVector = CVector3f::Zero();
        }
        ++offsetFlags;
        translations.mBytes += stride;
      }
    } else {
      const CVector3f* referenceOffsets = layout.GetLinearParentOffsets().data();
      for (unsigned long i = 0; i < count; ++i) {
        if (*rotationFlags) {
          *rotations.mRotation = SlerpRotation(prior.GetQuat(i), next.GetQuat(i), t);
        } else {
          *rotations.mRotation = CQuaternion::NoRotation();
        }
        rotations.mBytes += stride;
        ++rotationFlags;
        if (*offsetFlags) {
          *translations.mVector = CVector3f::Lerp(prior.GetVector(i), next.GetVector(i), t);
        } else {
          *translations.mVector = *referenceOffsets;
        }
        ++referenceOffsets;
        ++offsetFlags;
        translations.mBytes += stride;
      }
    }
  } else {
    data.SetHasOffsets(true);
    data.SetHasScales(true);
    const bool* offsetFlags = next.GetOffsetFlags();
    const bool* scaleFlags = next.GetScaleFlags();
    if (data.UsesZeroOffsets()) {
      for (unsigned long i = 0; i < count; ++i) {
        if (*rotationFlags) {
          *rotations.mRotation = SlerpRotation(prior.GetQuat(i), next.GetQuat(i), t);
        } else {
          *rotations.mRotation = CQuaternion::NoRotation();
        }
        rotations.mBytes += stride;
        ++rotationFlags;
        if (*offsetFlags) {
          *translations.mVector = CVector3f::Lerp(prior.GetVector(i), next.GetVector(i), t);
        } else {
          *translations.mVector = CVector3f::Zero();
        }
        ++offsetFlags;
        translations.mBytes += stride;
        if (*scaleFlags) {
          *scales.mVector = CVector3f::Lerp(prior.GetScale(i), next.GetScale(i), t);
        } else {
          *scales.mVector = CVector3f::One();
        }
        ++scaleFlags;
        scales.mBytes += stride;
      }
    } else {
      const CVector3f* referenceOffsets = layout.GetLinearParentOffsets().data();
      for (unsigned long i = 0; i < count; ++i) {
        if (*rotationFlags) {
          *rotations.mRotation = SlerpRotation(prior.GetQuat(i), next.GetQuat(i), t);
        } else {
          *rotations.mRotation = CQuaternion::NoRotation();
        }
        rotations.mBytes += stride;
        ++rotationFlags;
        if (*offsetFlags) {
          *translations.mVector = CVector3f::Lerp(prior.GetVector(i), next.GetVector(i), t);
        } else {
          *translations.mVector = *referenceOffsets;
        }
        translations.mBytes += stride;
        ++referenceOffsets;
        ++offsetFlags;
        if (*scaleFlags) {
          *scales.mVector = CVector3f::Lerp(prior.GetScale(i), next.GetScale(i), t);
        } else {
          *scales.mVector = CVector3f::One();
        }
        ++scaleFlags;
        scales.mBytes += stride;
      }
    }
  }
  if (time != mCurTime) {
    SetReadTime(mCurTime);
  }
#endif
}

void CFBStreamedAnimReader::VGetJointData_Linear(const CCharLayoutInfo& layout,
                                                 CJointData_LinearStorage& data) const {
  VGetJointData_Linear(layout, data, mCurTime);
}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

const CVisibilityAnimationDataReader*
CFBStreamedAnimReader::VGetVisibilityDataAtCurrentTime() const {
  return nullptr;
}

const CVisibilityAnimationDataReader*
CFBStreamedAnimReader::VGetVisibilityDataAtTime(const CCharAnimTime& time) const {
  return nullptr;
}
#endif
#endif
