#include "Kyoto/Animation/CAnimBitStream.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"

#include "rstl/math.hpp"

CAnimBitStream::CAnimBitStream(const void* data, uint size)
: mNumChannels(0)
, mWordCount(1)
, x8_(0)
, mChannelBitCounts(nullptr)
, mWords(nullptr)
, mCurrentChannel(0)
#if RSTL_RETAIL_CORRUPTION
, mWordOffset(0)
, mFrameBits(0)
, mBitOffset(0)
, mOwnsData(false)
, mFrameSizeKnown(false)
#else
, mBitOffset(0)
, mWordOffset(0)
, mOwnsData(false)
#endif
{
  CMemoryInStream in(data, size, CMemoryInStream::kOS_NotOwned);
  mNumChannels = in.ReadInt32();
  mWordCount = in.ReadInt32();
  x8_ = in.ReadInt32();
  const uchar* channelBitCounts = static_cast< const uchar* >(data) + in.GetReadPosition();
  mChannelBitCounts = channelBitCounts;
  mWords = reinterpret_cast< const uint* >(channelBitCounts + GetChannelBitCountsByteSize());
}

CAnimBitStream::~CAnimBitStream() {
  if (mOwnsData) {
    delete[] mChannelBitCounts;
    delete[] mWords;
  }
}

int CAnimBitStream::ReadNextChannelValue() {
  if (mWordOffset < mWordCount) {
    // The native reader skips the leading bit in each channel cycle.
    if (mCurrentChannel == 0) {
      ReadBit();
    }

    const uchar bits = mChannelBitCounts[mCurrentChannel];
    ++mCurrentChannel;
    if (mCurrentChannel >= mNumChannels) {
      mCurrentChannel = 0;
    }
    return ReadSignedBits(bits);
  }
  return 0;
}

#if RSTL_RETAIL_CORRUPTION
void CAnimBitStream::ReadChannelDeltas(uint count, short* values) {
  if (count == 0) {
    return;
  }

  uint word = mWords[mWordOffset] >> mBitOffset;
  int remaining = 32 - mBitOffset;
  if (mCurrentChannel == 0) {
    word >>= 1;
    if (--remaining == 0) {
      word = mWords[++mWordOffset];
      remaining = 32;
    }
  }

  do {
    const uint bits = mChannelBitCounts[mCurrentChannel++];
    if (bits != 0) {
      const uint mask = (1u << bits) - 1;
      uint value = word & mask;
      word >>= bits;
      remaining -= bits;
      if (remaining < 0) {
        word = mWords[++mWordOffset];
        value |= (word << (bits + remaining)) & mask;
        word >>= -remaining;
        remaining += 32;
      }
      if (value & (1u << (bits - 1))) {
        value |= ~mask;
      }
      *values += static_cast< short >(value);
    }
    ++values;
  } while (--count);

  mBitOffset = 32 - remaining;
  if (mBitOffset == 32) {
    mBitOffset = 0;
    ++mWordOffset;
  }
  if (mCurrentChannel >= mNumChannels) {
    mCurrentChannel = 0;
  }
}
#endif

void CAnimBitStream::ResetReadPosition() {
  mCurrentChannel = 0;
  mWordOffset = 0;
  mBitOffset = 0;
}

#if RSTL_RETAIL_CORRUPTION
void CAnimBitStream::ResetChannel() { mCurrentChannel = 0; }

void CAnimBitStream::CalculateFrameSize() {
  mFrameBits = 1;
  for (uint i = 0; i < mNumChannels; ++i) {
    mFrameBits += mChannelBitCounts[i];
  }
  mFrameSizeKnown = true;
}

int CAnimBitStream::GetNextFramePosition() {
  if (!mFrameSizeKnown) {
    CalculateFrameSize();
  }
  return mFrameBits + (mWordOffset * 32 + mBitOffset);
}

void CAnimBitStream::SetReadPosition(int position) {
  mBitOffset = position & 31;
  mWordOffset = position >> 5;
}
#endif

uint CAnimBitStream::ReadBits(uchar bits) {
  uint count;
  uint value = 0;
  uint shift = 0;
  while (bits != 0) {
    count = rstl::min_val< uchar >(32 - mBitOffset, bits);
    const uint padding = 32 - count;
    value |= ((mWords[mWordOffset] >> mBitOffset) << padding) >> (padding - shift);
    mBitOffset = mBitOffset + count;
    shift += count;
    bits -= count;
    if (mBitOffset == 32) {
      mBitOffset = 0;
      ++mWordOffset;
    }
  }
  return value;
}

int CAnimBitStream::ReadSignedBits(uchar bits) {
  if (bits == 0) {
    return 0;
  }
  uint value = ReadBits(bits);
  if (value & (1 << (bits - 1))) {
    value |= ~0u << bits;
  }
  return value;
}

uint CAnimBitStream::ReadBit() { return ReadBits(1); }

uint CAnimBitStream::GetChannelBitCountsByteSize() const { return mNumChannels * sizeof(uchar); }
