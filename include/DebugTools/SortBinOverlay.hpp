#ifndef _DEBUGTOOLS_SORTBINOVERLAY
#define _DEBUGTOOLS_SORTBINOVERLAY

// Optional sort-bin occupancy graph for debug builds.
#ifndef ENABLE_SORT_BIN_OVERLAY
#define ENABLE_SORT_BIN_OVERLAY 0
#endif

#if defined(ENABLE_DEBUG_TOOLS) && ENABLE_SORT_BIN_OVERLAY
#include "Kyoto/Graphics/CGraphics.hpp"

template < class Renderer >
inline void DrawSortBins(Renderer& renderer, const int* sizes, int count, int peak, float right) {
  if (peak == 0 || count == 0)
    return;
  const float width = (right - 16.f) / count;
  renderer.PrimColor(CColor::White());
  for (int i = 0; i < count; ++i) {
    if (sizes[i] == 0)
      continue;
    const float x = 16.f + i * width;
    const float top = 32.f + 24.f * sizes[i] / peak;
    renderer.BeginTriangleStrip(4);
    renderer.PrimVertex(CVector3f(x, 0.f, 32.f));
    renderer.PrimVertex(CVector3f(x + width * 0.8f, 0.f, 32.f));
    renderer.PrimVertex(CVector3f(x, 0.f, top));
    renderer.PrimVertex(CVector3f(x + width * 0.8f, 0.f, top));
    renderer.EndPrimitive();
  }
}

template < class Renderer, class Buckets >
inline void DrawSortBinOverlay(Renderer& renderer, const Buckets& buckets) {
  int sizes[50];
  int peak = 0;
  const int count = buckets.size();
  if (count > 50)
    return;
  for (int i = 0; i < count; ++i) {
    sizes[i] = buckets[i].size();
    if (sizes[i] > peak)
      peak = sizes[i];
  }
  if (!peak)
    return;

  const CGraphics::CProjectionState projection = CGraphics::GetProjectionState();
  const CTransform4f view = CGraphics::GetViewMatrix();
  const CTransform4f model = CGraphics::GetModelMatrix();
  const ERglCullMode cull = CGraphics::GetCullMode();
  const CViewport& viewport = CGraphics::GetViewport();
  CGraphics::SetOrtho(0.f, viewport.mWidth, viewport.mHeight, 0.f, -1.f, 1.f);
  CGraphics::SetViewPointMatrix(CTransform4f::Identity());
  CGraphics::SetModelMatrix(CTransform4f::Identity());
  CGraphics::SetCullMode(kCM_None);
  renderer.SetDepthReadWrite(false, false);
  renderer.SetBlendMode_AlphaBlended();
  DrawSortBins(renderer, sizes, count, peak, viewport.mWidth - 16.f);
  CGraphics::SetProjectionState(projection);
  CGraphics::SetViewPointMatrix(view);
  CGraphics::SetModelMatrix(model);
  CGraphics::SetCullMode(cull);
}
#endif
#endif
