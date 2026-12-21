#include "rstl/RstlVersions.h"
#include "Kyoto/Math/CQuaternion.hpp"

#include "Kyoto/Basics/CCast.hpp"

#include "Kyoto/Math/CRelAngle.hpp"
#include "Kyoto/Math/CUnitVector3f.hpp"
#include "Kyoto/Math/CloseEnough.hpp"
#include "Kyoto/Streams/CInputStream.hpp"

#include "rstl/math.hpp"

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
const CQuaternion CQuaternion::sNoRotation = CQuaternion(1.f, 0.f, 0.f, 0.f);
static const CUnitVector3f XAxis(CVector3f(1.f, 0.f, 0.f), CUnitVector3f::kN_No);
static const CUnitVector3f YAxis(CVector3f(0.f, 1.f, 0.f), CUnitVector3f::kN_No);
static const CUnitVector3f ZAxis(CVector3f(0.f, 0.f, 1.f), CUnitVector3f::kN_No);
#else
const CQuaternion CQuaternion::sNoRotation = CQuaternion(1.f, CVector3f(0.f, 0.f, 0.f));
static const CUnitVector3f& XAxis = CUnitVector3f::Right();
static const CUnitVector3f& YAxis = CUnitVector3f::Forward();
static const CUnitVector3f& ZAxis = CUnitVector3f::Up();
#endif

CQuaternion::CQuaternion(CInputStream& in) : w(in.ReadFloat()), imaginary(in) {}

CQuaternion CQuaternion::FromMatrixRows(const CVector3f& row0, const CVector3f& row1,
                                        const CVector3f& row2) {
  const float trace = 1.f + row0.GetX() + row1.GetY() + row2.GetZ();
  if (trace > 1.f) {
    const float qw = CMath::SqrtF(trace) / 2.f;
    const float scale = 0.25f / qw;
    const float qx = scale * (row2.GetY() - row1.GetZ());
    const float qy = scale * (row0.GetZ() - row2.GetX());
    const float qz = scale * (row1.GetX() - row0.GetY());
    return CQuaternion(qw, qx, qy, qz);
  }

  int axis;
  if (row1.GetY() > row0.GetX()) {
    axis = row2.GetZ() > row1.GetY() ? 2 : 1;
  } else {
    axis = row2.GetZ() > row0.GetX() ? 2 : 0;
  }

  if (axis == 0) {
    const float size = 2.f * CMath::SqrtF(row0.GetX() - row1.GetY() - row2.GetZ() + 1.f);
    const float scale = 1.f / size;
#if !RSTL_PRIME1
    const float qw = scale * (row2.GetY() - row1.GetZ());
#endif

    const float qx = size / 4.f;
    const float qy = scale * (row0.GetY() + row1.GetX());
    const float qz = scale * (row0.GetZ() + row2.GetX());
#if RSTL_PRIME1
    const float qw = scale * (row2.GetY() - row1.GetZ());
#endif

    return CQuaternion(qw, qx, qy, qz);
  } else if (axis == 1) {
    const float size = 2.f * CMath::SqrtF(row1.GetY() - row2.GetZ() - row0.GetX() + 1.f);
    const float scale = 1.f / size;
#if !RSTL_PRIME1
    const float qw = scale * (row0.GetZ() - row2.GetX());
#endif

    const float qy = size / 4.f;
    const float qz = scale * (row1.GetZ() + row2.GetY());
    const float qx = scale * (row1.GetX() + row0.GetY());
#if RSTL_PRIME1
    const float qw = scale * (row0.GetZ() - row2.GetX());
#endif

    return CQuaternion(qw, qx, qy, qz);
  } else {
    const float size = 2.f * CMath::SqrtF(row2.GetZ() - row0.GetX() - row1.GetY() + 1.f);
    const float scale = 1.f / size;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    const float qz = size / 4.f;
#else
    const float qw = scale * (row1.GetX() - row0.GetY());
#endif

    const float qx = scale * (row2.GetX() + row0.GetZ());
    const float qy = scale * (row2.GetY() + row1.GetZ());
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    const float qw = scale * (row1.GetX() - row0.GetY());
#else
    const float qz = size / 4.f;
#endif

    return CQuaternion(qw, qx, qy, qz);
  }
}

