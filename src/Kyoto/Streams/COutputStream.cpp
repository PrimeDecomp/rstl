#include "Kyoto/Streams/COutputStream.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Streams/StreamSupport.hpp"

#include "Kyoto/Alloc/CMemory.hpp"

#include <stdint.h>
#include <string.h>

COutputStream::COutputStream(const int len)
: mUnwrittenLen(0)
, mBufLen(len)
#if RSTL_KYOTO_OUTPUT_SCRATCH_BUFFER
, mBufPtr(len > 64 ? rs_new_line(22) uchar[len]
                   : &mScratch[32 - reinterpret_cast< uintptr_t >(mScratch) % 31])
#else
, mBufPtr(rs_new_line(22) uchar[len])
#endif
, mNumWrites(0)
#if RSTL_KYOTO_PRIME_OUTPUT_STREAM
, mShiftRegister(0)
, mShiftRegisterOffset(32)
#if RSTL_KYOTO_OUTPUT_SCRATCH_BUFFER
, mScratch()
#endif
#endif
{
}

COutputStream::~COutputStream() {
#if RSTL_KYOTO_OUTPUT_SCRATCH_BUFFER
  if (mBufLen > 64) {
    delete[] static_cast< const uchar* >(mBufPtr);
  }
#else
  delete[] static_cast< const uchar* >(mBufPtr);
#endif
}

#if RSTL_RETAIL_CORRUPTION
void COutputStream::Put(const void* ptr, const size_t len)
#else
void COutputStream::DoPut(const void* ptr, const size_t len)
#endif
{
  uint offset = 0;
  const uchar* offsetPtr = nullptr;
  uint tempLen = len;
  if (tempLen != 0) {
    mNumWrites += tempLen;
    if (tempLen + mUnwrittenLen <= mBufLen) {
      memcpy(static_cast< uchar* >(mBufPtr) + mUnwrittenLen, ptr, tempLen);
      mUnwrittenLen += tempLen;
      return;
    }

    offsetPtr = static_cast< const uchar* >(ptr) + tempLen;
    while (tempLen != 0) {
      const uint count = mBufLen - mUnwrittenLen;
      offset = count;
      if (tempLen < count) {
        offset = tempLen;
      }
      if (offset != 0) {
        memcpy(static_cast< uchar* >(mBufPtr) + mUnwrittenLen, offsetPtr - tempLen, offset);

        tempLen -= offset;
        mUnwrittenLen += offset;
      } else {
        DoFlush();
      }
    }
  }
}

#if RSTL_KYOTO_PRIME_OUTPUT_STREAM
void COutputStream::Flush() {
  FlushShiftRegister();
  DoFlush();
}
#endif

#if RSTL_RETAIL_CORRUPTION
void COutputStream::Flush()
#else
void COutputStream::DoFlush()
#endif
{
  if (mUnwrittenLen != 0) {
    Write(mBufPtr, mUnwrittenLen);
    mUnwrittenLen = 0;
  }
}

#if RSTL_KYOTO_PRIME_OUTPUT_STREAM
void COutputStream::FlushShiftRegister() {
  if (mShiftRegisterOffset < 32) {
    mShiftRegister = CBasics::SwapBytes(mShiftRegister);
    DoPut(&mShiftRegister, min_containing_bytes(32 - mShiftRegisterOffset));
    mShiftRegister = 0;
    mShiftRegisterOffset = 32;
  }
}

void COutputStream::WriteBits(const uint val, const uint bitCount) {

#if NONMATCHING
  for (uint i = bitCount; i > 0; --i) {
    if (mShiftRegisterOffset == 0) {
      FlushShiftRegister();
    }
    mShiftRegisterOffset = mShiftRegisterOffset - 1;
    mShiftRegister |= ((val >> (i - 1)) & 1u) << mShiftRegisterOffset;
  }
#else
  const uint registerOffset = mShiftRegisterOffset;
  if (registerOffset >= bitCount) {
    const uint off = registerOffset - bitCount;
    mShiftRegister |= (val & (bitCount != 32 ? (1 << bitCount) - 1 : 0xffffffff)) << off;
    mShiftRegisterOffset -= bitCount;
  } else {
    const uint shiftAmt = bitCount - registerOffset;
    const uint shiftA = val >> shiftAmt;

    mShiftRegister |= shiftA & (registerOffset != 0x20 ? (1 << registerOffset) - 1 : 0xffffffff);
    mShiftRegisterOffset = 0;
    FlushShiftRegister();
    const uint shift = 32 - shiftAmt;
    mShiftRegister = (val & (shiftAmt != 32 ? (1 << shiftAmt) - 1 : 0xffffffff)) << shift;
    mShiftRegisterOffset -= shiftAmt;
  }
#endif
}
#endif
