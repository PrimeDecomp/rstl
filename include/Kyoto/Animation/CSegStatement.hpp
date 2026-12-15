#ifndef _CSEGSTATEMENT
#define _CSEGSTATEMENT
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Math/CQuaternion.hpp"
#include "Kyoto/Math/CVector3f.hpp"
#include "rstl/types.h"

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
struct
#else
class
#endif
CSegStatement {
public:
  CSegStatement()
#if RSTL_PRIME1
  : mStatus(0)
#else
  : mRotationValid(false)
  , mOffsetValid(false)
  , mScaleValid(false)
#endif
  {
  }
  CQuaternion& Orientation() { return mRotation; }
  const CQuaternion& Orientation() const { return mRotation; }
  CQuaternion GetOrientation() const { return Orientation(); }
#if !RSTL_PRIME1
  bool RotationValid() const { return mRotationValid; }
#endif
  void Set(const CQuaternion& rotation) {
#if RSTL_PRIME1
    Orientation() = rotation;
#else
    mRotation = rotation;
    mRotationValid = true;
#endif
  }
  
  CVector3f& Offset() { return mOffset; }
  const CVector3f& Offset() const { return mOffset; }
  CVector3f GetOffset() const { return Offset(); }
  bool OffsetValid() const {
#if RSTL_PRIME1
    return mStatus != 0;
#else
    return mOffsetValid;
#endif
  }
  void Set(const CVector3f& offset) {
    mOffset = offset;
#if RSTL_PRIME1
    mStatus = 1;
#else
    mOffsetValid = true;
#endif
  }

#if RSTL_PRIME1
  void SetStatus(uint status) { mStatus = status; }
#endif

#if !RSTL_PRIME1
  bool ScaleValid() const { return mScaleValid; }
  const CVector3f& Scale() const { return mScale; }
  void SetScale(const CVector3f& scale) {
    mScale = scale;
    mScaleValid = true;
  }
#endif

// FIXME: forcing public for prime 1
#if !RSTL_PRIME1
private:
#endif

  CQuaternion mRotation;
  CVector3f mOffset;
#if RSTL_PRIME1
  uint mStatus; // 0 free, 1 used
#else
  CVector3f mScale;
  bool mRotationValid : 1;
  bool mOffsetValid : 1;
  bool mScaleValid : 1;
#endif
};
CHECK_SIZEOF(CSegStatement, RSTL_PRIME1 ? 0x20 : 0x2c)

#endif // _CSEGSTATEMENT
