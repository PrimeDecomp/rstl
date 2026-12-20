#ifndef _DEBUGTOOLS_DEBUGLIGHTINGOPTIONS
#define _DEBUGTOOLS_DEBUGLIGHTINGOPTIONS

enum EDebugLightingOption {
  kDebugFullBrightActors,
  kDebugFullBrightWorld,
  kDebugDrawAreaLights,
  kDebugUseNewWorldLights,
  kDebugDrawDynamicLights,
  kDebugRenderWorldShadow,
  kDebugLightingOptionCount
};

struct SDebugLightingOption {
  const char* mName;
  bool mDefault;
};

static const SDebugLightingOption skDebugLightingOptions[kDebugLightingOptionCount] = {
    {"Full Bright Actors", false},  {"Full Bright World", false},   {"Draw Area Lights", false},
    {"Use new world lights", true}, {"Draw dynamic lights", false}, {"Render World Shadow", true},
};

static const char* const skDebugDynamicLightModes[] = {"OFF", "ON", "ON With Z"};

#endif
