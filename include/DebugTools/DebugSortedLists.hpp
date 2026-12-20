#ifndef _DEBUGTOOLS_DEBUGSORTEDLISTS
#define _DEBUGTOOLS_DEBUGSORTEDLISTS

#include "Kyoto/Math/CAABox.hpp"
#include <dolphin/os.h>

template < class List, class Node, class Manager, class Actor >
void DumpDebugSortedLists(const Manager& manager, const char* (*name)(const Actor&)) {
  static const char* names[] = {"MinX", "MinY", "MinZ", "MaxX", "MaxY", "MaxZ"};
  for (int axis = 0; axis < 6; ++axis) {
    const List& list = manager.GetList(axis);
    OSReport("%s: %u entries\n", names[axis], uint(list.mSize));
    for (uint i = 0; i < uint(list.mSize); ++i) {
      const Node& node = manager.GetNode(list.mIds[i]);
      const CVector3f& point = axis < 3 ? node.mBox.GetMinPoint() : node.mBox.GetMaxPoint();
      OSReport("%u: %04x %.6f %s\n", i, node.mActor->GetUniqueId().Value(), point[axis % 3],
               name(*node.mActor));
    }
  }
}

#endif
