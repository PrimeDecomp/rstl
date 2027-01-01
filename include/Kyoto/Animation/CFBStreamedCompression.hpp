#ifndef _CFBSTREAMEDCOMPRESSION
#define _CFBSTREAMEDCOMPRESSION
#include "rstl/RstlVersions.h"
#include "rstl/static_assert.hpp"

#include "rstl/types.h"
#include "Kyoto/Animation/TLoadedVal.hpp"

#include "Kyoto/Animation/CAnimPOIData.hpp"
#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Animation/CSteadyStateAnimInfo.hpp"

#include "Kyoto/Alloc/Assert.hpp"

#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Animation/IAnimReader.hpp"
#include "Kyoto/Math/CVector3f.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/TToken.hpp"

#include "rstl/auto_ptr.hpp"
#include "rstl/pair.hpp"
#include "rstl/single_ptr.hpp"

#include "string.h"

class IObjectStore;

class CStandardMultiFormatHeader {
#if RSTL_PRIME1
  typedef uint TVersionNumber; // Guessed name
#else
  typedef uchar TVersionNumber; // Guessed name
#endif

public:
  explicit CStandardMultiFormatHeader(CInputStream& in)
  : mVersionNumber(in.Get< TVersionNumber >())
  , mMaxTime(in.Get< float >())
  , mStandardInterval(in.Get< float >())
  , mRootBoneId(in.Get< uint >())
  , mLooping(in.Get< uint >())
  , mRotationValueForOne(in.Get< uint >())
  , mOffsetResolution(in.Get< float >())
#if !RSTL_PRIME1
  , mScaleResolution(in.Get< float >())
#endif
  , mBoneChannelCount(in.Get< uint >())
  , x24_(in.Get< uint >()) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    RS_VERIFY_THROW_IN("CMultiFormatAnimSource.H", 75, mVersionNumber == kCurrentVersionNumber, 0,
                       "Compressed Animation Header has wrong version number");
#endif
  }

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
  static const uchar kCurrentVersionNumber;

  TVersionNumber mVersionNumber;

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
  uint x24_;
};
CHECK_SIZEOF(CStandardMultiFormatHeader, RSTL_PRIME1 ? 0x24 : 0x28)

static inline short ReadPackedChannelSample(const uchar* bytes) {
#ifdef __MWERKS__
  return *reinterpret_cast< const short* >(bytes);
#else
  return TLoadedVal< short >::Read(bytes);
#endif
}

// The variable-length payload follows the fixed header without padding.
template < uint Components, uint ConstantComponent, uint SignComponent >
class CFBBitCompressedDataChannelHeader {
public:
  explicit CFBBitCompressedDataChannelHeader(CInputStream& in);
  static void Write(uchar* out, short value) { TLoadedVal< short >::Write(out, value); }
  const TLoadedVal< ushort >& Width() const { return mWidth; }
  uint GetWidth() const {
    return *mWidth;
  }
  static uint Height() { return Components; }

  short GetInitialValue(uint component) const;
  uint GetBitCount(uint component) const;
  const uchar* AfterEnd() const;
  uint GetSumOfBitCounts() const;

private:
  TLoadedVal< ushort > mWidth;
};

template < uint Components, uint ConstantComponent, uint SignComponent >
RSTL_KYOTO_ANIMATION_INLINE
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::
    CFBBitCompressedDataChannelHeader(CInputStream& in) {
  ushort width = in.ReadUint16();
  TLoadedVal< ushort >::Write(this, width);
  uchar* data = reinterpret_cast< uchar* >(this) + sizeof(ushort);
  if (width != 0) {
    for (uint i = 0; i < Components; ++i) {
      if (i != SignComponent) {
        Write(data, in.ReadInt16());
        data[2] = in.ReadChar();
        data += 3;
      }
    }
  }
}

template < uint Components, uint ConstantComponent, uint SignComponent >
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
RSTL_KYOTO_ANIMATION_INLINE const uchar*
CFBBitCompressedDataChannelHeader< Components, ConstantComponent, SignComponent >::AfterEnd() const
{
  if (*Width() == 0) {
    return reinterpret_cast< const uchar* >(this) + sizeof(ushort);
  }
  return reinterpret_cast< const uchar* >(this) + sizeof(ushort) +
         3 * (Components - (SignComponent < Components));
}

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
#if RSTL_PRIME1
  typedef uint TSegIdValue; // Guessed name
#else
  typedef uchar TSegIdValue; // Guessed name
#endif
  enum { kStoresScale = !RSTL_PRIME1 }; // Guessed name
  typedef CFBBitCompressedDataChannelHeader< 4, 100000, 0 > RotationHeader;
  typedef CFBBitCompressedDataChannelHeader< 3, 100000, 100000 > OffsetHeader;
  typedef CFBBitCompressedDataChannelHeader< 3, 100000, 100000 > ScaleHeader;

  explicit CFBStreamedPerChannelHeader(CInputStream& in)
#if RSTL_PRIME1
  : mSegId(in.Get< uint >())
#else
  : mSegId(in.ReadChar())
