#include "Kyoto/Math/CFrustumPlanes.hpp"

#include "Kyoto/Basics/CCast.hpp"
#include "Kyoto/Math/CAABox.hpp"
#include "Kyoto/Math/CPlane.hpp"
#include "Kyoto/Math/CSphere.hpp"
#include "Kyoto/Math/CTransform4f.hpp"
#include "rstl/RstlVersions.h"

#include "math.h"

#if RSTL_PRIME1
#define cosf(x) CCast::ToReal32(cos(x))
#define sinf(x) CCast::ToReal32(sin(x))
#endif

static CUnitVector3f CreateNormal(const CVector3f& a, const CVector3f& b, const CVector3f& c) {
  return CVector3f::Cross(b - a, c - a);
}

static inline CUnitVector3f Negated(const CUnitVector3f& v) {
  return CUnitVector3f(-v.GetX(), -v.GetY(), -v.GetZ());
}

CFrustumPlanes::CFrustumPlanes(const CTransform4f& xf, float fov, float aspect, float nearZ,
                               bool useFarPlane, float farZ) {
  float halfFov = fov / 2.f;
  const float cosV = cosf(halfFov);
  const float sinV = sinf(halfFov);

  const float verticalLength = nearZ / cosV;
  const float height = verticalLength * sinV;
#if IS_TARGET_PC
  // TODO: should this just be NONMATCHING?
  // The original code scales incorrectly, which breaks at wide aspect ratios
  // However it's also subtly wrong even at 4:3 which causes the frustum to go beyond the screen edges,
  // causing slightly off-screen objects to still be rendered.
  // Unfortunately, certain objects rely on this bug to not be culled incorrectly.

  // In order to mitigate this, we add a 10% margin which is roughly equivalent to the original error.
  const float cullingMargin = 1.1f;
  const float width = height * aspect * cullingMargin;
#else
  halfFov *= aspect;
  const float cosH = cosf(halfFov);
  const float sinH = sinf(halfFov);
  const float horizontalLength = nearZ / cosH;
  const float width = horizontalLength * sinH;
#endif

  CVector3f corners[4] = {CVector3f(width, nearZ, height), CVector3f(width, nearZ, -height),
                          CVector3f(-width, nearZ, -height), CVector3f(-width, nearZ, height)};
  CVector3f worldCorners[4] = {xf.Rotate(corners[0]), xf.Rotate(corners[1]), xf.Rotate(corners[2]),
                               xf.Rotate(corners[3])};
  CVector3f pos = xf.GetTranslation();
  CVector3f nearPos = xf * CVector3f(0.f, nearZ, 0.f);

  mPlanes.push_back(
      CPlane(nearPos, CreateNormal(worldCorners[0], worldCorners[2], worldCorners[1])));
  mPlanes.push_back(CPlane(pos, CreateNormal(CVector3f::Zero(), worldCorners[1], worldCorners[0])));
  mPlanes.push_back(CPlane(pos, CreateNormal(CVector3f::Zero(), worldCorners[3], worldCorners[2])));
  mPlanes.push_back(CPlane(pos, CreateNormal(CVector3f::Zero(), worldCorners[0], worldCorners[3])));
  mPlanes.push_back(CPlane(pos, CreateNormal(CVector3f::Zero(), worldCorners[2], worldCorners[1])));

  if (useFarPlane) {
    const CUnitVector3f normal = Negated(mPlanes[0].GetNormal());
#if RSTL_KYOTO_FRUSTUM_FAR_CONSTANT_INLINE
    mPlanes.push_back(CPlane(farZ - mPlanes[0].GetConstant(), normal));
#else
    float constant = farZ - mPlanes[0].GetConstant();
    mPlanes.push_back(CPlane(constant, normal));
#endif
  }
}

bool CFrustumPlanes::BoxInFrustumPlanes(const CAABox& box) const {
  for (int i = 0; i < mPlanes.size(); ++i) {
    if (!box.InsidePlane(mPlanes[i])) {
      return false;
    }
  }
  return true;
}

bool CFrustumPlanes::BoxInFrustumPlanes(const rstl::optional_object< CAABox >& box) const {
  if (mPlanes.empty()) {
    return true;
  }

  if (!box.valid()) {
    return false;
  }

  return BoxInFrustumPlanes(*box);
}

int CFrustumPlanes::BoxFrustumPlanesCheck(const CAABox& box) const {
  int ret = 1;

  for (int i = 0; i < mPlanes.size(); ++i) {
    CVector3f closestPoint = box.ClosestPointAlongVector(mPlanes[i].GetNormal());

    if (mPlanes[i].IsFacing(closestPoint)) {
      return 0;
    }

    if (ret == 1) {
      CVector3f furthestPoint = box.FurthestPointAlongVector(mPlanes[i].GetNormal());
      if (mPlanes[i].IsFacing(furthestPoint)) {
        ret = 2;
      }
    }
  }
  return ret;
}

bool CFrustumPlanes::SphereInFrustumPlanes(const CSphere& sphere) const {
  float radius = sphere.GetRadius();
  CVector3f pos = sphere.GetCenter();
  for (int i = 0; i < mPlanes.size(); ++i) {
    if (mPlanes[i].GetHeight(pos) - radius > 0.f) {
      return false;
    }
  }
  return true;
}

bool CFrustumPlanes::PointInFrustumPlanes(const CVector3f& point) const {
  for (int i = 0; i < mPlanes.size(); ++i) {
    if (mPlanes[i].IsFacing(point)) {
      return false;
    }
  }
  return true;
}
