#ifndef _CTIMESCALEFUNCTIONS
#define _CTIMESCALEFUNCTIONS

#include "rstl/static_assert.hpp"
#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/ownership_transfer.hpp"

enum EVaryingAnimationTimeScaleType { kVATST_Constant, kVATST_Linear };

class IVaryingAnimationTimeScale {
public:
#if NONMATCHING
  virtual ~IVaryingAnimationTimeScale() {}
#endif
  virtual EVaryingAnimationTimeScaleType GetType() const = 0;
  virtual float VTimeScaleIntegral(const float& lowerLimit, const float& upperLimit) const = 0;
  virtual float VFindUpperLimit(const float& lowerLimit, const float& root) const = 0;
  virtual rstl::ownership_transfer< IVaryingAnimationTimeScale > VClone() const = 0;
  virtual rstl::ownership_transfer< IVaryingAnimationTimeScale >
  VGetFunctionMirrored(const float& value) const = 0;

  rstl::ownership_transfer< IVaryingAnimationTimeScale > Clone() const { return VClone(); }
  CCharAnimTime TimeScaleIntegral(const CCharAnimTime& lower, const CCharAnimTime& upper) const {
    return CCharAnimTime(VTimeScaleIntegral(lower.GetSeconds(), upper.GetSeconds()));
  }
  CCharAnimTime FindUpperLimit(const CCharAnimTime& lower, const CCharAnimTime& root) const {
    return CCharAnimTime(VFindUpperLimit(lower.GetSeconds(), root.GetSeconds()));
  }
};
DECLARE_FULL_SIZE_FOR(IVaryingAnimationTimeScale, 0x4)
CHECK_SIZEOF(IVaryingAnimationTimeScale, IVaryingAnimationTimeScale_FULL_SIZE)

class CConstantAnimationTimeScale : public IVaryingAnimationTimeScale {
public:
  explicit CConstantAnimationTimeScale(float scale) : mScale(scale) {}

  EVaryingAnimationTimeScaleType GetType() const override { return kVATST_Constant; }
  float VTimeScaleIntegral(const float& lowerLimit, const float& upperLimit) const override;
  float VFindUpperLimit(const float& lowerLimit, const float& root) const override;
  rstl::ownership_transfer< IVaryingAnimationTimeScale > VClone() const override;
  rstl::ownership_transfer< IVaryingAnimationTimeScale >
  VGetFunctionMirrored(const float& value) const override;


private:
  float mScale;
};
CHECK_CHILD_SIZEOF(CConstantAnimationTimeScale, IVaryingAnimationTimeScale, 0x4)

class CLinearAnimationTimeScale : public IVaryingAnimationTimeScale {
public:
  EVaryingAnimationTimeScaleType GetType() const override { return kVATST_Linear; }
  float VTimeScaleIntegral(const float& lowerLimit, const float& upperLimit) const override;
  float VFindUpperLimit(const float& lowerLimit, const float& root) const override;
  rstl::ownership_transfer< IVaryingAnimationTimeScale > VClone() const override;
  rstl::ownership_transfer< IVaryingAnimationTimeScale >
  VGetFunctionMirrored(const float& value) const override;

CLinearAnimationTimeScale(const CCharAnimTime& t1, float y1, const CCharAnimTime& t2, float y2)
#if RSTL_VERSION >= RSTL_GM8P_00 && RSTL_VERSION < RSTL_R32J
: mDesc(y1, y2, (t2 - t1).GetSeconds(), t1.GetSeconds(), (t2 - t1).GetSeconds(), t1.GetSeconds(),
        t2.GetSeconds()){}
#else
  : mDesc((y2 - y1) / (t2 - t1).GetSeconds(),
          y1 - (y2 - y1) / (t2 - t1).GetSeconds() * t1.GetSeconds(), t1.GetSeconds(),
          t2.GetSeconds()) {}
#endif

private : class CFunctionDescription {
  public:
#if RSTL_VERSION >= RSTL_GM8P_00
    static float Intercept(float y, float slope, float x) { return y - slope * x; }

    CFunctionDescription(float y1, float y2, float slopeRun, float x, float interceptRun, float t1,
                         float t2)
    : mSlope((y2 - y1) / slopeRun)
    , mYIntercept(Intercept(y1, (y2 - y1) / interceptRun, x))
    , mT1(t1)
    , mT2(t2) {}
#endif
    CFunctionDescription(float slope, const float& yIntercept, const float& t1, const float& t2)
    : mSlope(slope), mYIntercept(yIntercept), mT1(t1), mT2(t2) {}

    CFunctionDescription FunctionMirroredAround(const float& value) const {
#if RSTL_VERSION >= RSTL_GM8P_00
      RSTL_ECHOES_CONST float twiceValue = 2.f * value;
      return CFunctionDescription(-mSlope, mYIntercept - mSlope * twiceValue, twiceValue - mT2,
                                  twiceValue - mT1);
#else
      CFunctionDescription result(*this);
      float twiceValue = 2.f * value;
      result.mSlope = -mSlope;
      result.mYIntercept = mYIntercept - mSlope * twiceValue;
      result.mT1 = twiceValue - mT2;
      result.mT2 = twiceValue - mT1;
      return result;
#endif
    }

    RSTL_KYOTO_TIMESCALE_CONST float mSlope;
    RSTL_KYOTO_TIMESCALE_CONST float mYIntercept;
    RSTL_KYOTO_TIMESCALE_CONST float mT1;
    RSTL_KYOTO_TIMESCALE_CONST float mT2;
  };

  static float FindUpperLimitFromRoot(const CFunctionDescription& desc, const float& lowerLimit,
                                      const float& root);
  static float TimeScaleIntegralWithSortedLimits(const CFunctionDescription& desc,
                                                 const float& lowerLimit, const float& upperLimit);
  static float GetScale(const CFunctionDescription& desc, const float& time) {
    return desc.mSlope * time + desc.mYIntercept;
  }
  CFunctionDescription mDesc;
};
CHECK_CHILD_SIZEOF(CLinearAnimationTimeScale, IVaryingAnimationTimeScale, 0x10)

#endif // _CTIMESCALEFUNCTIONS
