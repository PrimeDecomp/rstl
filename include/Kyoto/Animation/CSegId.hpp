#ifndef _CSEGID
#define _CSEGID

#include "Kyoto/Streams/CInputStream.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/static_assert.hpp"
#include "rstl/types.h"

class CSegId {
public:
#if !RSTL_PRIME1
  CSegId() : mId(-1) {}
#endif
  CSegId(int id) : mId(id) {}
  CSegId(uint id) : mId(id) {}
  CSegId(const char& id) : mId(id) {}
#if RSTL_PRIME1
  CSegId(CInputStream& in) : mId(in.Get< uint >()) {}
#else
  CSegId(CInputStream& in);
#endif

  const uchar val() const { return mId; }

  static CSegId Null() { return CSegId(RSTL_PRIME1 ? 0 : (RSTL_KYOTO_SEGMENT_COUNT - 1)); }
  static CSegId Invalid() { return CSegId(RSTL_PRIME1 ? -1 : 255); }
  static CSegId Root() { return CSegId(RSTL_PRIME1 ? 3 : 0); }
#if !RSTL_PRIME1
  static CSegId SkeletonRoot() { return CSegId(1); } // Guessed name
#endif
  static CSegId Character() { return CSegId(RSTL_PRIME1 ? 2 : 97); }

#if !RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J
  bool operator==(CSegId other) const { return mId == other.mId; }
#else
  bool operator==(const CSegId& other) const { return mId == other.mId; }
#endif
  bool operator!=(const CSegId& other) const { return mId != other.mId; }

private:
  uchar mId;
};
#if !RSTL_PRIME1
CHECK_SIZEOF(CSegId, 0x1)

namespace rstl {
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(CSegId)
} // namespace rstl
namespace rstl {
RSTL_DECLARE_DIRECT_CONSTRUCTION(CSegId)
} // namespace rstl
#endif

#endif // _CSEGID
