#ifndef _DEBUGTOOLS_DEBUGMENUDRAW
#define _DEBUGTOOLS_DEBUGMENUDRAW

#include "DebugTools/DebugMenu.hpp"
#include "Kyoto/Graphics/CColor.hpp"
#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Math/CTransform4f.hpp"
#include "Kyoto/Math/CVector3f.hpp"
#include "rstl/string.hpp"
#include <string.h>

inline void GetDebugMenuRowLayout(int fontSize, float lineSpacing, int itemCount,
                                  const CViewport& viewport, int& rowHeight, int& halfRow,
                                  int& totalHeight, int& y) {
  rowHeight = static_cast< int >(lineSpacing * static_cast< float >(fontSize));
  halfRow = rowHeight / 2;
  totalHeight = rowHeight * (itemCount + 2);
  y = viewport.mHeight / 2 + totalHeight / 2 - halfRow;
}

template < class Item >
inline void MeasureDebugMenuItem(const Item& item, int& maxLength) {
  const int length = strlen(item.mLabel);
  if (length > maxLength) {
    maxLength = length;
  }
}

inline void MeasureDebugMenuTitle(const rstl::string& title, int& maxLength) {
  // The title is framed by " - " on both sides.
  if (static_cast< int >(title.size()) + 6 > maxLength) {
    maxLength = title.size() + 6;
  }
}

template < class RendererPtr >
inline void BeginDebugMenu(const RendererPtr& renderer, const CViewport& viewport) {
  CGraphics::SetOrtho(static_cast< float >(CGraphics::GetViewport().mLeft),
                      static_cast< float >(CGraphics::GetViewport().mLeft + viewport.mWidth),
                      static_cast< float >(CGraphics::GetViewport().mTop + viewport.mHeight),
                      static_cast< float >(CGraphics::GetViewport().mTop), -1.f, 1.f);
  CGraphics::SetViewPointMatrix(CTransform4f::Identity());
  renderer->SetModelMatrix(CTransform4f::Identity());
  renderer->SetBlendMode_AlphaBlended();
}

template < class RendererPtr >
inline void SetDebugMenuCornerColor(const RendererPtr& renderer, float pulse) {
  renderer->PrimColor(pulse, pulse, pulse, 0.75f);
}

template < class RendererPtr >
inline void BeginDebugMenuFrame(const RendererPtr& renderer, float pulse) {
  renderer->BeginTriangleStrip(4);
  SetDebugMenuCornerColor(renderer, pulse);
}

// The left inset scales with glyph size, while the right inset is fixed.
enum { kDebugMenuLeftPaddingGlyphs = 3, kDebugMenuRightPaddingPixels = 10 };

inline float GetDebugMenuBottom(int frameTop, int totalHeight, int halfRow) {
  return static_cast< float >(frameTop) - static_cast< float >(totalHeight) -
         static_cast< float >(halfRow);
}

inline CVector3f GetDebugMenuTopVertex(float x, const int& frameTop, int halfRow) {
  return CVector3f(x, 0.f, static_cast< float >(halfRow + frameTop));
}

template < class Font >
inline void DrawDebugMenuTitle(Font& font, const rstl::string& title, const int& x, int& y,
                               int halfRow) {
#if NONMATCHING
  font.DrawString(title.data(), x, y, CColor::Black());
  font.DrawString(title.data(), x + 1, y + 1, CColor::Grey());
#else
  font.DrawString(title.data(), x, y, CColor::White());
  font.DrawString(title.data(), x + 1, y + 1, CColor::White());
#endif
  font.DrawString(title.data(), x + 2, y + 2, CColor::White());
  // Leave an extra half row between the heading and the options.
  y -= halfRow;
}

// Guessed names. The arrow glyphs framing the selected row.
static const char sLeftArrow[] = "\x8D";
static const char sRightArrow[] = "\x88";

template < class Font, class Items >
inline void DrawDebugMenuSelection(Font& font, const Items& items, const int& index, const int& x,
                                   const int& y, const int& fontSize, const int& maxLength,
                                   const CColor& color) {
  font.DrawString(sLeftArrow, x - fontSize, y, color);
  font.DrawString(items[index].mLabel, x + 1, y - 1, color);
  font.DrawString(sRightArrow, x + fontSize * maxLength, y, color);
}

#endif
