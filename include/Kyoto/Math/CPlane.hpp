#ifndef _CPLANE
#define _CPLANE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "Kyoto/Math/CUnitVector3f.hpp"
#include "Kyoto/Math/CVector3f.hpp"

class CInputStream;

class CPlane {
public:
  CPlane() {}
  CPlane(CInputStream& in);

  CPlane(const CVector3f& vec, const CUnitVector3f& normal)
  : mNormal(normal), mConstant(CVector3f::Dot(vec, normal)) {}
  CPlane(const CVector3f& point, const CVector3f& normal)
  : mNormal(normal, CUnitVector3f::kN_No), mConstant(CVector3f::Dot(point, mNormal)) {}
  CPlane(const float constant, const CUnitVector3f& normal);

  CPlane(const CVector3f&, const CVector3f&, const CVector3f&);
  // TODO

  // Guessed name.
  void InitFromPointNormal(const CVector3f& point, const CUnitVector3f& normal) {
    mNormal = normal;
    mConstant = CVector3f::Dot(point, mNormal);
  }

  const CUnitVector3f& GetNormal() const { return mNormal; }
  float GetConstant() const { return mConstant; }
  float GetHeight(const CVector3f& pos) const {
    return CVector3f::Dot(GetNormal(), pos) - GetConstant();
  }
  // Guessed name
  float GetSignedDistance(const CVector3f& pos) const {
    return mNormal.GetX() * pos.GetX() + mNormal.GetY() * pos.GetY() + mNormal.GetZ() * pos.GetZ() -
           mConstant;
  }
  bool IsFacing(const CVector3f& vec) const {
    return CVector3f::Dot(mNormal, vec) >= GetConstant();
  }
  CVector3f GetClosestPoint(const CVector3f& point) const;
  float ClipLineSegment(const CVector3f& start, const CVector3f& end) const;
  // TODO: Fake?
#if !RSTL_PRIME1
  // Guessed names, corroborated by later-engine metadata.
  void SetCenter(
#if RSTL_KYOTO_PLANE_CENTER_BY_REFERENCE
      const CVector3f& point
#else
      CVector3f point
#endif
  ) {
    mConstant = CVector3f::Dot(point, mNormal);
  }
  void SetNormal(const CUnitVector3f& normal) { mNormal = normal; }
#endif

  void SetFrom(const float& d, const CVector3f& vec) {
    mNormal.SetX(vec.GetX());
    mNormal.SetY(vec.GetY());
    mNormal.SetZ(vec.GetZ());
    mConstant = d;
  }

private:
  CUnitVector3f mNormal;
  float mConstant;
};
CHECK_SIZEOF(CPlane, 0x10)

#if !RSTL_PRIME1 && defined(__MWERKS__)
#pragma cpp_extensions on
#endif
inline CPlane::CPlane(const float constant, const CUnitVector3f& normal)
: mNormal(normal), mConstant(constant) {}
#if !RSTL_PRIME1 && defined(__MWERKS__)
#pragma cpp_extensions reset
#endif

#if RSTL_KYOTO_PLANE_PUSH_CONSTRUCTION
namespace rstl {
RSTL_DECLARE_TRIVIALLY_DESTRUCTIBLE(CPlane)
RSTL_DECLARE_RESERVED_VECTOR_PUSH_CONSTRUCTION(CPlane)
} // namespace rstl
#elif !RSTL_PRIME1
namespace rstl {
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(CPlane)
} // namespace rstl
#endif

#endif // _CPLANE
