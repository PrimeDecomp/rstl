#define RS_TTOKEN_FILE "TToken.H"

#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAllFormatsAnimSource.hpp"

#include "Kyoto/Animation/CAnimSourceReader.hpp"
#include "Kyoto/Animation/CFBStreamedAnimReader.hpp"

#include "Kyoto/CVParamTransfer.hpp"
#include "Kyoto/IObjectStore.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Animation/CCompressedAnimSourceReader.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"
#endif

CAnimFormatUnion::CAnimFormatUnion(CInputStream& in, IObjectStore& store) {
  mFormatType = in.Get< uint >();
  SubConstruct(mFormatData, mFormatType, in, store);
}

CAnimFormatUnion::~CAnimFormatUnion() {
  switch (mFormatType) {
  case kF_AnimSource:
    AsCAnimSource().~CAnimSource();
    break;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  case kF_CompressedAnimSource:
    AsCCompressedAnimSource().~CCompressedAnimSource();
    break;
#endif
  case kF_FBStreamedCompression:
    AsCFBStreamedCompression().~CFBStreamedCompression();
    break;
  default:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    RS_VERIFY_THROW(31, false, kException_UnknownType, "Unknown type");
#endif
    break;
  }
}

void CAnimFormatUnion::SubConstruct(uchar* ptr, const uint format, CInputStream& in,
                                    IObjectStore& store) {
  switch (format) {
  case kF_AnimSource:
    new (ptr) CAnimSource(in
#if RSTL_PRIME1
                          , store
#endif
    );
    break;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  case kF_CompressedAnimSource:
    new (ptr) CCompressedAnimSource(in);
    break;
#endif
  case kF_FBStreamedCompression:
    new (ptr) CFBStreamedCompression(in, store);
    break;
  default:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    RS_VERIFY_THROW(54, false, kException_UnknownType, "Unknown type");
#endif
    break;
  }
}

CAllFormatsAnimSource::CAllFormatsAnimSource(CInputStream& in, IObjectStore& store,
                                             const SObjectTag& tag)
: mFormatUnion(in, store)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
, mUnknownVector(CVector3f::Zero())
#else
, mUnknownVector(0.f, 0.f, 0.f)
#endif
, mTag(tag) {
}

RSTL_PRIME1_CONST CFactoryFnReturn AnimSourceFactory(const SObjectTag& tag,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                                                     const rstl::auto_ptr< uchar >& buffer,
                                                     int size,
#else
                                                     CInputStream& in,
#endif
                                                     const CVParamTransfer& param) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CMemoryInStream in(buffer.get(), size);
#endif
  const rstl::rc_ptr< IVParamObj > obj = param.GetObj();
  IObjectStore* pool = static_cast< TObjOwnerParam< IObjectStore* >* >(obj.GetPtr())->GetData();

  return rs_new_line(86) CAllFormatsAnimSource(in, *pool, tag);
}

rstl::ownership_transfer< IAnimReader >
CAllFormatsAnimSource::GetNewReader(const TLockedToken< CAllFormatsAnimSource >& tok,
                                    const CCharAnimTime& time
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
                                    , const CAnimPOIData* poiData
#endif
                                    ) {
  switch (tok->GetType()) {
  case CAnimFormatUnion::kF_AnimSource:
    return rs_new_line(101) CAnimSourceReader(TSubAnimTypeToken< CAnimSource >(tok), time
#if !RSTL_PRIME1
                                              ,
                                              poiData
#endif
    );
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  case CAnimFormatUnion::kF_CompressedAnimSource:
    return rs_new_line(104)
        CCompressedAnimSourceReader(TSubAnimTypeToken< CCompressedAnimSource >(tok), time, poiData);
#endif
  case CAnimFormatUnion::kF_FBStreamedCompression:
    return rs_new_line(107)
        CFBStreamedAnimReader(TSubAnimTypeToken< CFBStreamedCompression >(tok), time
#if !RSTL_PRIME1
                              ,
                              poiData
#endif
        );

  default:
    return rs_new_line(113)
        CFBStreamedAnimReader(TSubAnimTypeToken< CFBStreamedCompression >(tok), time
#if !RSTL_PRIME1
                              ,
                              poiData
#endif
        );
  }
}

CAllFormatsAnimSource::~CAllFormatsAnimSource() {}

