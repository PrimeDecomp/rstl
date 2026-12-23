#ifndef _CSKELETONEVENTFILTERS
#define _CSKELETONEVENTFILTERS

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Animation/CSegId.hpp"

#include "rstl/vector.hpp"

class CSkeletonEventFilters {
public:
  CSkeletonEventFilters(int count, int mask);

  int GetMask(const CSegId& id) const; // Guessed name
  void SetAllFilters(int mask);

private:
  rstl::vector< int > mMasks;
};
CHECK_SIZEOF(CSkeletonEventFilters, 0x10)

#endif // _CSKELETONEVENTFILTERS
