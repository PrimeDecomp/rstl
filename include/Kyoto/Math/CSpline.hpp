#ifndef _CSPLINE
#define _CSPLINE

#include "rstl/static_assert.hpp"
#include "Kyoto/Math/CMayaSpline.hpp"
#include "Kyoto/Math/CMotionSpline.hpp"
#include "Kyoto/Math/CQuaternion.hpp"
#include "rstl/vector.hpp"

// Guessed name. Runtime spline, distinct from the serialized CGameSplineDesc.
class CSpline {
public:
  // Guessed flag names, based on native construction and sampling controls.
  enum EFlags {
    kF_LoopPosition = 0x1,
    kF_LoopLookAt = 0x2,
    kF_UsePositionTimeForLookAt = 0x4,
    kF_UsePositionForLookAt = 0x8,
  };

  CSpline(float duration, uint flags, const CMayaSpline& positionTimeSpline,
          const CMayaSpline& lookAtTimeSpline, CMotionSpline::ESplineType positionType,
          CMotionSpline::ESplineType lookAtType);
  virtual ~CSpline();

  // Guessed name; replaces both motion paths and their position-key orientations.
  void Initialise(const rstl::vector< CVector3f >& positions,
                  const rstl::vector< CQuaternion >& orientations,
                  const rstl::vector< CVector3f >& lookAtPoints);
#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
  // Guessed name; stripped from the link.
  void AddKnot(const CVector3f& position, const CQuaternion& orientation);
#endif

  // Guessed accessor names, recovered from the script-camera callers.
  uint GetPositionKnotCount() const;
  uint GetLookAtKnotCount() const;
  CMotionSpline& PositionSpline();
  CMotionSpline& LookAtSpline();
  const CMotionSpline& GetPositionSpline() const;
  const CMotionSpline& GetLookAtSpline() const;
  CMayaSpline& PositionTimeSpline();
  CMayaSpline& LookAtTimeSpline();
  float GetLength() const;
  float GetDuration() const;
  uint GetFlags() const { return mFlags; }
  float FindClosestLengthOnSpline(float start, const CVector3f& position) const;
  float ValidateLength(float distance) const;
  CVector3f GetPositionByTime(float time) const;
  CVector3f GetPositionByLength(float distance) const;
  CVector3f GetLookAtByTime(float time) const;
  CVector3f GetLookAtByLength(float distance) const;
  CQuaternion GetOrientationByTime(float time) const;
  CQuaternion GetOrientationByLength(float distance) const;

protected:
  // Guessed semantic names, supported by construction and native samplers.
  CMotionSpline mPositionSpline;
  CMayaSpline mPositionTimeSpline;
  CMotionSpline mLookAtSpline;
  CMayaSpline mLookAtTimeSpline;
  rstl::vector< CQuaternion > mOrientations;
  float mDuration;
  uint mFlags;
};
DECLARE_FULL_SIZE_FOR(CSpline, 0x12c)
CHECK_SIZEOF(CSpline, CSpline_FULL_SIZE)

#endif // _CSPLINE
