#include "PrimeDemo/Kyoto/PVS/CPVSBounds.hpp"

#include "Kyoto/Streams/CInputStream.hpp"

CPVSBounds::CPVSBounds(CInputStream& in) : mValid(true) {
  mMax = ReadCVector3f(in);
  mMin = ReadCVector3f(in);
}

bool CPVSBounds::PointInBounds(const CVector3f& point) const {
  if (point.GetX() < mMin.GetX() || point.GetX() > mMax.GetX()) {
    return false;
  }
  if (point.GetY() < mMin.GetY() || point.GetY() > mMax.GetY()) {
    return false;
  }
  if (point.GetZ() < mMin.GetZ() || point.GetZ() > mMax.GetZ()) {
    return false;
  }
  return true;
}

CVector3f CPVSBounds::ReadCVector3f(CInputStream& in) const {
  const float x = in.ReadFloat();
  const float y = in.ReadFloat();
  const float z = in.ReadFloat();
  return CVector3f(x, y, z);
}
