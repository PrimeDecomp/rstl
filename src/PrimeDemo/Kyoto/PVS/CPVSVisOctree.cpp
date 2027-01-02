#include "PrimeDemo/Kyoto/PVS/CPVSVisOctree.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/Streams/CInputStream.hpp"

/*
 * A node is one byte, followed by the offsets of its children except the first:
 *   0x07  the axes that the node splits
 *   0x18  the kind of a leaf
 *   0x60  the size of a child offset
 */
enum EPVSNodeFlags {
  kNF_AxisMask = 0x7,
  kNF_LeafMask = 0x18,
  kNF_LeafAllVisible = 0x8,
  kNF_LeafNoneVisible = 0x10,
  kNF_LeafVisData = 0x18,
  kNF_Offset8 = 0x20,
  kNF_OffsetMask = 0x60,
};

CPVSVisOctree::CPVSVisOctree(CInputStream& in)
: mFileSize(in.ReadLong())
, mBounds(in)
, mNumFeatures(in.ReadLong())
, mVisSet(mNumFeatures)
, mMin(mBounds.GetMinPoint())
, mMax(mBounds.GetMaxPoint()) {
  const uint dataSize = mFileSize - CPVSBounds::GetBoundsFileSize() - 2 * sizeof(uint);
  mOctreeData = rs_new uchar[dataSize];
  in.Get(mOctreeData, dataSize);
}

CPVSVisOctree::~CPVSVisOctree() {
  if (mOctreeData != nullptr) {
    delete[] mOctreeData;
  }
}

void CPVSVisOctree::SetTestPoint(const CVector3f& point) const {
  if (!mBounds.PointInBounds(point)) {
    mVisSet.Reset(true);
    return;
  }

  const uchar* data = mOctreeData;
  mMin = mBounds.GetMinPoint();
  mMax = mBounds.GetMaxPoint();

  uchar node;
  int child;
  while ((child = IterateSearch(node = *data++, point)) != -1) {
    if (child != 0) {
      if ((node & kNF_OffsetMask) == 0) {
        data += CBasics::SwapBytes(reinterpret_cast< const ushort* >(data)[child - 1]);
      } else if (node & kNF_Offset8) {
        data += data[child - 1];
      } else {
        const uchar* offset = data + (child - 1) * 3;
        data += (offset[0] << 16) + (offset[1] << 8) + offset[2];
      }
    }
    if ((node & kNF_OffsetMask) == 0) {
      data += (GetNumChildren(node) - 1) * 2;
    } else if (node & kNF_Offset8) {
      data += GetNumChildren(node) - 1;
    } else {
      data += (GetNumChildren(node) - 1) * 3;
    }
  }

  switch (node & kNF_LeafMask) {
  case kNF_LeafVisData:
    mVisSet.SetFromMemory(data);
    break;
  case kNF_LeafAllVisible:
    mVisSet.Reset(true);
    break;
  case kNF_LeafNoneVisible:
    mVisSet.Reset(false);
    break;
  }
}

int CPVSVisOctree::IterateSearch(uchar octant, const CVector3f& pos) const {
  if (!(octant & kNF_AxisMask)) {
    return -1;
  }

  CVector3f halfExtent = (mMax - mMin) * 0.5f;
  CVector3f center = halfExtent + mMin;

  const float* const centerCoords = center.GetArrayPtr();
  float minX, maxX;
  float minY, maxY;
  float minZ, maxZ;
  bool highX, highY, highZ;
  if (pos[0] > centerCoords[0]) {
    minX = centerCoords[0];
    maxX = mMax[0];
    highX = true;
  } else {
    maxX = centerCoords[0];
    minX = mMin[0];
    highX = false;
  }
  if (pos[1] > centerCoords[1]) {
    minY = centerCoords[1];
    maxY = mMax[1];
    highY = true;
  } else {
    maxY = centerCoords[1];
    minY = mMin[1];
    highY = false;
  }
  if (pos[2] > centerCoords[2]) {
    minZ = centerCoords[2];
    maxZ = mMax[2];
    highZ = true;
  } else {
    maxZ = centerCoords[2];
    minZ = mMin[2];
    highZ = false;
  }

  int xCount = 1;
  int yCount = 1;
  if (octant & 1)
    xCount = 2;
  if (octant & 2)
    yCount = 2;
  mMin = CVector3f(octant & 1 ? minX : mMin[0], octant & 2 ? minY : mMin[1],
                   octant & 4 ? minZ : mMin[2]);
  mMax = CVector3f(octant & 1 ? maxX : mMax[0], octant & 2 ? maxY : mMax[1],
                   octant & 4 ? maxZ : mMax[2]);
  return highX * bool(octant & 1) + highY * xCount * bool(octant & 2) +
         highZ * xCount * yCount * bool(octant & 4);
}

uint CPVSVisOctree::GetNumChildren(uchar octant) const {
  static const uint childCount[8] = {0, 2, 2, 4, 2, 4, 4, 8};
  return childCount[octant & kNF_AxisMask];
}

inline int CPVSBounds::GetBoundsFileSize() { return 2 * sizeof(CVector3f); }