#if !RSTL_PRIME1
CQuaternion CQuaternion::FromMatrixColumns(const CVector3f& col0, const CVector3f& col1,
                                           const CVector3f& col2) {
  const float trace = 1.f + col0.GetX() + col1.GetY() + col2.GetZ();
  if (trace > 1.f) {
    const float qw = CMath::SqrtF(trace) / 2.f;
    const float scale = 0.25f / qw;
    const float qx = scale * (col1.GetZ() - col2.GetY());
    const float qy = scale * (col2.GetX() - col0.GetZ());
    const float qz = scale * (col0.GetY() - col1.GetX());
    return CQuaternion(qw, qx, qy, qz);
  }

  int axis;
  if (col1.GetY() > col0.GetX()) {
    axis = col2.GetZ() > col1.GetY() ? 2 : 1;
  } else {
    axis = col2.GetZ() > col0.GetX() ? 2 : 0;
  }

  if (axis == 0) {
    const float size = 2.f * CMath::SqrtF(col0.GetX() - col1.GetY() - col2.GetZ() + 1.f);
    const float scale = 1.f / size;
    const float qw = scale * (col1.GetZ() - col2.GetY());
    const float qx = size / 4.f;
    const float qy = scale * (col1.GetX() + col0.GetY());
    const float qz = scale * (col2.GetX() + col0.GetZ());
    return CQuaternion(qw, qx, qy, qz);
  } else if (axis == 1) {
    const float size = 2.f * CMath::SqrtF(col1.GetY() - col2.GetZ() - col0.GetX() + 1.f);
    const float scale = 1.f / size;
    const float qw = scale * (col2.GetX() - col0.GetZ());
    const float qy = size / 4.f;
    const float qz = scale * (col2.GetY() + col1.GetZ());
    const float qx = scale * (col0.GetY() + col1.GetX());
    return CQuaternion(qw, qx, qy, qz);
  } else {
    const float size = 2.f * CMath::SqrtF(col2.GetZ() - col0.GetX() - col1.GetY() + 1.f);
    const float scale = 1.f / size;
    const float qw = scale * (col0.GetY() - col1.GetX());
    const float qx = scale * (col0.GetZ() + col2.GetX());
    const float qy = scale * (col1.GetZ() + col2.GetY());
    const float qz = size / 4.f;
    return CQuaternion(qw, qx, qy, qz);
  }
}
#endif

CQuaternion CQuaternion::FromMatrix(const CMatrix3f& matrix) {
  const CQuaternion result =
      FromMatrixRows(matrix.GetRow(kDX), matrix.GetRow(kDY), matrix.GetRow(kDZ));
  return result;
}

CQuaternion CQuaternion::FromMatrix(const CTransform4f& matrix) {
  const CQuaternion result =
      FromMatrixRows(matrix.GetRow(kDX), matrix.GetRow(kDY), matrix.GetRow(kDZ));
  return result;
}

CMatrix3f CQuaternion::BuildTransform() const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  float two = 2.f;
  const float x2 = two * AxisX();
  const float y2 = two * AxisY();
  const float z2 = two * AxisZ();
#else
  const float x2 = 2.f * AxisX();
  const float y2 = 2.f * AxisY();
  const float z2 = 2.f * AxisZ();
#endif

  const float wx = w * x2;
  const float wy = w * y2;
  const float wz = w * z2;
  const float xy = x2 * AxisY();
  const float xz = x2 * AxisZ();
#if !RSTL_PRIME1
  const float yz = y2 * AxisZ();
#endif

  const float xx = x2 * AxisX();
  const float yy = y2 * AxisY();
#if RSTL_PRIME1
  const float yz = y2 * AxisZ();
#endif

  const float zz = z2 * AxisZ();
  return CMatrix3f(1.f - yy - zz, xy - wz, xz + wy, xy + wz, 1.f - xx - zz, yz - wx, xz - wy,
                   yz + wx, 1.f - xx - yy);
}

CTransform4f CQuaternion::BuildTransform4f() const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  float two = 2.f;
  const float x2 = two * AxisX();
  const float y2 = two * AxisY();
  const float z2 = two * AxisZ();
#else
  const float x2 = 2.f * AxisX();
  const float y2 = 2.f * AxisY();
  const float z2 = 2.f * AxisZ();
#endif

  const float wx = w * x2;
  const float wy = w * y2;
  const float wz = w * z2;
  const float xy = x2 * AxisY();
  const float xz = x2 * AxisZ();
#if !RSTL_PRIME1
  const float yz = y2 * AxisZ();
#endif

  const float xx = x2 * AxisX();
  const float yy = y2 * AxisY();
#if RSTL_PRIME1
  const float yz = y2 * AxisZ();
