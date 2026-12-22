#ifndef _CFBSTREAMEDCOMPRESSION
#define _CFBSTREAMEDCOMPRESSION
#include "rstl/RstlVersions.h"
#include "rstl/static_assert.hpp"

#include "rstl/types.h"
#include "Kyoto/Animation/TLoadedVal.hpp"

#include "Kyoto/Animation/CAnimPOIData.hpp"
#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Animation/CSteadyStateAnimInfo.hpp"

#if RSTL_PRIME1
#include "string.h"
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Alloc/Assert.hpp"
#endif

#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Animation/IAnimReader.hpp"
#include "Kyoto/Math/CVector3f.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/TToken.hpp"

#include "rstl/auto_ptr.hpp"
#include "rstl/pair.hpp"
#include "rstl/single_ptr.hpp"

#if !RSTL_PRIME1
#include "string.h"
#endif

class IObjectStore;

class CStandardMultiFormatHeader {
public:
  explicit CStandardMultiFormatHeader(CInputStream& in)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  : mVersionNumber(in.ReadInt8())
  , mMaxTime(in.ReadFloat())
  , mStandardInterval(in.ReadFloat())
  , mRootBoneId(in.ReadInt32())
  , mLooping(in.ReadInt32())
  , mRotationValueForOne(in.ReadInt32())
  , mOffsetResolution(in.ReadFloat())
  , mScaleResolution(in.ReadFloat())
  , mBoneChannelCount(in.ReadInt32())
  , x24_(in.ReadInt32()) {
    RS_VERIFY_THROW_IN("CMultiFormatAnimSource.H", 75, mVersionNumber == kCurrentVersionNumber, 0,
                       "Compressed Animation Header has wrong version number");
  }
#else
#if RSTL_PRIME1
  : x0_(in.Get< uint >())
  , mMaxTime(in.Get< float >())
  , mStandardInterval(in.Get< float >())
  , mRootBoneId(in.Get< uint >())
  , mLooping(in.Get< uint >())
  , mRotationValueForOne(in.Get< uint >())
  , mOffsetResolution(in.Get< float >())
  , mBoneChannelCount(in.Get< uint >())
  , x20_(in.Get< uint >())
#else
  : mVersionNumber(in.ReadInt8())
  , mMaxTime(in.ReadFloat())
  , mStandardInterval(in.ReadFloat())
  , mRootBoneId(in.ReadInt32())
  , mLooping(in.ReadInt32())
  , mRotationValueForOne(in.ReadInt32())
  , mOffsetResolution(in.ReadFloat())
  , mScaleResolution(in.ReadFloat())
  , mBoneChannelCount(in.ReadInt32())
  , x24_(in.ReadInt32())
#endif
  {
  }
#endif

  const void* AfterEnd() const { return this + 1; }
  CCharAnimTime GetMaxTime() const { return CCharAnimTime(mMaxTime); }
  CCharAnimTime GetStandardInterval() const { return CCharAnimTime(mStandardInterval); }
  bool IsLooping() const { return mLooping != 0; }
  uint GetRotationValueForOne() const { return mRotationValueForOne; }
  float GetOffsetResolution() const { return mOffsetResolution; }
#if !RSTL_PRIME1
  float GetScaleResolution() const { return mScaleResolution; }
#endif

private:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  static const uchar kCurrentVersionNumber;
#else
// TODO: verify that this Prime/Echoes difference is real
#endif
#if RSTL_PRIME1
  uint x0_;
#else
  uchar mVersionNumber;
#endif

  float mMaxTime;
  float mStandardInterval;
  uint mRootBoneId;
  uint mLooping;
  uint mRotationValueForOne;
  float mOffsetResolution;
#if !RSTL_PRIME1
  float mScaleResolution;
#endif

  uint mBoneChannelCount;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  uint x20_;
#else
  uint x24_;
#endif
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CStandardMultiFormatHeader, 0x28)
// Variable-length payloads follow these headers in the resource buffer.
#else
CHECK_SIZEOF(CStandardMultiFormatHeader, RSTL_PRIME1 ? 0x24 : 0x28)

