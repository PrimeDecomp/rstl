#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAllFormatsAnimSource.hpp"

#include "Kyoto/Animation/CAnimSourceReader.hpp"
#include "Kyoto/Animation/CFBStreamedAnimReader.hpp"

#include "Kyoto/CVParamTransfer.hpp"
#include "Kyoto/IObjectStore.hpp"
#include "Kyoto/Streams/CInputStream.hpp"

CAnimFormatUnion::CAnimFormatUnion(CInputStream& in, IObjectStore& store) {
  mFormatType = in.Get< uint >();
  SubConstruct(mFormatData, mFormatType, in, store);
}

CAnimFormatUnion::~CAnimFormatUnion() {
  switch (mFormatType) {
  case kF_AnimSource:
    reinterpret_cast< CAnimSource* >(mFormatData)->~CAnimSource();
    break;
  case kF_FBStreamedCompression:
    reinterpret_cast< CFBStreamedCompression* >(mFormatData)->~CFBStreamedCompression();
    break;
  default:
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
  case kF_FBStreamedCompression:
    new (ptr) CFBStreamedCompression(in, store);
    break;
  default:
    break;
  }
}

CAllFormatsAnimSource::CAllFormatsAnimSource(CInputStream& in, IObjectStore& store,
                                             const SObjectTag& tag)
: mFormatUnion(in, store)
, mUnknownVector(0.f, 0.f, 0.f)
, mTag(tag) {}

RSTL_PRIME1_CONST CFactoryFnReturn AnimSourceFactory(const SObjectTag& tag, CInputStream& in,
                                   const CVParamTransfer& param) {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  const rstl::rc_ptr< IVParamObj > obj = param.mObj;
#else
  const rstl::rc_ptr< IVParamObj > obj = param.GetObj();
#endif
  IObjectStore* pool = static_cast< TObjOwnerParam< IObjectStore* >* >(obj.GetPtr())->GetData();

  return rs_new CAllFormatsAnimSource(in, *pool, tag);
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

CAllFormatsAnimSource::~CAllFormatsAnimSource() {}

