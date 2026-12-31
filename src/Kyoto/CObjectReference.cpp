#include "rstl/RstlVersions.h"
#include "Kyoto/CObjectReference.hpp"
#include "Kyoto/Alloc/CMemory.hpp"

#include "Kyoto/IFactory.hpp"
#include "Kyoto/CSimplePool.hpp"
#include "Kyoto/IObjectStore.hpp"

CObjectReference::CObjectReference(IObjectStore& store, const rstl::auto_ptr< IObj >& obj,
#if RSTL_RETAIL_CORRUPTION
                                   const SObjectTag& tag)
#else
                                   const SObjectTag& tag, CVParamTransfer xfer)
#endif
: mRefCount(0)
, mLockCount(0)
, mLoading(false)
, mObjTag(tag)
, mObjectStore(&store)
, mObject(obj.release())
#if !RSTL_RETAIL_CORRUPTION
, mParams(xfer)
#endif
{}

CObjectReference::CObjectReference(const rstl::auto_ptr< IObj >& obj)
: mRefCount(0)
, mLockCount(0)
, mLoading(false)
#if !RSTL_PRIME1 && !RSTL_KYOTO_OBJECT_TAG_DEFAULT_INVALID
, mObjTag(0xFFFFFFFF, kInvalidAssetId)
#endif
, mObjectStore(nullptr)
, mObject(obj.release())
#if !RSTL_RETAIL_CORRUPTION
, mParams(CVParamTransfer::Null())
#endif
{}

CObjectReference::~CObjectReference() {
  if (mObject) {
    delete mObject;
  } else if (mLoading) {
    mObjectStore->GetFactory().CancelBuild(mObjTag);
  }
}

void CObjectReference::Lock() {
  ++mLockCount;

  if (mObject == nullptr && !mLoading) {
#if RSTL_RETAIL_CORRUPTION
    mObjectStore->GetFactory().BuildAsync(mObjTag, GetParams(), &mObject);
#else
    mObjectStore->GetFactory().BuildAsync(mObjTag, mParams, &mObject);
#endif
    mLoading = true;
  }
}

IObj* CObjectReference::GetObject() {
  if (mObject == nullptr) {
#if RSTL_RETAIL_CORRUPTION
    mObject = mObjectStore->GetFactory().Build(mObjTag, GetParams()).release();
#else
    mObject = mObjectStore->GetFactory().Build(mObjTag, mParams).release();
#endif
  }
  mLoading = false;
  return mObject;
}

void CObjectReference::Unload() {
  delete mObject;
  mObject = nullptr;
  mLoading = false;
}

void CObjectReference::CancelLoad() {
  if (mObjectStore == nullptr) {
    return;
  }

  if (!IsLoading()) {
    return;
  }
  mObjectStore->GetFactory().CancelBuild(mObjTag);
  mLoading = false;
}

int CObjectReference::RemoveReference() {
  --mRefCount;
  if (mRefCount == 0) {
    if (mObject != nullptr) {
      Unload();
    } else if (IsLoading()) {
      CancelLoad();
    }
    if (mObjectStore != nullptr) {
      mObjectStore->ObjectUnreferenced(mObjTag);
    }
  }

  return mRefCount;
}

void CObjectReference::Unlock() {
  --mLockCount;

  if (mLockCount != 0) {
    return;
  }

  if (mObject != nullptr && mObjectStore != nullptr) {
    Unload();
  } else if (IsLoading()) {
    CancelLoad();
  }
}

bool CObjectReference::IsLoading() const { return mLoading && mObject == nullptr; }

#if RSTL_KYOTO_OBJECT_REFERENCE_ADD_OUT_OF_LINE
void CObjectReference::AddReference() { ++mRefCount; }
#endif

#if RSTL_RETAIL_CORRUPTION
void CObjectReference::DetachStore() {
  if (mObjectStore != nullptr) {
    if (IsLoading()) {
      CancelLoad();
    }
    mObjectStore = nullptr;
  }
}

const CVParamTransfer& CObjectReference::GetParams() const {
  return mObjectStore->GetDefaultParams();
}
#endif
