#ifndef _CPOSEASQUATERNIONS
#define _CPOSEASQUATERNIONS

#include "rstl/RstlVersions.h"
#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Animation/TSegIdMap.hpp"
#include "Kyoto/Math/CMatrix3f.hpp"
#include "Kyoto/Math/CQuaternion.hpp"
#include "Kyoto/Math/CVector3f.hpp"

#include "rstl/auto_ptr.hpp"

// Guessed names. A pose keyed by segment, with an optional scale for each segment.
class CPoseAsQuaternions {
public:
  class CElementType {
  public:
    CElementType(const CQuaternion& rotation, const CVector3f& offset)
    : mRotation(rotation), mOffset(offset) {}

    CQuaternion mRotation;
    CVector3f mOffset;
  };

  CPoseAsQuaternions(uchar count, bool animatedScale);

  void Clear();
  void Insert(const CSegId& seg, const CQuaternion& rotation, const CVector3f& offset,
              const CVector3f& scale);
  const CQuaternion& GetRotation(const CSegId& seg) const;
  const CVector3f& GetOffset(const CSegId& seg) const;
  const CVector3f& GetScale(const CSegId& seg) const;
  CMatrix3f GetTransformMinusOffset(const CSegId& seg) const;

  int GetNumSegments() const { return mSegments.GetNumNodes(); }
  bool HasScales() const { return mScales.get() != nullptr; }

private:
  TSegIdMap< CElementType > mSegments;
  rstl::auto_ptr< TSegIdMap< CVector3f > > mScales;
};
CHECK_SIZEOF(CPoseAsQuaternions, RSTL_CORRUPTION ? 0x144 : 0xe0)

#endif // _CPOSEASQUATERNIONS