static inline short ReadPackedChannelSample(const uchar* bytes) {
#ifdef __MWERKS__
  return *reinterpret_cast< const short* >(bytes);
#else
  return TLoadedVal< short >::Read(bytes);
#endif
}

// The variable-length payload follows the fixed header without padding.
#endif
template < uint Components, uint ConstantComponent, uint SignComponent >
class CFBBitCompressedDataChannelHeader {
public:
  explicit CFBBitCompressedDataChannelHeader(CInputStream& in);
#if RSTL_PRIME1
  static void Write(uchar* out, short value) { TLoadedVal< short >::Write(out, value); }
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint GetWidth() const { return *mWidth; }
#else
  const TLoadedVal< ushort >& Width() const { return mWidth; }
  uint GetWidth() const {
#if RSTL_PRIME1
    return *Width();
#else
    return *mWidth;
#endif
  }
#endif
#if RSTL_PRIME1
  static uint Height() { return Components; }
#endif

  short GetInitialValue(uint component) const;
  uint GetBitCount(uint component) const;
  const uchar* AfterEnd() const;
  uint GetSumOfBitCounts() const;

private:
  TLoadedVal< ushort > mWidth;
};

#if RSTL_PRIME1
template < uint Components, uint ConstantComponent, uint SignComponent >
RSTL_KYOTO_ANIMATION_INLINE
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::
    CFBBitCompressedDataChannelHeader(CInputStream& in) {
  ushort width = in.Get< ushort >();
  TLoadedVal< ushort >::Write(this, width);
  uchar* data = reinterpret_cast< uchar* >(this) + sizeof(ushort);
  if (width != 0) {
    for (uint i = 0; i < Components; ++i) {
      if (i != SignComponent) {
        Write(data, in.Get< short >());
        data[2] = in.Get< schar >();
        data += 3;
      }
    }
  }
}
#endif

template < uint Components, uint ConstantComponent, uint SignComponent >
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
short CFBBitCompressedDataChannelHeader< Components, ConstantComponent,
                                         SignComponent >::GetInitialValue(uint component) const {
  if (component == SignComponent) {
    return 0;
  }
  uint index = component;
  if (SignComponent < Components) {
    --index;
  }
  return TLoadedVal< short >::Read(reinterpret_cast< const uchar* >(this) + sizeof(ushort) +
                                   index * 3);
}
#else
RSTL_KYOTO_ANIMATION_INLINE short
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::GetInitialValue(
    uint component) const {
  if (component == SignComponent) {
    return 0;
  }
  uint index = component;
  if (SignComponent < Components) {
    --index;
  }
  return ReadPackedChannelSample(reinterpret_cast< const uchar* >(this) + sizeof(ushort) +
                                 index * 3);
}
#endif

template < uint Components, uint ConstantComponent, uint SignComponent >
RSTL_KYOTO_ANIMATION_INLINE uint
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::GetBitCount(
    uint component) const {
  if (SignComponent < Components && component == SignComponent) {
    return 1;
  }
  return reinterpret_cast< const uchar* >(
      this)[sizeof(ushort) + component * 3 + 2 - 3 * (SignComponent < Components)];
}

template < uint Components, uint ConstantComponent, uint SignComponent >
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::
    CFBBitCompressedDataChannelHeader(CInputStream& in) {
  ushort width = in.ReadUint16();
  TLoadedVal< ushort >::Write(this, width);
  uchar* data = reinterpret_cast< uchar* >(this) + sizeof(ushort);
  if (width != 0) {
    for (uint i = 0; i < Components; ++i) {
      if (i != SignComponent) {
        TLoadedVal< short >::Write(data, in.ReadInt16());
        data[2] = in.ReadInt8();
        data += 3;
      }
    }
  }
}
template < uint Components, uint ConstantComponent, uint SignComponent >
const uchar*
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::AfterEnd()
    const {
  if (GetWidth() == 0) {
    return reinterpret_cast< const uchar* >(this) + sizeof(ushort);
  }
  return reinterpret_cast< const uchar* >(this) + sizeof(ushort) +
         3 * (Components - (SignComponent < Components));
}
#else
#if RSTL_PRIME1
RSTL_KYOTO_ANIMATION_INLINE const uchar*
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::AfterEnd() const
#else
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::
    CFBBitCompressedDataChannelHeader(CInputStream& in) {
  ushort width = in.ReadUint16();
  TLoadedVal< ushort >::Write(this, width);
  uchar* data = reinterpret_cast< uchar* >(this) + sizeof(ushort);
  if (width != 0) {
    for (uint i = 0; i < Components; ++i) {
      if (i != SignComponent) {
        TLoadedVal< short >::Write(data, in.ReadInt16());
        data[2] = in.ReadInt8();
        data += 3;
      }
    }
  }
}

