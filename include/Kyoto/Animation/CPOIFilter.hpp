#ifndef _CPOIFILTER
#define _CPOIFILTER
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CSkeletonEventFilters.hpp"
#include "rstl/string.hpp"
#include "rstl/types.h"

// Guessed names.
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
typedef const CSkeletonEventFilters& TPOIFilter;
#else
typedef int TPOIFilter;
#endif
#if RSTL_PRIME1
typedef const char* TPOIName;
typedef rstl::string TStoredPOIName;
typedef const rstl::string& TPOINameParam;
#else
typedef uint TPOIName;
typedef uint TStoredPOIName;
typedef const uint TPOINameParam;
#endif

template < class T >
inline bool PassesPOIFilter(const T& node, TPOIFilter filter) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return node.GetUnk2C() & filter.GetMask(node.GetSegId());
#else
  return true;
#endif
}

#endif // _CPOIFILTER
