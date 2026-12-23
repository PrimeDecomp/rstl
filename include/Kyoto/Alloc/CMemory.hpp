#ifndef _CMEMORY
#define _CMEMORY

#include "Kyoto/Alloc/CCallStack.hpp"
#include "Kyoto/Alloc/IAllocator.hpp"
#include "rstl/types.h"

#include "rstl/RstlVersions.h"

#if RSTL_KYOTO_CMEMORY_MUTABLE_FREE
#define RSTL_CMEMORY_FREE_CONST
#else
#define RSTL_CMEMORY_FREE_CONST const
#endif

class COsContext;
class CMemory {
  static IAllocator* mpAllocator;
  static bool mInitialized;

public:
  static void Startup(COsContext& ctx);
  static void Shutdown();
  static void SetAllocator(COsContext& ctx, IAllocator& allocator);
  static IAllocator* GetAllocator() { return mpAllocator; }
  static void* Alloc(size_t len, IAllocator::EHint hint = IAllocator::kHI_None,
                     IAllocator::EScope scope = IAllocator::kSC_Unk1,
                     IAllocator::EType type = IAllocator::kTP_Heap,
                     const CCallStack& callstack = CCallStack(-1, "\?\?(\?\?)"));
  static void Free(RSTL_CMEMORY_FREE_CONST void* ptr);
#if RSTL_KYOTO_DEBUG_BUILD
  // Guessed names.
  static void* AllocSecondary(size_t len, IAllocator::EHint hint, IAllocator::EScope scope,
                              IAllocator::EType type, const CCallStack& callstack);
  static void FreeSecondary(const void* ptr);
#endif
  static void SetOutOfMemoryCallback(IAllocator::FOutOfMemoryCb callback, const void* context);
  static IAllocator::SMetrics GetMetrics(bool resetPeriodicPeak, bool resetPeak);
  static IAllocator::SAllocatorMetrics GetMetrics();
  static void OffsetFakeStatics(int);
  // Guessed name and result.
  static int EnumAllocations(IAllocator::FEnumAllocationsCb callback, const void* context, bool b);
};

#if !defined(TARGET_PC)
void* operator new(size_t sz, const char*, const char*);
void* operator new[](size_t sz, const char*, const char*);

// TODO remove
inline void* operator new(size_t sz) { return operator new(sz, "??(??)", nullptr); }
inline void* operator new[](size_t sz) { return operator new[](sz, "??(??)", nullptr); }

// placement new
inline void* operator new(size_t n, void* ptr) { return ptr; };
#else

#include <new>

#endif

#if !defined(TARGET_PC)
#ifdef WEAK_DELETE_HACK
__declspec(weak)
#else
inline
#endif
void operator delete(void* ptr) {
  CMemory::Free(ptr);
}
inline void operator delete[](void* ptr) {
  CMemory::Free(ptr);
}
#endif

// Allocations without a source position ("??(??)", escaped so it is not read as trigraphs).
#if !defined(TARGET_PC)
#define rs_new new ("\?\?(\?\?)", nullptr)
#else
#define rs_new new
#endif

// Raw block rounded up to the allocator's alignment, for buffers that are read into directly.
#define rs_aligned_new(size) CMemory::Alloc(size, IAllocator::kHI_RoundUpLen)

// Allocations at a source position. Debug builds record "File.cpp(line) : " (the line is explicit
// so the original line numbers survive; the _in forms name an original file other than ours, such
// as "rc_ptr.h"). Other builds allocate exactly as rs_new and rs_aligned_new do.
#if RSTL_KYOTO_DEBUG_BUILD && defined(__MWERKS__)
#define rs_callstack_line_in(file, line) CCallStack(-1, RS_SOURCE_POSITION(file, line), gkUnknownType)
#define rs_new_line_in(file, line) new (RS_SOURCE_POSITION(file, line), nullptr)
// Guessed name
#define rs_alloc_line_in(file, line, size)                                                         \
  CMemory::Alloc(size, IAllocator::kHI_None, IAllocator::kSC_Unk1, IAllocator::kTP_Heap,           \
                 rs_callstack_line_in(file, line))
#define rs_aligned_new_line_in(file, line, size)                                                   \
  CMemory::Alloc(size, IAllocator::kHI_RoundUpLen, IAllocator::kSC_Unk1, IAllocator::kTP_Heap,     \
                 rs_callstack_line_in(file, line))
#else
#define rs_callstack_line_in(file, line) CCallStack(-1, "\?\?(\?\?)")
#define rs_new_line_in(file, line) rs_new
#define rs_alloc_line_in(file, line, size) CMemory::Alloc(size)
#define rs_aligned_new_line_in(file, line, size) rs_aligned_new(size)
#endif

// Texture, palette and movie buffers use MEM2 when the second heap is available.
#if RSTL_KYOTO_ALLOCATOR_MULTIPLE_HEAPS
#define rs_aligned_new_mem2_line(size, line)                                                      \
  CMemory::Alloc(size, IAllocator::EHint(IAllocator::kHI_RoundUpLen | IAllocator::kHI_MEM2))
#else
#define rs_aligned_new_mem2_line(size, line) rs_aligned_new_line(size, line)
#endif

// The call stack an explicit CMemory::Alloc records at a source position.
#define rs_callstack_line(line) rs_callstack_line_in(__FILE__, line)
#define rs_new_line(line) rs_new_line_in(__FILE__, line)
#define rs_aligned_new_line(size, line) rs_aligned_new_line_in(__FILE__, line, size)

#endif // _CMEMORY
