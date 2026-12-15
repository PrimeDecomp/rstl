#ifndef _CLINESEG
#define _CLINESEG

#include "rstl/RstlVersions.h"
#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Math/CLine.hpp"
#include "Kyoto/Math/CUnitVector3f.hpp"
#include "Kyoto/Math/CVector3f.hpp"

class CLineSeg : public CLine {
public:
  CLineSeg(const CVector3f& start, const CVector3f& end);

  const CVector3f& GetEndPoint() const { return mEnd; }
  // Guessed name
  CVector3f GetClosestPoint(const CVector3f& point) const;

private:
  CVector3f mEnd;
};
CHECK_SIZEOF(CLineSeg, 0x24)

#if !RSTL_KYOTO_OUT_OF_LINE_GEOMETRY_CTORS
inline CLineSeg::CLineSeg(const CVector3f& start, const CVector3f& end)
: CLine(start, CUnitVector3f((end - start).AsNormalized())), mEnd(end) {}
#endif

#endif // _CLINESEG
