#ifndef _CVECTOR3F
#define _CVECTOR3F

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Math/CVector2f.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/construct.hpp"

#include "float.h"

#if RSTL_RETAIL_CORRUPTION
#define RSTL_VECTOR3F_CONSTANT(name) sk##name
#else
#define RSTL_VECTOR3F_CONSTANT(name) s##name
#endif

class CInputStream;
class COutputStream;

class CRelAngle;
class CUnitVector3f;

enum EDimX { kDX = 0 };
enum EDimY { kDY = 1 };
enum EDimZ { kDZ = 2 };

class CVector3f {
public:
  CVector3f() {}
  explicit CVector3f(float x, float y, float z) : mX(x), mY(y), mZ(z) {}
  CVector3f(const CVector2f& v, float z) : mX(v.GetX()), mY(v.GetY()), mZ(z) {}

  CVector3f(CInputStream& in);
  void PutTo(COutputStream& out) const;

  const float GetX() const { return mX; }
  const float GetY() const { return mY; }
  const float GetZ() const { return mZ; }

  void SetX(float x) { mX = x; }
  void SetY(float y) { mY = y; }
  void SetZ(float z) { mZ = z; }

  static CVector3f ByElementMultiply(const CVector3f& lhs, const CVector3f& rhs) {
    return CVector3f(lhs.GetX() * rhs.GetX(), lhs.GetY() * rhs.GetY(), lhs.GetZ() * rhs.GetZ());
  }

  static CVector3f Slerp(const CVector3f& a, const CVector3f& b, const CRelAngle& angle);
#if RSTL_KYOTO_VECTOR3F_CORRUPTION
  float Normalize();
#else
  CVector3f& Normalize();
#endif
  float NormalizeWithMagnitude();
#if RSTL_RETAIL_CORRUPTION
  // Guessed name
  void Renormalize();
#endif
  float Magnitude() const;
  CVector3f AsNormalized() const;
  bool IsNotInf() const;
  bool IsNormalizable() const;
  bool CanBeNormalized() const;
  static float GetAngleDiff(const CVector3f& a, const CVector3f& b);
#if RSTL_RETAIL_CORRUPTION
  static bool IsAngleBetweenLessThan(const CVector3f& a, const CVector3f& b,
                                     const CRelAngle& angle);
  static bool IsAngleBetweenLessThanUsingCos(const CVector3f& a, const CVector3f& b,
                                             float cosAngle);
#endif
  bool IsEqu(const CVector3f& other, float epsilon = FLT_EPSILON) const;
  static CVector3f Lerp(const CVector3f& a, const CVector3f& b, float v) {
    float inv = 1.f - v;
    float x = a.mX * inv + b.mX * v;
    float y = a.mY * inv + b.mY * v;
    float z = a.mZ * inv + b.mZ * v;
    return CVector3f(x, y, z);
  }
  inline float MagSquared() const { return mX * mX + mY * mY + mZ * mZ; }
  static CVector3f Cross(const CVector3f& lhs, const CVector3f& rhs);

  float& operator[](EDimX dim) { return mX; }
  float& operator[](EDimY dim) { return mY; }
  float& operator[](EDimZ dim) { return mZ; }
  const float& operator[](EDimX) const { return mX; }
  const float& operator[](EDimY) const { return mY; }
  const float& operator[](EDimZ) const { return mZ; }

  float& operator[](RSTL_PRIME1_CONST int i) {
#if RSTL_PRIME1
    return reinterpret_cast< float* >(this)[i];
#else
    return (&mX)[i];
#endif
  }
#if RSTL_PRIME1
  const float operator[](const int i) const { return (&mX)[i]; }
#else
  const float& operator[](int i) const { return (&mX)[i]; }
#endif
  const float* GetArrayPtr() const { return &mX; } // Guessed name
  bool IsNonZero() const { return mX != 0.f || mY != 0.f || mZ != 0.f; }

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  CVector2f DropZ() const { return CVector2f(mX, mY); }
#else
  CVector3f DropZ() const { return CVector3f(mX, mY, 0.f); }
#endif

