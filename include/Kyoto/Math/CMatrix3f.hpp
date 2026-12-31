#ifndef _CMATRIX3F
#define _CMATRIX3F
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "Kyoto/Math/CTransform4f.hpp"
#include "Kyoto/Math/CVector3f.hpp"

class CInputStream;

class CMatrix3f {
#if RSTL_RETAIL_CORRUPTION
  static const float skIdentity[3][3];
#else
  static const CMatrix3f sIdentity;
#endif

public:
  CMatrix3f(const float _m00, const float _m01, const float _m02, const float _m10,
            const float _m11, const float _m12, const float _m20, const float _m21,
            const float _m22)
  : m00(_m00)
  , m01(_m01)
  , m02(_m02)
  , m10(_m10)
  , m11(_m11)
  , m12(_m12)
  , m20(_m20)
  , m21(_m21)
  , m22(_m22) {}
  CMatrix3f(const CVector3f& _m0, const CVector3f& _m1, const CVector3f& _m2);
  CMatrix3f(const CMatrix3f& other, float scale);

  CMatrix3f(const CMatrix3f& left, float leftScale, const CMatrix3f& right, float rightScale);
  CMatrix3f(CInputStream& in);
  CMatrix3f(const CMatrix3f&);
  //  fake but useful for CEulerAngles?
  CMatrix3f(const CTransform4f& xf); /*
   : m0(xf.GetRow(kDX))
   , m1(xf.GetRow(kDY))
   , m2(xf.GetRow(kDZ)) {}*/

  static CMatrix3f FromColumns(const CVector3f& col0, const CVector3f& col1, const CVector3f& col2);
  static CMatrix3f RotateX(const CRelAngle& angle);

  static CMatrix3f RotateY(const CRelAngle& angle);
  static CMatrix3f RotateZ(const CRelAngle& angle);
  const CMatrix3f& operator=(const CMatrix3f& other);
  const CVector3f operator*(const CVector3f&) const;
  const CMatrix3f operator*(const CMatrix3f&) const;

  static const CMatrix3f& Identity() {
#if RSTL_RETAIL_CORRUPTION
    return *reinterpret_cast< const CMatrix3f* >(skIdentity);
#else
    return sIdentity;
#endif
  }

  CMatrix3f Orthonormalized() const;
  float Determinant() const;
  CMatrix3f Inverse() const {
    const float detScale = 1.f / Determinant();
    return CMatrix3f((m11 * m22 - m12 * m21) * detScale, (-(m01 * m22 - m02 * m21)) * detScale,
                     (m01 * m12 - m02 * m11) * detScale, (-(m10 * m22 - m12 * m20)) * detScale,
                     (m00 * m22 - m02 * m20) * detScale, (-(m00 * m12 - m02 * m10)) * detScale,
                     (m10 * m21 - m11 * m20) * detScale, (-(m00 * m21 - m01 * m20)) * detScale,
                     (m00 * m11 - m01 * m10) * detScale);
  }

  CMatrix3f GetTranspose() const { return CMatrix3f(m00, m10, m20, m01, m11, m21, m02, m12, m22); }
  CVector3f TransposeMultiply(const CVector3f& vec) const;

  void AddScaledMatrix(const CMatrix3f& mat, float scale);

  // Guessed name
  inline CVector3f& GetRow(EDimX dim) { return *reinterpret_cast< CVector3f* >(&m00); }
  // Guessed name
  inline CVector3f& GetRow(EDimY dim) { return *reinterpret_cast< CVector3f* >(&m10); }
  // Guessed name
  inline CVector3f& GetRow(EDimZ dim) { return *reinterpret_cast< CVector3f* >(&m20); }

  // TODO: names/check
  inline const CVector3f& GetRow(EDimX dim) const {
    return *reinterpret_cast< const CVector3f* >(&m00);
  }
  inline const CVector3f& GetRow(EDimY dim) const {
    return *reinterpret_cast< const CVector3f* >(&m10);
  }
  inline const CVector3f& GetRow(EDimZ dim) const {
    return *reinterpret_cast< const CVector3f* >(&m20);
  }

