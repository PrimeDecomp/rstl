#ifndef _DEBUGTOOLS_DEBUGENVFXOPTIONS
#define _DEBUGTOOLS_DEBUGENVFXOPTIONS

enum EDebugEnvFxOption {
  kDebugEnvFxEnable,
  kDebugEnvFxVisorDrops,
  kDebugEnvFxCells,
  kDebugEnvFxOptionCount
};

struct SDebugEnvFxOption {
  const char* mName;
  bool mDefault;
};

static const SDebugEnvFxOption skDebugEnvFxOptions[kDebugEnvFxOptionCount] = {
    {"Enable", true},
    {"Enable Visor Drops", true},
    {"Enable Cell Debug Drawing", false},
};

#endif
