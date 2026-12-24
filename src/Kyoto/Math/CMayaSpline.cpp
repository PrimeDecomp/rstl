#include "rstl/RstlVersions.h"
#if RSTL_CORRUPTION
#define RSTL_INLINE_SWAP
#endif
#include "Kyoto/Math/CMayaSpline.hpp"

#include "Kyoto/Math/CMath.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
#include "Kyoto/TTokenSet.hpp"

#include "rstl/StringExtras.hpp"
#endif

#include "rstl/algorithm.hpp"
#include "rstl/functional.hpp"

#include "float.h"
#include "math.h"

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
#if RSTL_VERSION >= RSTL_R3IJ

CMayaSplineKnot::CMayaSplineKnot(float time, float amplitude, ETangentType inTangentType,
                               ETangentType outTangentType, const CAbsAngle& inAngle,
                               const CAbsAngle& outAngle)
: mTime(time)
, mAmplitude(amplitude)
, mInTangentType(inTangentType)
, mOutTangentType(outTangentType)
, mDirty(true)
, mCachedTangentA(CVector2f(0.f, 0.f))
, mCachedTangentB(CVector2f(0.f, 0.f)) {
  if (inTangentType == kTT_Fixed) {
    mCachedTangentA = CVector2f(3.f * cosf(inAngle.AsRadians()), 3.f * sinf(inAngle.AsRadians()));
  }
  if (outTangentType == kTT_Fixed) {
    mCachedTangentB = CVector2f(3.f * cosf(outAngle.AsRadians()), 3.f * sinf(outAngle.AsRadians()));
  }
}

void CMayaSplineKnot::GetTangents(const CMayaSplineKnot* previous, const CMayaSplineKnot* next,
                                CVector2f& tangentA, CVector2f& tangentB) const {
  if (mDirty) {
    CalculateTangents(previous, next);
  }
  tangentA = mCachedTangentA;
  tangentB = mCachedTangentB;
}

static void ValidateTangent(CVector2f& tangent) {
  if (tangent[0] < 0.f) {
    tangent[0] = 0.f;
  }
  const float magnitude = tangent.Magnitude();
  if (magnitude != 0.f) {
    tangent /= magnitude;
  }
  if (tangent[0] == 0.f && tangent[1] != 0.f) {
    tangent[0] = 0.0001f;
    tangent[1] = 5729578.f * tangent[0] * (tangent[1] < 0.f ? -1.f : 1.f);
  }
}

void CMayaSplineKnot::CalculateTangents(const CMayaSplineKnot* previous,
                                      const CMayaSplineKnot* next) const {
  mDirty = false;
  bool calculateSmooth = false;
  if (mInTangentType == kTT_Clamped && previous != nullptr) {
    const float previousDifference = fabsf(previous->GetAmplitude() - GetAmplitude());
    const float nextDifference = next != nullptr
                                     ? fabsf(next->GetAmplitude() - GetAmplitude())
                                     : previousDifference;
    if (nextDifference <= 0.05f || previousDifference <= 0.05f) {
      mInTangentType = kTT_Flat;
    }
  }

  switch (mInTangentType) {
  case kTT_Linear:
    if (previous == nullptr) {
      mCachedTangentA = CVector2f(1.f, 0.f);
    } else {
      mCachedTangentA = CVector2f(GetTime() - previous->GetTime(), GetAmplitude() - previous->GetAmplitude());
    }
    break;
  case kTT_Flat: {
    const float difference = previous != nullptr ? GetTime() - previous->GetTime()
                            : next != nullptr ? next->GetTime() - GetTime()
                                              : 0.f;
    mCachedTangentA = CVector2f(difference, 0.f);
    break;
  }
  case kTT_Step:
    mCachedTangentA = CVector2f(1.f, 0.f);
    break;
  case kTT_Clamped:
    mInTangentType = kTT_Smooth;
  case kTT_Smooth:
    calculateSmooth = true;
    break;
  }

  if (mOutTangentType == kTT_Clamped && next != nullptr) {
    const float nextDifference = fabsf(next->GetAmplitude() - GetAmplitude());
    const float previousDifference = previous != nullptr
                                     ? fabsf(previous->GetAmplitude() - GetAmplitude())
                                     : nextDifference;
    if (nextDifference <= 0.05f || previousDifference <= 0.05f) {
      mOutTangentType = kTT_Flat;
    }
  }

  switch (mOutTangentType) {
  case kTT_Linear:
    if (next == nullptr) {
      mCachedTangentB = CVector2f(1.f, 0.f);
    } else {
      mCachedTangentB = CVector2f(next->GetTime() - GetTime(), next->GetAmplitude() - GetAmplitude());
    }
    break;
  case kTT_Flat: {
    const float difference = next != nullptr ? next->GetTime() - GetTime()
                            : previous != nullptr ? GetTime() - previous->GetTime()
                                              : 0.f;
    mCachedTangentB = CVector2f(difference, 0.f);
    break;
  }
  case kTT_Step:
    mCachedTangentB = CVector2f(1.f, 0.f);
    break;
  case kTT_Clamped:
    mOutTangentType = kTT_Smooth;
  case kTT_Smooth:
    calculateSmooth = true;
    break;
  }

  if (calculateSmooth) {
    CVector2f tangentA(0.f, 0.f);
    CVector2f tangentB(0.f, 0.f);
    if (previous == nullptr && next != nullptr) {
      tangentA = tangentB = CVector2f(next->GetTime() - GetTime(),
                                     next->GetAmplitude() - GetAmplitude());
    } else if (previous != nullptr && next == nullptr) {
      tangentA = tangentB = CVector2f(GetTime() - previous->GetTime(),
                                     GetAmplitude() - previous->GetAmplitude());
    } else if (previous != nullptr && next != nullptr) {
      const float timeDifference = next->GetTime() - previous->GetTime();
      const float amplitudeDifference = next->GetAmplitude() - previous->GetAmplitude();
      float slope;
      if (timeDifference < 0.0001f) {
        slope = amplitudeDifference > 0.f ? 5729578.f : -5729578.f;
      } else {
        slope = amplitudeDifference / timeDifference;
      }
      float nextTime = next->GetTime() - GetTime();
      float previousTime = GetTime() - previous->GetTime();
      float nextAmplitude;
      float previousAmplitude;
      if (nextTime < 0.0001f) {
        nextAmplitude = slope;
        nextTime = 0.f;
      } else {
        nextAmplitude = nextTime * slope;
      }
      if (previousTime < 0.0001f) {
        previousAmplitude = slope;
        previousTime = 0.f;
      } else {
        previousAmplitude = previousTime * slope;
      }
      tangentB = CVector2f(previousTime, previousAmplitude);
      tangentA = CVector2f(nextTime, nextAmplitude);
    } else {
      tangentA = CVector2f(1.f, 0.f);
      tangentB = CVector2f(1.f, 0.f);
    }
    if (mInTangentType == kTT_Smooth) {
      mCachedTangentA = tangentA;
    }
    if (mOutTangentType == kTT_Smooth) {
      mCachedTangentB = tangentB;
    }
  }
  ValidateTangent(mCachedTangentA);
  ValidateTangent(mCachedTangentB);
}

CMayaSpline::CMayaSpline(const CMayaSpline& other)
: mPreInfinity(other.mPreInfinity)
, mPostInfinity(other.mPostInfinity)
, mKnots(other.mKnots)
, mClampMode(other.mClampMode)
, mMinAmplitude(other.mMinAmplitude)
, mMaxAmplitude(other.mMaxAmplitude)
, mCache(other.mCache) {}

void CMayaSpline::operator=(const CMayaSpline& other) {
#if NONMATCHING
  if (this == &other) {
    return;
  }
#endif
  this->~CMayaSpline();
  new (this) CMayaSpline(other);
}

CMayaSpline::CMayaSpline(const rstl::vector< CMayaSplineKnot >& knots, float minAmplitude,
                         float maxAmplitude, EClampMode clampMode, EInfinityType preInfinity,
                         EInfinityType postInfinity)
: mPreInfinity(preInfinity)
, mPostInfinity(postInfinity)
, mKnots(knots)
, mClampMode(clampMode)
, mMinAmplitude(minAmplitude)
, mMaxAmplitude(maxAmplitude) {
  rstl::sort(mKnots.begin(), mKnots.end(), rstl::less< CMayaSplineKnot >());
}