template < uint Components, uint ConstantComponent, uint SignComponent >
const uchar*
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::AfterEnd() const
#endif
{
  if (*Width() == 0) {
    return reinterpret_cast< const uchar* >(this) + sizeof(ushort);
  }
  return reinterpret_cast< const uchar* >(this) + sizeof(ushort) +
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
         3 * (Height() - (SignComponent < Components));
#else
         3 * (Components - (SignComponent < Components));
#endif
}
#endif

template < uint Components, uint ConstantComponent, uint SignComponent >
RSTL_KYOTO_ANIMATION_INLINE uint CFBBitCompressedDataChannelHeader<
    Components, ConstantComponent, SignComponent >::GetSumOfBitCounts() const {
#if RSTL_PRIME1
  if (*Width() == 0)
#else
  if (*mWidth == 0)
#endif
  {
    return 0;
  }
  uint sum = 0;
  const uchar* data = reinterpret_cast< const uchar* >(this) + sizeof(ushort);
  for (uint i = 0; i < Components; ++i) {
    if (i == SignComponent) {
      sum += 1;
    } else {
      sum += data[2];
      data += 3;
    }
  }
  return sum;
}

class CFBStreamedPerChannelHeader {
public:
  typedef CFBBitCompressedDataChannelHeader< 4, 100000, 0 > RotationHeader;
  typedef CFBBitCompressedDataChannelHeader< 3, 100000, 100000 > OffsetHeader;
#if !RSTL_PRIME1
  typedef CFBBitCompressedDataChannelHeader< 3, 100000, 100000 > ScaleHeader;
#endif

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  CFBStreamedPerChannelHeader(CInputStream& in)
  : mSegId(in.Get< uint >())
#else
  explicit CFBStreamedPerChannelHeader(CInputStream& in)
  : mSegId(in.ReadInt8())
#endif
  {
    new (const_cast< RotationHeader* >(&GetRotationBitStorage())) RotationHeader(in);
    new (const_cast< OffsetHeader* >(&GetOffsetBitStorage())) OffsetHeader(in);
#if !RSTL_PRIME1
    new (const_cast< ScaleHeader* >(&GetScaleBitStorage())) ScaleHeader(in);
#endif
  }
  CSegId GetSegId() const {
#if RSTL_PRIME1
    return CSegId(*mSegId);
#else
    return mSegId;
#endif
  }

  const RotationHeader& GetRotationBitStorage() const {
    return *reinterpret_cast< const RotationHeader* >(this + 1);
  }
  const OffsetHeader& GetOffsetBitStorage() const {
    return *reinterpret_cast< const OffsetHeader* >(GetRotationBitStorage().AfterEnd());
  }
#if !RSTL_PRIME1
  const ScaleHeader& GetScaleBitStorage() const {
    return *reinterpret_cast< const ScaleHeader* >(GetOffsetBitStorage().AfterEnd());
  }
#endif

  const CFBStreamedPerChannelHeader* AfterEnd() const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    return reinterpret_cast< const CFBStreamedPerChannelHeader* >(GetOffsetBitStorage().AfterEnd());
#else
    return reinterpret_cast< const CFBStreamedPerChannelHeader* >(GetScaleBitStorage().AfterEnd());
#endif
  }
  uint GetSumOfBitCounts() const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    return GetRotationBitStorage().GetSumOfBitCounts() + GetOffsetBitStorage().GetSumOfBitCounts();
