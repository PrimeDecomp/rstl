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
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    AsCAnimSource().~CAnimSource();
    break;
  case kF_CompressedAnimSource:
    AsCCompressedAnimSource().~CCompressedAnimSource();
#else
    reinterpret_cast< CAnimSource* >(mFormatData)->~CAnimSource();
#endif
    break;
  case kF_FBStreamedCompression:
    reinterpret_cast< CFBStreamedCompression* >(mFormatData)->~CFBStreamedCompression();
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
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    new (ptr) CAnimSource(in);
    break;
  case kF_CompressedAnimSource:
    new (ptr) CCompressedAnimSource(in);
#else
    new (ptr) CAnimSource(in
#if RSTL_PRIME1
                          , store
#endif
    );
#endif
    break;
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
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
: mFormatUnion(in, store)
, x9c_(CVector3f::Zero())
, mTag(tag){}
#else
: mFormatUnion(in, store), mUnknownVector(0.f, 0.f, 0.f), mTag(tag) {
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CFactoryFnReturn AnimSourceFactory(const SObjectTag& tag, const rstl::auto_ptr< uchar >& buffer,
                                   int size, const CVParamTransfer& param) {
  CMemoryInStream in(buffer.get(), size);
  const rstl::rc_ptr< IVParamObj > obj = param.GetObj();
  IObjectStore* pool = static_cast< TObjOwnerParam< IObjectStore* >* >(obj.GetPtr())->GetData();
  return rs_new_line(86) CAllFormatsAnimSource(in, *pool, tag);
}

rstl::ownership_transfer< IAnimReader >
CAllFormatsAnimSource::GetNewReader(const TLockedToken< CAllFormatsAnimSource >& tok,
                                    const CCharAnimTime& time, const CAnimPOIData* poiData) {
  switch (tok->GetType()) {
  case CAnimFormatUnion::kF_AnimSource:
    return rs_new_line(101) CAnimSourceReader(TSubAnimTypeToken< CAnimSource >(tok), time, poiData);
  case CAnimFormatUnion::kF_CompressedAnimSource:
    return rs_new_line(104)
        CCompressedAnimSourceReader(TSubAnimTypeToken< CCompressedAnimSource >(tok), time, poiData);
  case CAnimFormatUnion::kF_FBStreamedCompression:
    return rs_new_line(107)
        CFBStreamedAnimReader(TSubAnimTypeToken< CFBStreamedCompression >(tok), time, poiData);
  default:
    return rs_new_line(113)
        CFBStreamedAnimReader(TSubAnimTypeToken< CFBStreamedCompression >(tok), time, poiData);
  }
}
#else
RSTL_PRIME1_CONST CFactoryFnReturn AnimSourceFactory(const SObjectTag& tag, CInputStream& in,
                                   const CVParamTransfer& param) {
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
    return rs_new CAnimSourceReader(
        TSubAnimTypeToken< CAnimSource >(tok)
        , time
#if !RSTL_PRIME1
        , poiData
#endif
    );
  case CAnimFormatUnion::kF_FBStreamedCompression:
    return rs_new CFBStreamedAnimReader(
        TSubAnimTypeToken< CFBStreamedCompression >(tok)
        , time
#if !RSTL_PRIME1
        , poiData
#endif
    );

  default:
    return rs_new CFBStreamedAnimReader(
        TSubAnimTypeToken< CFBStreamedCompression >(tok)
        , time
#if !RSTL_PRIME1
        , poiData
#endif
    );
  }
}
#endif

CAllFormatsAnimSource::~CAllFormatsAnimSource() {}