CMayaSpline::CMayaSpline()
: mPreInfinity(kIT_Constant)
, mPostInfinity(kIT_Constant)
, mClampMode(kCM_None)
, mMinAmplitude(-RSTL_KYOTO_FLT_MAX)
, mMaxAmplitude(RSTL_KYOTO_FLT_MAX) {}

float CMayaSpline::EvaluateHermite(float time) const {
  const float t = time - mCache.mMinTime;
  return mCache.mHermiteCoefficients[3] +
         t * (mCache.mHermiteCoefficients[2] +
              t * (mCache.mHermiteCoefficients[1] + t * mCache.mHermiteCoefficients[0]));
}

float CMayaSpline::EvaluateInfinities(float time, bool preInfinity) const {
  if (mKnots.empty()) {
    return 0.f;
  }
  const int last = mKnots.size() - 1;
  const float startTime = mKnots[0].GetTime();
  const float endTime = mKnots[last].GetTime();
  float duration = endTime - startTime;
  if (CMath::IsEpsilon(duration, 0.f, 1.e-5f)) {
    return mKnots[0].GetAmplitude();
  }

  double cycles;
  float fraction;
  if (time > endTime) {
    fraction = fabsf(static_cast< float >(modf((time - endTime) / duration, &cycles)));
  } else {
    fraction = fabsf(static_cast< float >(modf((time - startTime) / duration, &cycles)));
  }
  duration *= fraction;
  cycles = 1.f + fabsf(static_cast< float >(cycles));

  if (preInfinity) {
    if (mPreInfinity == kIT_Oscillate) {
      fraction = fmod(cycles, 2.0);
      if (!CMath::IsEpsilon(fraction, 0.f, 1.e-5f)) {
        duration = startTime + duration;
      } else {
        duration = endTime - duration;
      }
    } else if (mPreInfinity == kIT_Cycle || mPreInfinity == kIT_CycleRelative) {
      duration = endTime - duration;
    } else if (mPreInfinity == kIT_Linear) {
      time = startTime - time;
      CVector2f tangentA(0.f, 0.f);
      CVector2f tangentB(0.f, 0.f);
      mKnots[0].GetTangents(nullptr, &mKnots[1], tangentA, tangentB);
      float amplitude = mKnots[0].GetAmplitude();
      if (!CMath::IsEpsilon(tangentA.GetX(), 0.f, 1.e-5f)) {
        amplitude -= time * tangentA.GetY() / tangentA.GetX();
      }
      return amplitude;
    }
  } else {
    if (mPostInfinity == kIT_Oscillate) {
      fraction = fmod(cycles, 2.0);
      if (!CMath::IsEpsilon(fraction, 0.f, 1.e-5f)) {
        duration = endTime - duration;
      } else {
        duration = startTime + duration;
      }
    } else if (mPostInfinity == kIT_Cycle || mPostInfinity == kIT_CycleRelative) {
      duration = startTime + duration;
    } else if (mPostInfinity == kIT_Linear) {
      time = time - endTime;
      CVector2f tangentA(0.f, 0.f);
      CVector2f tangentB(0.f, 0.f);
      mKnots[last].GetTangents(last > 0 ? &mKnots[last - 1] : nullptr, nullptr,
                                tangentA, tangentB);
      float amplitude = mKnots[last].GetAmplitude();
      if (!CMath::IsEpsilon(tangentB.GetX(), 0.f, 1.e-5f)) {
        amplitude += time * tangentB.GetY() / tangentB.GetX();
      }
      return amplitude;
    }
  }

  float amplitude = EvaluateAt(duration);
  if (preInfinity && mPreInfinity == kIT_CycleRelative) {
    const float delta = mKnots[last].GetAmplitude() - mKnots[0].GetAmplitude();
    amplitude -= static_cast< float >(cycles) * delta;
  } else if (!preInfinity && mPostInfinity == kIT_CycleRelative) {
    const float delta = mKnots[last].GetAmplitude() - mKnots[0].GetAmplitude();
    amplitude += static_cast< float >(cycles) * delta;
  }
  return amplitude;
}

bool CMayaSpline::FindKnot(float time, int& knotIndex) const {
  knotIndex = 0;
  if (!mKnots.empty()) {
    int low = 0;
    int high = mKnots.size() - 1;
    do {
      const int middle = (low + high) >> 1;
      const float knotTime = mKnots[middle].GetTime();
      if (time < knotTime) {
        high = middle - 1;
      } else if (time > knotTime) {
        low = middle + 1;
      } else {
        knotIndex = middle;
        return true;
      }
    } while (low <= high);
    knotIndex = low;
  }
  return false;
}

float CMayaSpline::EvaluateAt(float time) const {
  const float amplitude = EvaluateAtUnclamped(time);
  switch (mClampMode) {
  case kCM_Clamp:
    return CMath::FastClamp(mMinAmplitude, amplitude, mMaxAmplitude);
  case kCM_Wrap: {
    const float range = mMaxAmplitude - mMinAmplitude;
    if (range > 0.f) {
      if (amplitude > FLT_EPSILON + mMaxAmplitude) {
        return amplitude - range * (static_cast< int >((amplitude - mMaxAmplitude) / range) + 1);
      }
      if (amplitude < mMinAmplitude - FLT_EPSILON) {
        return amplitude + range *
                               (abs(static_cast< int >((amplitude - mMinAmplitude) / range)) + 1);
      }
      return amplitude;
    }
    return mMinAmplitude;
  }
  case kCM_None:
    return amplitude;
  default:
    return 0.f;
  }
}

