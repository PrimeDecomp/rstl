#ifndef _PRIMEDEMO_CPVSVISSET
#define _PRIMEDEMO_CPVSVISSET

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "rstl/vector.hpp"

// One visibility bit for each feature.
class CPVSVisSet {
public:
  CPVSVisSet(int numFeatures) : mNumFeatures(numFeatures), mNumVisibleFeatures(0) {
    mVisData.resize((numFeatures + 7) / 8);
  }

  void Reset(bool visible);
  bool GetVisible(int feature) const;
  void SetVisible(int feature, bool visible);
  void SetFromMemory(const uchar* data);

  int GetNumFeatures() const { return mNumFeatures; }
  int GetNumVisibleFeatures() const { return mNumVisibleFeatures; }

private:
  int mNumFeatures;
  int mNumVisibleFeatures;
  rstl::vector< uchar > mVisData;
};
CHECK_SIZEOF(CPVSVisSet, 0x18)

#endif // _PRIMEDEMO_CPVSVISSET
