#ifndef _RSTL_RC_PTR
#define _RSTL_RC_PTR

#include "rstl/RstlVersions.h"

#include "Kyoto/Alloc/CMemory.hpp"
#include "rstl/construct.hpp"
#include "rstl/pair.hpp"
#include "rstl/rmemory_allocator.hpp"
#include "rstl/types.h"

#if defined(TARGET_PC)
#include <type_traits>
class CInstruction;
#endif

// Prime's and Echoes' own CMemory.hpp, used until they take Kyoto from RSTL, have no positioned
// allocations. Outside the prototype these allocate exactly as rs_new does.
#ifndef rs_new_line_in
#define rs_new_line_in(file, line) rs_new
#endif

namespace rstl {
#if RSTL_RC_PTR_PRIVATE_COUNT || RSTL_RC_PTR_INLINE_COUNT
// Reference count shared by every null rc_ptr; it starts high so it is never released.
// The name comes from the Wii SEL export sNull__Q24rstl14rc_ptr_private (Echoes Trilogy, and the
// Trilogy and New Play Control front ends).
class rc_ptr_private {
public:
  static int sNull;
};

#else
class CRefData {
public:
  CRefData(const void* ptr) : mPtr(ptr), mRefCount(1) {}
  CRefData(const void* ptr, int refCount) : mPtr(ptr), mRefCount(refCount) {}
  ~CRefData() {}

  const void* GetPtr() const { return mPtr; }
  int GetRefCount() const { return mRefCount; }
  int AddRef() { return ++mRefCount; }
  int DelRef() { return --mRefCount; }

  const void* mPtr;
  int mRefCount;

  static CRefData sNull;
};
#endif

#if RSTL_RC_PTR_PRIVATE_COUNT
template < typename T >
class rc_ptr {
public:
  rc_ptr() : mPtr(nullptr), mRefCount(&rc_ptr_private::sNull) { ++*mRefCount; }
  rc_ptr(const T* ptr) : mPtr(ptr), mRefCount(rs_new_line_in("rc_ptr.h", 87) int(1)) {}
  // The empty statements stand in for release-build precondition checks; they count toward
  // MWCC's inline size limit (rbtree node ctors holding rc_ptr pairs are outlined).
  rc_ptr(const rc_ptr& other) : mPtr(other.mPtr), mRefCount(other.mRefCount) {
    RSTL_PRECONDITION(mRefCount != nullptr);
    RSTL_PRECONDITION(*mRefCount > 0);
    *mRefCount += 1;
  }
  template < typename U >
  explicit rc_ptr(const rc_ptr< U >& other)
  : mPtr(static_cast< const T* >(other.mPtr)), mRefCount(other.mRefCount) {
    ++*mRefCount;
  }
  ~rc_ptr() { ReleaseData(); }
  rc_ptr& operator=(const rc_ptr& other) {
    RSTL_PRECONDITION(mRefCount != nullptr);
    RSTL_PRECONDITION(other.mRefCount != nullptr);
    RSTL_PRECONDITION(*other.mRefCount > 0);
    if (GetPtr() != other.GetPtr()) {
      ReleaseData();
      mPtr = other.GetPtr();
      mRefCount = other.mRefCount;
      ++*mRefCount;
    }
    return *this;
  }
  T* GetPtr() const { return const_cast< T* >(mPtr); }
  int* GetRefCountPtr() const { return mRefCount; }
  bool IsNull() const { return GetPtr() == nullptr; }
  template < typename U >
  void Assign(const U* ptr) {
    const T* base = ptr;
    ReleaseData();
    mPtr = base;
    mRefCount = rs_new_line_in("rc_ptr.h", 310) int(1);
  }
  void ReleaseData();
  // Guessed name; shares the reference count with a pointer to a derived class.
  template < typename U >
  rc_ptr< U > Cast() const;
  void reset() {
    ReleaseData();
    mPtr = nullptr;
    mRefCount = &rc_ptr_private::sNull;
    ++*mRefCount;
  }
#if RSTL_RC_PTR_GET_PTR_ACCESS
  T* operator->() const { return GetPtr(); }
#else
  T* operator->() const { return const_cast< T* >(mPtr); }
#endif
  T& operator*() const { return *const_cast< T* >(mPtr); }
#if RSTL_RC_PTR_GET_PTR_ACCESS
  operator bool() const { return GetPtr() != nullptr; }
#else
  operator bool() const { return mPtr != nullptr; }
#endif

