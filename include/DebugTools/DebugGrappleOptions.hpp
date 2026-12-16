#ifndef _DEBUGTOOLS_DEBUGGRAPPLEOPTIONS
#define _DEBUGTOOLS_DEBUGGRAPPLEOPTIONS

enum EDebugGrappleOption {
  kDebugGrappleDistance,
  kDebugGrappleBeamLength,
  kDebugGrappleSwingTime,
  kDebugGrappleMaxVelocity,
  kDebugGrapplePullCloseDistance,
  kDebugGrapplePullDampenDistance,
  kDebugGrapplePullVelocity,
  kDebugGrappleTurnRate,
  kDebugGrappleJumpForce,
  kDebugGrappleHoldOrbitButton,
  kDebugGrappleTurnControlsReversed,
  kDebugGrappleControlScheme,
  kDebugGrappleCount
};

struct SDebugGrappleOption {
  const char* mName;
  float mDefault;
  float mMin;
  float mMax;
  float mStep;

  bool IsToggle() const { return mMin == 0.f && mMax == 1.f && mStep == 1.f; }
};

// Keep the registration order and limits from Corruption's AddDebugOptions.
static const SDebugGrappleOption skDebugGrappleOptions[kDebugGrappleCount] = {
    {"Distance", 1.f, 0.1f, 100.f, 0.1f},
    {"BeamLength", 1.f, 0.1f, 100.f, 0.1f},
    {"SwingTime", 1.f, 0.1f, 10.f, 0.1f},
    {"MaxVelocity", 1.f, 0.1f, 100.f, 0.1f},
    {"PullCloseDistance", 1.f, 0.1f, 100.f, 0.1f},
    {"PullDampenDistance", 1.f, 0.1f, 100.f, 0.1f},
    {"PullVelocity", 1.f, 0.1f, 100.f, 0.1f},
    {"TurnRate", 30.f, 0.1f, 360.f, 0.1f},
    {"JumpForce", 1.f, 0.1f, 100.f, 0.1f},
    {"HoldOrbitButton", 0.f, 0.f, 1.f, 1.f},
    {"TurnControlsReversed", 1.f, 0.f, 1.f, 1.f},
    {"ControlScheme", 0.f, 0.f, 2.f, 1.f},
};

#endif
