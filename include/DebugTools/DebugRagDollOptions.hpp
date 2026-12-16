#ifndef _DEBUGTOOLS_DEBUGRAGDOLLOPTIONS
#define _DEBUGTOOLS_DEBUGRAGDOLLOPTIONS

#include "rstl/RstlVersions.h"

enum EDebugRagDollOption {
  kDebugShowRagdolls,
  kDebugIsStaticSpeed,
  kDebugMinImpactSoundSpeed,
  kDebugImpactVolumePerSpeed,
  kDebugMinImpactVolume,
  kDebugMinImpactInterval,
#if RSTL_ECHOES_GC
  kDebugPlayerImpactSpeed,
  kDebugPlayerImpactVolume,
#endif
  kDebugRagDollOptionCount
};

struct SDebugRagDollOption {
  const char* mName;
  float mDefault;
  float mMin;
  float mMax;
  float mStep;
};

static const char* const skDebugRagDollModes[] = {"OFF", "Show sticks", "Show sticks and spheres"};

static const SDebugRagDollOption skDebugRagDollOptions[kDebugRagDollOptionCount] = {
    {"Show Ragdolls", 0.f, 0.f, 2.f, 1.f},
    {"Is Static Speed", 0.5f, 0.f, 10.f, 0.05f},
#if RSTL_PRIME1
    {"Min Impact Sound speed", 2.5f, 0.f, 100.f, 0.5f},
#else
    {"Min Impact Sound speed", 18.f, 0.f, 100.f, 0.5f},
#endif
    {"Impact volume per speed", 25.f, 0.f, 30.f, 0.1f},
#if RSTL_PRIME1
    {"Min impact volume", 127.f, 0.f, 127.f, 1.f},
#else
    {"Min impact volume", 105.f, 0.f, 255.f, 1.f},
#endif
    {"Min impact interval", 0.222f, 0.f, 1.f, 0.01f},
#if RSTL_ECHOES_GC
    {"Player impact sound speed", 2.5f, 0.f, 100.f, 0.5f},
    {"Player impact volume cap", 127.f, 0.f, 127.f, 1.f},
#endif
};

#endif
