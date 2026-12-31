#ifndef _IOBJ
#define _IOBJ

#include "rstl/RstlVersions.h"
#include "rstl/types.h"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/SObjectTag.hpp"
#include "rstl/auto_ptr.hpp"

extern const SObjectTag gkInvalidObjectTag;

class IObj {
public:
#if RSTL_KYOTO_IOBJ_INLINE_DTOR
  virtual ~IObj() {}
#else
  virtual ~IObj() = 0;
#endif
};

#if !RSTL_KYOTO_IOBJ_INLINE_DTOR
inline IObj::~IObj() {}
#endif

class CObjOwnerDerivedFromIObjUntyped : public IObj {
public:
#if RSTL_KYOTO_IOBJ_INLINE_DTOR
  ~CObjOwnerDerivedFromIObjUntyped() {}
#else
  virtual ~CObjOwnerDerivedFromIObjUntyped() = 0;
#endif
  template < typename T >
  CObjOwnerDerivedFromIObjUntyped(T* obj) : m_objPtr(obj) {}
  template < typename T >
  CObjOwnerDerivedFromIObjUntyped(const rstl::auto_ptr< T >& obj) : m_objPtr(obj.release()) {}

  void* GetContents() RSTL_PRIME1_CONST { return m_objPtr; }

protected:
  void* m_objPtr;
};

#if !RSTL_KYOTO_IOBJ_INLINE_DTOR
inline CObjOwnerDerivedFromIObjUntyped::~CObjOwnerDerivedFromIObjUntyped() {}
#endif

#endif // _IOBJ
