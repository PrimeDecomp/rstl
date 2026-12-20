#ifndef _DEBUGTOOLS_DEBUGCOLLISIONDRAW
#define _DEBUGTOOLS_DEBUGCOLLISIONDRAW

#include "Collision/CMaterialList.hpp"
#include "Kyoto/Graphics/CGraphics.hpp"
#include "WorldFormat/CAreaOctTree.hpp"
#include "WorldFormat/CMetroidAreaCollider.hpp"
#include <math.h>

inline CCollisionSurface GetDebugCollisionTriangle(const CAreaOctTree& tree, ushort index) {
#if RSTL_PRIME1
  return tree.GetMasterListTriangle(index);
#else
  return tree.GetTriangle(index);
#endif
}

inline const CVector3f& GetDebugLeafColor(int index) {
  static CVector3f colors[6] = {
      CVector3f(1.f, 0.f, 0.f),   CVector3f(0.f, 1.f, 0.f),   CVector3f(0.f, 0.f, 1.f),
      CVector3f(0.5f, 0.5f, 0.f), CVector3f(0.f, 0.5f, 0.5f), CVector3f(0.5f, 0.f, 0.5f),
  };
  return colors[index % 6];
}

// Draws the box as its two five-vertex rings (the bottom and the top face) and the four
// vertical edges.
template < class Renderer >
inline void DrawDebugOctreeBox(Renderer& renderer, const CAABox& box) {
  const int order[4] = {0, 1, 3, 2};

  renderer.BeginLineStrip(5);
  for (int i = 0; i < 5; ++i) {
    renderer.PrimVertex(box.GetPoint(order[i & 3]));
  }
  renderer.EndPrimitive();

  renderer.BeginLineStrip(5);
  for (int i = 0; i < 5; ++i) {
    renderer.PrimVertex(box.GetPoint(order[i & 3] | 4));
  }
  renderer.EndPrimitive();

  renderer.BeginLines(8);
  for (int i = 0; i < 4; ++i) {
    const CVector3f bottom = box.GetPoint(i);
    const CVector3f top = box.GetPoint(i | 4);
    renderer.PrimVertex(bottom);
    renderer.PrimVertex(top);
  }
  renderer.EndPrimitive();
}

template < class Renderer >
void DrawDebugOctreeNode(Renderer& renderer, const CAreaOctTree::Node& node, int mode, int& count) {
  if (node.GetTreeType() == CAreaOctTree::Node::kTT_Branch) {
    for (int i = 0; i < 8; ++i)
      DrawDebugOctreeNode(renderer, node.GetChild(i), mode, count);
    return;
  }
  if (node.GetTreeType() != CAreaOctTree::Node::kTT_Leaf)
    return;

  ++count;
  if (mode == 1) {
    renderer.PrimColor(0.f, 1.f, 0.f, 1.f);
    DrawDebugOctreeBox(renderer, node.GetBoundingBox());
    return;
  }

  const CVector3f& color = GetDebugLeafColor(count);
  renderer.PrimColor(color.GetX(), color.GetY(), color.GetZ(), 1.f);
  DrawDebugOctreeBox(renderer, node.GetBoundingBox());
  const CAreaOctTree::TriListReference triangles = node.GetTriangleArray();
  const CVector3f center = node.GetBoundingBox().GetCenterPoint();
  for (int i = 0; i < triangles.GetSize(); ++i) {
    const CCollisionSurface surface =
        GetDebugCollisionTriangle(node.GetOwner(), triangles.GetAt(i));
    const CVector3f middle =
        (surface.GetVert(0) + surface.GetVert(1) + surface.GetVert(2)) * (1.f / 3.f);
    renderer.BeginLines(2);
    renderer.PrimVertex(middle);
    renderer.PrimVertex(center);
    renderer.EndPrimitive();
  }
}

inline float GetDebugCollisionBlink() {
  const float phase = static_cast< float >(fmod(CGraphics::GetSecondsMod900(), 10.f)) / 10.f;
  return (1.f + static_cast< float >(sin(6.2831853f * phase))) * 0.5f;
}

template < class Renderer >
inline void DrawDebugCollisionVertices(Renderer& renderer, const CAreaOctTree& tree, uint count) {
  const float blink = GetDebugCollisionBlink();
  for (uint i = 0; i < count; ++i) {
    if ((tree.GetVertMaterial(i) & (1u << kMT_NoEdgeCollision)) != 0)
      renderer.PrimColor(0.f, 0.5f * blink, 1.f, 1.f);
    else
      renderer.PrimColor(blink, 1.f, blink, 1.f);
    const CVector3f& point = tree.GetVert(i);
    // One six-vertex marker per submission stays within GX's 16-bit count.
    renderer.BeginLines(6);
    for (int axis = 0; axis < 3; ++axis) {
      CVector3f offset = CVector3f::Zero();
      offset[axis] = 0.2f;
      renderer.PrimVertex(point - offset);
      renderer.PrimVertex(point + offset);
    }
    renderer.EndPrimitive();
  }
}

template < class Renderer >
inline void DrawDebugCollisionEdges(Renderer& renderer, const CAreaOctTree& tree, uint count) {
  const float blink = GetDebugCollisionBlink();
  for (uint i = 0; i < count; ++i) {
    const CCollisionEdge& edge = tree.GetEdge(i);
    if ((tree.GetEdgeMaterial(i) & (1u << kMT_NoEdgeCollision)) != 0) {
      renderer.PrimColor(0.f, 0.5f * blink, 1.f, 1.f);
    } else {
      renderer.PrimColor(1.f - blink, 1.f, blink, 1.f);
    }
    // Keep individual GX submissions below its 16-bit vertex-count limit.
    renderer.BeginLines(2);
    renderer.PrimVertex(tree.GetVert(edge.GetVertIndex1()));
    renderer.PrimVertex(tree.GetVert(edge.GetVertIndex2()));
    renderer.EndPrimitive();
  }
}

