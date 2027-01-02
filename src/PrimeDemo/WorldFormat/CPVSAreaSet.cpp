#include "PrimeDemo/WorldFormat/CPVSAreaSet.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#include "PrimeDemo/Kyoto/PVS/CPVSVisOctree.hpp"

CPVSAreaSet::CPVSAreaSet(CInputStream& in) {
  const uint count = in.ReadLong();
  mAreas.reserve(count);
  for (uint i = 0; i < count; ++i) {
    mAreas.push_back(CPVSAreaHolder(in));
  }
}

CPVSAreaSet::~CPVSAreaSet() {
  for (int i = 0; i < mAreas.size(); ++i) {
    delete mAreas[i].mOctree;
  }
}

const CPVSVisOctree* CPVSAreaSet::GetVisOctree(uint id) const {
  for (int i = 0; i < mAreas.size(); ++i) {
    if (id == mAreas[i].mId) {
      return mAreas[i].mOctree;
    }
  }
  return nullptr;
}

CPVSAreaSet::CPVSAreaHolder::CPVSAreaHolder(CInputStream& in)
: mId(0), mFlags(0), mOctree(rs_new CPVSVisOctree(in)) {}