  float Get00() const { return m00; }
  float Get01() const { return m01; }
  float Get02() const { return m02; }
  float Get10() const { return m10; }
  float Get11() const { return m11; }
  float Get12() const { return m12; }
  float Get20() const { return m20; }
  float Get21() const { return m21; }
  float Get22() const { return m22; }

  inline CVector3f GetColumn(EDimX dim) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
#if RSTL_VERSION >= RSTL_R3IJ
    float x, y, z;
    z = GetRow(kDZ)[dim];
    y = GetRow(kDY)[dim];
    x = GetRow(kDX)[dim];
#else
    float z = GetRow(kDZ)[dim];
    float y = GetRow(kDY)[dim];
    float x = GetRow(kDX)[dim];
#endif
    return CVector3f(x, y, z);
#else
    return CVector3f(GetRow(kDX)[dim], GetRow(kDY)[dim], GetRow(kDZ)[dim]);
#endif
  }

  inline CVector3f GetColumn(EDimY dim) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
#if RSTL_VERSION >= RSTL_R3IJ
    float x, y, z;
    z = GetRow(kDZ)[dim];
    y = GetRow(kDY)[dim];
    x = GetRow(kDX)[dim];
#else
    float z = GetRow(kDZ)[dim];
    float y = GetRow(kDY)[dim];
    float x = GetRow(kDX)[dim];
#endif
    return CVector3f(x, y, z);
#else
    return CVector3f(GetRow(kDX)[dim], GetRow(kDY)[dim], GetRow(kDZ)[dim]);
#endif
  }

  inline CVector3f GetColumn(EDimZ dim) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1 && RSTL_VERSION < RSTL_R3IJ
    float z = GetRow(kDZ)[dim];
    float y = GetRow(kDY)[dim];
    float x = GetRow(kDX)[dim];
    return CVector3f(x, y, z);
#else
    const unsigned char* column =
        reinterpret_cast< const unsigned char* >(this) + sizeof(float) * dim;
    return CVector3f(*reinterpret_cast< const float* >(column),
                     *reinterpret_cast< const float* >(column + sizeof(CVector3f)),
                     *reinterpret_cast< const float* >(column + 2 * sizeof(CVector3f)));
#endif
  }

  inline CVector3f GetColumn(int idx) const {
    const CVector3f& rowX = GetRow(kDX);
    const CVector3f& rowY = GetRow(kDY);
    const CVector3f& rowZ = GetRow(kDZ);
    switch (idx) {
    case 0:
      return CVector3f(rowX[kDX], rowY[kDX], rowZ[kDX]);
    case 1:
      return CVector3f(rowX[kDY], rowY[kDY], rowZ[kDY]);
    case 2:
      return CVector3f(rowX[kDZ], rowY[kDZ], rowZ[kDZ]);
    default:
      return CVector3f::Zero();
    }
  }

  static inline CMatrix3f Scale(float s) {
    return CMatrix3f(s, 0.f, 0.f, 0.f, s, 0.f, 0.f, 0.f, s);
  }

  static inline CMatrix3f Scale(float x, float y, float z) {
    return CMatrix3f(x, 0.f, 0.f, 0.f, y, 0.f, 0.f, 0.f, z);
  }

  static CMatrix3f FromTransform(const CTransform4f& xf);

private:
  float m00;
  float m01;
  float m02;
  float m10;
  float m11;
  float m12;
  float m20;
  float m21;
  float m22;
};
CHECK_SIZEOF(CMatrix3f, 0x24);

#if !RSTL_PRIME1
namespace rstl {
RSTL_DECLARE_TRIVIALLY_DESTRUCTIBLE(CMatrix3f)
RSTL_DECLARE_BITWISE_CONSTRUCTION(CMatrix3f)
} // namespace rstl
#endif

#endif // _CMATRIX3F