#endif

  const float zz = z2 * AxisZ();
  return CTransform4f(1.f - yy - zz, xy - wz, xz + wy, 0.f, xy + wz, 1.f - xx - zz, yz - wx, 0.f,
                      xz - wy, yz + wx, 1.f - xx - yy, 0.f);
}

CTransform4f CQuaternion::BuildTransform4f(const CVector3f& translation) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  float two = 2.f;
  const float x2 = two * AxisX();
  const float y2 = two * AxisY();
  const float z2 = two * AxisZ();
#else
  const float x2 = 2.f * AxisX();
  const float y2 = 2.f * AxisY();
  const float z2 = 2.f * AxisZ();
#endif

  const float wx = w * x2;
  const float wy = w * y2;
  const float wz = w * z2;
  const float xy = x2 * AxisY();
  const float xz = x2 * AxisZ();
#if !RSTL_PRIME1
  const float yz = y2 * AxisZ();
#endif

  const float xx = x2 * AxisX();
  const float yy = y2 * AxisY();
#if RSTL_PRIME1
  const float yz = y2 * AxisZ();
#endif

  const float zz = z2 * AxisZ();
  return CTransform4f(1.f - yy - zz, xy - wz, xz + wy, translation.GetX(), xy + wz, 1.f - xx - zz,
                      yz - wx, translation.GetY(), xz - wy, yz + wx, 1.f - xx - yy,
                      translation.GetZ());
}

CQuaternion CQuaternion::Slerp(const CQuaternion& a, const CQuaternion& b, float t) {
  const float product = Dot(a, b);
  const float dot = product > 1.f ? 1.f : product < -1.f ? -1.f : product;
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1 || RSTL_VERSION >= RSTL_R3IJ
  const double angle = acosf(dot);
#else
  const double angle = acos(dot);
#endif

  const double sineAngle = sin(angle);
  if (sineAngle == 0.0 && dot > 0.f) {
    return a;
  }

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1 && RSTL_VERSION >= RSTL_R3IJ
  const float aScale = CCast::ToReal32(sin(angle * (1.f - t)));
  const float bScale = CCast::ToReal32(sin(angle * t));
  const double scale = 1.0 / sineAngle;
  const float vectorScale = scale;
  return CQuaternion(CCast::ToReal32(scale * (aScale * a.GetScalar() + bScale * b.GetScalar())),
                     vectorScale * (aScale * a.GetVector() + bScale * b.GetVector()));
#else
  const float aScale = sin(angle * (1.f - t));
  const float bScale = sin(angle * t);
  const double scale = 1.0 / sineAngle;
  const float vectorScale = scale;
  return CQuaternion(scale * (aScale * a.w + bScale * b.w),
                     vectorScale * (aScale * a.imaginary + bScale * b.imaginary));
#endif
}

CQuaternion CQuaternion::ShortestRotationArc(const CVector3f& from, const CVector3f& to) {
  CVector3f fromUnit = from;
  CVector3f toUnit = to;
  if (fromUnit.IsNonZero()) {
    fromUnit.Normalize();
  }
  if (toUnit.IsNonZero()) {
    toUnit.Normalize();
  }
  const CVector3f cross = CVector3f::Cross(fromUnit, toUnit);
  if (cross.MagSquared() < (RSTL_KYOTO_VECTOR3F_CORRUPTION ? 0.000001f : 0.001f)) {
    if (CVector3f::Dot(fromUnit, toUnit) > 0.f) {
      return NoRotation();
    }
    const bool normalizable = RSTL_KYOTO_CAN_BE_NORMALIZED(cross);
    if (normalizable) {
      return CQuaternion(0.f, cross.AsNormalized());
    }
    return NoRotation();
  }

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1 && RSTL_VERSION >= RSTL_R3IJ
  const float size =
      CMath::SqrtF((1.f + CMath::FastLimit(CVector3f::Dot(fromUnit, toUnit), 1.f)) * 2.f);
  const CVector3f scaled = (1.f / size) * cross;
  const CQuaternion result = CQuaternion(0.5f * size, scaled);
  return result;
#else
  const float size =
      CMath::SqrtF((1.f + CMath::Clamp(-1.f, CVector3f::Dot(fromUnit, toUnit), 1.f)) * 2.f);
  return CQuaternion(0.5f * size, (1.f / size) * cross);
#endif
}

static inline float normalize_angle(float value) {
  static float skHalf = CRelAngle::FromDegrees(180.f).AsRadians();
  float angle = value;
  if (angle > skHalf) {
    angle -= 2.f * skHalf;
  } else if (angle < -skHalf) {
    angle += 2.f * skHalf;
  }
  return angle;
}

