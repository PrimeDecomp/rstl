#include "Kyoto/Math/CVector4f.hpp"

#include "Kyoto/Math/CMath.hpp"

CVector4f CVector4f::sZeroVector(0.f, 0.f, 0.f, 0.f);
CVector4f CVector4f::sOneRGBVector(1.f, 1.f, 1.f, 0.f);

float CVector4f::Magnitude() const {
  float mag = mX * mX;
  mag += mY * mY;
  mag += mZ * mZ;
  mag += mW * mW;
  return CMath::SqrtF(mag);
}

#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
// Guessed name; stripped from the link.
CVector4f CVector4f::AsNormalized() const {
  float mag = 1.f / Magnitude();
  float x = mX * mag;
  float y = mY * mag;
  float z = mZ * mag;
  float w = mW * mag;
  return CVector4f(x, y, z, w);
}
#endif
