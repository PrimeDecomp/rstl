#include "rstl/RstlVersions.h"
#include "Kyoto/Text/CSaveableState.hpp"

CSaveableState::CSaveableState()
#if RSTL_KYOTO_TEXT_COLOR_ALLOCATOR
: mColors(3, CTextColor(0, 0, 0, 255), rstl::rmemory_allocator())
#else
: mColors(3, CTextColor(0, 0, 0, 255))
#endif
, mColorOverrides(16, false)
, mLineSpacing(1.f)
, mExtraLineSpacing(0)
, mEnableWordWrap(false)
, mJust(kJustification_Left)
, mVjust(kVerticalJustification_Top) {}

bool CSaveableState::IsFinishedLoading()
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
    const
#endif
{
  if (mFont) {
    TToken< CRasterFont > font(mFont.data());
    return font.IsLoaded() && font.GetT()->IsFinishedLoading();
  }

  return false;
}

