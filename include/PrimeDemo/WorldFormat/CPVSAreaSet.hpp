#ifndef _PRIMEDEMO_CPVSAREASET
#define _PRIMEDEMO_CPVSAREASET

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "rstl/vector.hpp"

class CInputStream;
class CPVSVisOctree;

class CPVSAreaSet {
public:
  CPVSAreaSet(CInputStream& in);
  ~CPVSAreaSet();

  // Null when the set has no octree with this id.
  const CPVSVisOctree* GetVisOctree(uint id) const;

private:
  struct CPVSAreaHolder {
    uint mId;    // Guessed name
    uint mFlags; // Guessed name, not used
    CPVSVisOctree* mOctree;

    CPVSAreaHolder(CInputStream& in);
  };

  rstl::vector< CPVSAreaHolder > mAreas;
};
CHECK_SIZEOF(CPVSAreaSet, 0x10)

#endif // _PRIMEDEMO_CPVSAREASET
