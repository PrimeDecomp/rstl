#include "rstl/RstlVersions.h"
#include "float.h"

#include "Kyoto/Graphics/CLight.hpp"
#if RSTL_KYOTO_LIGHT_CORRUPTION
#include "Kyoto/Math/CVector4f.hpp"
#endif

#include "Kyoto/Math/CMath.hpp"
#include "rstl/math.hpp"

static const float gkEpsilon32 = FLT_EPSILON;

const CVector3f CLight::kDefaultPosition(0.f, 0.f, 0.f);
const CVector3f CLight::kDefaultDirection(0.f, -1.f, 0.f);

#if RSTL_KYOTO_LIGHT_CORRUPTION
// Guessed name.
static inline CColor ProcessColor(CColor color, bool enabled) {
  if (enabled) {
    return color;
  }
  return color.WithAlphaOf(uchar(0));
}
#endif

CLight::CLight(ELightType type, const CVector3f& position, const CVector3f& direction,
               const CColor& color, float cutoff)
: mPos(position)
, mDir(direction)
, mColor(color)
#if RSTL_KYOTO_LIGHT_CORRUPTION
, mProcessedColor(color.WithAlphaOf(uchar(0)))
#endif
, mType(type)
, mSpotCutoff(cutoff)
, mDistC(0.f)
, mDistL(1.f)
, mDistQ(0.f)
, mAngleC(0.f)
, mAngleL(1.f)
, mAngleQ(0.f)
, mPriority(0)
, mLightId(0)
, mCachedRadius(0.f)
, mCachedIntensity(0.f)
#if RSTL_KYOTO_LIGHT_CORRUPTION
, mColorProcessing(false)
#endif
, mIntensityDirty(true)
, mRadiusDirty(true) {}

CLight::CLight(const CVector3f& position, const CVector3f& direction, const CColor& color,
               float distC, float distL, float distQ, float angleC, float angleL, float angleQ)
: mPos(position)
, mDir(direction)
, mColor(color)
#if RSTL_KYOTO_LIGHT_CORRUPTION
, mProcessedColor(color.WithAlphaOf(uchar(0)))
#endif
, mType(kLT_Custom)
, mSpotCutoff(0.f)
, mDistC(distC)
, mDistL(distL)
, mDistQ(distQ)
, mAngleC(angleC)
, mAngleL(angleL)
, mAngleQ(angleQ)
, mPriority(0)
, mLightId(0)
, mCachedRadius(0.f)
, mCachedIntensity(0.f)
#if RSTL_KYOTO_LIGHT_CORRUPTION
, mColorProcessing(false)
#endif
, mIntensityDirty(true)
, mRadiusDirty(true) {}

CLight::CLight(ELightType type, const CVector3f& position, const CVector3f& direction,
               const CColor& color, float distC, float distL, float distQ, float angleC,
               float angleL, float angleQ)
: mPos(position)
, mDir(direction)
, mColor(color)
#if RSTL_KYOTO_LIGHT_CORRUPTION
, mProcessedColor(color.WithAlphaOf(uchar(0)))
#endif
, mType(type)
, mSpotCutoff(0.f)
, mDistC(distC)
, mDistL(distL)
, mDistQ(distQ)
, mAngleC(angleC)
, mAngleL(angleL)
, mAngleQ(angleQ)
, mPriority(0)
, mLightId(0)
, mCachedRadius(0.f)
, mCachedIntensity(0.f)
#if RSTL_KYOTO_LIGHT_CORRUPTION
, mColorProcessing(false)
#endif
, mIntensityDirty(true)
, mRadiusDirty(true) {}

CLight CLight::BuildLocalAmbient(const CVector3f& pos, const CColor& col) {
  return CLight(kLT_LocalAmbient, pos, kDefaultDirection, col, 180.f);
}

CLight CLight::BuildDirectional(const CVector3f& direction, const CColor& col) {
  return CLight(kLT_Directional, kDefaultPosition, direction, col, 180.f);
}

CLight CLight::BuildPoint(const CVector3f& pos, const CColor& color) {
  return CLight(kLT_Point, pos, kDefaultDirection, color, 180.f);
}

CLight CLight::BuildSpot(const CVector3f& pos, const CVector3f& dir, const CColor& color,
                         float cutoff) {
  return CLight(kLT_Spot, pos, dir, color, cutoff);
}

CLight CLight::BuildCustom(const CVector3f& pos, const CVector3f& dir, const CColor& color,
                           float distC, float distL, float distQ, float angleC, float angleL,
                           float angleQ) {
#if RSTL_PRIME1
  return CLight(pos, dir, color, distC, distL, distQ, angleC, angleL, angleQ);
#else
  return CLight(kLT_Custom, pos, dir, color, distC, distL, distQ, angleC, angleL, angleQ);
#endif
}

#if !RSTL_PRIME1 && !RSTL_KYOTO_LIGHT_CORRUPTION
CLight CLight::BuildHard(const CVector3f& pos, const CColor& color, float radius) {
  return CLight(kLT_Hard, pos, CVector3f::Up(), color, 0.0001f * radius, -0.0001f, 0.f, 1.f, 0.f,
                0.f);
}
#endif

