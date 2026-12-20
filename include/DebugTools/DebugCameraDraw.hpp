#ifndef _DEBUGTOOLS_DEBUGCAMERADRAW
#define _DEBUGTOOLS_DEBUGCAMERADRAW

#include "DebugTools/DebugLightDraw.hpp"
#include "rstl/reserved_vector.hpp"

template < class T >
inline void ResetDebugTrail(rstl::reserved_vector< T, 80 >& points, int& next) {
  // Keep the first sample. Prime's reserved_vector::resize only grows.
  while (points.size() > 1)
    points.pop_back();
  next = 1;
}

template < class T >
inline void AddDebugBreadcrumb(rstl::reserved_vector< T, 80 >& points, int& next, const T& point) {
  if (points.size() < 80)
    points.push_back(point);
  else
    points[next] = point;
  next = (next + 1) % 80;
}

template < class Renderer >
inline void DrawDebugCameraPoint(Renderer& renderer, const CVector3f& position, float radius,
                                 float degrees, const CColor& color) {
  renderer.PrimColor(color);
  DrawDebugWireSphere(renderer, CSphere(position, radius), degrees);
}

template < class Renderer >
inline void DrawDebugCameraLink(Renderer& renderer, const CVector3f& from, const CVector3f& to,
                                const CColor& color) {
  renderer.BeginLineStrip(3);
  renderer.PrimColor(color);
  renderer.PrimVertex(from);
  renderer.PrimVertex(from);
  renderer.PrimVertex(to);
  renderer.EndPrimitive();
}

template < class Renderer >
inline void DrawDebugIdealLookAt(Renderer& renderer, const CVector3f& player,
                                 const CVector3f& target) {
  DrawDebugCameraLink(renderer, player, target, CColor::Purple());
  DrawDebugCameraPoint(renderer, target, 0.3f, 45.f, CColor::Purple());
}

template < class Renderer >
inline void DrawDebugLookAt(Renderer& renderer, const CVector3f& camera, const CVector3f& target,
                            bool debugCamera) {
  if (debugCamera) {
    DrawDebugCameraLink(renderer, camera, target, CColor::Yellow());
    DrawDebugCameraPoint(renderer, camera, 0.3f, 45.f, CColor::Yellow());
  }
  DrawDebugCameraPoint(renderer, target, 0.3f, 45.f, CColor::Yellow());
}

template < class Renderer >
inline void DrawDebugPlayerTrail(Renderer& renderer,
                                 const rstl::reserved_vector< CVector3f, 80 >& points, int first) {
  for (int i = 0; i < points.size(); ++i)
    DrawDebugCameraPoint(renderer, points[(first + i) % 80], 0.2f, 90.f, CColor::Orange());
}

template < class Renderer >
inline void DrawDebugCameraTrail(Renderer& renderer,
                                 const rstl::reserved_vector< CTransform4f, 80 >& transforms,
                                 int first, int count) {
  if (!count)
    return;
  for (int i = 0; i < count; ++i)
    DrawDebugCameraPoint(renderer, transforms[(first + i) % 80].GetTranslation(), 0.2f, 90.f,
                         CColor::Green());
  renderer.BeginLineStrip(2 * count);
  renderer.PrimColor(1.f, 0.5f, 0.5f, 1.f);
  for (int i = 0; i < count; ++i) {
    const CVector3f point = transforms[(first + i) % 80].GetTranslation();
    renderer.PrimVertex(point);
    renderer.PrimVertex(point);
  }
  renderer.EndPrimitive();
}

#endif
