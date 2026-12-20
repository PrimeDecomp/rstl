#ifndef _DEBUGTOOLS_DEBUGFRAMEBARS
#define _DEBUGTOOLS_DEBUGFRAMEBARS

#include "Kyoto/Graphics/CGraphics.hpp"

template < class Renderer >
void DrawDebugFrameBars(Renderer* renderer, const CViewport& viewport, int mode,
                        float updateFrames, float cpuFrames, float gpuFrames) {
  if (!mode)
    return;
  const float width = viewport.mWidth * 0.4f;
  const float barFrames = 1.5f;
  for (int row = 0; row < 2; ++row) {
    if ((row == 0 && mode == 2) || (row == 1 && mode == 1))
      continue;
    const float draw = row == 0 ? cpuFrames : gpuFrames;
    const bool slow = updateFrames + draw > 1.125f;
    const float times[] = {updateFrames, draw, barFrames};
    float left = viewport.mLeft + 12.f;
    const float right = left + width;
    const float y = viewport.mTop + 12.f + row * 8.f;
    for (int part = 0; part < 3; ++part) {
      float end = left + width * times[part] / barFrames;
      if (end > right)
        end = right;
      renderer->BeginTriangleStrip(4);
      if (part == 2)
        renderer->PrimColor(0.f, 0.2f, 0.f, 1.f);
      else if (slow)
        renderer->PrimColor(1.f, part * 0.25f, part * 0.25f, 1.f);
      else
        renderer->PrimColor(0.25f, part == 0 ? 0.25f : 1.f, part == 0 ? 1.f : 0.25f, 1.f);
      renderer->PrimVertex(CVector3f(left, 0.f, y));
      renderer->PrimVertex(CVector3f(left, 0.f, y + 5.f));
      renderer->PrimVertex(CVector3f(end, 0.f, y));
      renderer->PrimVertex(CVector3f(end, 0.f, y + 5.f));
      renderer->EndPrimitive();
      left = end;
    }
  }
}

#endif