float CMayaSpline::EvaluateAtUnclamped(float time) const {
  if (GetKnots().empty()) {
    return 0.f;
  }
  const int last = GetKnots().size() - 1;
  if (time < GetKnots()[0].GetTime()) {
    if (mPreInfinity == kIT_Constant) {
      return GetKnots()[0].GetAmplitude();
    }
    return EvaluateInfinities(time, true);
  }
  if (time > GetKnots()[last].GetTime()) {
    if (mPostInfinity == kIT_Constant) {
      return GetKnots()[last].GetAmplitude();
    }
    return EvaluateInfinities(time, false);
  }

  int knotIndex = -1;
  bool found = false;
  const int& cached = mCache.mKnotIndex;
  if (cached != -1) {
#if NONMATCHING
    // Use the cached knot to enable the forward shortcut.
    if (cached < last && time > GetKnots()[cached].GetTime()) {
#else
    // The original checks the final knot, making this shortcut unreachable for finite times.
    if (cached < last && time > GetKnots()[last].GetTime()) {
#endif
      const int next = cached + 1;
      if (time == GetKnots()[next].GetTime()) {
#if NONMATCHING
        mCache.mKnotIndex = next;
        return GetKnots()[next].GetAmplitude();
#else
        mCache.mKnotIndex = last;
        return GetKnots()[last].GetAmplitude();
#endif
      }
      if (time < GetKnots()[next].GetTime()) {
        knotIndex = next;
        found = true;
      }
    } else if (cached > 0 && time < GetKnots()[mCache.mKnotIndex].GetTime()) {
      const int previous = cached - 1;
      if (time > GetKnots()[previous].GetTime()) {
        knotIndex = cached;
        found = true;
      }
      if (time == GetKnots()[previous].GetTime()) {
        mCache.mKnotIndex = previous;
        return GetKnots()[mCache.mKnotIndex].GetAmplitude();
      }
    }
  }
  if (!found && FindKnot(time, knotIndex)) {
#if NONMATCHING
    // An exact knot hit has the same amplitude regardless of the preceding segment's mode.
    mCache.mKnotIndex = knotIndex;
    return GetKnots()[knotIndex].GetAmplitude();
#else
    if (knotIndex == 0) {
      mCache.mKnotIndex = knotIndex;
      return GetKnots()[knotIndex].GetAmplitude();
    }
    if (knotIndex == GetKnots().size()) {
      mCache.mKnotIndex = 0;
      return GetKnots()[last].GetAmplitude();
    }
#endif
  }

  const int segment = knotIndex - 1;
  if (mCache.mSegmentIndex != segment) {
    mCache.mKnotIndex = segment;
    mCache.mSegmentIndex = segment;
    if (GetKnots()[segment].GetOutTangentType() == CMayaSplineKnot::kTT_Step) {
      mCache.mStep = true;
    } else {
      mCache.mStep = false;
      rstl::reserved_vector< CVector2f, 4 > points;
      FindControlPoints(segment, points);
      CalculateHermiteCoefficients(points, mCache.mHermiteCoefficients);
      mCache.mMinTime = points[0].GetX();
    }
  }
  if (mCache.mStep) {
#if NONMATCHING
    // Exact knot hits can move the lookup index without changing the cached segment.
    return GetKnots()[mCache.mSegmentIndex].GetAmplitude();
#else
    return GetKnots()[mCache.mKnotIndex].GetAmplitude();
#endif
  }
  return EvaluateHermite(time);
}

CMayaSpline CMayaSpline::BuildLinearSpline(float timeA, float amplitudeA, float timeB,
                                          float amplitudeB) {
  rstl::vector< CMayaSplineKnot > knots;
  knots.reserve(2);
  knots.push_back_unsafe(CMayaSplineKnot(timeA, amplitudeA, CMayaSplineKnot::kTT_Linear,
                                 CMayaSplineKnot::kTT_Linear));
  knots.push_back_unsafe(CMayaSplineKnot(timeB, amplitudeB, CMayaSplineKnot::kTT_Linear,
                                 CMayaSplineKnot::kTT_Linear));
  return CMayaSpline(knots, amplitudeA, amplitudeB, kCM_None, kIT_Constant, kIT_Constant);
}

CMayaSpline CMayaSpline::BuildSpline(const CMayaSplineKnot* knots, uint count, EClampMode clampMode,
                                    EInfinityType preInfinity, EInfinityType postInfinity,
                                    float minAmplitude, float maxAmplitude) {
  rstl::vector< CMayaSplineKnot > knotVector(count);
  for (uint i = 0; i < count; ++i) {
    knotVector.push_back_unsafe(knots[i]);
  }
  return CMayaSpline(knotVector, minAmplitude, maxAmplitude, clampMode, preInfinity, postInfinity);
}

void CMayaSpline::FindControlPoints(int knotIndex,
                                    rstl::reserved_vector< CVector2f, 4 >& points) const {
  const CMayaSplineKnot* knot = &mKnots[knotIndex];
  points.push_back(CVector2f(knot->GetTime(), knot->GetAmplitude()));
  CVector2f tangentA(0.f, 0.f);
  CVector2f tangentB(0.f, 0.f);
  knot->GetTangents(knotIndex - 1 >= 0 ? &mKnots[knotIndex - 1] : nullptr,
                    knotIndex + 1 < mKnots.size() ? &mKnots[knotIndex + 1] : nullptr,
                    tangentA, tangentB);
  points.push_back(points[0] + tangentB * (1.f / 3.f));

  ++knotIndex;
  knot = &mKnots[knotIndex];
  CVector2f tangentC(0.f, 0.f);
  CVector2f tangentD(0.f, 0.f);
  knot->GetTangents(knotIndex - 1 >= 0 ? &mKnots[knotIndex - 1] : nullptr,
                     knotIndex + 1 < mKnots.size() ? &mKnots[knotIndex + 1] : nullptr,
                     tangentC, tangentD);
  const CVector2f end(knot->GetTime(), knot->GetAmplitude());
  points.push_back(end - tangentC * (1.f / 3.f));
  points.push_back(end);
}

void CMayaSpline::CalculateHermiteCoefficients(
    const rstl::reserved_vector< CVector2f, 4 >& points, float* coefficients) const {
  const CVector2f span = points[3] - points[0];
  float slopeA = 5729578.f;
  const CVector2f tangentA = points[1] - points[0];
  if (tangentA.GetX() != 0.f) {
    slopeA = tangentA.GetY() / tangentA.GetX();
  }
  float slopeB = 5729578.f;
  const CVector2f tangentB = points[3] - points[2];
  if (tangentB.GetX() != 0.f) {
    slopeB = tangentB.GetY() / tangentB.GetX();
  }
  const float& dy = span[1];
  const float dx = span.GetX();
  const float invSquare = 1.f / (dx * dx);
  const float scaledA = slopeA * dx;
  const float scaledB = slopeB * dx;
  coefficients[0] = invSquare * (scaledA + scaledB - dy - dy) / dx;
  coefficients[1] = invSquare * (dy + (dy + dy) - scaledA - scaledA - scaledB);
  coefficients[2] = slopeA;
  coefficients[3] = points[0].GetY();
}

#endif
#else
CMayaSplineKnot::CMayaSplineKnot(CInputStream& in)
: mTime(in.ReadFloat())
, mAmplitude(in.ReadFloat())
, mInTangentType(in.ReadInt8())
, mOutTangentType(in.ReadInt8())
, mDirty(true)
, mCachedTangentA(CVector2f(0.f, 0.f))
, mCachedTangentB(CVector2f(0.f, 0.f)) {
  if (mInTangentType == kTT_Fixed) {
    float x = in.ReadFloat();
    float y = in.ReadFloat();
    mCachedTangentA.SetX(x);
    mCachedTangentA.SetY(y);
  }
  if (mOutTangentType == kTT_Fixed) {
    float x = in.ReadFloat();
    float y = in.ReadFloat();
    mCachedTangentB.SetX(x);
    mCachedTangentB.SetY(y);
  }
}

#if RSTL_CORRUPTION
void CMayaSplineKnot::PutTo(COutputStream& out) const {
  out.Put(mTime);
  out.Put(mAmplitude);
  out.WriteInt8(mInTangentType);
  out.WriteInt8(mOutTangentType);
  if (mInTangentType == kTT_Fixed) {
    out.Put(mCachedTangentA.GetX());
    out.Put(mCachedTangentA.GetY());
  }
  if (mOutTangentType == kTT_Fixed) {
    out.Put(mCachedTangentB.GetX());
    out.Put(mCachedTangentB.GetY());
  }
}

#endif

CMayaSplineKnot::CMayaSplineKnot(float time, float amplitude, int inTangentType,
                                 int outTangentType, const CAbsAngle& inAngle,
                                 const CAbsAngle& outAngle)
: mTime(time)
, mAmplitude(amplitude)
, mInTangentType(inTangentType)
, mOutTangentType(outTangentType)
, mDirty(true)
, mCachedTangentA(CVector2f(0.0f, 0.0f))
, mCachedTangentB(CVector2f(0.0f, 0.0f)) {
  if (inTangentType == kTT_Fixed) {
    float s = sin(inAngle.AsRadians());
    float c = cos(inAngle.AsRadians());
    mCachedTangentA = CVector2f(3.0f * c, 3.0f * s);
  }
  if (outTangentType == kTT_Fixed) {
    float s = sin(outAngle.AsRadians());
    float c = cos(outAngle.AsRadians());
    mCachedTangentB = CVector2f(3.0f * c, 3.0f * s);
  }
}

void CMayaSplineKnot::GetTangents(const CMayaSplineKnot* prev, const CMayaSplineKnot* next,
                                  CVector2f& tangentA, CVector2f& tangentB) const {
  if (mDirty) {
    CalculateTangents(prev, next);
  }

  tangentA = mCachedTangentA;
  tangentB = mCachedTangentB;
}

void ValidateTangent(CVector2f& tangent) {
  if (tangent.GetX() < 0.f) {
    tangent.SetX(0.f);
  }

  const float mag = tangent.Magnitude();
  if (mag != 0.f) {
    tangent /= mag;
  }

  if (tangent.GetX() == 0.f && tangent.GetY() != 0.f) {
    tangent.SetX(0.0001f);
    tangent.SetY(5729578.0f * tangent.GetX() * (tangent.GetY() < 0.f ? -1.f : 1.f));
  }
}

void CMayaSplineKnot::CalculateTangents(const CMayaSplineKnot* prev,
                                        const CMayaSplineKnot* next) const {
  mDirty = false;
  bool calculateTangents = false;
  if (mInTangentType == kTT_Clamped && prev != nullptr) {
    float prevAmplitude = CMath::AbsF(prev->GetAmplitude() - GetAmplitude());
    float nextAmplitude;
    if (next != nullptr) {
      nextAmplitude = CMath::AbsF(next->GetAmplitude() - GetAmplitude());
    } else {
      nextAmplitude = prevAmplitude;
    }
    if (nextAmplitude <= 0.05f || prevAmplitude <= 0.05f) {
      mInTangentType = kTT_Flat;
    }
  }

  switch (mInTangentType) {
  case 0:
    if (prev == nullptr) {
      mCachedTangentA = CVector2f(1.f, 0.f);
    } else {
      mCachedTangentA =
          CVector2f(GetTime() - prev->GetTime(), GetAmplitude() - prev->GetAmplitude());
    }
    break;
  case 1:
    mCachedTangentA = CVector2f(prev != nullptr   ? GetTime() - prev->GetTime()
                                : next != nullptr ? next->GetTime() - GetTime()
                                                  : 0.f,
                                0.f);
    break;
  case 3:
    mCachedTangentA = CVector2f(1.f, 0.f);
    break;
  case 4:
    mInTangentType = kTT_Smooth;
  case 2:
    calculateTangents = true;
    break;
  case 5:
    break;
  }

  if (mOutTangentType == kTT_Clamped && next != nullptr) {
    float nextAmplitude = CMath::AbsF(next->GetAmplitude() - GetAmplitude());
    float prevAmplitude;
    if (prev != nullptr) {
      prevAmplitude = CMath::AbsF(prev->GetAmplitude() - GetAmplitude());
    } else {
      prevAmplitude = nextAmplitude;
    }
    if (nextAmplitude <= 0.05f || prevAmplitude <= 0.05f) {
      mOutTangentType = kTT_Flat;
    }
  }

  switch (mOutTangentType) {
  case 0:
    if (next == nullptr) {
      mCachedTangentB = CVector2f(1.f, 0.f);
    } else {
      mCachedTangentB =
          CVector2f(next->GetTime() - GetTime(), next->GetAmplitude() - GetAmplitude());
    }
    break;
  case 1:
    mCachedTangentB = CVector2f(next != nullptr   ? next->GetTime() - GetTime()
                                : prev != nullptr ? GetTime() - prev->GetTime()
                                                  : 0.f,
                                0.f);
    break;
  case 3:
    mCachedTangentB = CVector2f(1.f, 0.f);
    break;
  case 4:
    mOutTangentType = kTT_Smooth;
  case 2:
    calculateTangents = true;
    break;
  case 5:
    break;
  }

  if (calculateTangents) {
    CVector2f tangentA(0.f, 0.f);
    CVector2f tangentB(0.f, 0.f);
    if (prev == nullptr && next != nullptr) {
      tangentA = tangentB =
          CVector2f(next->GetTime() - GetTime(), next->GetAmplitude() - GetAmplitude());
    } else if (prev != nullptr && next == nullptr) {
      tangentA = tangentB =
          CVector2f(GetTime() - prev->GetTime(), GetAmplitude() - prev->GetAmplitude());
    } else if (prev != nullptr && next != nullptr) {
      float timeDiff = next->GetTime() - prev->GetTime();
      float amplitudeDiff = next->GetAmplitude() - prev->GetAmplitude();
      float slope;
      if (timeDiff < 0.0001f) {
        slope = amplitudeDiff > 0.f ? 5729578.f : -5729578.f;
      } else {
        slope = amplitudeDiff / timeDiff;
      }
      float nextTime = next->GetTime() - GetTime();
      float prevTime = GetTime() - prev->GetTime();
      float nextAmplitude;
      float prevAmplitude;
      if (nextTime < 0.0001f) {
        nextAmplitude = slope;
        nextTime = 0.f;
      } else {
        nextAmplitude = nextTime * slope;
      }
      if (prevTime < 0.0001f) {
        prevAmplitude = slope;
        prevTime = 0.f;
      } else {
        prevAmplitude = prevTime * slope;
      }
      tangentB = CVector2f(prevTime, prevAmplitude);
      tangentA = CVector2f(nextTime, nextAmplitude);
    } else {
      tangentA = CVector2f(1.f, 0.f);
      tangentB = CVector2f(1.f, 0.f);
    }
    if (mInTangentType == kTT_Smooth) {
      mCachedTangentA = tangentA;
    }
    if (mOutTangentType == kTT_Smooth) {
      mCachedTangentB = tangentB;
    }
  }
  ValidateTangent(mCachedTangentA);
  ValidateTangent(mCachedTangentB);
}

CMayaSpline::CMayaSpline(CInputStream& in)
: mPreInfinity(static_cast< EInfinityType >(in.ReadInt8()))
, mPostInfinity(static_cast< EInfinityType >(in.ReadInt8()))
, mKnots(in)
, mClampMode(static_cast< EClampMode >(in.ReadInt8()))
, mMinAmplitude(in.ReadFloat())
, mMaxAmplitude(in.ReadFloat())
, mCache() {}

#if RSTL_CORRUPTION
void CMayaSpline::WriteToStream(COutputStream& out) const {
  out.WriteInt8(mPreInfinity);
  out.WriteInt8(mPostInfinity);
  out.Put(mKnots);
  out.WriteInt8(mClampMode);
  out.Put(mMinAmplitude);
  out.Put(mMaxAmplitude);
}
#endif

#if RSTL_VERSION >= RSTL_R32J
CMayaSpline::CMayaSpline(const CMayaSpline& other)
: mPreInfinity(other.mPreInfinity)
, mPostInfinity(other.mPostInfinity)
, mKnots(other.mKnots)
, mClampMode(other.mClampMode)
, mMinAmplitude(other.mMinAmplitude)
, mMaxAmplitude(other.mMaxAmplitude)
, mCache(other.mCache) {}

void CMayaSpline::operator=(const CMayaSpline& other) {
  this->~CMayaSpline();
  new (this) CMayaSpline(other);
}
#endif

static rstl::less< CMayaSplineKnot > sKnotLess;

CMayaSpline::CMayaSpline(const rstl::vector< CMayaSplineKnot >& knots, int clampMode,
                         int preInfinity, int postInfinity, float minAmplitudeTime,
                         float maxAmplitudeTime)
: mPreInfinity(static_cast< EInfinityType >(preInfinity))
, mPostInfinity(static_cast< EInfinityType >(postInfinity))
, mKnots(knots)
, mClampMode(static_cast< EClampMode >(clampMode))
, mMinAmplitude(minAmplitudeTime)
, mMaxAmplitude(maxAmplitudeTime)
, mCache() {
  rstl::sort(mKnots.begin(), mKnots.end(), sKnotLess);
}

CMayaSpline::CMayaSpline()
: mPreInfinity(kIT_Constant)
, mPostInfinity(kIT_Constant)
, mKnots()
, mClampMode(kCM_None)
, mCache() {}

float CMayaSpline::EvaluateHermite(float time) const {
  const float timeDiff = time - mCache.mMinTime;
  return ((timeDiff * mCache.mHermiteCoefs[0] + mCache.mHermiteCoefs[1]) * timeDiff +
          mCache.mHermiteCoefs[2]) *
             timeDiff +
         mCache.mHermiteCoefs[3];
}

float CMayaSpline::EvaluateInfinities(float time, bool pre) const {
  if (mKnots.empty()) {
    return 0.f;
  }

  int lastIdx = mKnots.size() - 1;
  const CMayaSplineKnot* curKnot = &mKnots[0];
  const float startTime = mKnots[0].GetTime();
  const float endTime = mKnots[lastIdx].GetTime();
  float center = endTime - startTime;

  if (CMath::IsEpsilon(center, 0, 1.e-5f)) {
    return curKnot->GetAmplitude();
  }

  double tmp;
  float divTime;
  if (time > endTime) {
    divTime = CMath::AbsF(modf((time - endTime) / center, &tmp));
  } else {
    divTime = CMath::AbsF(modf((time - startTime) / center, &tmp));
  }
  center *= divTime;
  tmp = 1.f + CMath::AbsF(tmp);

  if (pre) {
    if (mPreInfinity == kIT_Oscillate) {
      divTime = CMath::ModF(tmp, 2.f);
      if (!CMath::IsEpsilon(divTime, 0.f, 1.e-5f)) {
        center = startTime + center;
      } else {
        center = endTime - center;
      }
    } else if (mPreInfinity == kIT_Cycle || mPreInfinity == kIT_CycleRelative) {
      center = endTime - center;
    } else if (mPreInfinity == kIT_Linear) {
      center = (startTime - time);
      CVector2f tangentA(0.0f, 0.0f);
      CVector2f tangentB(0.0f, 0.0f);
      mKnots[0].GetTangents(nullptr, &mKnots[1], tangentA, tangentB);
      const float tangentAX = tangentA.GetX();
      const float amplitude = mKnots[0].GetAmplitude();
      return !CMath::IsEpsilon(tangentAX, 0.f, 1.e-5f)
                 ? amplitude - center * tangentA.GetY() / tangentAX
                 : amplitude;
    }
  } else {
    if (mPostInfinity == kIT_Oscillate) {
      divTime = CMath::ModF(tmp, 2.f);
      if (!CMath::IsEpsilon(divTime, 0.f, 1.e-5f)) {
        center = endTime - center;
      } else {
        center = startTime + center;
      }
    } else if (mPostInfinity == kIT_Cycle || mPostInfinity == kIT_CycleRelative) {
      center = startTime + center;
    } else if (mPostInfinity == kIT_Linear) {
      center = time - endTime;
      CVector2f tangentA(0.0f, 0.0f);
      CVector2f tangentB(0.0f, 0.0f);
      mKnots[lastIdx].GetTangents(lastIdx > 0 ? &mKnots[lastIdx - 1] : nullptr, nullptr, tangentA,
                                  tangentB);
      const float tangentBX = tangentB.GetX();
      const float amplitude = mKnots[lastIdx].GetAmplitude();
      return !CMath::IsEpsilon(tangentBX, 0.f, 1.e-5f)
                 ? amplitude + center * tangentB.GetY() / tangentBX
                 : amplitude;
    }
  }

  float eval = EvaluateAt(center);
  if (pre && mPreInfinity == kIT_CycleRelative) {
    return eval - (float(tmp) * (mKnots[lastIdx].GetAmplitude() - mKnots[0].GetAmplitude()));
  }

  if (!pre && mPostInfinity == kIT_CycleRelative) {
    return eval + (float(tmp) * (mKnots[lastIdx].GetAmplitude() - mKnots[0].GetAmplitude()));
  }
  return eval;
}

bool CMayaSpline::FindKnot(float time, int& knotIndex) const {
  knotIndex = 0;
  int count = mKnots.size();
  if (count != 0) {
    int lower = 0;
    int upper = count - 1;
    do {
      int index = (lower + upper) >> 1;
      const CMayaSplineKnot& knot = mKnots[index];
      if (time < knot.GetTime()) {
        upper = index - 1;
      } else if (time > knot.GetTime()) {
        lower = index + 1;
      } else {
        knotIndex = index;
        return true;
      }
    } while (lower <= upper);
    knotIndex = lower;
  }

  return false;
}

float CMayaSpline::EvaluateAt(float time) const {
  float amplitude = EvaluateAtUnclamped(time);
  switch (mClampMode) {
  case 0:
    break;
  case 1:
    return CMath::Clamp(mMinAmplitude, amplitude, mMaxAmplitude);
  case 2: {
    const float range = mMaxAmplitude - mMinAmplitude;

    if (range > 0.f) {
      if (amplitude > FLT_EPSILON + mMaxAmplitude) {
        return amplitude - range * (static_cast< int >((amplitude - mMaxAmplitude) / range) + 1);
      }
      float result;
      if (!(amplitude < mMinAmplitude - FLT_EPSILON)) {
        result = amplitude;
      } else {
        const int steps = static_cast< int >((amplitude - mMinAmplitude) / range);
#if RSTL_CORRUPTION
        return amplitude + range * ((abs)(steps) + 1);
#else
        return amplitude + range * (abs(steps) + 1);
#endif
      }
      return result;
    }
    return mMinAmplitude;
  }
  }

  return amplitude;
}

// Guessed source owner for the signed-conversion literal retained after stripping.
static float StrippedSplineConversion(int value) { return static_cast< float >(value); }

float CMayaSpline::EvaluateAtUnclamped(float time) const {
  if (mKnots.empty()) {
    return 0.f;
  }

  int lastIdx = mKnots.size() - 1;
  if (time < mKnots[0].GetTime()) {
    if (mPreInfinity == kIT_Constant) {
      return mKnots[0].GetAmplitude();
    }
    return EvaluateInfinities(time, true);
  }

  if (time > mKnots[lastIdx].GetTime()) {
    if (mPostInfinity == kIT_Constant) {
      return mKnots[lastIdx].GetAmplitude();
    }
    return EvaluateInfinities(time, false);
  }

  int nextKnotIndex = -1;
  bool segmentKnown = false;
  const int& cachedKnotIndex = mCache.mKnotIndex;
  if (cachedKnotIndex != -1) {
    // The target compares against the last knot here, not the cached one.
    if (cachedKnotIndex < lastIdx && time > mKnots[lastIdx].GetTime()) {
      int next = cachedKnotIndex + 1;
      float nextTime = mKnots[next].GetTime();
      if (time == nextTime) {
        mCache.mKnotIndex = lastIdx;
        return mKnots[mCache.mKnotIndex].GetAmplitude();
      }
      if (time < nextTime) {
        nextKnotIndex = next;
        segmentKnown = true;
      }
    } else if (cachedKnotIndex > 0 && time < mKnots[cachedKnotIndex].GetTime()) {
      int previousKnotIndex = cachedKnotIndex - 1;
      if (time > mKnots[previousKnotIndex].GetTime()) {
        nextKnotIndex = cachedKnotIndex;
        segmentKnown = true;
      }
      if (time == mKnots[previousKnotIndex].GetTime()) {
        mCache.mKnotIndex = previousKnotIndex;
        return mKnots[mCache.mKnotIndex].GetAmplitude();
      }
    }
  }

  if (!segmentKnown && FindKnot(time, nextKnotIndex)) {
    if (nextKnotIndex == 0) {
      mCache.mKnotIndex = nextKnotIndex;
      return mKnots[nextKnotIndex].GetAmplitude();
    }
    if (nextKnotIndex == mKnots.size()) {
      mCache.mKnotIndex = 0;
      return mKnots[lastIdx].GetAmplitude();
    }
  }

  const int segment = nextKnotIndex - 1;
  if (mCache.mSegmentIndex != segment) {
    mCache.mKnotIndex = segment;
    mCache.mSegmentIndex = segment;
    if (mKnots[mCache.mKnotIndex].GetOutTangentType() == CMayaSplineKnot::kTT_Step) {
      mCache.mStepSegment = true;
    } else {
      mCache.mStepSegment = false;
      rstl::reserved_vector< CVector2f, 4 > points;
      FindControlPoints(mCache.mKnotIndex, points);
      // Guessed type for the second 36-byte scratch object initialized here.
      rstl::reserved_vector< CVector2f, 4 > scratch;
      CalculateHermiteCoefficients(points, mCache.mHermiteCoefs);
      mCache.mMinTime = points[0].GetX();
    }
  }

  if (mCache.mStepSegment) {
    return mKnots[mCache.mKnotIndex].GetAmplitude();
  }
  return EvaluateHermite(time);
}

CMayaSpline CMayaSpline::CreateFor(float timeA, float amplitudeA, float timeB, float amplitudeB) {
  rstl::vector< CMayaSplineKnot > knots;
  knots.reserve(2);
  knots.push_back_unsafe(CMayaSplineKnot(timeA, amplitudeA, CMayaSplineKnot::kTT_Smooth,
                                         CMayaSplineKnot::kTT_Smooth));
  knots.push_back_unsafe(CMayaSplineKnot(timeB, amplitudeB, CMayaSplineKnot::kTT_Smooth,
                                         CMayaSplineKnot::kTT_Smooth));
  return CMayaSpline(knots, kCM_None, kIT_Constant, kIT_Constant, -RSTL_FLT_MAX, RSTL_FLT_MAX);
}

const rstl::vector< CMayaSplineKnot >& CMayaSpline::GetKnots() const { return mKnots; }

CMayaSpline CMayaSpline::BuildSpline(const CMayaSplineKnot* knots, uint count, int clampMode,
                                    int preInfinity, int postInfinity, float minAmplitude,
                                    float maxAmplitude) {
  rstl::vector< CMayaSplineKnot > knotVector;
  knotVector.reserve(count);
  for (uint i = 0; i < count; ++i) {
    knotVector.push_back_unsafe(knots[i]);
  }
  return CMayaSpline(knotVector, clampMode, preInfinity, postInfinity, minAmplitude, maxAmplitude);
}

#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
static const TTokenSet< CMayaSpline::EInfinityType > skInfinityTypes[] = {
    {"constant", CMayaSpline::kIT_Constant},
    {"linear", CMayaSpline::kIT_Linear},
    {"cycle", CMayaSpline::kIT_Cycle},
    {"cyclerelative", CMayaSpline::kIT_CycleRelative},
    {"oscillate", CMayaSpline::kIT_Oscillate},
    {nullptr, CMayaSpline::kIT_Invalid},
};

static const TTokenSet< CMayaSplineKnot::ETangentType > skTangentTypes[] = {
    {"linear", CMayaSplineKnot::kTT_Linear},   {"flat", CMayaSplineKnot::kTT_Flat},
    {"smooth", CMayaSplineKnot::kTT_Smooth},   {"step", CMayaSplineKnot::kTT_Step},
    {"clamped", CMayaSplineKnot::kTT_Clamped}, {"fixed", CMayaSplineKnot::kTT_Fixed},
    {nullptr, CMayaSplineKnot::kTT_Invalid},
};

rstl::string CMayaSpline::SplineToText(const CMayaSpline& spline) {
  rstl::string text("");
  text.append(rstl::string_l(skInfinityTypes->GetNameByToken(spline.mPreInfinity)) + "; ");
  for (int i = 0; i < spline.mKnots.size(); ++i) {
    const CMayaSplineKnot& knot = spline.mKnots[i];
    text.append(rstl::string_l(skTangentTypes->GetNameByToken(knot.GetInTangentType())) + ", ");
    text.append(CStringExtras::CreateFromReal(knot.GetTime(), 6) + ", ");
    text.append(CStringExtras::CreateFromReal(knot.GetAmplitude(), 6) + ", ");
    text.append(rstl::string_l(skTangentTypes->GetNameByToken(knot.GetOutTangentType())));

    CVector2f tangentA(0.f, 0.f);
    CVector2f tangentB(0.f, 0.f);
    knot.GetTangents(i > 0 ? &spline.mKnots[i - 1] : nullptr,
                     i + 1 < spline.mKnots.size() ? &spline.mKnots[i + 1] : nullptr, tangentA,
                     tangentB);
    if (knot.GetInTangentType() == CMayaSplineKnot::kTT_Fixed) {
      const CAbsAngle angle = CAbsAngle::FromRadians(atan2(tangentA.GetY(), tangentA.GetX()));
      text.append(rstl::string_l(", ") + CStringExtras::CreateFromReal(angle.AsDegrees(), 6));
    }
    if (knot.GetOutTangentType() == CMayaSplineKnot::kTT_Fixed) {
      const CAbsAngle angle = CAbsAngle::FromRadians(atan2(tangentB.GetY(), tangentB.GetX()));
      text.append(rstl::string_l(", ") + CStringExtras::CreateFromReal(angle.AsDegrees(), 6));
    }
    text += "; ";
  }
  text += skInfinityTypes->GetNameByToken(spline.mPostInfinity);
  return text;
}

CMayaSpline CMayaSpline::TextToSpline(const rstl::string& text) {
  const rstl::vector< rstl::string > tokens = CStringExtras::TokenizeString(text, ";", 0);
  rstl::vector< CMayaSplineKnot > knots;
  knots.reserve(tokens.size());
  EInfinityType preInfinity = kIT_Constant;
  EInfinityType postInfinity = kIT_Constant;

  rstl::vector< rstl::string >::const_iterator token = tokens.begin();
  if (token != tokens.end()) {
    const EInfinityType type =
        skInfinityTypes->GetTokenNoCase(CStringExtras::TrimString(*token).data());
    if (type != kIT_Invalid) {
      preInfinity = type;
      ++token;
    }
  }

  for (; token != tokens.end(); ++token) {
    const EInfinityType type =
        skInfinityTypes->GetTokenNoCase(CStringExtras::TrimString(*token).data());
    if (type != kIT_Invalid) {
      postInfinity = type;
      break;
    }

    const rstl::vector< rstl::string > fields = CStringExtras::TokenizeString(*token, ",", 0);
    rstl::vector< rstl::string >::const_iterator field = fields.begin();
    CMayaSplineKnot::ETangentType inType = CMayaSplineKnot::kTT_Invalid;
    CMayaSplineKnot::ETangentType outType = CMayaSplineKnot::kTT_Invalid;
    float time = 0.f;
    float amplitude = 0.f;
    CAbsAngle inAngle = CAbsAngle::FromRadians(0.f);
    CAbsAngle outAngle = CAbsAngle::FromRadians(0.f);
    if (field != fields.end()) {
      inType = skTangentTypes->GetTokenNoCase(CStringExtras::TrimString(*field).data());
      if (inType != CMayaSplineKnot::kTT_Invalid) {
        ++field;
      }
    }
    if (field != fields.end()) {
      time = CStringExtras::ConvertToReal(CStringExtras::TrimString(*field));
      ++field;
    }
    if (field != fields.end()) {
      amplitude = CStringExtras::ConvertToReal(CStringExtras::TrimString(*field));
      ++field;
    }
    if (field != fields.end()) {
      outType = skTangentTypes->GetTokenNoCase(CStringExtras::TrimString(*field).data());
      if (outType != CMayaSplineKnot::kTT_Invalid) {
        ++field;
      }
    }
    if (inType == CMayaSplineKnot::kTT_Invalid) {
      inType = CMayaSplineKnot::kTT_Smooth;
    }
    if (outType == CMayaSplineKnot::kTT_Invalid) {
      outType = CMayaSplineKnot::kTT_Smooth;
    }
    if (inType == CMayaSplineKnot::kTT_Fixed && field != fields.end()) {
      inAngle =
          CAbsAngle::FromDegrees(CStringExtras::ConvertToReal(CStringExtras::TrimString(*field)));
      ++field;
    }
    if (outType == CMayaSplineKnot::kTT_Fixed && field != fields.end()) {
      outAngle =
          CAbsAngle::FromDegrees(CStringExtras::ConvertToReal(CStringExtras::TrimString(*field)));
    }
    knots.push_back_unsafe(CMayaSplineKnot(time, amplitude, inType, outType, inAngle, outAngle));
  }
  return CMayaSpline(knots, kCM_None, preInfinity, postInfinity, -RSTL_FLT_MAX, RSTL_FLT_MAX);
}
#endif

float CMayaSpline::GetMaxTime() const {
  int count = mKnots.size();
  if (count == 0) {
    return 0.0f;
  }
  return mKnots[count - 1].GetTime();
}

float CMayaSpline::GetDuration() const {
  if (mKnots.empty()) {
    return 0.0f;
  }
  return GetMaxTime() - mKnots[0].GetTime();
}

size_t CMayaSpline::GetKnotCount() const { return mKnots.size(); }

void CMayaSpline::FindControlPoints(int knotIndex,
                                    rstl::reserved_vector< CVector2f, 4 >& controlPoints) const {
  const CMayaSplineKnot* knot = &mKnots[knotIndex];
  controlPoints.push_back(CVector2f(knot->GetTime(), knot->GetAmplitude()));

  CVector2f tangentA(0.f, 0.f);
  CVector2f tangentB(0.f, 0.f);
  knot->GetTangents(knotIndex - 1 >= 0 ? &mKnots[knotIndex - 1] : nullptr,
                    knotIndex + 1 < mKnots.size() ? &mKnots[knotIndex + 1] : nullptr, tangentA,
                    tangentB);
  controlPoints.push_back(controlPoints[0] + tangentB * (1.f / 3.f));

#if RSTL_CORRUPTION
  knot = &mKnots[knotIndex + 1];
  CVector2f nextTangentA(0.f, 0.f);
  CVector2f nextTangentB(0.f, 0.f);
  knot->GetTangents(knotIndex >= 0 ? &mKnots[knotIndex] : nullptr,
                    knotIndex + 2 < mKnots.size() ? &mKnots[knotIndex + 2] : nullptr,
                    nextTangentA, nextTangentB);
#else
  const int previousKnotIndex = knotIndex;
  const int nextKnotIndex = knotIndex + 1;
  knot = &mKnots[nextKnotIndex];
  CVector2f nextTangentA(0.f, 0.f);
  CVector2f nextTangentB(0.f, 0.f);
  knot->GetTangents(previousKnotIndex >= 0 ? &mKnots[previousKnotIndex] : nullptr,
                    knotIndex + 2 < mKnots.size() ? &mKnots[knotIndex + 2] : nullptr,
                    nextTangentA, nextTangentB);
#endif
  CVector2f knotPoint(knot->GetTime(), knot->GetAmplitude());
  controlPoints.push_back(knotPoint - nextTangentA * (1.f / 3.f));
  controlPoints.push_back(knotPoint);
}

void CMayaSpline::CalculateHermiteCoefficients(
    const rstl::reserved_vector< CVector2f, 4 >& controlPoints, float* coefs) const {
  const CVector2f span = controlPoints[3] - controlPoints[0];
  float slopeA = 5729578.f;
  const CVector2f tangentA = controlPoints[1] - controlPoints[0];
  if (tangentA[0] != 0.f) {
    slopeA = tangentA[1] / tangentA[0];
  }
  float slopeB = 5729578.f;
  const CVector2f tangentB = controlPoints[3] - controlPoints[2];
  if (tangentB[0] != 0.f) {
    slopeB = tangentB[1] / tangentB[0];
  }
  const float time = span[0];
  const float amplitude = span[1];
  const float invTimeSq = 1.f / (time * time);
  const float amplitudeA = slopeA * time;
  const float amplitudeB = slopeB * time;
  coefs[0] = invTimeSq * ((amplitudeA + amplitudeB - amplitude) - amplitude) / time;
  coefs[1] =
      invTimeSq * (((amplitude + amplitude + amplitude - amplitudeA) - amplitudeA) - amplitudeB);
  coefs[2] = slopeA;
  coefs[3] = controlPoints[0].GetY();
}

static inline bool WithinIntersectionTolerance(float a, float b); // Guessed name

// Guessed name
static inline float* CompactAdjacentIntersections(
    rstl::reserved_vector< float, 8 >& intersections, bool (&equivalent)(float, float)) {
#if RSTL_KYOTO_MAYA_SPLINE_INTERSECTION_REFERENCE
  float* next;
  float* last = intersections.begin();
  for (next = intersections.begin() + 1; next <= intersections.end() - 1; ++next) {
    if (!equivalent(*next, *last)) {
      const float& value = *next;
      *++last = value;
    }
  }
#else
  float* last = intersections.begin();
  for (float* next = intersections.begin() + 1; next <= intersections.end() - 1; ++next) {
    if (!equivalent(*next, *last)) {
      *++last = *next;
    }
  }
#endif
  return last;
}

void CMayaSpline::FindSegmentIntersections(float amplitude, int knotIndex,
                                           rstl::reserved_vector< float, 3 >& intersections) const {
  if (mKnots[knotIndex].GetOutTangentType() == CMayaSplineKnot::kTT_Step) {
    if (WithinIntersectionTolerance(mKnots[knotIndex].GetAmplitude(), amplitude)) {
      intersections.push_back(mKnots[knotIndex].GetTime());
      intersections.push_back(mKnots[knotIndex + 1].GetTime());
    }
    return;
  }

  rstl::reserved_vector< CVector2f, 4 > points;
  FindControlPoints(knotIndex, points);
  float coefs[4];
  CalculateHermiteCoefficients(points, coefs);
  coefs[3] -= amplitude;
  double roots[4];
  int count = CMath::SolveCubicDouble(coefs[3], coefs[2], coefs[1], coefs[0], FLT_EPSILON, roots);
  const float start = mKnots[knotIndex].GetTime();
  const float end = mKnots[knotIndex + 1].GetTime();
  if (count < 0 && WithinIntersectionTolerance(mKnots[knotIndex].GetAmplitude(), amplitude)) {
    count = 2;
    roots[0] = 0.0;
    roots[1] = end - start;
  }
  if (count > 0 && intersections.size() != 3) {
    for (int i = 0; i < count; ++i) {
      float time = start + float(roots[i]);
      if (WithinIntersectionTolerance(time, start)) {
        time = start;
      }
      if (WithinIntersectionTolerance(time, end)) {
        time = end;
      }
      if (time >= start && time <= end) {
        intersections.push_back(time);
      }
    }
  }
  rstl::sort(intersections.begin(), intersections.end());
}

void CMayaSpline::FindIntersections(float amplitude,
                                    rstl::reserved_vector< float, 8 >& intersections) const {
  if (mKnots.size() < 2) {
    return;
  }
  rstl::reserved_vector< float, 3 > segmentIntersections;
  for (int i = 0; i < mKnots.size() - 1; ++i) {
    segmentIntersections.clear();
    FindSegmentIntersections(amplitude, i, segmentIntersections);
    if (!segmentIntersections.empty()) {
      for (int j = 0; j < segmentIntersections.size(); ++j) {
        if (intersections.size() != 8) {
          intersections.push_back(segmentIntersections[j]);
        }
      }
    }
  }

  float* last = CompactAdjacentIntersections(intersections, WithinIntersectionTolerance);
  const int count = last - intersections.begin() + 1;
  intersections.resize(count, 0.f);
}

rstl::reserved_vector< float, 8 >
CMayaSpline::FilterLeftIntersections(const rstl::reserved_vector< float, 8 >& intersections) const {
  rstl::reserved_vector< float, 8 > result;
  for (int i = 0; i <= intersections.size() - 1; ++i) {
    const float time = intersections[i];
    for (int j = 0; j < mKnots.size() - 1; ++j) {
      bool atEndpoint = false;
      if (WithinIntersectionTolerance(time, mKnots[j].GetTime()) ||
          WithinIntersectionTolerance(time, mKnots[j + 1].GetTime())) {
        atEndpoint = true;
      }
      if (atEndpoint || (time >= mKnots[j].GetTime() && time <= mKnots[j + 1].GetTime())) {
        CVector2f tangentA = CVector2f::Zero();
        CVector2f tangentB = CVector2f::Zero();
        const CMayaSplineKnot* next = &mKnots[j + 1];
        mKnots[j].GetTangents(nullptr, next, tangentA, tangentB);
        if (CMath::IsEpsilon(mKnots[j].GetAmplitude(), 0.f, 1.e-5f) && tangentB.GetY() < 0.f) {
          tangentB.SetY(0.f);
        }
        if (CMath::IsEpsilon(mKnots[j].GetAmplitude(), 1.f, 1.e-5f) && tangentB.GetY() > 0.f) {
          tangentB.SetY(0.f);
        }
        CVector2f nextTangentA = CVector2f::Zero();
        CVector2f nextTangentB = CVector2f::Zero();
        const CMayaSplineKnot* prev = &mKnots[j];
        mKnots[j + 1].GetTangents(prev, nullptr, nextTangentA, nextTangentB);
        if (CMath::IsEpsilon(mKnots[j + 1].GetAmplitude(), 0.f, 1.e-5f) &&
            nextTangentA.GetY() > 0.f) {
          nextTangentA.SetY(0.f);
        }
        if (CMath::IsEpsilon(mKnots[j + 1].GetAmplitude(), 1.f, 1.e-5f) &&
            nextTangentA.GetY() < 0.f) {
          nextTangentA.SetY(0.f);
        }
        if (mKnots[j].GetOutTangentType() == CMayaSplineKnot::kTT_Step ||
            (CMath::IsEpsilon(mKnots[j].GetAmplitude(), mKnots[j + 1].GetAmplitude(), 1.e-5f) &&
             CMath::IsEpsilon(tangentB.GetY(), 0.f, 1.e-5f) &&
             CMath::IsEpsilon(nextTangentA.GetY(), 0.f, 1.e-5f))) {
          if (!WithinIntersectionTolerance(time, mKnots[j].GetTime())) {
            break;
          }
          result.push_back(time);
          if (result.size() == 8) {
            break;
          }
        } else {
          result.push_back(time);
          break;
        }
      }
    }
  }
  return result;
}

rstl::reserved_vector< float, 8 > CMayaSpline::FilterRightIntersections(
    const rstl::reserved_vector< float, 8 >& intersections) const {
  rstl::reserved_vector< float, 8 > result;
  for (int i = 0; i <= intersections.size() - 1; ++i) {
    const float time = intersections[i];
    for (int j = mKnots.size() - 2; j >= 0; --j) {
      bool atEndpoint = false;
      if (WithinIntersectionTolerance(time, mKnots[j].GetTime()) ||
          WithinIntersectionTolerance(time, mKnots[j + 1].GetTime())) {
        atEndpoint = true;
      }
      if (atEndpoint || (time >= mKnots[j].GetTime() && time <= mKnots[j + 1].GetTime())) {
        if (IsSegmentConstant(j)) {
          if (!WithinIntersectionTolerance(time, mKnots[j + 1].GetTime())) {
            break;
          }
          result.push_back(time);
        } else {
          result.push_back(time);
          break;
        }
      }
    }
  }
  return result;
}

bool CMayaSpline::IsSegmentConstant(int knotIndex) const {
  if (knotIndex > mKnots.size() - 2) {
    return false;
  }
  CVector2f tangentA = CVector2f::Zero();
  CVector2f tangentB = CVector2f::Zero();
  const CMayaSplineKnot* next = &mKnots[knotIndex + 1];
  mKnots[knotIndex].GetTangents(nullptr, next, tangentA, tangentB);
  if (CMath::IsEpsilon(mKnots[knotIndex].GetAmplitude(), 0.f, 1.e-5f) && tangentB.GetY() < 0.f) {
    tangentB.SetY(0.f);
  }
  if (CMath::IsEpsilon(mKnots[knotIndex].GetAmplitude(), 1.f, 1.e-5f) && tangentB.GetY() > 0.f) {
    tangentB.SetY(0.f);
  }
  CVector2f nextTangentA = CVector2f::Zero();
  CVector2f nextTangentB = CVector2f::Zero();
  const CMayaSplineKnot* prev = &mKnots[knotIndex];
  mKnots[knotIndex + 1].GetTangents(prev, nullptr, nextTangentA, nextTangentB);
  if (CMath::IsEpsilon(mKnots[knotIndex + 1].GetAmplitude(), 0.f, 1.e-5f) &&
      nextTangentA.GetY() > 0.f) {
    nextTangentA.SetY(0.f);
  }
  if (CMath::IsEpsilon(mKnots[knotIndex + 1].GetAmplitude(), 1.f, 1.e-5f) &&
      nextTangentA.GetY() < 0.f) {
    nextTangentA.SetY(0.f);
  }
  if (mKnots[knotIndex].GetOutTangentType() == CMayaSplineKnot::kTT_Step ||
      (CMath::IsEpsilon(mKnots[knotIndex].GetAmplitude(), mKnots[knotIndex + 1].GetAmplitude(),
                        1.e-5f) &&
       CMath::IsEpsilon(tangentB.GetY(), 0.f, 1.e-5f) &&
       CMath::IsEpsilon(nextTangentA.GetY(), 0.f, 1.e-5f))) {
    return true;
  }
  return false;
}

void CMayaSpline::FindSegmentExtrema(
    int knotIndex, rstl::reserved_vector< rstl::pair< float, float >, 2 >& extrema) const {
  typedef rstl::pair< float, float > Point;
  if (mKnots[knotIndex].GetOutTangentType() == CMayaSplineKnot::kTT_Step) {
    extrema.push_back(Point(mKnots[knotIndex].GetTime(), mKnots[knotIndex].GetAmplitude()));
    extrema.push_back(Point(mKnots[knotIndex + 1].GetTime(), mKnots[knotIndex].GetAmplitude()));
  } else if (mKnots[knotIndex].GetOutTangentType() == CMayaSplineKnot::kTT_Linear) {
    extrema.push_back(Point(mKnots[knotIndex].GetTime(), mKnots[knotIndex].GetAmplitude()));
    const CMayaSplineKnot& next = mKnots[knotIndex + 1];
    extrema.push_back(Point(next.GetTime(), next.GetAmplitude()));
  } else {
    rstl::reserved_vector< CVector2f, 4 > points;
    FindControlPoints(knotIndex, points);
    float coefs[4];
    CalculateHermiteCoefficients(points, coefs);
#if RSTL_CORRUPTION
    float roots[4];
    uint count = CMath::SolveQuadratic(3.f * coefs[0], 2.f * coefs[1], coefs[2], roots);
    const float start = mKnots[knotIndex].GetTime();
    const float end = mKnots[knotIndex + 1].GetTime();
    for (uint i = 0; i < count; ++i) {
      float time = roots[i];
      time += start;
      if (WithinIntersectionTolerance(time, start)) {
        time = start;
      }
      if (WithinIntersectionTolerance(time, end)) {
        time = end;
      }
      if (time >= start && time <= end) {
        extrema.push_back(Point(time, EvaluateAt(time)));
      }
    }
#else
    float rootA = 0.f;
    float rootB = 0.f;
    bool found = CMath::SolveQuadratic(3.f * coefs[0], 2.f * coefs[1], coefs[2], rootA, rootB);
    const float start = mKnots[knotIndex].GetTime();
    const float end = mKnots[knotIndex + 1].GetTime();
    if (found) {
      rootA += start;
      rootB += start;
      if (WithinIntersectionTolerance(rootA, start)) {
        rootA = start;
      }
      if (WithinIntersectionTolerance(rootA, end)) {
        rootA = end;
      }
      if (WithinIntersectionTolerance(rootB, start)) {
        rootB = start;
      }
      if (WithinIntersectionTolerance(rootB, end)) {
        rootB = end;
      }
      if (rootA >= start && rootA <= end) {
        extrema.push_back(Point(rootA, EvaluateAt(rootA)));
      }
      if (rootB >= start && rootB <= end) {
        extrema.push_back(Point(rootB, EvaluateAt(rootB)));
      }
    }
#endif
    rstl::sort(extrema.begin(), extrema.end());
  }
}

static inline bool WithinIntersectionTolerance(float a, float b) {
  return CMath::IsEpsilon(a, b, 0.002f);
}

float CMayaSpline::FindFirstIntersection(float amplitude) const {
  if (mKnots.size() < 2) {
    return -1.f;
  }
  rstl::reserved_vector< float, 3 > intersections;
  for (int i = 0; i < mKnots.size() - 1; ++i) {
    intersections.clear();
    FindSegmentIntersections(amplitude, i, intersections);
    if (!intersections.empty()) {
      return intersections.front();
    }
  }
  return -1.f;
}

float CMayaSpline::FindLastIntersection(float amplitude) const {
  if (mKnots.size() < 2) {
    return -1.f;
  }
  rstl::reserved_vector< float, 3 > intersections;
  for (int i = mKnots.size() - 2; i >= 0; --i) {
    intersections.clear();
    FindSegmentIntersections(amplitude, i, intersections);
    if (!intersections.empty()) {
      return intersections.back();
    }
  }
  return -1.f;
}

rstl::pair< float, float > CMayaSpline::FindMaximumAmplitude() const {
  rstl::pair< float, float > result(0.f, 0.f);
  if (mKnots.size() < 2) {
    return result;
  }
  rstl::reserved_vector< rstl::pair< float, float >, 2 > extrema;
  for (int i = 0; i < mKnots.size() - 1; ++i) {
    extrema.clear();
    FindSegmentExtrema(i, extrema);
    if (!extrema.empty()) {
      for (int j = 0; j < extrema.size(); ++j) {
        float amplitude = CMath::AbsF(extrema[j].second);
        if (result.second < amplitude) {
          result.first = extrema[j].first;
          result.second = amplitude;
        }
      }
    }
  }
  return result;
}

#endif

