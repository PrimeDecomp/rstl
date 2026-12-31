#include "Kyoto/Graphics/CCubeSurface.hpp"

const CVector3f CCubeSurface::skDefaultNormal = CUnitVector3f(1.f, 0.f, 0.f);

CAABox CCubeSurface::GetBounds() const {
#if RSTL_CORRUPTION
  if (mData->mExtraSize >= sizeof(CAABox))
#else
  if (mData->mExtraSize != 0)
#endif
  {
    return mData->mBounds;
  }

  return CAABox(mData->mCenter, mData->mCenter);
}

#if RSTL_RETAIL_CORRUPTION
bool CCubeSurface::DoBoundsOverlap(const CAABox& bounds) const {
  if (mData->mExtraSize >= sizeof(CAABox)) {
    return mData->mBounds.DoBoundsOverlap(bounds);
  }
  return false;
}

const CAABox& CCubeSurface::GetStoredBounds() const { return mData->mBounds; }
#endif

uchar CCubeSurface::GetDrawMaskBitIndex() const {
  const uchar* extra = reinterpret_cast< const uchar* >(&mData->mBounds);
  switch (mData->mExtraSize) {
  case 1:
    return extra[0];
  case sizeof(CAABox) + 1:
    return extra[sizeof(CAABox)];
  default:
    return 0xff;
  }
}

#if RSTL_RETAIL_CORRUPTION
uchar CCubeSurface::GetSurfaceFlags() const {
  const uchar* extra = reinterpret_cast< const uchar* >(&mData->mBounds);
  switch (mData->mExtraSize) {
  case 1:
    return extra[1];
  case sizeof(CAABox) + 1:
    return extra[sizeof(CAABox) + 1];
  default:
    return 0;
  }
}
#endif
