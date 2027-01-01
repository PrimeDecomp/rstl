#include "Kyoto/Animation/CCompressedAnimSource.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Animation/CAnimChannelMask.hpp"
#include "Kyoto/Streams/CInputStream.hpp"

#include "string.h"

const uint CCompressedAnimSourceHeader::skHasOffsets = 2;
const uint CCompressedAnimSourceHeader::skHasScales = 4;

CCompressedAnimSourceHeader::CCompressedAnimSourceHeader(CInputStream& in)
: mVersion(in.Get< ushort >())
, mFlags(in.Get< uint >())
, x8_(in.ReadFloat())
, mOffsetScale(in.ReadFloat())
, mScaleScale(in.ReadFloat())
, mAverageVelocity(in)
, mDuration(in.ReadFloat())
, mNumKeyframes(in.Get< ushort >())
, mBufferSize(in.Get< uint >())
, x2c_(-1) {
  if (mVersion != 0) {
    x2c_ = in.Get< signed char >();
  }
}

CCompressedAnimSource::CCompressedAnimSource(CInputStream& in)
: mHeader(in)
, x30_(in.Get< uint >())
, x34_(in.Get< uint >())
, x38_(in.Get< uint >())
, x3c_(in.Get< uint >())
, x40_(mHeader.GetVersion() > 1 ? in.Get< uint >() : 0)
#if RSTL_RETAIL_CORRUPTION
, x44_(mHeader.GetVersion() > 2 ? in.Get< uint >() : 0)
#endif
, mBuffer(ReadOwnedBuffer(in, mHeader.GetBufferSize()))
, mKeyframeTimes(nullptr)
, mChannelMask(nullptr)
, mBaseFrame(nullptr)
, mBitStream(nullptr) {
  RebaseSectionPointers();
  CalcAverageVelocity();
}

CCompressedAnimSource::CCompressedAnimSource(const CCompressedAnimSource& other)
: mHeader(other.mHeader)
, x30_(other.x30_)
, x34_(other.x34_)
, x38_(other.x38_)
, x3c_(other.x3c_)
, x40_(other.x40_)
#if RSTL_RETAIL_CORRUPTION
, x44_(other.x44_)
#endif
, mBuffer(rs_new_line(106) uchar[other.mHeader.GetBufferSize()])
, mKeyframeTimes(nullptr)
, mChannelMask(nullptr)
, mBaseFrame(nullptr)
, mBitStream(nullptr) {
  memcpy(mBuffer.get(), other.mBuffer.get(), mHeader.GetBufferSize());
  RebaseSectionPointers();
}

#if RSTL_RETAIL_CORRUPTION
CCompressedAnimSource::~CCompressedAnimSource() {
  if (mBuffer) {
    mBuffer = nullptr;
  }
}
#endif

uchar* CCompressedAnimSource::ReadOwnedBuffer(CInputStream& in, uint size) {
#if RSTL_RETAIL_CORRUPTION
  uchar* buffer = static_cast< uchar* >(rs_aligned_new_mem2_line(size, 165));
#else
  uchar* buffer = rs_new_line(165) uchar[size];
#endif
  in.Get(buffer, size);
  return buffer;
}

void CCompressedAnimSource::RebaseSectionPointers() {
  if (mBuffer.get() == nullptr) {
    return;
  }
  mKeyframeTimes = mBuffer.get();
  uint offset = x30_;
  mChannelMask = mBuffer.get() + offset;
  offset += x34_;
  mBaseFrame = mBuffer.get() + offset;
  offset += x38_;
  mBitStream = mBuffer.get() + offset;
  offset += x3c_;
  mVisibilityData = mBuffer.get() + offset;
#if RSTL_RETAIL_CORRUPTION
  offset += x40_;
  if (mHeader.GetVersion() > 2) {
    x60_ = mBuffer.get() + offset;
  }
#endif
}

bool CCompressedAnimSource::HasScaleData() const {
  CAnimChannelMask channelMask(mChannelMask, x34_);
  const uchar* masks = channelMask.GetMasks();
  bool hasScale = false;
  const uint numChannels = channelMask.GetNumChannels();
  for (uchar i = 0; i < numChannels; ++i) {
    if (masks[i] & 4) {
      hasScale = true;
    }
  }
  return hasScale;
}

void CCompressedAnimSource::CalcAverageVelocity() {}

float CCompressedAnimSource::GetAverageVelocity() const {
  return mHeader.GetAverageVelocity().Magnitude();
}

CVector3f CCompressedAnimSource::GetRootOffset() const {
  return mHeader.GetDuration() * mHeader.GetAverageVelocity();
}