#endif
  {
    new (const_cast< RotationHeader* >(&GetRotationBitStorage())) RotationHeader(in);
    new (const_cast< OffsetHeader* >(&GetOffsetBitStorage())) OffsetHeader(in);
    if (kStoresScale) {
      new (const_cast< ScaleHeader* >(&GetScaleBitStorage())) ScaleHeader(in);
    }
  }
  CSegId GetSegId() const {
    return CSegId(*mSegId);
  }

  const RotationHeader& GetRotationBitStorage() const {
    return *reinterpret_cast< const RotationHeader* >(this + 1);
  }
  const OffsetHeader& GetOffsetBitStorage() const {
    return *reinterpret_cast< const OffsetHeader* >(GetRotationBitStorage().AfterEnd());
  }
  const ScaleHeader& GetScaleBitStorage() const {
    return *reinterpret_cast< const ScaleHeader* >(GetOffsetBitStorage().AfterEnd());
  }

  const CFBStreamedPerChannelHeader* AfterEnd() const {
    return reinterpret_cast< const CFBStreamedPerChannelHeader* >(
        kStoresScale ? GetScaleBitStorage().AfterEnd() : GetOffsetBitStorage().AfterEnd());
  }
  uint GetSumOfBitCounts() const {
    return GetRotationBitStorage().GetSumOfBitCounts() + GetOffsetBitStorage().GetSumOfBitCounts() +
           (kStoresScale ? GetScaleBitStorage().GetSumOfBitCounts() : 0);
  }

private:
  TLoadedVal< TSegIdValue > mSegId;
};
CHECK_SIZEOF(CFBStreamedPerChannelHeader, RSTL_PRIME1 ? 0x4 : 0x1)

#include "Kyoto/Animation/TLoadedContainer.hpp"

class CFBStreamedPerChannelHeaderList
: public TVectorOfVaryingLengthItems< uint, CFBStreamedPerChannelHeader > {
public:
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
  // Guessed names.
  bool HasOffsetData() const;
  bool HasScaleData() const;
};
CHECK_SIZEOF(CFBStreamedPerChannelHeaderList, 0x4)

class CFBKeyFrameReductionPerChannel_HeaderForAll {
public:
  typedef rstl::pair< const uint*, uint > FrameIterator;

#if RSTL_PRIME1
  template < typename Stream >
  CFBKeyFrameReductionPerChannel_HeaderForAll(Stream& in)
#else
  explicit CFBKeyFrameReductionPerChannel_HeaderForAll(CInputStream& in)
#endif
  : mBitCount(LoadUint32(in)) {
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
      RS_ASSERT(frame < mBitCount, "Ran past the last keyframe");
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
DECLARE_FULL_SIZE_FOR(CFBKeyFrameReductionPerChannel_HeaderForAll, 0x4)
CHECK_SIZEOF(CFBKeyFrameReductionPerChannel_HeaderForAll,
             CFBKeyFrameReductionPerChannel_HeaderForAll_FULL_SIZE)

class CFBStreamedCompressionTimeHeader : public CFBKeyFrameReductionPerChannel_HeaderForAll {
public:
#if RSTL_PRIME1
  template < typename Stream >
  CFBStreamedCompressionTimeHeader(Stream& in)
#else
  explicit CFBStreamedCompressionTimeHeader(CInputStream& in)
#endif
  : CFBKeyFrameReductionPerChannel_HeaderForAll(in) {
  }
};
CHECK_CHILD_SIZEOF(CFBStreamedCompressionTimeHeader, CFBKeyFrameReductionPerChannel_HeaderForAll,
                   0x0)

class CFBStreamedCompression {
public:
  CFBStreamedCompression(CInputStream& in, IObjectStore& store);
  ~CFBStreamedCompression();

  CCharAnimTime GetAnimationDuration() const;
  float GetAverageVelocity() const { return mAverageVelocity; }
#if RSTL_PRIME1
  bool HasPOIData() const { return !mEvntToken.null(); }
  const rstl::vector< CBoolPOINode >& GetBoolPOIStream() const;
  const rstl::vector< CInt32POINode >& GetInt32POIStream() const;
  const rstl::vector< CParticlePOINode >& GetParticlePOIStream() const;
  const rstl::vector< CSoundPOINode >& GetSoundPOIStream() const;
#endif
  bool HasScaleData() const; // Guessed name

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
  enum { kCurrentVersionNumber = 1 };
  static rstl::auto_ptr< uint > GetRotationsAndOffsets(uint words, CInputStream& in);

  uint mScratchSize;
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
CHECK_SIZEOF(CFBStreamedCompression, RSTL_PRIME1 ? 0x20 : 0x1c)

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

#if RSTL_PRIME1
// Defined after the class: this sets the order of the helpers that PAL and JPN keep out of line.
inline const rstl::vector< CBoolPOINode >& CFBStreamedCompression::GetBoolPOIStream() const {
  return (*mEvntToken)->GetBoolPOIStream();
}

inline const rstl::vector< CInt32POINode >& CFBStreamedCompression::GetInt32POIStream() const {
  return (*mEvntToken)->GetInt32POIStream();
}

inline const rstl::vector< CParticlePOINode >&
CFBStreamedCompression::GetParticlePOIStream() const {
  return (*mEvntToken)->GetParticlePOIStream();
}

inline const rstl::vector< CSoundPOINode >& CFBStreamedCompression::GetSoundPOIStream() const {
  return (*mEvntToken)->GetSoundPOIStream();
}
#endif

#endif // _CFBSTREAMEDCOMPRESSION
