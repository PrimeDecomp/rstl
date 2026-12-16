#ifndef _DEBUGTOOLS_DEBUGRENDEROPTIONS
#define _DEBUGTOOLS_DEBUGRENDEROPTIONS

enum EDebugPVSMode {
  kDebugPVS_Off,
  kDebugPVS_Enabled,
  kDebugPVS_Reversed,
  kDebugPVS_ActorsOnly
};

enum EDebugWireframeMode {
  kDebugWireframe_Normal,
  kDebugWireframe_Models,
  kDebugWireframe_World,
  kDebugWireframe_All,
  kDebugWireframe_NoWorld,
  kDebugWireframe_NoWorldModels
};

inline const char* GetDebugPVSName(int mode) {
  static const char* const names[] = {"OFF [Show All]", "Enabled", "Reversed", "Actors Only"};
  return mode >= kDebugPVS_Off && mode <= kDebugPVS_ActorsOnly ? names[mode] : 0;
}

inline const char* GetDebugWireframeName(int mode) {
  static const char* const names[] = {"Normal",   "Wire Models", "Wire World",
                                      "Wire All", "No World",    "No World, Wire Models"};
  return mode >= kDebugWireframe_Normal && mode <= kDebugWireframe_NoWorldModels ? names[mode] : 0;
}

#endif
