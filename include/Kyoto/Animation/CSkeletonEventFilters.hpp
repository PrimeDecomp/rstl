#ifndef _CSKELETONEVENTFILTERS
#define _CSKELETONEVENTFILTERS

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Animation/CAnimMemoryAllocator.hpp"
#include "Kyoto/Animation/CSegId.hpp"

#include "rstl/vector.hpp"

class CSkeletonEventFilters {
public:
  CSkeletonEventFilters(int count, int mask);

  int GetMask(const CSegId& id) const; // Guessed name
  void SetAllFilters(int mask);
#if RSTL_RETAIL_CORRUPTION
  void AllFiltersBitwiseOR(int mask);
  void AllFiltersBitwiseAND(int mask);
#endif

private:
  rstl::vector< int, CAnimMemoryAllocator > mMasks;
};
CHECK_SIZEOF(CSkeletonEventFilters, RSTL_RETAIL_CORRUPTION ? 0xc : 0x10)

#endif // _CSKELETONEVENTFILTERS
