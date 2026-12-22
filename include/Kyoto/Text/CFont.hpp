#ifndef _CFONT
#define _CFONT
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Graphics/CColor.hpp"

#include "rstl/types.h"

class CTexture;

#if RSTL_KYOTO_SYSTEM_FONT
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
  static const float skAdvance;  // Guessed name
  static const float skCellSize; // Guessed name

  static void BindSystemFont();
  static void LinearToTile8(unsigned char* destination, unsigned char* source);
  static void TileCopy8(unsigned char* destination, unsigned char* source);

  static unsigned char sSystemFont[65536];
  static bool sFontInitialized;

  int mFontSize;
  float mScale;
};
#else
class CFont {
public:
  CFont(float scale);
  ~CFont();
#if defined(ENABLE_DEBUG_TOOLS) && (RSTL_PRIME1 || RSTL_ECHOES)
  CFont(const CFont& other);
  int StringWidth(const char* str) const;
#endif

  int CharWidth(char) const;
  int GetFontSize() const { return mFontSize; }

  void DrawString(const char* str, long x, long y, const CColor& col) const;

private:
#if defined(ENABLE_DEBUG_TOOLS) && (RSTL_PRIME1 || RSTL_ECHOES)
  static void TileCopy8(uchar* dst, const uchar* src);
  static void LinearToTile8(uchar* dst, const uchar* src);
  static const uchar sSystemFont[65536];
  static int sNumInstances;
  static CTexture* mpTexture;
#endif

  int mFontSize;
  float mScale;
};
#endif
CHECK_SIZEOF(CFont, 0x8)

#endif // _CFONT
