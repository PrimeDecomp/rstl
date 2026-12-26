#include "Kyoto/Math/CLine.hpp"

CVector3f CLine::GetClosestPoint(const CVector3f& point) const {
  const CVector3f delta = CVector3f(point - GetRefPoint());
  const CVector3f offset = CVector3f::Dot(delta, GetNormal()) * GetNormal();
  return GetRefPoint() + offset;
}

