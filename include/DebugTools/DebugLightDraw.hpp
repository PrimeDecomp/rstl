#ifndef _DEBUGTOOLS_DEBUGLIGHTDRAW
#define _DEBUGTOOLS_DEBUGLIGHTDRAW

#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Math/CRelAngle.hpp"
#include "Kyoto/Math/CSphere.hpp"
#include "Kyoto/Math/CTransform4f.hpp"
#include <math.h>

inline float DebugLightScale(const CVector3f& position, float size) {
  if (size < 0.f)
    return (position - CGraphics::GetViewMatrix().GetTranslation()).Magnitude() / 40.f;
  return size / 40.f;
}

template < class Renderer >
inline void DrawDebugPointLight(Renderer& renderer, const CTransform4f& xf, const CColor& color,
                                float size) {
  const CVector3f position = xf.GetTranslation();
  CTransform4f model = CGraphics::GetViewMatrix().GetRotation();
  model.SetTranslation(position);
  renderer.SetModelMatrix(model * CTransform4f::Scale(DebugLightScale(position, size)));
  renderer.BeginLines(28);
  renderer.PrimColor(color);
  CVector3f ring[10];
  for (int i = 0; i < 10; ++i) {
    const float angle = CRelAngle::FromDegrees(36.f * float(i)).AsRadians();
    ring[i] = CVector3f(cos(angle), 0.f, sin(angle));
  }
  for (int i = 0; i < 10; ++i) {
    renderer.PrimVertex(ring[i]);
    renderer.PrimVertex(ring[(i + 1) % 10]);
  }
  renderer.PrimVertex(CVector3f(1.4f, 0.f, 1.4f));
  renderer.PrimVertex(CVector3f(-1.4f, 0.f, -1.4f));
  renderer.PrimVertex(CVector3f(1.4f, 0.f, -1.4f));
  renderer.PrimVertex(CVector3f(-1.4f, 0.f, 1.4f));
  renderer.PrimVertex(CVector3f(0.f, 0.f, 1.4f));
  renderer.PrimVertex(CVector3f(0.f, 0.f, -1.4f));
  renderer.PrimVertex(CVector3f(1.4f, 0.f, 0.f));
  renderer.PrimVertex(CVector3f(-1.4f, 0.f, 0.f));
  renderer.PrimColor(CColor::White());
  renderer.EndPrimitive();
}

template < class Renderer >
inline void DrawDebugLocalAmbientLight(Renderer& renderer, const CTransform4f& xf,
                                       const CColor& color, float size) {
  const CVector3f position = xf.GetTranslation();
  CTransform4f model = CGraphics::GetViewMatrix().GetRotation();
  model.SetTranslation(position);
  renderer.SetModelMatrix(model * CTransform4f::Scale(DebugLightScale(position, size)));
  renderer.BeginLines(36);
  renderer.PrimColor(color);
  CVector3f ring[10];
  for (int i = 0; i < 10; ++i) {
    const float angle = CRelAngle::FromDegrees(36.f * float(i)).AsRadians();
    ring[i] = CVector3f(sin(angle), 0.f, cos(angle));
  }
  for (int i = 0; i < 10; ++i) {
    renderer.PrimVertex(ring[i]);
    renderer.PrimVertex(ring[(i + 1) % 10]);
  }
  for (int i = 0; i < 8; ++i) {
    const float angle = CRelAngle::FromDegrees(45.f * float(i)).AsRadians();
    const CVector3f point(cos(angle), 0.f, sin(angle));
    renderer.PrimVertex(point);
    renderer.PrimVertex(point + point * 0.4f);
  }
  renderer.PrimColor(CColor::White());
  renderer.EndPrimitive();
}

template < class Renderer >
inline void DrawDebugArrow(Renderer& renderer, const CTransform4f& xf, const CColor& color) {
  renderer.SetModelMatrix(xf);
  renderer.BeginLines(8);
  renderer.PrimColor(color);
  renderer.PrimVertex(CVector3f(0.f, -2.5f, 0.f));
  renderer.PrimVertex(CVector3f(0.f, 1.5f, 0.f));
  const CVector3f head[3] = {CVector3f(1.f, 1.5f, 0.f), CVector3f(0.f, 2.5f, 0.f),
                             CVector3f(-1.f, 1.5f, 0.f)};
  for (int i = 0; i < 3; ++i) {
    renderer.PrimVertex(head[i]);
    renderer.PrimVertex(head[(i + 1) % 3]);
  }
  renderer.PrimColor(CColor::White());
  renderer.EndPrimitive();
}