#else
    return GetRotationBitStorage().GetSumOfBitCounts() + GetOffsetBitStorage().GetSumOfBitCounts() +
           GetScaleBitStorage().GetSumOfBitCounts();
#endif
  }

private:
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  TLoadedVal< uint > mSegId;
#else
  CSegId mSegId;
#endif
};
CHECK_SIZEOF(CFBStreamedPerChannelHeader, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x1
                                          : RSTL_PRIME1                   ? 0x4
                                                                          : 0x1)

#include "Kyoto/Animation/TLoadedContainer.hpp"

class CFBStreamedPerChannelHeaderList
: public TVectorOfVaryingLengthItems< uint, CFBStreamedPerChannelHeader > {
public:
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  template < typename Stream >
  CFBStreamedPerChannelHeaderList(Stream& in)
#else
  explicit CFBStreamedPerChannelHeaderList(CInputStream& in)
#endif
  : TVectorOfVaryingLengthItems< uint, CFBStreamedPerChannelHeader >(in) {
  }

  uint GetSumOfBitCounts() const {
    uint sum = 0;
    for (const_iterator it = begin(); it != end(); ++it) {
      sum += it->GetSumOfBitCounts();
    }
    return sum;
  }
#if !RSTL_PRIME1
  // Guessed names.
  bool HasOffsetData() const;
  bool HasScaleData() const;
#endif
};
CHECK_SIZEOF(CFBStreamedPerChannelHeaderList, 0x4)

class CFBKeyFrameReductionPerChannel_HeaderForAll {
public:
  typedef rstl::pair< const uint*, uint > FrameIterator;

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  template < typename Stream >
  CFBKeyFrameReductionPerChannel_HeaderForAll(Stream& in)
  : mBitCount(in.template Get< uint >())
#else
  explicit CFBKeyFrameReductionPerChannel_HeaderForAll(CInputStream& in)
  : mBitCount(LoadUint32(in))
#endif
  {
    uint words = Uint32sForBitCount(mBitCount);
    uint* data = &mBitCount + 1;
    for (uint i = 0; i < words; ++i) {
      data[i] = LoadUint32(in);
    }
  }
  static uint LoadUint32(CInputStream& in) {
    const uint result = in.Get< uint >();
    return result;
  }
  static uint Uint32sForBitCount(uint bits) { return bits % 32 == 0 ? bits / 32 : bits / 32 + 1; }

  uint FrameAfter(uint frame) const {
    uint word = frame / 32;
    uint bit = frame - word * 32;
    FrameIterator it(reinterpret_cast< const uint* >(this + 1) + word, 1u << bit);
    do {
      ++frame;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
      RS_ASSERT(frame < mBitCount, "Ran past the last keyframe");
#else
      RSTL_PRECONDITION(frame < mBitCount);
#endif
      Advance(it);
    } while (!FrameAt(it));
    return frame;
  }
  static bool FrameAt(const FrameIterator& it) { return (*it.first & it.second) != 0; }
  static void Advance(FrameIterator& it) {
    it.second <<= 1;
    if (it.second == 0) {
      it.second = 1;
      ++it.first;
    }
  }
  const void* AfterEnd() const {
    return reinterpret_cast< const uint* >(this + 1) + Uint32sForBitCount(mBitCount);
  }

private:
  uint mBitCount;
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CFBKeyFrameReductionPerChannel_HeaderForAll, 0x4)
#else
DECLARE_FULL_SIZE_FOR(CFBKeyFrameReductionPerChannel_HeaderForAll, 0x4)
CHECK_SIZEOF(CFBKeyFrameReductionPerChannel_HeaderForAll,
             CFBKeyFrameReductionPerChannel_HeaderForAll_FULL_SIZE)
#endif

