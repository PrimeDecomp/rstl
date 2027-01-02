#include "rstl/RstlVersions.h"
#include "rstl/macros.hpp"
#include "Kyoto/CSimplePool.hpp"
#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/IFactory.hpp"

CSimplePool::CSimplePool(IFactory& factory)
: mFactory(&factory)
, mParamXfr(CVParamTransfer::Null()) {
  mParamXfr = CVParamTransfer(rs_new_line(32) TObjOwnerParam< IObjectStore* >(this));
}

CSimplePool::~CSimplePool() {
  Flush();
  if (mResources.size() > 0) {
    RS_DEBUGGER_PRINT("Error: Object store %x still contains referenced objects:\n");
    DebugDumpPool();
#if RSTL_RETAIL_CORRUPTION
    for (AUTO(it, mResources.begin()); it != mResources.end(); ++it) {
      (*it)->DetachStore();
    }
#endif
  }
}

void CSimplePool::ObjectUnreferenced(const SObjectTag& tag) {
  AUTO(it, mResources.find(tag));
  mResources.erase(it);
}

CToken CSimplePool::GetObj(const SObjectTag& inTag, const CVParamTransfer& xfer) {
#if RSTL_TRILOGY_CORRUPTION
  SObjectTag tag = inTag;
  if (tag.type == 'TXTR') {
    if (tag.id.Value() == 0xDBF3704363FF691DULL) {
      tag = SObjectTag(tag.type, CAssetID(0xE84503B86EF882C8ULL));
    }
  } else if (tag.type == 'FONT') {
    if (tag.id.Value() == 0xC4A72A398E17CAFAULL) {
      tag = SObjectTag(tag.type, CAssetID(0x073A875DB4D51CE9ULL));
    }
  }
#else
  const SObjectTag& tag = inTag;
#endif
  AUTO(it, mResources.find(tag));
  if (it != mResources.end()) {
#if RSTL_RETAIL_CORRUPTION
    CObjectReference* ref = *it;
#else
    CObjectReference* ref = it->second;
#endif
    RS_VERIFY_THROW(
        83, tag.GetType() == ref->GetObjectTag().GetType(), false,
        CBasics::Stringize("Object tag types don't match in CSimplePool::GetObj. Type:%s\tID:%s",
                           SObjectTag::Type2Text(tag.GetType()), ASSET_ID_TO_HEX_STRING(tag.GetId())));
    return CToken(ref);
  }

  RS_VERIFY_THROW(91, mFactory->CanBuild(tag), false,
                  CBasics::Stringize("Asset doesn't exist in .pak files. Type:%s\tID:%s",
                                     SObjectTag::Type2Text(tag.GetType()),
                                     ASSET_ID_TO_HEX_STRING(tag.GetId())));
  RS_VERIFY_THROW(95, mFactory != NULL, false,
                  CBasics::Stringize("Missing factory for type:%s\tID:%s",
                                     SObjectTag::Type2Text(tag.GetType()),
                                     ASSET_ID_TO_HEX_STRING(tag.GetId())));
#if RSTL_RETAIL_CORRUPTION
  CObjectReference* ref =
      rs_new_line(97) CObjectReference(*this, rstl::auto_ptr< IObj >(nullptr), tag);
  mResources.insert(ref);
#else
  CObjectReference* ref =
      rs_new_line(97) CObjectReference(*this, rstl::auto_ptr< IObj >(nullptr), tag, xfer);
  RSTL_PRIME1_CONST ResourceMap::value_type item(tag, ref);

  mResources.insert(item);
#endif
  return CToken(ref);
}

CToken CSimplePool::GetObj(const SObjectTag& tag) { return CSimplePool::GetObj(tag, mParamXfr); }

CToken CSimplePool::GetObj(const char* name) { return CSimplePool::GetObj(name, mParamXfr); }

CToken CSimplePool::GetObj(const char* name, const CVParamTransfer& xfer) {
#if RSTL_RETAIL_CORRUPTION
  const SObjectTag* tag = mFactory->GetResourceIdByName(name);
#else
  const SObjectTag* tag = CSimplePool::GetFactory().GetResourceIdByName(name);
#endif
  RS_VERIFY_THROW(121, tag != NULL, false,
                  CBasics::Stringize("Can't find resource id for: %s\n", name));
  return CSimplePool::GetObj(*tag, xfer);
}

bool CSimplePool::HasObject(const SObjectTag& tag) const {
  AUTO(it, mResources.find(tag));
#if RSTL_RETAIL_CORRUPTION
  return it != mResources.end() || (mFactory != nullptr && mFactory->CanBuild(tag));
#else
  bool result = true;
  if (!(it != mResources.end())) {
    const bool canBuild = (NONMATCHING || mFactory != nullptr) && mFactory->CanBuild(tag);
    if (!canBuild) {
      result = false;
    }
  }
  return result;
#endif
}

bool CSimplePool::ObjectIsLive(const SObjectTag& tag) const {
  AUTO(it, mResources.find(tag));
  if (it == mResources.end()) {
    return false;
  }
#if RSTL_RETAIL_CORRUPTION
  return (*it)->IsLoaded();
#else
  return it->second->IsLoaded();
#endif
}

void CSimplePool::Flush() {}

void CSimplePool::DebugDumpPool() const {
  RS_DEBUGGER_PRINT("Object Store contents:\n");
  AUTO(it, mResources.begin());
  for (; it != mResources.end(); ++it) {
#if RSTL_RETAIL_CORRUPTION
    RS_DEBUGGER_PRINT_ADDED("   Asset %s type %s\n",
                            ASSET_ID_TO_HEX_STRING((*it)->GetObjectTag().GetId()),
                            SObjectTag::Type2Text((*it)->GetObjectTag().GetType()));
#elif RSTL_PRIME1_DEMO
    RS_DEBUGGER_PRINT("   Asset 0x%x type %s\n", it->first.GetId(),
                      SObjectTag::Type2Text(it->first.GetType()));
#elif RSTL_PRIME1 && !RSTL_KYOTO_DEBUG_BUILD
    SObjectTag::Type2Text(it->first.GetType());
#else
    RS_DEBUGGER_PRINT_ADDED("   Asset %s type %s\n", ASSET_ID_TO_HEX_STRING(it->first.GetId()),
                            SObjectTag::Type2Text(it->first.GetType()));
#endif
  }
}

rstl::vector< SObjectTag > CSimplePool::GetReferencedTags() const {
  rstl::vector< SObjectTag > tags;
  tags.reserve(mResources.size());
  AUTO(it, mResources.begin());
  AUTO(end, mResources.end());
  for (; it != end; ++it) {
#if RSTL_RETAIL_CORRUPTION
    tags.push_back_unsafe((*it)->GetObjectTag());
#else
    tags.push_back_unsafe(it->first);
#endif
  }
  return tags;
}
