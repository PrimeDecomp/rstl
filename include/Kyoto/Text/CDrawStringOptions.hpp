#ifndef _CDRAWSTRINGOPTIONS
#define _CDRAWSTRINGOPTIONS
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Graphics/CColor.hpp"
#include "Kyoto/Text/TextCommon.hpp"
#include "rstl/reserved_vector.hpp"

class CDrawStringOptions {
public:
  CDrawStringOptions();

  void SetTextDirection(ETextDirection dir) { mDirection = dir; }
  ETextDirection GetTextDirection() const { return mDirection; }
  uint GetPaletteEntry(int idx) const { return mColors[idx]; }

  void SetPaletteEntry(int idx, uint color) { mColors[idx] = color; }
#if RSTL_KYOTO_CHARACTER_SPACING
  void SetCharacterExtraSpace(int spacing) { mExtraCharacterSpacing = spacing; }
#endif
  int GetCharacterExtraSpace() const {
#if RSTL_KYOTO_CHARACTER_SPACING
    return mExtraCharacterSpacing;
#else
    return 0;
#endif
  }

private:
  ETextDirection mDirection;
  rstl::reserved_vector< u32, 16 > mColors;
#if RSTL_KYOTO_CHARACTER_SPACING
  int mExtraCharacterSpacing;
#endif
};

CHECK_SIZEOF(CDrawStringOptions, RSTL_KYOTO_CHARACTER_SPACING ? 0x4c : 0x48)

#endif // _CDRAWSTRINGOPTIONS
