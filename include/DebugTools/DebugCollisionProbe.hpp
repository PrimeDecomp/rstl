#ifndef _DEBUGTOOLS_DEBUGCOLLISIONPROBE
#define _DEBUGTOOLS_DEBUGCOLLISIONPROBE

#include "Collision/CCollidableAABox.hpp"
#include "Collision/CCollidableSphere.hpp"
#include "Collision/CRayCastResult.hpp"
#include "DebugTools/DebugCollisionDraw.hpp"
#include "DebugTools/DebugLightDraw.hpp"

inline CAABox GetDebugSweepBounds(const CVector3f& origin, const CVector3f& end) {
  const CVector3f extent(1.f, 1.f, 1.f);
  CAABox bounds(origin - extent, origin + extent);
  bounds.AccumulateBounds(end - extent);
  bounds.AccumulateBounds(end + extent);
  return bounds;
}

template < class Renderer >
inline void DrawDebugCollisionLine(Renderer& renderer, const CVector3f& start, const CVector3f& end,
                                   const CColor& color) {
  renderer.PrimColor(color);
  renderer.BeginLines(2);
  renderer.PrimVertex(start);
  renderer.PrimVertex(end);
  renderer.EndPrimitive();
}

// Compare a solid ray with a unit box or sphere swept through the same near list.
template < class Collision, class Renderer, class Manager, class List, class Id >
void DrawDebugCollisionProbe(Renderer& renderer, const Manager& mgr, CAreaCollisionCache& cache,
                             const List& nearList, Id id, const CMaterialFilter& filter,
                             const CVector3f& origin, const CVector3f& direction, float length,
                             bool sphereTest, float& rayDistance, float& sweepDistance) {
  const CVector3f extent(1.f, 1.f, 1.f);
  rayDistance = -1.f;
  sweepDistance = -1.f;
  renderer.SetModelMatrix(CTransform4f::Identity());
  const CRayCastResult ray =
      mgr.RayWorldIntersection(id, origin, direction, length, filter, nearList);
  if (ray.IsValid()) {
    rayDistance = ray.GetTime();
    DrawDebugCollisionLine(renderer, origin, ray.GetPoint(), CColor::Red());
    DrawDebugCollisionLine(renderer, ray.GetPoint(), ray.GetPoint() + ray.GetPlane().GetNormal(),
                           CColor::Yellow());
  } else {
    DrawDebugCollisionLine(renderer, origin, origin + direction * length, CColor::Green());
  }

  CCollisionInfo info;
  double distance = length;
  bool hit;
  if (sphereTest) {
    const CCollidableSphere sphere(CSphere(origin, 1.f), CMaterialList(kMT_Solid));
    hit = Collision::DetectCollision_Cached_Moving(mgr, cache, sphere, CTransform4f::Identity(),
                                                   CMaterialFilter::GetPassEverything(), nearList,
                                                   direction, id, info, distance);
  } else {
    const CCollidableAABox box(CAABox(-extent, extent), CMaterialList(kMT_Solid));
    hit = Collision::DetectCollision_Cached_Moving(mgr, cache, box, CTransform4f::Translate(origin),
                                                   CMaterialFilter::GetPassEverything(), nearList,
                                                   direction, id, info, distance);
  }
  const CVector3f end = origin + direction * float(hit ? distance : length);
  renderer.PrimColor(hit ? 1.f : 0.f, hit ? 0.f : 1.f, 1.f, 1.f);
  if (sphereTest)
    DrawDebugWireSphere(renderer, CSphere(end, 1.f), 30.f);
  else
    DrawDebugOctreeBox(renderer, CAABox(end - extent, end + extent));
  if (hit) {
    sweepDistance = float(distance);
    DrawDebugCollisionLine(renderer, info.GetPoint(), info.GetPoint() + info.GetNormalLeft(),
                           CColor::Yellow());
  }
}

#endif
