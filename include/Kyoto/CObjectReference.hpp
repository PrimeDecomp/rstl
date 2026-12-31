#ifndef _COBJECTREFERENCE
#define _COBJECTREFERENCE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#if !RSTL_PRIME1
#include "Kyoto/CVParamTransfer.hpp"
#endif

#include "Kyoto/SObjectTag.hpp"
#if RSTL_PRIME1
#include "Kyoto/CVParamTransfer.hpp"
#endif

#include "rstl/auto_ptr.hpp"

class IObj;
class IObjectStore;
class CObjectReference {
public:
  CObjectReference(const rstl::auto_ptr< IObj >& obj);
  ~CObjectReference();
#if RSTL_RETAIL_CORRUPTION
  CObjectReference(IObjectStore& store, const rstl::auto_ptr< IObj >& obj, const SObjectTag& tag);
#else
  CObjectReference(IObjectStore& store, const rstl::auto_ptr< IObj >& obj, const SObjectTag& tag,
                   CVParamTransfer xfer);
#endif

  bool IsLoaded() const { return mObject != nullptr; }

  void AddReference();
  int RemoveReference();
  void Lock();
  void Unlock();
  IObj* GetObject();
  void Unload();
  void CancelLoad();
#if RSTL_RETAIL_CORRUPTION
  void DetachStore(); // Guessed name
#endif
  bool IsLoading() const;
  const SObjectTag& GetObjectTag() const { return mObjTag; }
  int GetReferenceCount() const { return mRefCount; } // Guessed name

private:
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_KYOTO_OBJECT_REFERENCE_PACKED_COUNTS
  short mRefCount : 16;
  short mLockCount : 15;
  short mLoading : 1;
#else
  int mRefCount;
  int mLockCount;
  int mLoading;
#endif

  SObjectTag mObjTag;
  IObjectStore* mObjectStore;
  IObj* mObject;
#if RSTL_RETAIL_CORRUPTION
  const CVParamTransfer& GetParams() const; // Guessed name
#else
  CVParamTransfer mParams;
#endif
};
#if !RSTL_KYOTO_OBJECT_REFERENCE_ADD_OUT_OF_LINE
inline void CObjectReference::AddReference() { mRefCount++; }
#endif
#if RSTL_RETAIL_CORRUPTION
CHECK_SIZEOF(CObjectReference, 0x20)
#elif !RSTL_PRIME1 && !RSTL_ECHOES_DEMO
CHECK_SIZEOF(CObjectReference, RSTL_KYOTO_ASSET_ID_CLASS ? 0x30 : 0x24)
#endif

#endif // _COBJECTREFERENCE
