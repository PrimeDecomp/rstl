#include "rstl/locked_cache_allocator.hpp"
#include "rstl/macros.hpp"

// Guessed name. The only observed consumer is the static initializer, which clears every flag and
// the allocation count of the object; mode 1 is neither the cache-first nor the heap-first mode.
RS_EXPORT rstl::locked_cache_allocator sLockedCacheAllocator(1);
