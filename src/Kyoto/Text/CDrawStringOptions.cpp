#include "rstl/RstlVersions.h"
#include "Kyoto/Text/CDrawStringOptions.hpp"

static const uint col = 0;

CDrawStringOptions::CDrawStringOptions()
: mDirection(kTD_Horizontal)
, mColors(16, col)
#if RSTL_KYOTO_CHARACTER_SPACING
, mExtraCharacterSpacing(0)
#endif
{}

