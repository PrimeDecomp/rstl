#include "rstl/RstlVersions.h"
#include "Kyoto/Graphics/CColor.hpp"

const CColor::Constant CColor::sBlackColor(0x000000FF);
const CColor::Constant CColor::sWhiteColor(0xFFFFFFFF);
const CColor::Constant CColor::sGreyColor(0x808080FF);
const CColor::Constant CColor::sRedColor(0xFF0000FF);
const CColor::Constant CColor::sGreenColor(0x00FF00FF);
const CColor::Constant CColor::sBlueColor(0x0000FFFF);
const CColor::Constant CColor::sYellowColor(0xFFFF00FF);
const CColor::Constant CColor::sPurpleColor(0xA000FFFF);
const CColor::Constant CColor::sOrangeColor(0xFF7000FF);

#if !RSTL_CCOLOR_INLINE_CONSTANTS
const CColor& CColor::Black() { return sBlackColor; }
const CColor& CColor::White() { return sWhiteColor; }
const CColor& CColor::Grey() { return sGreyColor; }
const CColor& CColor::Red() { return sRedColor; }
const CColor& CColor::Green() { return sGreenColor; }
const CColor& CColor::Blue() { return sBlueColor; }
const CColor& CColor::Yellow() { return sYellowColor; }
const CColor& CColor::Purple() { return sPurpleColor; }
const CColor& CColor::Orange() { return sOrangeColor; }
#endif
