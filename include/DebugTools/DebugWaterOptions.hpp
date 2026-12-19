#ifndef _DEBUGTOOLS_DEBUGWATEROPTIONS
#define _DEBUGTOOLS_DEBUGWATEROPTIONS

enum EDebugWaterOption {
  kDebugWaterEnable,
  kDebugWaterRefraction,
  kDebugWaterLightMap,
  kDebugWaterColorMap,
  kDebugWaterColorWarpMap,
  kDebugWaterGlossMap,
  kDebugWaterEnvMap,
  kDebugWaterFogOverWater,
  kDebugWaterOptionCount
};

struct SDebugWaterOption {
  const char* mName;
  bool mDefault;
};

static const SDebugWaterOption skDebugWaterOptions[kDebugWaterOptionCount] = {
    {"Enable", true},
    {"Refraction", true},
    {"Light map", true},
    {"Color map", true},
    {"Color warp map", true},
    {"Gloss map", true},
    {"Env map", true},
    {"Fog over water", true},
};

#endif
