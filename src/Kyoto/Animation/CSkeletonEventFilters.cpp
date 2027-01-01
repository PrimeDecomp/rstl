#include "Kyoto/Animation/CSkeletonEventFilters.hpp"

CSkeletonEventFilters::CSkeletonEventFilters(const int count, int mask) : mMasks(count, mask) {}

int CSkeletonEventFilters::GetMask(const CSegId& id) const {
  const uint index = id.val();
  return index < static_cast< uint >(mMasks.size()) ? mMasks[index] : 0;
}

void CSkeletonEventFilters::SetAllFilters(int mask) {
  const uint count = mMasks.size();
  for (uint i = 0; i < count; ++i) {
    int& value = mMasks[i];
    value = mask;
  }
}

#if RSTL_RETAIL_CORRUPTION
void CSkeletonEventFilters::AllFiltersBitwiseOR(int mask) {
  const uint count = mMasks.size();
  for (uint i = 0; i < count; ++i) {
    int& value = mMasks[i];
    value |= mask;
  }
}

void CSkeletonEventFilters::AllFiltersBitwiseAND(int mask) {
  const uint count = mMasks.size();
  for (uint i = 0; i < count; ++i) {
    int& value = mMasks[i];
    value &= mask;
  }
}
#endif
