#include "Kyoto/Animation/CQuantizedAnimFrame.hpp"

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Animation/CAnimBitStream.hpp"
#include "Kyoto/Animation/CAnimChannelMask.hpp"

#include "string.h"

const uchar CQuantizedAnimFrame::skRotationChannels = 4;
const uchar CQuantizedAnimFrame::skTranslationChannels = 3;
const uchar CQuantizedAnimFrame::skScaleChannels = 3;

#if RSTL_RETAIL_CORRUPTION
// Guessed name
static const uint skDataChannels[] = {0, 4, 3, 7, 3, 7, 6, 10};
#endif

CQuantizedAnimFrame::CQuantizedAnimFrame(uint numDataChannels)
: mOwnsData(true)
, mNumDataChannels(numDataChannels)
, mData(rs_new_line(18) short[numDataChannels]) {}

CQuantizedAnimFrame::CQuantizedAnimFrame(const CQuantizedAnimFrame& other)
: mOwnsData(true)
, mNumDataChannels(other.mNumDataChannels)
, mData(rs_new_line(37) short[other.mNumDataChannels]) {
  other.CopyPackedData(*this);
}

CQuantizedAnimFrame::CQuantizedAnimFrame(short* data, uint numDataChannels)
: mOwnsData(false), mNumDataChannels(numDataChannels), mData(data) {}

CQuantizedAnimFrame::~CQuantizedAnimFrame() {
  if (mOwnsData) {
    delete[] mData;
  }
}

uint CQuantizedAnimFrame::GetPackedDataByteSize() const { return mNumDataChannels * sizeof(short); }

inline void CQuantizedAnimFrame::ReadChannelDelta(uint index, CAnimBitStream& bitPacker) {
  const int delta = bitPacker.ReadNextChannelValue();
  const short previous = mData[index];
  mData[index] = previous + static_cast< short >(delta);
}

#if RSTL_RETAIL_CORRUPTION
void CQuantizedAnimFrame::GetPackedFrame(const CAnimChannelMask& channelMask,
                                         CAnimBitStream& bitPacker) {
  const uchar* masks = channelMask.GetMasks();
  uint count = 0;
  for (uint i = 0; i < channelMask.GetNumChannels(); ++i) {
    count += skDataChannels[masks[i] & 7];
  }
  bitPacker.ReadChannelDeltas(count, mData);
}

void CQuantizedAnimFrame::GetRootPackedData(const CAnimChannelMask& channelMask,
                                            CAnimBitStream& bitPacker) {
  const uint count = skDataChannels[channelMask.GetMasks()[0] & 7];
  bitPacker.ResetChannel();
  const int nextFrame = bitPacker.GetNextFramePosition();
  bitPacker.ReadChannelDeltas(count, mData);
  bitPacker.SetReadPosition(nextFrame);
}
#endif

void CQuantizedAnimFrame::GetPackedData(const CAnimChannelMask& channelMask,
                                        CAnimBitStream& bitPacker) {
  RS_VERIFY_THROW(76, bitPacker.GetNumChannels() == mNumDataChannels, 0,
                  "CQuantizedAnimFrame::GetPackedData -- Number of data channels between packed data "
                  "and quantized data buffer do not match!");

  const uchar numChannels = channelMask.GetNumChannels();
  const uchar* masks = channelMask.GetMasks();
  uchar channel;
  uint dataChannel = 0;
  for (channel = 0; channel < numChannels; ++channel) {
    const uchar mask = masks[channel];
    if (mask & CAnimChannelMask::skRotation) {
      mData[dataChannel] = short(bitPacker.ReadNextChannelValue());
      ReadChannelDelta(dataChannel + 1, bitPacker);
      ReadChannelDelta(dataChannel + 2, bitPacker);
      ReadChannelDelta(dataChannel + 3, bitPacker);
      dataChannel += 4;
    }
    if (mask & CAnimChannelMask::skTranslation) {
      ReadChannelDelta(dataChannel, bitPacker);
      ReadChannelDelta(dataChannel + 1, bitPacker);
      ReadChannelDelta(dataChannel + 2, bitPacker);
      dataChannel += 3;
    }
    if (mask & CAnimChannelMask::skScale) {
      ReadChannelDelta(dataChannel, bitPacker);
      ReadChannelDelta(dataChannel + 1, bitPacker);
      ReadChannelDelta(dataChannel + 2, bitPacker);
      dataChannel += 3;
    }
  }
}

void CQuantizedAnimFrame::CopyPackedData(CQuantizedAnimFrame& out) const {
  memcpy(out.mData, mData, GetPackedDataByteSize());
}

#if RSTL_RETAIL_CORRUPTION
void CQuantizedAnimFrame::CopyRootPackedData(CQuantizedAnimFrame& out) const {
  memcpy(out.mData, mData, 10 * sizeof(short));
}
#endif
