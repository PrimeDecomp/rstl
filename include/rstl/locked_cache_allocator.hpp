#ifndef _RSTL_LOCKED_CACHE_ALLOCATOR
#define _RSTL_LOCKED_CACHE_ALLOCATOR

#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/rmemory_allocator.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Alloc/LockedCache.hpp"
#include "rstl/types.h"

namespace rstl {
// Guessed name
class locked_cache_allocator {
public:
#if RSTL_LOCKED_CACHE_RAW_MODE
  explicit locked_cache_allocator(int mode = 0)
  : mHeapAfterCacheAttempt(mode == 0)
  , mPreferHeap(mode == 2)
#else
  // Guessed names; values follow the native allocation flags.
  enum EMode { kM_CacheThenHeap = 0, kM_PreferCache = 1, kM_HeapOnly = 2 };
  explicit locked_cache_allocator(EMode mode = kM_CacheThenHeap)
  : mHeapAfterCacheAttempt(mode == kM_CacheThenHeap)
  , mPreferHeap(mode == kM_HeapOnly)
#endif
  , mHeapAllocation(false)
  , mPreviousHeapAllocation(false)
  , mAllocationCount(0) {}
#if defined(TARGET_PC)
  // A copied vector allocates its own storage using the source allocator's policy.
  locked_cache_allocator(const locked_cache_allocator& other) : locked_cache_allocator() {
    mHeapAfterCacheAttempt = other.mHeapAfterCacheAttempt;
    mPreferHeap = other.mPreferHeap;
  }
#endif
  template < typename T >
  void allocate(T*& out, int size) {
    if (size == 0) {
      out = 0;
      return;
    }
    ++mAllocationCount;
    if (mPreferHeap) {
      if (mAllocationCount == 2)
        mPreviousHeapAllocation = true;
      else
        mHeapAllocation = true;
      out = static_cast< T* >(CMemory::Alloc(
          size, IAllocator::kHI_RoundUpLen, IAllocator::kSC_Unk1, IAllocator::kTP_Heap,
          rs_callstack_line_in("lc_allocator.h", 71)));
    } else {
      out = static_cast< T* >(AllocateLockedCache32(size));
      if (mHeapAfterCacheAttempt)
        mPreferHeap = true;
      if (out == 0) {
        --mAllocationCount;
        mPreferHeap = true;
        allocate(out, size);
      }
    }
  }

  template < typename T >
  void deallocate(T* ptr) {
    if (ptr != 0) {
      if (mHeapAllocation) {
        CMemory::Free(ptr);
      } else {
        rs_lc_free(ptr);
      }
      --mAllocationCount;
      if (mAllocationCount != 0) {
        mHeapAllocation = mPreviousHeapAllocation;
      }
    }
  }

private:
  // Guessed names; byte positions are recovered from allocation/free consumers.
#if RSTL_LOCKED_CACHE_UINT_FLAGS
  uint mHeapAfterCacheAttempt : 1;
  uint mPreferHeap : 1;
  uint mHeapAllocation : 1;
  uint mPreviousHeapAllocation : 1;
#else
  bool mHeapAfterCacheAttempt : 1;
  bool mPreferHeap : 1;
  bool mHeapAllocation : 1;
  bool mPreviousHeapAllocation : 1;
#endif
  uint mAllocationCount : 2;
  uint mUnknownTail : 2;
};
CHECK_SIZEOF(locked_cache_allocator, 0x4)

template < typename T >
struct allocator_units_per_element< locked_cache_allocator, T > {
  enum { value = sizeof(T) };
};

} // namespace rstl

#endif // _RSTL_LOCKED_CACHE_ALLOCATOR
