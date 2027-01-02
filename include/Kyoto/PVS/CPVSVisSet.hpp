#ifndef _CPVSVISSET
#define _CPVSVISSET

#include "rstl/RstlVersions.h"

#if RSTL_PRIME1_DEMO
#include "PrimeDemo/Kyoto/PVS/CPVSVisSet.hpp"
#else
#include "rstl/static_assert.hpp"
#include "rstl/auto_ptr.hpp"

enum EPVSVisSetState {
  kVSS_EndOfTree,
  kVSS_NodeFound,
  kVSS_OutOfBounds,
};

class CPVSVisOctree;
class CVector3f;
class CPVSVisSet {
public:
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  CPVSVisSet(int numBits, int numLights, const rstl::auto_ptr< const char >& leafPtr);
#else
  CPVSVisSet(int numBits, int numLights, rstl::auto_ptr< const char > leafPtr);
#endif
  CPVSVisSet(EPVSVisSetState state);

  EPVSVisSetState GetVisible(int index) const;
  EPVSVisSetState GetState() const { return mState; }
  static EPVSVisSetState CombineStates(EPVSVisSetState a, EPVSVisSetState b);

  static inline CPVSVisSet MakeFromMemory(const int numBits, const int numLights,
                                          const rstl::auto_ptr< const char >& leafPtr) {
    return CPVSVisSet(numBits, numLights, leafPtr);
  }

private:
  EPVSVisSetState mState;
  int mNumBits;
  int mNumLights;
  rstl::auto_ptr< const char > mPtr;
};
CHECK_SIZEOF(CPVSVisSet, 0x14);

#endif // RSTL_PRIME1_DEMO

#endif // _CPVSVISSET