  CVector3f& operator+=(const CVector3f& other) {
    mX += other.mX;
    mY += other.mY;
    mZ += other.mZ;
    return *this;
  }
  CVector3f& operator-=(const CVector3f& other) {
    mX -= other.mX;
    mY -= other.mY;
    mZ -= other.mZ;
    return *this;
  }
  CVector3f& operator*=(RSTL_KYOTO_SCALAR_PARAM_CONST float v) {
    mX *= v;
    mY *= v;
    mZ *= v;
    return *this;
  }
  CVector3f& operator/=(const float v) {
#if RSTL_PRIME1
    return *this *= (1.f / v);
#else
    mX /= v;
    mY /= v;
    mZ /= v;
    return *this;
#endif
  }

  CVector2f ToVec2f() const { return CVector2f(mX, mY); }

  static RSTL_PRIME1_CONST float Dot(const CVector3f& a, const CVector3f& b) {
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1 || RSTL_VERSION >= RSTL_R3IJ
    return a.mX * b.mX + a.mY * b.mY + a.mZ * b.mZ;
#else
    return (a.GetX() * b.GetX()) + (a.GetY() * b.GetY()) + (a.GetZ() * b.GetZ());
#endif
  }

  static const CVector3f& Zero() { return RSTL_VECTOR3F_CONSTANT(ZeroVector); }
  static const CVector3f& One() { return RSTL_VECTOR3F_CONSTANT(OneVector); }
  static const CVector3f& Up();
  static const CVector3f& Down();
  static const CVector3f& Left();
  static const CVector3f& Right();
  static const CVector3f& Forward();
  static const CVector3f& Back();

#if RSTL_PRIME1
  friend CVector3f operator-(const CVector3f& lhs, const CVector3f& rhs);
  friend CVector3f operator+(const CVector3f& lhs, const CVector3f& rhs);
  friend CVector3f operator*(const CVector3f& lhs, const CVector3f& rhs);
  friend CVector3f operator*(const CVector3f& vec, const float f);
  friend CVector3f operator*(const float f, const CVector3f& vec);
  friend CVector3f operator/(const CVector3f& vec, const float f);
  friend CVector3f operator-(const CVector3f& vec);
  friend bool operator==(const CVector3f& lhs, const CVector3f& rhs);
  friend bool operator!=(const CVector3f& lhs, const CVector3f& rhs);
#endif

protected:
  float mX;
  float mY;
  float mZ;

  static const CVector3f RSTL_VECTOR3F_CONSTANT(ZeroVector);
  static const CVector3f RSTL_VECTOR3F_CONSTANT(OneVector);
  static const CUnitVector3f RSTL_VECTOR3F_CONSTANT(UpVector);
  static const CUnitVector3f RSTL_VECTOR3F_CONSTANT(DownVector);
  static const CUnitVector3f RSTL_VECTOR3F_CONSTANT(LeftVector);
  static const CUnitVector3f RSTL_VECTOR3F_CONSTANT(RightVector);
  static const CUnitVector3f RSTL_VECTOR3F_CONSTANT(ForwardVector);
  static const CUnitVector3f RSTL_VECTOR3F_CONSTANT(BackVector);
};
DECLARE_FULL_SIZE_FOR(CVector3f, 0xc)
CHECK_SIZEOF(CVector3f, CVector3f_FULL_SIZE)

inline CVector3f CVector3f::Cross(const CVector3f& lhs, const CVector3f& rhs) {
  float lX = lhs.GetX();
  float lY = lhs.GetY();
  float lZ = lhs.GetZ();
  float rX = rhs.GetX();
  float rY = rhs.GetY();
  float rZ = rhs.GetZ();
  return CVector3f(lY * rZ - rY * lZ, lZ * rX - rZ * lX, lX * rY - rX * lY);
}