CQuaternion CQuaternion::LookAt(const CUnitVector3f& source, const CUnitVector3f& dest,
                                const CRelAngle& maxAngle) {
  CVector3f destNoZ = dest;
  CVector3f sourceNoZ = source;
  const float maxRadians = maxAngle.AsRadians();
  destNoZ.SetZ(0.f);
  sourceNoZ.SetZ(0.f);
  CQuaternion yaw = NoRotation();
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
#if RSTL_VERSION >= RSTL_R3IJ
  CVector3f horizontal(1.f, 0.f, 0.f);
  const float sourceMag = CVector3f::Dot(sourceNoZ, sourceNoZ);
  const float destMag = CVector3f::Dot(destNoZ, destNoZ);
#else
  const float sourceMag = sourceNoZ.MagSquared();
  const float destMag = destNoZ.MagSquared();
  CVector3f horizontal(1.f, 0.f, 0.f);
#endif
#else
  CVector3f horizontal(1.f, 0.f, 0.f);
  const float sourceMag = sourceNoZ.MagSquared();
  const float destMag = destNoZ.MagSquared();
#endif

  if (sourceMag > 0.0001f && destMag > 0.0001f) {
    sourceNoZ.Normalize();
    destNoZ.Normalize();
    const float sourceAngle = atan2f(sourceNoZ.GetX(), sourceNoZ.GetY());
    const float destAngle = atan2f(destNoZ.GetX(), destNoZ.GetY());
    float angle = normalize_angle(destAngle - sourceAngle);
    angle = rstl::min_val(angle, maxRadians);
    angle = rstl::max_val(angle, -maxRadians);
    yaw = ZRotation(CRelAngle::FromRadians(-angle));
    horizontal = (yaw * ScalarVector(0.f, sourceNoZ) * yaw.BuildInverted()).GetVector();
  } else if (sourceMag > 0.0001f) {
    horizontal = sourceNoZ.AsNormalized();
  } else if (destMag > 0.0001f) {
    horizontal = destNoZ.AsNormalized();
  } else {
    return NoRotation();
  }

  const CVector3f axis = CVector3f::Cross(horizontal, CVector3f(0.f, 0.f, 1.f));
  float angle = normalize_angle(acosf(dest.GetZ()) - acosf(source.GetZ()));
  angle = rstl::min_val(angle, maxRadians);
  angle = rstl::max_val(angle, -maxRadians);
  const CQuaternion pitch =
      AxisAngle(CUnitVector3f(axis, CUnitVector3f::kN_No), CRelAngle::FromRadians(-angle));
  return pitch * yaw;
}

#if RSTL_KYOTO_QUATERNION_VALID_DOUBLE
bool CQuaternion::IsValidQuaternion(float epsilon) const {
  if (!CMath::IsFinite(GetScalar()) || !CMath::IsFinite(AxisX()) || !CMath::IsFinite(AxisY()) ||
      !CMath::IsFinite(AxisZ())) {
    return false;
  }
  const double scalarSquared = double(GetScalar()) * GetScalar();
  const double xSquared = double(AxisX()) * AxisX();
  const double ySquared = double(AxisY()) * AxisY();
  const double zSquared = double(AxisZ()) * AxisZ();
  return CMath::IsEpsilon(scalarSquared + (xSquared + ySquared + zSquared), 1.f, epsilon);
}
#endif

CQuaternion CQuaternion::SlerpLocal(const CQuaternion& from, const CQuaternion& to, float t) {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  return to.LocalTo(from) ? Slerp(from, to, t) : Slerp(from, to.BuildEquivalent(), t);
#else
  return Dot(from, to) >= 0.f ? Slerp(from, to, t) : Slerp(from, to.BuildEquivalent(), t);
#endif
}

CRelAngle CQuaternion::AngleFrom(const CQuaternion& other) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1 && RSTL_VERSION >= RSTL_R3IJ
  const CRelAngle angle =
      CRelAngle::ArcCosine(rstl::min_val(rstl::max_val(Dot(*this, other), -1.f), 1.f));
  return angle;
#else
  return CRelAngle::FromRadians(
      CMath::ArcCosineR(rstl::min_val(rstl::max_val(Dot(*this, other), -1.f), 1.f)));
#endif
}

