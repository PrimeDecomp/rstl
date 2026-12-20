#ifndef _DEBUGTOOLS_DEBUGSCRIPTOPTIONS
#define _DEBUGTOOLS_DEBUGSCRIPTOPTIONS

#include "rstl/RstlVersions.h"

enum EDebugScriptOption {
  kDebugScriptLevel,
  kDebugScriptSender,
  kDebugScriptTarget,
  kDebugScriptType,
  kDebugScriptExcludeType,
  kDebugScriptState,
  kDebugScriptExcludeState,
  kDebugScriptFilterCount
};

struct SDebugScriptOption {
  const char* mName;
  const char* const* mChoices;
  int mCount;

  const char* ChoiceName(int index) const {
    return index >= 0 && index < mCount ? mChoices[index] : 0;
  }
};

static const char* const skDebugScriptLevels[] = {"Off", "Events", "Events + Damage", "All"};
static const char* const skDebugScriptEntities[] = {
    "Any", "Actor", "Player", "Trigger", "Platform", "Patterned", "Camera", "CameraHint",
    "PlayerHint",
#if !RSTL_PRIME1
    "ControlHint",
#endif
    "Weapon", "Door", "Dock", "Effect", "LayerController", "Waypoint", "Sound",
};
static const char* const skDebugScriptMessages[] = {
    "Any", "Action", "Activate", "Deactivate", "Increment", "Decrement", "Start", "Stop", "SetToZero",
#if RSTL_PRIME1
    "Touched",
#elif RSTL_CORRUPTION
    "Entered",
#else
    "HitObject",
#endif
    "Damage", "EnteredFluid", "ExitedFluid", "InsideFluid",
};
static const char* const skDebugScriptStates[] = {
    "Any", "Active", "Arrive", "Damage", "Dead", "Entered", "Exited", "Inside", "MaxReached", "Zero",
};

static const SDebugScriptOption skDebugScriptOptions[kDebugScriptFilterCount] = {
    {"Script msg Debugger", skDebugScriptLevels, 4},
    {"Script msg Sender", skDebugScriptEntities, sizeof(skDebugScriptEntities) / sizeof(const char*)},
    {"Script msg Target", skDebugScriptEntities, sizeof(skDebugScriptEntities) / sizeof(const char*)},
    {"Script msg Type", skDebugScriptMessages, 14},
    {"Script msg Exclude Type", skDebugScriptMessages, 14},
    {"Script msg State", skDebugScriptStates, 10},
    {"Script msg Exclude State", skDebugScriptStates, 10},
};

inline const char* GetDebugScriptChoice(int option, int choice) {
  if (choice == 0 && (option == kDebugScriptExcludeType || option == kDebugScriptExcludeState))
    return "None";
  return skDebugScriptOptions[option].ChoiceName(choice);
}

#endif
