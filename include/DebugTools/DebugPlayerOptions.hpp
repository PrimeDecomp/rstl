#ifndef _DEBUGTOOLS_DEBUGPLAYEROPTIONS
#define _DEBUGTOOLS_DEBUGPLAYEROPTIONS

enum EDebugPlayerOption {
  kDebugNormalTurnFactor,
  kDebugFreeLookTurnFactor,
  kDebugScanFreezesGame,
  kDebugScanRequiresLineOfSight,
  kDebugDashEnabled,
  kDebugUsesTapHold,
  kDebugTapTime,
  kDebugStickXAxisThreshold,
  kDebugDoubleJumpImpulse,
  kDebugHorizDoubleJumpAccel,
  kDebugVerticalDoubleJumpAccel,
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
  kDebugPlayerOptionCount
};

struct SDebugPlayerOption {
  const char* mName;
  float mDefault;
  float mMin;
  float mMax;
  float mStep;

  bool IsToggle() const { return mMin == 0.f && mMax == 1.f && mStep == 1.f; }
};

// Keep the registration order and limits from Corruption's AddDebugOptions.
static const SDebugPlayerOption skDebugPlayerOptions[kDebugPlayerOptionCount] = {
    {"NormalTurnFactor", 1.f, 1.f, 1000.f, 1.f},
    {"FreeLookTurnFactor", 1.f, 1.f, 1000.f, 1.f},
    {"Scan Freezes Game", 0.f, 0.f, 1.f, 1.f},
    {"Scan Requires Line Of Sight", 0.f, 0.f, 1.f, 1.f},
    {"Dash Enabled", 0.f, 0.f, 1.f, 1.f},
    {"Uses Tap/Hold", 0.f, 0.f, 1.f, 1.f},
    {"Tap Time", 0.01f, 0.01f, 10.f, 0.05f},
    {"Stick X-axis threshold", 0.01f, 0.01f, 1.f, 0.05f},
    {"DoubleJumpImpulse", 0.f, 0.f, 100000.f, 1.f},
    {"HorizDoubleJumpAccel", 0.f, 0.f, 100000.f, 1.f},
    {"VerticalDoubleJumpAccel", 0.f, 0.f, 100000.f, 1.f},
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