template < class Renderer >
inline void DrawDebugCollisionTriangles(Renderer& renderer, const CAreaOctTree& tree, uint count) {
  const ERglCullMode cull = CGraphics::GetCullMode();
  CGraphics::SetCullMode(kCM_None);
  const CColor floor = CColor::Lerp(CColor::Yellow(), CColor::Black(), 0.5f);
  const CColor wall = CColor::Lerp(CColor::Blue(), CColor::Black(), 0.4f);
  const CColor ceiling = CColor::Lerp(CColor::Grey(), CColor::Black(), 0.3f);
  for (uint i = 0; i < count; ++i) {
    const CCollisionSurface& surface = GetDebugCollisionTriangle(tree, i);
    const CCollisionSurface::TFlags flags = surface.GetSurfaceFlags();
    if ((flags & (1u << kMT_Wall)) != 0)
      renderer.PrimColor(wall);
    else if ((flags & (1u << kMT_Ceiling)) != 0)
      renderer.PrimColor(ceiling);
    else if ((flags & (1u << kMT_Floor)) != 0)
      renderer.PrimColor(floor);
    else
      renderer.PrimColor(CColor::Purple());
    renderer.BeginTriangles(3);
    for (int j = 0; j < 3; ++j)
      renderer.PrimVertex(surface.GetVert(j));
    renderer.EndPrimitive();
  }
  CGraphics::SetCullMode(cull);
}

template < class Renderer >
inline uint DrawDebugCollisionCache(Renderer& renderer, const CAreaCollisionCache& cache) {
  const ERglCullMode cull = CGraphics::GetCullMode();
  CGraphics::SetCullMode(kCM_None);
  renderer.SetModelMatrix(CTransform4f::Identity());
  uint count = 0;
  for (uint i = 0; i < cache.GetNumCaches(); ++i) {
    const CMetroidAreaCollider::COctreeLeafCache& leaves = cache.GetOctreeLeafCache(i);
    const CAreaOctTree& tree = leaves.GetOctTree();
    // Leaf indices are 16-bit; mark them without allocating or changing collision counters.
    uint drawn[2048] = {0};
    for (int j = 0; j < leaves.GetNumLeaves(); ++j) {
      const CAreaOctTree::TriListReference triangles = leaves.GetLeaf(j).GetTriangleArray();
      for (int k = 0; k < triangles.GetSize(); ++k) {
        const ushort index = triangles.GetAt(k);
        const uint bit = 1u << (index & 31);
        if ((drawn[index >> 5] & bit) != 0)
          continue;
        drawn[index >> 5] |= bit;
        ++count;
        const CCollisionSurface& surface = GetDebugCollisionTriangle(tree, index);
        const CCollisionSurface::TFlags flags = surface.GetSurfaceFlags();
        if ((flags & (1u << kMT_Wall)) != 0)
          renderer.PrimColor(0.f, 0.f, 0.6f, 0.5f);
        else if ((flags & (1u << kMT_Ceiling)) != 0)
          renderer.PrimColor(0.35f, 0.35f, 0.35f, 0.5f);
        else if ((flags & (1u << kMT_Floor)) != 0)
          renderer.PrimColor(0.5f, 0.5f, 0.f, 0.5f);
        else
          renderer.PrimColor(1.f, 0.f, 1.f, 0.5f);
        renderer.BeginTriangles(3);
        for (int v = 0; v < 3; ++v)
          renderer.PrimVertex(surface.GetVert(v));
        renderer.EndPrimitive();
      }
    }
  }
  CGraphics::SetCullMode(cull);
  return count;
}

template < class Renderer, class Tree >
inline void DrawDebugTriangleEdges(Renderer& renderer, const Tree& tree, ushort triangle) {
  const ushort* edgeIndices = tree.GetTriangleEdgeIndices(triangle);
  renderer.BeginLines(6);
  for (int j = 0; j < 3; ++j) {
    const ushort index = edgeIndices[j];
    if ((tree.GetEdgeMaterial(index) & (1u << kMT_NoEdgeCollision)) != 0) {
      renderer.PrimColor(1.f, 0.f, 0.f, 1.f);
    } else
      renderer.PrimColor(0.7f, 0.7f, 0.7f, 1.f);
    const CCollisionEdge& edge = tree.GetEdge(index);
    renderer.PrimVertex(tree.GetVert(edge.GetVertIndex1()));
    renderer.PrimVertex(tree.GetVert(edge.GetVertIndex2()));
  }
  renderer.EndPrimitive();
}

template < class Renderer >
inline void DrawDebugTriangleNormal(Renderer& renderer, const CCollisionSurface& surface) {
  const CVector3f center = (surface.GetVert(0) + surface.GetVert(1) + surface.GetVert(2)) / 3.f;
  const CVector3f normal = surface.GetNormal();
  const float length = (surface.GetVert(0) - surface.GetVert(1)).Magnitude();
  renderer.BeginLines(2);
  renderer.PrimColor(0.f, 0.f, 0.f, 1.f);
  renderer.PrimVertex(center);
  renderer.PrimColor(static_cast< float >(fabs(normal.GetX())),
                     static_cast< float >(fabs(normal.GetY())),
                     static_cast< float >(fabs(normal.GetZ())), 1.f);
  renderer.PrimVertex(center + normal * length);
  renderer.EndPrimitive();
}

#endif