// Guessed name
template < typename T >
T MakeUniformScale(float scale) {
  return T(scale, scale, scale);
}

#if RSTL_KYOTO_CONSTRUCTION_POLICIES
namespace rstl {
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(CVector3f)
#if RSTL_KYOTO_VECTOR3F_CONTAINER_POLICIES
RSTL_DECLARE_RESERVED_VECTOR_PUSH_CONSTRUCTION(CVector3f)
RSTL_DECLARE_OPTIONAL_VALUE_CONSTRUCTION(CVector3f)
#endif
#if RSTL_KYOTO_VECTOR3F_VECTOR_CONSTRUCTION
RSTL_DECLARE_VECTOR_CONSTRUCTION(CVector3f)
#endif
} // namespace rstl
#endif

// ClassifyVector__FRC9CVector3f
// TGetType<9CVector3f>__FRC9CVector3f
// close_enough__FRC9CVector3fRC9CVector3ff in CloseEnough.cpp

inline bool operator==(const CVector3f& lhs, const CVector3f& rhs) {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  return lhs.mX == rhs.mX && lhs.mY == rhs.mY && lhs.mZ == rhs.mZ;
#else
  return lhs.GetX() == rhs.GetX() && lhs.GetY() == rhs.GetY() && lhs.GetZ() == rhs.GetZ();
#endif
}
inline bool operator!=(const CVector3f& lhs, const CVector3f& rhs) {
  return lhs.GetX() != rhs.GetX() || lhs.GetY() != rhs.GetY() || lhs.GetZ() != rhs.GetZ();
}

inline CVector3f operator-(const CVector3f& lhs, const CVector3f& rhs) {
  float x = lhs.GetX() - rhs.GetX();
  float y = lhs.GetY() - rhs.GetY();
  float z = lhs.GetZ() - rhs.GetZ();
  return CVector3f(x, y, z);
}

inline CVector3f operator+(const CVector3f& lhs, const CVector3f& rhs) {
  float x = lhs.GetX() + rhs.GetX();
  float y = lhs.GetY() + rhs.GetY();
  float z = lhs.GetZ() + rhs.GetZ();
  return CVector3f(x, y, z);
}

#if RSTL_KYOTO_VECTOR3F_ELEMENTWISE_MULTIPLY
inline CVector3f operator*(const CVector3f& lhs, const CVector3f& rhs) {
#if RSTL_PRIME1
  CVector3f ret(lhs);
  ret.mX *= rhs.mX;
  ret.mY *= rhs.mY;
  ret.mZ *= rhs.mZ;
  return ret;
#else
  return CVector3f(lhs.GetX() * rhs.GetX(), lhs.GetY() * rhs.GetY(), lhs.GetZ() * rhs.GetZ());
#endif
}
#endif

inline CVector3f operator*(const CVector3f& vec, RSTL_KYOTO_SCALAR_PARAM_CONST float f) {
  float x = vec.GetX() * f;
  float y = vec.GetY() * f;
  float z = vec.GetZ() * f;
  return CVector3f(x, y, z);
}

inline CVector3f operator*(RSTL_KYOTO_SCALAR_PARAM_CONST float f, const CVector3f& vec) {
  float x = f * vec.GetX();
  float y = f * vec.GetY();
  float z = f * vec.GetZ();
  return CVector3f(x, y, z);
}

inline CVector3f operator/(const CVector3f& vec, const float f) {
  float n = (1.f / f);
  float x = vec.GetX() * n;
  float y = vec.GetY() * n;
  float z = vec.GetZ() * n;
  return CVector3f(x, y, z);
}

inline CVector3f operator-(const CVector3f& vec) {
  return CVector3f(-vec.GetX(), -vec.GetY(), -vec.GetZ());
}

#include "Kyoto/Math/CUnitVector3f.hpp"

#endif // _CVECTOR3F
