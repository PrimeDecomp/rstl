#ifndef _CPRIMITIVE
#define _CPRIMITIVE

#include "rstl/static_assert.hpp"
#include "Kyoto/SObjectTag.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/StringExtras.hpp"
#include "rstl/string.hpp"

class CInputStream;
class COutputStream;

class CPrimitive {
public:
  CPrimitive(CInputStream& in);
  void PutTo(COutputStream& out) const;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CAssetId& GetResourceId() const { return mAnimId; }
#else
  CAssetId GetResourceId() const { return mAnimId; }
// TODO: verify that this Prime/Echoes difference is real
#endif
#if RSTL_PRIME1
  uint GetAnimDatabaseIndex() const { return mAnimIdx; }
#else
  int GetAnimDatabaseIndex() const { return mAnimIdx; }
#endif
  const rstl::string& GetName() const { return mAnimName; }
  int Compare(const CPrimitive& other) const {
    return CStringExtras::CompareCaseInsensitive(mAnimName, other.mAnimName);
  }

private:
  CAssetId mAnimId;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  uint mAnimIdx;
#else
  int mAnimIdx;
#endif
  rstl::string mAnimName;
};

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CPrimitive, 0x20)
inline bool operator<(const CPrimitive& a, const CPrimitive& b) { return a.Compare(b) < 0; }
#else
CHECK_SIZEOF(CPrimitive, 0x18)

inline bool operator<(const CPrimitive& a, const CPrimitive& b) { return a.Compare(b) < 0; }
#endif

#endif // _CPRIMITIVE
