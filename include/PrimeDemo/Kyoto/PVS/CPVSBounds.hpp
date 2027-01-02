#ifndef _PRIMEDEMO_CPVSBOUNDS
#define _PRIMEDEMO_CPVSBOUNDS

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Math/CVector3f.hpp"

class CInputStream;

class CPVSBounds {
public:
  CPVSBounds(CInputStream& in);

  bool PointInBounds(const CVector3f& point) const;

  const CVector3f& GetMinPoint() const { return mMin; }
  const CVector3f& GetMaxPoint() const { return mMax; }
  // The two points as they are stored in the file.
  static int GetBoundsFileSize();

private:
  CVector3f ReadCVector3f(CInputStream& in) const;

  bool mValid; // Guessed name
  CVector3f mMax;
  CVector3f mMin;
};
CHECK_SIZEOF(CPVSBounds, 0x1c)

#endif // _PRIMEDEMO_CPVSBOUNDS
