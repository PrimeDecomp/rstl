#include "PrimeDemo/Kyoto/PVS/CPVSVisSet.hpp"

void CPVSVisSet::Reset(bool visible) {
  for (int i = 0; i < mNumFeatures; ++i) {
    SetVisible(i, visible);
  }
}

bool CPVSVisSet::GetVisible(int feature) const {
  return mVisData[feature / 8] & (1 << (feature % 8));
}

void CPVSVisSet::SetVisible(int feature, bool visible) {
  const int bit = feature % 8;
  if (visible) {
    if (!GetVisible(feature)) {
      ++mNumVisibleFeatures;
    }
    mVisData[feature / 8] |= 1 << bit;
  } else {
    if (GetVisible(feature) == true) {
      --mNumVisibleFeatures;
    }
    mVisData[feature / 8] &= ~(1 << bit);
  }
}

void CPVSVisSet::SetFromMemory(const uchar* data) {
  for (int i = 0; i < mVisData.size(); ++i) {
    mVisData[i] = *data++;
  }
  mNumVisibleFeatures = 0;
  for (int i = 0; i < mNumFeatures; ++i) {
    if (GetVisible(i) == true) {
      ++mNumVisibleFeatures;
    }
  }
}