class CFBStreamedCompressionTimeHeader : public CFBKeyFrameReductionPerChannel_HeaderForAll {
public:
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  template < typename Stream >
  CFBStreamedCompressionTimeHeader(Stream& in)
#else
  explicit CFBStreamedCompressionTimeHeader(CInputStream& in)
#endif
  : CFBKeyFrameReductionPerChannel_HeaderForAll(in) {
  }
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CFBStreamedCompressionTimeHeader, 0x4)
#else
CHECK_CHILD_SIZEOF(CFBStreamedCompressionTimeHeader, CFBKeyFrameReductionPerChannel_HeaderForAll,
                   0x0)
#endif

class CFBStreamedCompression {
public:
  CFBStreamedCompression(CInputStream& in, IObjectStore& store);
  ~CFBStreamedCompression();

  CCharAnimTime GetAnimationDuration() const;
  float GetAverageVelocity() const { return mAverageVelocity; }
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  bool HasPOIData() const { return !mEvntToken.null(); }
  const rstl::vector< CBoolPOINode >& GetBoolPOIStream() const {
    return (*mEvntToken)->GetBoolPOIStream();
  }
  const rstl::vector< CInt32POINode >& GetInt32POIStream() const {
    return (*mEvntToken)->GetInt32POIStream();
  }
  const rstl::vector< CParticlePOINode >& GetParticlePOIStream() const {
    return (*mEvntToken)->GetParticlePOIStream();
  }
  const rstl::vector< CSoundPOINode >& GetSoundPOIStream() const {
    return (*mEvntToken)->GetSoundPOIStream();
  }
#else
  bool HasScaleData() const;
#endif

  CSteadyStateAnimInfo GetSteadyStateAnimInfo() const {
    return CSteadyStateAnimInfo(MainHeader().IsLooping(), GetAnimationDuration(), mRootOffset);
  }
  CCharAnimTime FinestSample() const { return MainHeader().GetStandardInterval(); }
  const CStandardMultiFormatHeader& MainHeader() const {
    return *reinterpret_cast< const CStandardMultiFormatHeader* >(mRotsAndOffs.get());
  }
  const CFBStreamedCompressionTimeHeader&
  TimeHeader(const CStandardMultiFormatHeader& header) const {
    return *static_cast< const CFBStreamedCompressionTimeHeader* >(header.AfterEnd());
  }
  const CFBStreamedPerChannelHeaderList&
  GetPerChannelHeaderList(const CFBStreamedCompressionTimeHeader& header) const {
    return *static_cast< const CFBStreamedPerChannelHeaderList* >(header.AfterEnd());
  }
  const uint* GetBytes(const CFBStreamedPerChannelHeaderList& header) const {
    return reinterpret_cast< const uint* >(header.AfterEnd());
  }

  uint GetNumKeyframes() const {
    const CFBStreamedPerChannelHeaderList& channels =
        GetPerChannelHeaderList(TimeHeader(MainHeader()));
    return channels.begin()->GetRotationBitStorage().GetWidth();
  }

private:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  enum { kCurrentVersionNumber = 1 };
#endif
  static rstl::auto_ptr< uint > GetRotationsAndOffsets(uint words, CInputStream& in);

  uint mScratchSize;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  uint mEvnt;
  rstl::single_ptr< TLockedToken< CAnimPOIData > > mEvntToken;
#else
  uchar mVersionNumber;
#endif

  rstl::single_ptr< uint > mRotsAndOffs;
  float mAverageVelocity;
  CVector3f mRootOffset;
};
#if RSTL_PRIME1
CHECK_SIZEOF(CFBStreamedCompression, 0x20)
#endif

#if !RSTL_PRIME1
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
inline bool CFBStreamedPerChannelHeaderList::HasScaleData() const {
  for (const_iterator it = begin(); it != end(); ++it) {
    if (it->GetScaleBitStorage().GetWidth() != 0) {
      return true;
    }
  }
  return false;
}

inline bool CFBStreamedCompression::HasScaleData() const {
  return GetPerChannelHeaderList(TimeHeader(MainHeader())).HasScaleData();
}
#endif

#endif

#endif // _CFBSTREAMEDCOMPRESSION