  // Public so that conversions from rc_ptr< U > can read them; the GameCube compiler rejects
  // template friend declarations.
  const T* mPtr;
  int* mRefCount;
};

template < typename T >
void rc_ptr< T >::ReleaseData() {
#if RSTL_RC_PTR_DTOR_PRECONDITION
  RSTL_PRECONDITION(mRefCount != nullptr);
#endif
  if (--*mRefCount <= 0) {
#if defined(TARGET_PC)
    if constexpr (std::is_same_v< T, CInstruction >) {
      GetPtr()->~T();
      ::operator delete(static_cast< void* >(GetPtr()));
    } else {
      delete GetPtr();
    }
#else
    delete GetPtr();
#endif
#if RSTL_RC_PTR_GET_PTR_ACCESS
    delete mRefCount;
#else
    delete GetRefCountPtr();
#endif
  }
}

template < typename T >
template < typename U >
rc_ptr< U > rc_ptr< T >::Cast() const {
  return rc_ptr< U >(*this);
}

#else
template < typename T >
class rc_ptr {
public:
#if RSTL_RC_PTR_INLINE_COUNT
  rc_ptr() : mPtr(nullptr), mCount(&rc_ptr_private::sNull) { ++*mCount; }
  rc_ptr(const T* ptr) : mPtr(ptr), mCount(rs_new int(1)) {}
  rc_ptr(const rc_ptr& other) : mPtr(other.mPtr), mCount(other.mCount) { ++*mCount; }
  template < typename U >
  explicit rc_ptr(const rc_ptr< U >& other)
  : mPtr(static_cast< const T* >(other.GetPtr())), mCount(other.GetRefCountPtr()) {
    ++*mCount;
  }
  int* GetRefCountPtr() const { return mCount; }
#else
  rc_ptr() : mRefData(&CRefData::sNull) { mRefData->AddRef(); }
  rc_ptr(const T* ptr) : mRefData(rs_new CRefData(ptr)) {}
  rc_ptr(const rc_ptr& other) : mRefData(other.mRefData) {
    RS_ASSERT(mRefData != nullptr, "rstl precondition");
    RS_ASSERT(mRefData->GetRefCount() > 0, "rstl precondition");
    mRefData->AddRef();
  }
#endif
  ~rc_ptr() {
#if RSTL_RC_PTR_INLINE_COUNT
    RS_ASSERT(mCount != nullptr, "rstl precondition");
    RS_ASSERT(*mCount > 0, "rstl precondition");
#else
    RS_ASSERT(mRefData != nullptr, "rstl precondition");
    RS_ASSERT(mRefData->GetRefCount() > 0, "rstl precondition");
    RS_ASSERT(mRefData != &CRefData::sNull || mRefData->GetPtr() == nullptr, "rstl precondition");
#endif
    ReleaseData();
  }
  rc_ptr& operator=(const rc_ptr& other) {
#if RSTL_RC_PTR_INLINE_COUNT
    if (mPtr != other.mPtr) {
      ReleaseData();
      mPtr = other.mPtr;
      mCount = other.mCount;
      ++*mCount;
    }
#else
    RS_ASSERT(mRefData != nullptr, "rstl precondition");
    RS_ASSERT(other.mRefData != nullptr, "rstl precondition");
    RS_ASSERT(other.mRefData->GetRefCount() > 0, "rstl precondition");
    if (mRefData != other.mRefData) {
      ReleaseData();
      mRefData = other.mRefData;
      mRefData->AddRef();
    }
#endif
    return *this;
  }
#if RSTL_RC_PTR_INLINE_COUNT
  T* GetPtr() const { return const_cast< T* >(mPtr); }
#else
  T* GetPtr() const;
#endif
  bool IsNull() const { return GetPtr() == nullptr; }
  template < typename U >
  void Assign(const U* ptr) {
    const T* base = ptr;
    ReleaseData();
#if RSTL_RC_PTR_INLINE_COUNT
    mPtr = base;
    mCount = rs_new int(1);
#else
    mRefData = rs_new CRefData(base);
#endif
  }
  void ReleaseData();
  void reset() {
    ReleaseData();
#if RSTL_RC_PTR_INLINE_COUNT
    mPtr = nullptr;
    mCount = &rc_ptr_private::sNull;
    ++*mCount;
#else
    mRefData = &CRefData::sNull;
    mRefData->AddRef();
#endif
  }
#if RSTL_RC_PTR_INLINE_COUNT
  template < typename U >
  rc_ptr< U > Cast() const {
    return rc_ptr< U >(*this);
  }
#endif
  T* operator->() const { return GetPtr(); }
  T& operator*() const { return *GetPtr(); }
  operator bool() const { return GetPtr() != nullptr; }

private:
#if RSTL_RC_PTR_INLINE_COUNT
  const T* mPtr;
  int* mCount;
#else
  CRefData* mRefData;
#endif
};

#if !RSTL_RC_PTR_INLINE_COUNT
template < typename T >
#ifndef RSTL_OUTLINE_RC_PTR_GET
inline
#endif
T* rc_ptr< T >::GetPtr() const {
  return const_cast< T* >(static_cast< const T* >(mRefData->GetPtr()));
}
#endif

template < typename T >
void rc_ptr< T >::ReleaseData() {
#if RSTL_RC_PTR_INLINE_COUNT
  if (--*mCount <= 0) {
#if defined(TARGET_PC)
    if constexpr (std::is_same_v< T, CInstruction >) {
      GetPtr()->~T();
      ::operator delete(static_cast< void* >(GetPtr()));
    } else {
      delete GetPtr();
    }
#else
    delete mPtr;
#endif
    delete mCount;
  }
#else
  if (mRefData->DelRef() <= 0) {
    T* const ptr = const_cast< T* >(static_cast< const T* >(mRefData->GetPtr()));
#if defined(TARGET_PC)
    if constexpr (std::is_same_v< T, CInstruction >) {
      ptr->~T();
      ::operator delete(static_cast< void* >(ptr));
    } else {
      delete ptr;
    }
#else
    delete ptr;
#endif
    delete mRefData;
  }
#endif
}

#endif

template < typename T >
class ncrc_ptr : public rc_ptr< T > {
public:
  ncrc_ptr() {}
  ncrc_ptr(T* ptr) : rc_ptr< T >(ptr) {}
#if RSTL_NCRC_PTR_COPY_CTOR
  // Explicit copy ctor; its size keeps list<ncrc_ptr<T>>::create_node out of line.
  ncrc_ptr(const ncrc_ptr& other) : rc_ptr< T >(other) {
    RSTL_PRECONDITION(this->mRefCount != nullptr);
    RSTL_PRECONDITION(*this->mRefCount > 0);
  }
#endif
  ncrc_ptr(const rc_ptr< T >& other) : rc_ptr< T >(other) {}
  template < typename U >
  ncrc_ptr(const rc_ptr< U >& other) : rc_ptr< T >(other) {}
  ncrc_ptr& operator=(const rc_ptr< T >& other) {
    rc_ptr< T >::operator=(other);
    return *this;
  }
  template < typename U >
  ncrc_ptr& operator=(const U* ptr) {
    rc_ptr< T >::Assign(ptr);
    return *this;
  }

#if !RSTL_RC_PTR_PRIVATE_COUNT
  T* operator->() const { return rc_ptr< T >::operator->(); }
  T& operator*() const { return rc_ptr< T >::operator*(); }
  operator bool() const { return rc_ptr< T >::operator bool(); }
#endif
};

template < typename T >
#if RSTL_RC_PTR_INLINE_EQUALITY
inline bool operator==(const rc_ptr< T >& left, const rc_ptr< T >& right) {
#else
bool operator==(const rc_ptr< T >& left, const rc_ptr< T >& right) {
#endif
  return left.GetPtr() == right.GetPtr();
}

#if RSTL_PAIR_CONSTRUCTION_POLICY
// Guessed reconstruction: pairs holding an rc_ptr keep the generic copy policy.
template < typename L, typename R >
struct construction_policy< pair< L, rc_ptr< R > >, false > {
  enum { checks_destination = false };
  static void construct(void* dest, const pair< L, rc_ptr< R > >& src) {
    RSTL_PRECONDITION(dest != nullptr);
    new (dest) pair< L, rc_ptr< R > >(src);
  }
};
template < typename L, typename R >
struct construction_policy< pair< rc_ptr< L >, R >, false > {
  enum { checks_destination = false };
  static void construct(void* dest, const pair< rc_ptr< L >, R >& src) {
    RSTL_PRECONDITION(dest != nullptr);
    new (dest) pair< rc_ptr< L >, R >(src);
  }
};
#endif

} // namespace rstl

#endif // _RSTL_RC_PTR