void CLight::SetAttenuation(float constant, float linear, float quadratic) {
  mDistC = constant;
  mDistL = linear;
  mDistQ = quadratic;
  mRadiusDirty = true;
  mIntensityDirty = true;
}

void CLight::SetAngleAttenuation(float constant, float linear, float quadratic) {
  mAngleC = constant;
  mAngleL = linear;
  mAngleQ = quadratic;
  mRadiusDirty = true;
  mIntensityDirty = true;
}

void CLight::SetColor(const CColor& col) {
#if RSTL_KYOTO_LIGHT_CORRUPTION
  if (col == mColor) {
    return;
  }
  mColor = col;
  mProcessedColor = ProcessColor(col, mColorProcessing);
#else
  mColor = col;
#endif
  mRadiusDirty = true;
  mIntensityDirty = true;
}

void CLight::SetPosition(const CVector3f& position) { mPos = position; }

void CLight::SetDirection(const CVector3f& direction) { mDir = direction; }

#if RSTL_KYOTO_LIGHT_CORRUPTION
void CLight::SetColorProcessingMode(bool enable) {
  if (enable == mColorProcessing) {
    return;
  }
  mColorProcessing = enable;
  mProcessedColor = ProcessColor(mColor, mColorProcessing);
  mRadiusDirty = true;
  mIntensityDirty = true;
}
#endif

#if !RSTL_PRIME1
void CLight::SetSpotCutoff(float cutoff) {
  mSpotCutoff = cutoff;
  mRadiusDirty = true;
  mIntensityDirty = true;
}
#endif

float CLight::GetRadius() const {
  if (mRadiusDirty) {
    mCachedRadius = CalculateLightRadius();
    mRadiusDirty = false;
  }
  return mCachedRadius;
}

float CLight::CalculateLightRadius() const {
#if !RSTL_PRIME1 && !RSTL_KYOTO_LIGHT_CORRUPTION
  if (mType == kLT_Hard) {
    return -mDistC / mDistL;
  }
#endif

  if (mDistL < gkEpsilon32 && mDistQ < gkEpsilon32) {
#if RSTL_KYOTO_LIGHT_CORRUPTION
    return 1.0e18f;
#elif RSTL_KYOTO_REVOLUTION_SDK
    static const float maxRadius = 0.1f * CMath::SqrtF(FLT_MAX);
    return maxRadius;
#else
    return 3.0E36f;
#endif
  }

  float intensity = GetIntensity();
  float ret = 0.f;
  // Yes, retro really did do this. Retail GameCube Prime compares both constants at runtime.
  // With the by-value min_val, the compiler folds the comparison to 1/17.
  if (mDistQ > gkEpsilon32) {
#if RSTL_VERSION == RSTL_GM8EAB_00
    const float mulVal = 5.f * intensity / 255.f;
#else
    const float mulVal = rstl::min_val(1.f / 17.f, 0.2f);
#endif

    if (intensity > gkEpsilon32) {
      ret = CMath::SqrtF(intensity / (mulVal * mDistQ));
    }
  } else {
#if RSTL_VERSION == RSTL_GM8EAB_00
    const float mulVal = rstl::min_val(5.f * intensity / 255.f, 0.2f);
#else
    const float mulVal = rstl::min_val(1.f / 17.f, 0.2f);
#endif

    if (mDistL > gkEpsilon32) {
      ret = intensity / (mulVal * mDistL);
    }
  }

  return ret;
}

float CLight::GetIntensity() const {
  if (mIntensityDirty) {
    mIntensityDirty = false;
    float coef = 1.f;
    if (mType == kLT_Custom) {
      coef = mAngleC;
    }
#if RSTL_KYOTO_LIGHT_CORRUPTION
    mCachedIntensity =
        coef * (CCast::ToReal32(rstl::max_val(
                    rstl::max_val(mProcessedColor.GetRedu8(), mProcessedColor.GetGreenu8()),
                    rstl::max_val(mProcessedColor.GetBlueu8(), mProcessedColor.GetAlphau8()))) /
                255.f);
#else
    mCachedIntensity =
        coef * rstl::max_val(mColor.GetRed(), rstl::max_val(mColor.GetGreen(), mColor.GetBlue()));
#endif

  }
  return mCachedIntensity;
}

static CVector3f GetDefaultDirection() {
  CVector3f direction;
  direction[1] = -1.f;
  direction[0] = 0.f;
  direction[2] = 0.f;
  return direction;
}

#if RSTL_KYOTO_LIGHT_CORRUPTION
CVector4f CLight::GetNormalIndependentLightingAtPoint(const CVector3f& point) const {
  CVector4f floatCol(mProcessedColor.GetRed(), mProcessedColor.GetGreen(),
                     mProcessedColor.GetBlue(), mProcessedColor.GetAlpha());
#else
CVector3f CLight::GetNormalIndependentLightingAtPoint(const CVector3f& point) const {
  CVector3f floatCol(mColor.GetRed(), mColor.GetGreen(), mColor.GetBlue());
#endif
  if (mType == kLT_LocalAmbient)
    return floatCol;

  float dist = rstl::max_val((mPos - point).Magnitude(), gkEpsilon32);
  const float attenuation = dist * (mDistQ * dist) + (mDistL * dist + mDistC);
  return (1.f / attenuation) * floatCol;
}
