#ifndef _CANIMMEMORYALLOCATOR
#define _CANIMMEMORYALLOCATOR

#include "rstl/rmemory_allocator.hpp"

#if RSTL_RETAIL_CORRUPTION && !defined(TARGET_PC)
// Guessed name
struct CAnimMemoryAllocator : rstl::rmemory_allocator {
  template < typename T >
  static void allocate(T*& out, int count) {
    const int size = count * sizeof(T);
    if (size == 0) {
      out = nullptr;
    } else {
      out = static_cast< T* >(CMemory::Alloc(size, IAllocator::kHI_None, IAllocator::kSC_Unk1,
                                             IAllocator::kTP_Heap, rs_callstack_line(__LINE__)));
    }
  }
};
#else
typedef rstl::rmemory_allocator CAnimMemoryAllocator;
#endif

#endif // _CANIMMEMORYALLOCATOR
