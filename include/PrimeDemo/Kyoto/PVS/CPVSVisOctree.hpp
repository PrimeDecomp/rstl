#ifndef _PRIMEDEMO_CPVSVISOCTREE
#define _PRIMEDEMO_CPVSVISOCTREE

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Math/CVector3f.hpp"
#include "PrimeDemo/Kyoto/PVS/CPVSBounds.hpp"
#include "PrimeDemo/Kyoto/PVS/CPVSVisSet.hpp"

class CInputStream;

class CPVSVisOctree {
public:
  CPVSVisOctree(CInputStream& in);
  ~CPVSVisOctree();

  // Finds the leaf at the point and updates GetVisData() with its features.
  void SetTestPoint(const CVector3f& point) const;
  uint GetNumChildren(uchar node) const;

  int GetNumFeatures() const { return mNumFeatures; }
  const CPVSVisSet& GetVisData() const { return mVisSet; }

private:
  int IterateSearch(uchar node, const CVector3f& pos) const;

  int mFileSize; // Guessed name
  CPVSBounds mBounds;
  int mNumFeatures;
  uchar* mOctreeData;
  mutable CPVSVisSet mVisSet;
  uint mCurrentNodeOffset; // Guessed name, not used
  mutable CVector3f mMin;
  mutable CVector3f mMax;
};
CHECK_SIZEOF(CPVSVisOctree, 0x5c)

#endif // _PRIMEDEMO_CPVSVISOCTREE