#if RSTL_PRIME1
CQuaternion CQuaternion::BuildEquivalent() const {
#if RSTL_VERSION >= RSTL_R3IJ
  const double angle = 2.f * acosf(rstl::max_val(rstl::min_val(GetScalar(), 1.f), -1.f));
#else
  const double angle = 2.0 * acos(rstl::max_val(rstl::min_val(GetScalar(), 1.f), -1.f));
#endif
  const double equivalentAngle = angle + 2.0 * M_PI;
  if (close_enough(angle, 0.0, 1.e-7)) {
    return CQuaternion(-1.f, CVector3f::Zero());
  }
  const CUnitVector3f axis(imaginary);
  return AxisAngle(axis, CRelAngle::FromRadians(equivalentAngle));
}
#endif

CQuaternion CQuaternion::BuildNormalized() const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  const float scale = CMath::InvSqrtF(w * w + CVector3f::Dot(imaginary, imaginary));
  return CQuaternion(scale * GetScalar(), scale * GetVector());
#else
  const float scale = CMath::InvSqrtF(w * w + imaginary.MagSquared());
  return CQuaternion(scale * w, scale * imaginary);
#endif
}

CQuaternion CQuaternion::AxisAngle(const CUnitVector3f& axis, const CRelAngle& angle) {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
#if RSTL_VERSION >= RSTL_R3IJ
  float w = cos(angle.AsRadians() / 2.f);
#else
  double w = cos(angle.AsRadians() / 2.f);
#endif
  CVector3f vec = axis * sine(angle / 2.f);
  return CQuaternion(w, vec);
#else
  const float w = cos(angle.AsRadians() / 2.f);
  return CQuaternion(w, sine(angle / 2.f) * axis);
#endif
}

#if RSTL_PRIME1
bool CQuaternion::IsValidQuaternion(float epsilon) const {
  const float error = GetVector().MagSquared() + GetScalar() * GetScalar() - 1.f;
  return (error >= 0.f ? error : -error) < epsilon;
}
#endif

CVector3f CQuaternion::Transform(const CVector3f& vector) const {
  const float scalar = -CVector3f::Dot(imaginary, vector);
  const CVector3f rotated(w * vector.GetX() + AxisY() * vector.GetZ() - vector.GetY() * AxisZ(),
                          w * vector.GetY() + AxisZ() * vector.GetX() - vector.GetZ() * AxisX(),
                          w * vector.GetZ() + AxisX() * vector.GetY() - vector.GetX() * AxisY());
  return CVector3f(
      w * rotated.GetX() - scalar * AxisX() - rotated.GetY() * AxisZ() + AxisY() * rotated.GetZ(),
      w * rotated.GetY() - scalar * AxisY() - rotated.GetZ() * AxisX() + AxisZ() * rotated.GetX(),
      w * rotated.GetZ() - scalar * AxisZ() - rotated.GetX() * AxisY() + AxisX() * rotated.GetY());
}

CQuaternion CQuaternion::operator*(const CQuaternion& rhs) const {
  const CVector3f& leftVector = GetVector();
  const CVector3f& rightVector = rhs.GetVector();
  const float leftScalar = GetScalar();
  const float rightScalar = rhs.GetScalar();
  const float scalar = leftScalar * rightScalar - CVector3f::Dot(leftVector, rightVector);

  return CQuaternion(scalar, leftScalar * rightVector + rightScalar * leftVector +
                                 CVector3f::Cross(leftVector, rightVector));
}

CQuaternion CQuaternion::XRotation(const CRelAngle& angle) { return AxisAngle(XAxis, angle); }

CQuaternion CQuaternion::YRotation(const CRelAngle& angle) { return AxisAngle(YAxis, angle); }

CQuaternion CQuaternion::ZRotation(const CRelAngle& angle) { return AxisAngle(ZAxis, angle); }

CQuaternion CQuaternion::ShortestRotationArcClamped(const CVector3f& from, const CVector3f& to,
                                                    const CRelAngle& angle) {
  const CQuaternion arc = ShortestRotationArc(from, to);
  const float radians = angle.AsRadians();
  if (radians >= 2.f * acosf(arc.GetScalar())) {
    return arc;
  }
  return AxisAngle(CUnitVector3f(arc.GetVector()), angle);
}

#if !RSTL_PRIME1
CQuaternion CQuaternion::Lerp(const CQuaternion& from, const CQuaternion& to, float t) {
  return CQuaternion(from.GetScalar() * (1.f - t) + to.GetScalar() * t,
                     CVector3f::Lerp(from.GetVector(), to.GetVector(), t)).BuildNormalized();
}

CQuaternion CQuaternion::LerpLocal(const CQuaternion& from, const CQuaternion& to, float t) {
  return Lerp(from, MadeLocalToFirst(from, to), t);
}
#endif
