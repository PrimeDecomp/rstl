#ifndef _CFMODSAMPLESUPPORT
#define _CFMODSAMPLESUPPORT

#include "FMOD/fmod.hpp"
#include "rstl/types.h"

struct SObjectTag;

class CFMODSampleSupport { // Guessed name
public:
  // Guessed name
  static FMOD::Sound* CreateSoundFromMemory(FMOD::System* system, const void* data, int length,
                                            FMOD_MODE mode, const SObjectTag& tag);
};

#endif // _CFMODSAMPLESUPPORT
