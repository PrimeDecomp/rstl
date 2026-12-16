#ifndef _DEBUGTOOLS_DEBUGGUIOPTIONS
#define _DEBUGTOOLS_DEBUGGUIOPTIONS

enum EDebugGuiOption {
  kDebugDisableHUD,
  kDebugEnableTargeting,
  kDebugEnableAutoMapper,
  kDebugEnableVisors,
  kDebugFaceReflectionWidth,
  kDebugFaceReflectionHeight,
  kDebugFaceReflectionPositionY,
  kDebugFaceReflectionPositionZ,
  kDebugFaceReflectionAspectRatio,
  kDebugGuiOptionCount
};

// Face reflection values are integer indices. Each game converts them to camera units.
struct SDebugGuiOption {
  const char* mName;
  int mMax;
};

static const SDebugGuiOption skDebugGuiOptions[kDebugGuiOptionCount] = {
    {"Disable HUD", 1},
    {"Enable Targeting", 1},
    {"Enable AutoMapper", 1},
    {"Enable Visors", 1},
    {"Face Reflection Width", 20},
    {"Face Reflection Height", 20},
    {"Face Reflection PositionY", 9},
    {"Face Reflection PositionZ", 20},
    {"Face Reflection Aspect Ratio", 20},
};

#endif
