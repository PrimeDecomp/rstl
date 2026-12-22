#include "Kyoto/Graphics/CCubeSurface.hpp"

const CVector3f CCubeSurface::skDefaultNormal = CUnitVector3f(1.f, 0.f, 0.f);

CAABox CCubeSurface::GetBounds() const {
#if RSTL_KYOTO_MATERIAL_RECORDS
  if (mData->mExtraSize >= sizeof(CAABox)) {
    return mData->mBounds;
  }
#else
  if (mData->mExtraSize != 0) {
    return mData->mBounds;
  }
#endif

  return CAABox(mData->mCenter, mData->mCenter);
}

#if RSTL_KYOTO_MATERIAL_RECORDS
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
#endif
