#ifndef _CFONT
#define _CFONT
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Graphics/CColor.hpp"

#include "rstl/types.h"

class CTexture;

class CFont {
public:
  static const int skLineHeight; // Guessed name

  explicit CFont(float scale);
  CFont(const CFont& other);
  ~CFont();
  int CharWidth(char) const;
  int CharsWidth(const char* text, unsigned int length) const;
  int StringWidth(const char* text) const;
  int GetFontSize() const { return mFontSize; }
  void DrawString(const char* str, long x, long y, const CColor& col) const;

private:
#if RSTL_KYOTO_SYSTEM_FONT
  static const float skAdvance;  // Guessed name
  static const float skCellSize; // Guessed name

  static void BindSystemFont();
  static void LinearToTile8(uchar* destination, uchar* source);
  static void TileCopy8(uchar* destination, uchar* source);

  static uchar sSystemFont[65536];
  static bool sFontInitialized;
#elif defined(ENABLE_DEBUG_TOOLS)
  static void TileCopy8(uchar* dst, const uchar* src);
  static void LinearToTile8(uchar* dst, const uchar* src);
  static const uchar sSystemFont[65536];
  static int sNumInstances;
  static CTexture* mpTexture;
#endif

  int mFontSize;
  float mScale;
};
CHECK_SIZEOF(CFont, 0x8)

#endif // _CFONT