template < class Renderer >
inline void DrawDebugDirectionalLight(Renderer& renderer, const CTransform4f& xf,
                                      const CColor& color) {
  const CVector3f offsets[4] = {CVector3f::Zero(), CVector3f(0.f, 0.f, -1.f),
                                CVector3f(-1.f, 0.f, 1.f), CVector3f(1.f, 0.f, 1.f)};
  const CTransform4f rotations[4] = {CTransform4f::Identity(), CTransform4f::Identity(),
                                     CTransform4f::RotateY(CRelAngle::FromDegrees(120.f)),
                                     CTransform4f::RotateY(CRelAngle::FromDegrees(-120.f))};
  for (int i = 0; i < 4; ++i) {
    CTransform4f arrow = rotations[i];
    arrow.SetTranslation(offsets[i]);
    DrawDebugArrow(renderer, xf * arrow, color);
  }
}

template < class Renderer >
inline void DrawDebugSpotLight(Renderer& renderer, const CTransform4f& xf, const CColor& color,
                               float cutoff) {
  const float radius = 7.f * float(tan(CRelAngle::FromDegrees(cutoff * 0.5f).AsRadians()));
  renderer.SetModelMatrix(xf);
  renderer.BeginLines(52);
  renderer.PrimColor(color);
  for (int i = 0; i < 20; ++i) {
    const float angle = CRelAngle::FromDegrees(18.f * float(i)).AsRadians();
    const float next = angle + CRelAngle::FromDegrees(18.f).AsRadians();
    renderer.PrimVertex(CVector3f(radius * float(cos(angle)), 7.f, radius * float(sin(angle))));
    renderer.PrimVertex(CVector3f(radius * float(cos(next)), 7.f, radius * float(sin(next))));
  }
  const float corner = radius * float(cos(CRelAngle::FromDegrees(45.f).AsRadians()));
  const CVector3f corners[4] = {CVector3f(corner, 7.f, corner), CVector3f(corner, 7.f, -corner),
                                CVector3f(-corner, 7.f, corner), CVector3f(-corner, 7.f, -corner)};
  for (int i = 0; i < 4; ++i) {
    renderer.PrimVertex(CVector3f::Zero());
    renderer.PrimVertex(corners[i]);
  }
  renderer.PrimVertex(CVector3f::Zero());
  renderer.PrimVertex(CVector3f(0.f, 7.5f, 0.f));
  renderer.PrimVertex(CVector3f(0.f, 7.f, -0.5f));
  renderer.PrimVertex(CVector3f(0.f, 7.f, 0.5f));
  renderer.PrimColor(CColor::White());
  renderer.EndPrimitive();
}

template < class Renderer >
inline void DrawDebugWireSphere(Renderer& renderer, const CSphere& sphere, float degrees) {
  const CVector3f& center = sphere.GetCenter();
  const float radius = sphere.GetRadius();

  renderer.SetModelMatrix(CTransform4f::Identity());

  if (degrees < 1.f || degrees > 180.f) {
    return;
  }
  const uint cells = 360 / static_cast< int >(degrees);
  const float step = 0.017453292f * degrees;
  for (uint i = 0; i < cells; ++i) {
    const float latitude0 = step * static_cast< float >(i);
    const float latitude1 = latitude0 + step;
    const float ring0 = radius * static_cast< float >(cos(latitude0));
    const float height0 = center.GetZ() + radius * static_cast< float >(sin(latitude0));
    const float ring1 = radius * static_cast< float >(cos(latitude1));
    const float height1 = center.GetZ() + radius * static_cast< float >(sin(latitude1));

    float longitude0 = 0.f;
    for (uint j = 0; j < cells; ++j) {
      const float longitude1 = longitude0 + step;
      const float cosLongitude0 = static_cast< float >(cos(longitude0));
      const float sinLongitude0 = static_cast< float >(sin(longitude0));
      const float cosLongitude1 = static_cast< float >(cos(longitude1));
      const float sinLongitude1 = static_cast< float >(sin(longitude1));

      renderer.BeginLineStrip(3);
      renderer.PrimVertex(CVector3f(center.GetX() + ring0 * cosLongitude0,
                                    center.GetY() + ring0 * sinLongitude0, height0));
      renderer.PrimVertex(CVector3f(center.GetX() + ring0 * cosLongitude1,
                                    center.GetY() + ring0 * sinLongitude1, height0));
      renderer.PrimVertex(CVector3f(center.GetX() + ring1 * cosLongitude1,
                                    center.GetY() + ring1 * sinLongitude1, height1));
      renderer.EndPrimitive();
      longitude0 = longitude1;
    }
  }
}

#endif
